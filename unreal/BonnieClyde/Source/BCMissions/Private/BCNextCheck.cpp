#include "BCNextCheck.h"

#if !UE_BUILD_SHIPPING

#include "BCGameFramework.h"
#include "BCTestMap.h"
#include "BCWholeWorld.h"
#include "BCInputSubsystem.h"
#include "BCLog.h"
#include "BCMissionRun.h"
#include "BCMissionWorld.h"
#include "BCMissionsComponent.h"
#include "BCFall.h"
#include "BCReady.h"
#include "BCMoveStrip.h"
#include "Engine/Engine.h"
#include "CollisionQueryParams.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "CollisionShape.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedPlayerInput.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputKeyEventArgs.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCMinigamesInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCOnlineInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Layout/Children.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Widgets/SWidget.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

namespace BCNextCheck
{
	const FName LawReason = TEXT("next_check");
	const FName Store = TEXT("grapevine_store");
	/** Whoever is hit by a bullet or a car lies no further off than this, cm. */
	constexpr double FarthestFall = 1200.0;

	/** Whoever lies has a capsule that cars ignore, see ABCNPCCharacter::StartRagdoll. */
	bool IsLying(const APawn& Person)
	{
		const UPrimitiveComponent* Body = Cast<UPrimitiveComponent>(Person.GetRootComponent());
		return !Body || Body->GetCollisionResponseToChannel(ECC_Vehicle) == ECR_Ignore;
	}

	FString Folder()
	{
		return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("CheckNext"));
	}

	/** A game of our own is open. Played alone it counts as offline, like the world behind the first page; only a game that was started listens. */
	bool IsOpen(const UBCOnlineServiceBase& Online, const UWorld& Here)
	{
		return Online.GetState() == EBCOnlineState::Hosting || (Online.GetState() == EBCOnlineState::Offline && Here.GetNetMode() == NM_ListenServer);
	}

	/** An empty car with an engine: the nearest thing on wheels may have somebody in it, or horses before it. */
	APawn* FindCar(const UBCVehicleServiceBase* Vehicles, const APawn& From, double Radius)
	{
		TArray<APawn*> All;
		if (Vehicles)
		{
			Vehicles->GetVehicles(All);
		}
		APawn* Best = nullptr;
		for (APawn* One : All)
		{
			const IBCVehicleInterface* Motor = Cast<IBCVehicleInterface>(One);
			const double Away = One ? FVector::Dist2D(One->GetActorLocation(), From.GetActorLocation()) : Radius;
			if (Motor && Away < Radius && !Motor->IsTeam() && !Motor->GetOccupant(0) && Motor->GetSeatPhase(0) == EBCSeatPhase::Free && !BCMissionWorld::IsWrecked(One))
			{
				Radius = Away;
				Best = One;
			}
		}
		return Best;
	}

	bool HasWords(const TSharedRef<SWidget>& From, const TCHAR* Words, int32 Depth)
	{
		if (From->GetTypeAsString() == TEXT("STextBlock") && StaticCastSharedRef<STextBlock>(From)->GetText().ToString().Contains(Words))
		{
			return true;
		}
		FChildren* Children = Depth < 60 ? From->GetChildren() : nullptr;
		for (int32 Index = 0; Children && Index < Children->Num(); ++Index)
		{
			if (HasWords(Children->GetChildAt(Index), Words, Depth + 1))
			{
				return true;
			}
		}
		return false;
	}

	TSharedPtr<SWidget> FindButton(const TSharedRef<SWidget>& From, const TCHAR* Words, int32 Depth)
	{
		if (From->GetTypeAsString() == TEXT("SBCButton"))
		{
			return From->IsEnabled() && HasWords(From, Words, 0) ? TSharedPtr<SWidget>(From) : nullptr;
		}
		FChildren* Children = Depth < 80 ? From->GetChildren() : nullptr;
		for (int32 Index = 0; Children && Index < Children->Num(); ++Index)
		{
			if (const TSharedPtr<SWidget> Below = FindButton(Children->GetChildAt(Index), Words, Depth + 1); Below.IsValid())
			{
				return Below;
			}
		}
		return nullptr;
	}
}

TSharedPtr<FBCNextCheck> FBCNextCheck::Create()
{
	FString List;
	if (GIsEditor || !FParse::Value(FCommandLine::Get(), TEXT("BCCheck="), List, false))
	{
		return nullptr;
	}
	const TSharedRef<FBCNextCheck> New = MakeShared<FBCNextCheck>();
	TArray<FString> Names;
	List.ParseIntoArray(Names, TEXT(","));
	for (const FString& Name : Names)
	{
		New->Steps.Add(FName(*Name));
	}
	return New;
}

void FBCNextCheck::Write(const FString& Line) const
{
	UE_LOG(LogBC, Display, TEXT("CHECK %s"), *Line);
	// Written at once: a crash must not take it along.
	FFileHelper::SaveStringToFile(Line + TEXT("\n"), *(BCNextCheck::Folder() / TEXT("steps.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
}

double FBCNextCheck::LimitOf(FName Step)
{
	if (Step == TEXT("start"))
	{
		return 180.0;
	}
	if (Step == TEXT("sound"))
	{
		return 420.0;
	}
	if (Step == TEXT("scenes"))
	{
		return 480.0;
	}
	if (Step == TEXT("whole"))
	{
		return 300.0;
	}
	if (Step == TEXT("heard"))
	{
		return 200.0;
	}
	if (Step == TEXT("cell") || Step == TEXT("hud") || Step == TEXT("street") || Step == TEXT("reach") || Step == TEXT("nojail"))
	{
		return 220.0;
	}
	if (Step == TEXT("twice") || Step == TEXT("leave") || Step == TEXT("die") || Step == TEXT("job") || Step == TEXT("caught"))
	{
		return 420.0;
	}
	if (Step == TEXT("intro") || Step == TEXT("job2"))
	{
		return Step == TEXT("intro") ? 200.0 : 300.0;
	}
	if (Step == TEXT("fear"))
	{
		return 110.0;
	}
	if (Step == TEXT("newgame") || Step == TEXT("load") || Step == TEXT("arrest") || Step == TEXT("talk"))
	{
		return 260.0;
	}
	if (Step == TEXT("runover"))
	{
		// 24 meetings of about four seconds, eight at most, and up to 25 s until somebody of the crowd comes along
		return 330.0;
	}
	return Step == TEXT("opening") || Step == TEXT("shot") || Step == TEXT("moves") || Step == TEXT("keys") ? 120.0 : Step == TEXT("rob") || Step == TEXT("mug") ? 110.0 : 75.0;
}

// ---------------------------------------------------------------- the course

bool FBCNextCheck::Tick()
{
	const double Now = FPlatformTime::Seconds();
	if (CloseAt > 0.0)
	{
		if (Now > CloseAt)
		{
			FPlatformMisc::RequestExit(false);
			return false;
		}
		return true;
	}
	if (!Steps.IsValidIndex(At))
	{
		Write(TEXT("finished"));
		CloseAt = Now + 2.0;
		return true;
	}
	const FName Step = Steps[At];
	if (!bBegun)
	{
		bBegun = true;
		bReady = bClean = bPictured = false;
		CleanPart = 0;
		Dirt.Reset();
		Part = 0;
		Count = 0;
		TalkFaults.Reset();
		JailCase = 0;
		TalkTimes = 0;
		WholeFaults.Reset();
		WholeBadSince = 0.0;
		Asked.Reset();
		Clerk = nullptr;
		for (double& One : Measured)
		{
			One = 0.0;
		}
		Note.Reset();
		StepSince = PartSince = Now;
		Write(TEXT("begin ") + Step.ToString());
		if (IConsoleVariable* MaxFPS = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
		{
			// Without a screen the game would run at thousands of frames a second, where walking no longer works.
			MaxFPS->Set(60.f, ECVF_SetByCode);
		}
	}
	if (const IBCCharacterInterface* Body = World() && Player() ? Cast<IBCCharacterInterface>(Me()) : nullptr; bBegun && bReady && Body && (Body->IsHeldForGround() || FBCWholeWorld::IsCovered()))
	{
		// Nobody can do anything behind the picture, so the parts of a step do not count that time. The limit of the whole step does, and WatchWhole says when it is too long.
		PartSince += FMath::Clamp(Now - TickedAt, 0.0, 0.5);
	}
	TickedAt = Now;
	EResult Result = EResult::Going;
	const bool bNeedsGame = Step != TEXT("start") && Step != TEXT("title") && Step != TEXT("newgame") && Step != TEXT("opening") && Step != TEXT("intro") && Step != TEXT("load");
	if (bNeedsGame && !bReady)
	{
		// Not on the account of the step: a world may have to be opened first.
		if (IsReady() && !BCTestMap::IsTownGame(World()))
		{
			Note = FString::Printf(TEXT("this is not Grapevine but %s"), *World()->GetOutermost()->GetName());
			Result = EResult::No;
		}
		else if (IsReady() && Clean())
		{
			bReady = true;
			StepSince = PartSince = Now;
		}
		else if (Now - StepSince > 220.0)
		{
			Note = TEXT("there is no running game to begin from");
			Result = EResult::No;
		}
	}
	else
	{
		Result = Run(Step);
		if (Result == EResult::Going && Now - StepSince > LimitOf(Step))
		{
			Result = EResult::No;
			Note = FString::Printf(TEXT("not done after %.0f s, it stopped at part %d. "), LimitOf(Step), Part) + Note;
		}
	}
	WatchWhole();
	if (Result == EResult::Going)
	{
		return true;
	}
	if (!WholeFaults.IsEmpty())
	{
		Result = EResult::No;
		Note = TEXT("the town was not whole: ") + WholeFaults + TEXT(". ") + Note;
	}
	AllUp();
	StopLooking();
	Strip.Reset();
	Write(FString::Printf(TEXT("%s %s: %s%s [%.0f s]"), Result == EResult::Yes ? TEXT("yes") : TEXT("NO"), *Step.ToString(), *Dirt, *Note, Now - StepSince));
	if (FApp::CanEverRender() && (Result == EResult::No || !bPictured))
	{
		FScreenshotRequest::RequestScreenshot(BCNextCheck::Folder() / FString::Printf(TEXT("%s_%s.png"), *Step.ToString(), Result == EResult::Yes ? TEXT("yes") : TEXT("NO")), true, false);
	}
	if (Result == EResult::No && (Step == TEXT("title") || Step == TEXT("newgame")))
	{
		// The pages are in the way now. The script starts again without them.
		CloseAt = Now + 2.0;
		return true;
	}
	++At;
	bBegun = false;
	return true;
}

FBCNextCheck::EResult FBCNextCheck::Run(FName Step)
{
	if (Step == TEXT("start"))
	{
		if (!Player() || !World()->HasBegunPlay() || T() < 2.0)
		{
			return EResult::Going;
		}
		Note = FString::Printf(TEXT("the program runs, map %s"), *World()->GetName());
		return EResult::Yes;
	}
	if (!World() || !Player())
	{
		// Between two worlds
		return EResult::Going;
	}
	if (Step == TEXT("title"))
	{
		return Title();
	}
	if (Step == TEXT("newgame"))
	{
		return NewGame();
	}
	if (Step == TEXT("opening"))
	{
		return Opening();
	}
	if (Step == TEXT("intro"))
	{
		return Intro();
	}
	if (Step == TEXT("load"))
	{
		return Load();
	}
	if (Step == TEXT("twice") || Step == TEXT("leave") || Step == TEXT("die") || Step == TEXT("job") || Step == TEXT("caught"))
	{
		// Between two worlds there is nobody: they wait for that themselves.
		return Return(Step);
	}
	if (!Me())
	{
		return EResult::Going;
	}
	if (Step == TEXT("keys"))
	{
		return Keys();
	}
	if (Step == TEXT("ready") || Step == TEXT("again"))
	{
		// The page READY of the log, measured after twenty seconds in which nobody does anything. Once in a new game and once in one that was loaded.
		if (T() < 20.0)
		{
			return EResult::Going;
		}
		TArray<BCReady::FLine> Lines;
		BCReady::Measure(Lines);
		BCReady::Write(TEXT("for the check"));
		const bool bNo = BCReady::HasNo(Lines);
		Note = bNo ? BCReady::InOneLine(Lines, true) : FString::Printf(TEXT("%d parts of the game answer, none says no"), Lines.Num());
		return bNo ? EResult::No : EResult::Yes;
	}
	if (Step == TEXT("walk"))
	{
		return Walk();
	}
	if (Step == TEXT("talk"))
	{
		return Talk();
	}
	if (Step == TEXT("shoot"))
	{
		return Shoot();
	}
	if (Step == TEXT("drive"))
	{
		return Drive();
	}
	if (Step == TEXT("moves"))
	{
		return Moves();
	}
	if (Step == TEXT("runover"))
	{
		return RunOver();
	}
	if (Step == TEXT("fences"))
	{
		return Fences();
	}
	if (Step == TEXT("shop"))
	{
		return Shop();
	}
	if (Step == TEXT("rob"))
	{
		return Rob();
	}
	if (Step == TEXT("mug"))
	{
		return Mug();
	}
	if (Step == TEXT("fear"))
	{
		return Fear();
	}
	if (Step == TEXT("job2"))
	{
		return JobTwo();
	}
	if (Step == TEXT("scenes"))
	{
		return Scenes();
	}
	if (Step == TEXT("jack"))
	{
		return Jack();
	}
	if (Step == TEXT("arrest"))
	{
		return Arrest(false);
	}
	if (Step == TEXT("cell"))
	{
		return Arrest(true);
	}
	if (Step == TEXT("hud"))
	{
		return Screen();
	}
	if (Step == TEXT("shot"))
	{
		return Shot();
	}
	if (Step == TEXT("save"))
	{
		return Save();
	}
	if (Step == TEXT("street"))
	{
		return Street();
	}
	if (Step == TEXT("reach"))
	{
		return Reaching();
	}
	if (Step == TEXT("nojail"))
	{
		return NoJail();
	}
	if (Step == TEXT("whole"))
	{
		return WholeTown();
	}
	if (Step == TEXT("sound"))
	{
		return Sound();
	}
	if (Step == TEXT("heard"))
	{
		return HeardVoices();
	}
	Note = TEXT("there is no such step");
	return EResult::No;
}

bool FBCNextCheck::IsReady()
{
	UBCOnlineServiceBase* Online = World() ? UBCOnlineServiceBase::Get(World()) : nullptr;
	const double Now = FPlatformTime::Seconds();
	if (!Online || !Player() || Online->GetState() == EBCOnlineState::Opening)
	{
		return false;
	}
	if (!BCNextCheck::IsOpen(*Online, *World()))
	{
		if (Now - AskedAt > 90.0)
		{
			AskedAt = Now;
			Online->StartGame(FString(), EBCJoinAccess::Solo);
		}
		return false;
	}
	if (!Me())
	{
		return false;
	}
	if (UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Player()); Screen && Screen->GetPage() != EBCUIPage::None)
	{
		Screen->ClosePage(EBCUIPage::None);
		return false;
	}
	if (IBCVehicleInterface* Ride = Cast<IBCVehicleInterface>(BCMissionWorld::VehicleOf(Me())))
	{
		// The step before may have ended at the wheel.
		AllUp();
		Ride->TryExit(Me(), true);
		return false;
	}
	if (InScene())
	{
		// As somebody who has seen it: once more every two seconds.
		if (Now > NextSkip)
		{
			NextSkip = Now + 2.0;
			Key(EKeys::SpaceBar, true);
		}
		else if (Now > NextSkip - 1.1)
		{
			Key(EKeys::SpaceBar, false);
		}
		return false;
	}
	if (const IBCMissionsInterface* Work = IBCMissionsInterface::Get(World()); Work && World()->GetTimeSeconds() < 20.0 && !Work->IsMissionDone(TEXT("gv_opening")) && !BCTestMap::IsLeftOut(World(), TEXT("intro")))
	{
		// The first scene begins three seconds after the game. Whoever does not wait for it aims, talks and drives in the middle of it.
		return false;
	}
	AllUp();
	if (IBCLawInterface* Law = IBCLawInterface::Get(World()))
	{
		// Only the step with the arrest wants the police.
		Law->SetSuppressed(BCNextCheck::LawReason, true, Player()->PlayerState);
	}
	return Now - StepSince > 1.0 && FMath::Abs(Me()->GetVelocity().Z) < 10.0;
}

int32 FBCNextCheck::Sweep() const
{
	// Weak: when one goes, another may go with it.
	TArray<TWeakObjectPtr<AActor>> Away;
	if (!World() || !Me())
	{
		return 0;
	}
	for (TActorIterator<APawn> It(World()); It; ++It)
	{
		APawn* Other = *It;
		if (Other == Car.Get())
		{
			// The step still needs it, also as a wreck.
			continue;
		}
		const double Metres = FVector::Dist2D(Other->GetActorLocation(), Me()->GetActorLocation()) / 100.0;
		if (Other == Me() || Metres > 150.0)
		{
			continue;
		}
		if (IBCAIPerson* Person = Cast<IBCAIPerson>(Other))
		{
			const EBCAIBehavior Does = Person->GetBehavior();
			const bool bHostile = Person->GetEnemyActor() != nullptr || Does == EBCAIBehavior::Combat;
			const bool bAfraid = Does == EBCAIBehavior::Flee || Does == EBCAIBehavior::Cower || Does == EBCAIBehavior::Surrender;
			if (BCMissionWorld::VehicleOf(Other))
			{
				// Whoever sits in a car leaves with it.
				continue;
			}
			if (Person->IsEssential() && Person->IsAliveAndUp())
			{
				if (bHostile)
				{
					Person->SetEnemy(nullptr);
				}
				continue;
			}
			if (!Person->IsAliveAndUp() || bHostile || (bAfraid && Metres < 40.0))
			{
				Away.Add(Other);
			}
		}
		else if (Cast<IBCVehicleInterface>(Other) && Metres < 60.0 && BCMissionWorld::IsWrecked(Other) && BCMissionWorld::VehicleOf(Me()) != Other)
		{
			Away.Add(Other);
		}
	}
	for (const TWeakObjectPtr<AActor>& One : Away)
	{
		if (One.IsValid())
		{
			One->Destroy();
		}
	}
	return Away.Num();
}

bool FBCNextCheck::Clean()
{
	const double Now = FPlatformTime::Seconds();
	IBCCombatantInterface* Body = IBCCombatantInterface::Get(Me());
	IBCLawInterface* Law = IBCLawInterface::Get(World());
	const APlayerState* Mine = Player()->PlayerState;
	if (bClean || !Body || !Mine)
	{
		return bClean;
	}
	if (CleanPart == 0)
	{
		CleanSince = Now;
		CleanPart = 1;
	}
	if (CleanPart == 1)
	{
		if (Law && Law->GetCustody(Mine) != EBCCustody::Free && Now - CleanSince < 20.0)
		{
			// Handcuffs from the step before: they come off by themselves.
			return false;
		}
		if (UBCMissionsComponent* Work = UBCMissionsComponent::Get(World()))
		{
			if (const ABCMissionRun* Run = Work->FindRunOf(Mine))
			{
				Work->RunUIAction(Player(), TEXT("mission.quit"), Run->MissionId, 0);
			}
		}
		if (Law)
		{
			Law->ClearHeat(Mine);
		}
		if (Body->GetCondition() != EBCCondition::Able)
		{
			Body->Revive(Body->GetMaxHealth());
		}
		Body->RestoreHealth(Body->GetMaxHealth());
		Body->SetHolstered(true);
		GEngine->Exec(World(), TEXT("BC.Weather Clear 600 now"));
		if (ABCGameState* Clock = World()->GetGameState<ABCGameState>(); Clock && (Clock->Hour < 9.f || Clock->Hour > 12.f))
		{
			Clock->SetClock(Clock->Day, 10.f);
		}
		const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World());
		if (const FBCPlace* Place = Things ? Things->FindPlace(BCNextCheck::Store) : nullptr)
		{
			if (IBCEconomyInterface* Economy = IBCEconomyInterface::Get(World()))
			{
				// The step before may have robbed it, and then it is closed until the next morning.
				Economy->ResetRobbery(BCNextCheck::Store);
			}
			const FVector Door = Place->GetDoorLocation();
			Put(Door + (Door - Place->Transform.GetLocation()).GetSafeNormal2D() * 600.0, Door);
		}
		Sweep();
		CleanPart = 2;
		CleanSince = Now;
		return false;
	}
	if (Now - CleanSince < 1.0)
	{
		return false;
	}
	const bool bWanted = Law && Law->GetHeat(Mine) > 0.05f;
	const int32 Left = Sweep();
	if ((Left > 0 || bWanted) && Now - CleanSince < 8.0)
	{
		return false;
	}
	if (bWanted)
	{
		Dirt = TEXT("(began with the police after the player) ");
	}
	else if (Left > 0)
	{
		Dirt = TEXT("(began with somebody hostile, afraid or dead near by) ");
	}
	bClean = true;
	return true;
}

void FBCNextCheck::Moment()
{
	if (!bPictured && FApp::CanEverRender() && Steps.IsValidIndex(At))
	{
		bPictured = true;
		FScreenshotRequest::RequestScreenshot(BCNextCheck::Folder() / Steps[At].ToString() + TEXT("_moment.png"), true, false);
	}
}

bool FBCNextCheck::FindWay(double Length, FVector& OutWay) const
{
	const FVector Feet = Me()->GetActorLocation() - FVector(0.0, 0.0, 90.0);
	FCollisionQueryParams Query(SCENE_QUERY_STAT(BCFreeWay), false, Me());
	for (int32 Turn = 0; Turn < 24; ++Turn)
	{
		const FVector Way = FRotator(0.0, Player()->GetControlRotation().Yaw + Turn * 15.0, 0.0).Vector();
		FVector Spot = Feet + Way * Length;
		FHitResult Hit;
		// Four metres more, for the fall.
		if (BCMissionWorld::HasFloor(World(), Spot) && FMath::Abs(Spot.Z - Feet.Z) < 120.0
			&& !World()->LineTraceSingleByChannel(Hit, Feet + FVector(0.0, 0.0, 110.0), Feet + FVector(0.0, 0.0, 110.0) + Way * (Length + 400.0), ECC_Visibility, Query))
		{
			OutWay = Way;
			return true;
		}
	}
	return false;
}

APawn* FBCNextCheck::MakeStranger(double Ahead) const
{
	IBCAIService* People = IBCAIService::Get(World());
	FVector Way;
	if (!People || !FindWay(Ahead, Way))
	{
		return nullptr;
	}
	FVector Spot = Me()->GetActorLocation() - FVector(0.0, 0.0, 90.0) + Way * Ahead;
	BCMissionWorld::HasFloor(World(), Spot);
	FBCAISpawn One;
	One.Transform = FTransform((-Way).Rotation(), Spot + FVector(0.0, 0.0, 95.0));
	One.Seed = 7100 + At;
	One.Bravery = 0.3f;
	One.bPersistent = false;
	return People->SpawnNPC(One);
}

FVector FBCNextCheck::BodyOf(const APawn& Person)
{
	const USkeletalMeshComponent* Mesh = Person.FindComponentByClass<USkeletalMeshComponent>();
	static const FName Hips(TEXT("hips"));
	return Mesh && Mesh->GetBoneIndex(Hips) != INDEX_NONE ? Mesh->GetBoneLocation(Hips) : Person.GetActorLocation();
}

// ---------------------------------------------------------------- the steps

FBCNextCheck::EResult FBCNextCheck::Title()
{
	const UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Player());
	if (!Screen || Screen->GetPage() != EBCUIPage::Title)
	{
		PartSince = FPlatformTime::Seconds();
		return EResult::Going;
	}
	if (T() < 6.0)
	{
		return EResult::Going;
	}
	Note = TEXT("the first page is there");
	return EResult::Yes;
}

FBCNextCheck::EResult FBCNextCheck::NewGame()
{
	const UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Player());
	const UBCOnlineServiceBase* Online = UBCOnlineServiceBase::Get(World());
	if (!Screen || !Online)
	{
		return EResult::Going;
	}
	const EBCUIPage Page = Screen->GetPage();
	if (Part == 0)
	{
		if (Page == EBCUIPage::Title && T() > 1.0)
		{
			OldWorld = World();
			Note = PressButton(TEXT("New game")) ? TEXT("no new world opens") : TEXT("there is no button \"New game\"");
			Part = 2;
			PartSince = FPlatformTime::Seconds();
		}
	}
	else if (Part == 2)
	{
		if (World() != OldWorld.Get() && BCNextCheck::IsOpen(*Online, *World()) && Me())
		{
			Note = TEXT("the world is open, but no page to choose a character");
			Next();
		}
	}
	else if (Part == 3)
	{
		if (Page == EBCUIPage::Cast && T() > 3.0)
		{
			Note = PressButton(TEXT("Clyde Barrow")) ? TEXT("the page of the characters does not close") : TEXT("there is no Clyde Barrow on the page of the characters");
			Next();
		}
	}
	else if (Page == EBCUIPage::None || Page == EBCUIPage::Title)
	{
		const ABCPlayerState* Mine = Player()->GetPlayerState<ABCPlayerState>();
		Note = FString::Printf(TEXT("a new game with the keys: first page, new game, character. Plays %s"), Mine ? *Mine->CastId.ToString() : TEXT("nobody"));
		if (!World()->GetOutermost()->GetName().EndsWith(TEXT("/L_Grapevine")))
		{
			Note = FString::Printf(TEXT("a new game opens the wrong map: %s"), *World()->GetOutermost()->GetName());
			return EResult::No;
		}
		return Page == EBCUIPage::None && Mine && Mine->CastId == TEXT("clyde") ? EResult::Yes : EResult::No;
	}
	return EResult::Going;
}

FBCNextCheck::EResult FBCNextCheck::Opening()
{
	const UBCOnlineServiceBase* Online = UBCOnlineServiceBase::Get(World());
	const IBCMissionsInterface* Work = IBCMissionsInterface::Get(World());
	if (Part == 0 && Online && !BCNextCheck::IsOpen(*Online, *World()))
	{
		// After a crash: a new game, or there is no opening.
		IsReady();
		StepSince = PartSince = FPlatformTime::Seconds();
		return FPlatformTime::Seconds() - AskedAt < 200.0 || AskedAt < 0.0 ? EResult::Going : EResult::No;
	}
	FName Mission;
	const bool bScene = InScene(&Mission);
	const ABCGameState* Clock = World()->GetGameState<ABCGameState>();
	if (Part == 0)
	{
		if (UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Player()); Screen && Screen->GetPage() == EBCUIPage::Cast)
		{
			Screen->ClosePage(EBCUIPage::Cast);
		}
		if (BCTestMap::IsLeftOut(World(), TEXT("intro")))
		{
			// Without a scene: the title, and then one plays.
			Note = bScene ? TEXT("a scene plays, and there should be none") : TEXT("the game does not begin");
			return bScene ? EResult::No : Work && Work->IsMissionDone(TEXT("gv_opening")) && T() > 6.0 ? EResult::Yes : EResult::Going;
		}
		Note = TEXT("no scene begins");
		if (bScene && Mission == TEXT("gv_opening"))
		{
			Note = TEXT("the scene does not end");
			Next();
		}
	}
	else if (Part == 1 && !bScene)
	{
		const double Took = T();
		const int32 Date = Clock ? Clock->GetDateDay() : -1;
		int32 Wanted = 454;
		GConfig->GetInt(TEXT("TownGame"), TEXT("FirstDay"), Wanted, GGameIni);
		const bool bDone = Work && Work->IsMissionDone(TEXT("gv_opening"));
		Note = FString::Printf(TEXT("the first scene took %.0f s, on day %d of %d, %s"), Took, Date, Wanted, bDone ? TEXT("and counts as seen") : TEXT("but does not count as seen"));
		return Took > 10.0 && Date == Wanted && bDone ? EResult::Yes : EResult::No;
	}
	return EResult::Going;
}

FBCNextCheck::EResult FBCNextCheck::Walk()
{
	if (Part == 0)
	{
		From = Me()->GetActorLocation();
		Key(EKeys::W, true);
		Next();
	}
	else if (T() > 2.0)
	{
		const double Way = FVector::Dist2D(Me()->GetActorLocation(), From);
		AllUp();
		if (Way < 100.0 && ++Count < 4)
		{
			// Perhaps a wall: a quarter turn, and again.
			Player()->SetControlRotation(FRotator(0.0, Player()->GetControlRotation().Yaw + 90.0, 0.0));
			Part = 0;
			return EResult::Going;
		}
		Note = FString::Printf(TEXT("W walks %.1f m in two seconds"), Way * 0.01);
		return Way >= 100.0 ? EResult::Yes : EResult::No;
	}
	return EResult::Going;
}

FBCNextCheck::EResult FBCNextCheck::Shoot()
{
	IBCCombatantInterface* Arms = IBCCombatantInterface::Get(Me());
	if (!Arms)
	{
		return EResult::Going;
	}
	if (Part == 0)
	{
		Arms->GiveWeapon(TEXT("revolver"), 24, true);
		// Over the roofs: nobody is to be hurt by a test.
		Player()->SetControlRotation(FRotator(28.0, Player()->GetControlRotation().Yaw, 0.0));
		Next();
	}
	else if (Part == 1 && T() > 1.0)
	{
		Measured[1] = Player()->PlayerCameraManager ? Player()->PlayerCameraManager->GetFOVAngle() : 0.0;
		Key(EKeys::RightMouseButton, true);
		Next();
	}
	else if (Part == 2 && T() <= 1.5)
	{
		// The gun is at the eye when the lens stands still again.
		const double Lens = Player()->PlayerCameraManager ? Player()->PlayerCameraManager->GetFOVAngle() : 0.0;
		if (FMath::Abs(Lens - Measured[1]) > 0.15)
		{
			Measured[0] = T();
		}
		Measured[1] = Lens;
	}
	else if (Part == 2)
	{
		if (!Arms->IsAimingWeapon())
		{
			Note = TEXT("the right button does not aim");
			return T() > 5.0 ? EResult::No : EResult::Going;
		}
		Before = Arms->GetClip();
		Measured[1] = Arms->GetSpreadDegrees();
		Sight = Player()->PlayerCameraManager ? Player()->PlayerCameraManager->GetCameraRotation() : Player()->GetControlRotation();
		Key(EKeys::LeftMouseButton, true);
		Next();
	}
	else if (Part == 3 && T() <= 0.8)
	{
		const FRotator Eye = Player()->PlayerCameraManager ? Player()->PlayerCameraManager->GetCameraRotation() : Player()->GetControlRotation();
		Measured[2] = FMath::Max(Measured[2], FMath::FindDeltaAngleDegrees(Sight.Pitch, Eye.Pitch));
	}
	else if (Part == 3)
	{
		const int32 Clip = Arms->GetClip();
		Note = FString::Printf(TEXT("aims, and a shot takes the revolver from %d rounds to %d. The gun is at the eye after %.2f s, the cone is %.2f degrees, the view kicks up by %.1f degrees"), static_cast<int32>(Before), Clip, Measured[0], Measured[1], Measured[2]);
		if (Clip < Before)
		{
			AllUp();
			Next();
			return EResult::Going;
		}
		return T() > 3.0 ? EResult::No : EResult::Going;
	}
	else if (Part == 4 && T() > 0.5)
	{
		// And now at somebody, seven metres away.
		Clerk = MakeStranger(700.0);
		if (!Clerk.IsValid())
		{
			Note = TEXT("there is no room for somebody to shoot at");
			return T() > 5.0 ? EResult::No : EResult::Going;
		}
		Count = 0;
		RunFalls = BCFall::GetLast().Falls;
		RunStill = -1.0;
		Next();
	}
	else if (Part == 5)
	{
		if (!Clerk.IsValid())
		{
			Note = TEXT("the one who was to be shot is gone");
			return EResult::No;
		}
		LookAt(Clerk->GetActorLocation() + FVector(0.0, 0.0, 20.0));
		Key(EKeys::RightMouseButton, true);
		if (BCNextCheck::IsLying(*Clerk))
		{
			RunHitAt = BodyOf(*Clerk);
			Key(EKeys::LeftMouseButton, false);
			Next();
		}
		else if (T() > 6.0)
		{
			AllUp();
			Note = FString::Printf(TEXT("%d shots at somebody seven metres away, and they do not fall"), Count);
			return EResult::No;
		}
		else if (T() > 1.2)
		{
			const bool bPull = FMath::Fmod(T() - 1.2, 0.9) < 0.15;
			Count += bPull && !Held.Contains(EKeys::LeftMouseButton) ? 1 : 0;
			Key(EKeys::LeftMouseButton, bPull);
		}
	}
	else if (Part == 6)
	{
		if (T() > 0.25)
		{
			Moment();
		}
		if (!Clerk.IsValid())
		{
			Note = TEXT("the body is gone before it lies still");
			return EResult::No;
		}
		RunRest = FVector::Dist2D(BodyOf(*Clerk), RunHitAt);
		if (RunStill < 0.0 && (BCFall::GetLast().Falls != RunFalls || !BCNextCheck::IsLying(*Clerk) || !FApp::CanEverRender()))
		{
			RunStill = T();
		}
		const bool bStill = RunStill >= 0.0 && T() > RunStill + 0.3;
		if (bStill || T() > 6.0)
		{
			AllUp();
			Arms->SetHolstered(true);
			const bool bNear = RunRest <= BCNextCheck::FarthestFall;
			Note = FString::Printf(TEXT("somebody seven metres away falls after %d shots and lies %.1f m from there%s. The gun is at the eye after %.2f s and kicks up by %.1f degrees"), Count, RunRest * 0.01,
				!bNear ? TEXT(", which is too far") : bStill ? TEXT("") : TEXT(", but does not come to rest"), Measured[0], Measured[2]);
			Clerk->Destroy();
			Clerk = nullptr;
			return bStill && bNear ? EResult::Yes : EResult::No;
		}
	}
	return EResult::Going;
}

FBCNextCheck::EResult FBCNextCheck::Drive()
{
	UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(World());
	IBCVehicleInterface* Motor = Cast<IBCVehicleInterface>(Car.Get());
	if (Part == 0)
	{
		Car = BCNextCheck::FindCar(Vehicles, *Me(), 6000.0);
		Motor = Cast<IBCVehicleInterface>(Car.Get());
		if (!Motor)
		{
			Note = TEXT("no empty car within 60 m");
			return EResult::No;
		}
		const FVector Door = Motor->GetDoorTransform(0).GetLocation();
		Put(Door + (Door - Car->GetActorLocation()).GetSafeNormal2D() * 60.0, Car->GetActorLocation());
		Next();
		return EResult::Going;
	}
	if (!Motor)
	{
		Note = TEXT("the car is gone");
		return EResult::No;
	}
	if (Part == 1)
	{
		LookAt(Car->GetActorLocation() + FVector(0.0, 0.0, 60.0));
		Note = TEXT("E does not open the car");
		if (T() > 1.6)
		{
			Key(EKeys::E, true);
			Next();
		}
	}
	else if (Part == 2)
	{
		if (T() > 0.12)
		{
			Key(EKeys::E, false);
		}
		if (BCMissionWorld::VehicleOf(Me()) == Car.Get() && Motor->GetSeatPhase(0) == EBCSeatPhase::Seated)
		{
			Measured[0] = T();
			Note = TEXT("sits in the car, but the engine does not start");
			Next();
		}
		else if (T() > 10.0 && Count++ < 3)
		{
			// Somebody may have stood there, and E was for them: beside the door once more.
			const FVector Door = Motor->GetDoorTransform(0).GetLocation();
			Put(Door + (Door - Car->GetActorLocation()).GetSafeNormal2D() * 60.0, Car->GetActorLocation());
			Part = 1;
			PartSince = FPlatformTime::Seconds();
		}
	}
	else if (Part == 3)
	{
		FBCVehicleReadout Readout;
		Motor->GetReadout(Readout);
		if (Readout.bEngineOn)
		{
			From = Car->GetActorLocation();
			Key(EKeys::W, true);
			Next();
		}
	}
	else if (Part == 4 && T() > 4.0)
	{
		const double Way = FVector::Dist2D(Car->GetActorLocation(), From);
		if (Way < 200.0 && Count < 10)
		{
			// Something stands before it.
			Count = 10;
			AllUp();
			Key(EKeys::S, true);
			PartSince = FPlatformTime::Seconds();
			return EResult::Going;
		}
		AllUp();
		// The brake pedal of the way it rolls
		Key(Count < 10 ? EKeys::S : EKeys::W, true);
		Before = FMath::RoundToInt64(Way);
		From = Car->GetActorLocation();
		Measured[1] = Car->GetVelocity().Size2D();
		Next();
	}
	else if (Part == 5 && T() <= 4.0)
	{
		if (Measured[2] <= 0.0 && (Car->GetVelocity().Size2D() < 60.0 || T() > 3.8))
		{
			Measured[2] = FMath::Max(1.0, FVector::Dist2D(Car->GetActorLocation(), From));
			AllUp();
			Key(EKeys::SpaceBar, true);
		}
	}
	else if (Part == 5)
	{
		AllUp();
		Key(EKeys::E, true);
		Next();
	}
	else if (Part == 6)
	{
		if (T() > 0.12)
		{
			Key(EKeys::E, false);
		}
		const bool bOut = !BCMissionWorld::VehicleOf(Me());
		if (bOut && Measured[3] <= 0.0)
		{
			Measured[3] = T();
		}
		if ((bOut && T() > 2.0) || T() > 8.0)
		{
			Note = FString::Printf(TEXT("sits at the wheel after %.1f s, drives %.0f m in four seconds, brakes from %.0f km/h in %.0f m, is out after %.1f s, %s"), Measured[0], Before * 0.01, Measured[1] * 0.036, Measured[2] * 0.01, Measured[3], bOut ? TEXT("and gets out") : TEXT("but does not get out"));
			return bOut && Before >= 200 ? EResult::Yes : EResult::No;
		}
	}
	return EResult::Going;
}

namespace BCNextCheck
{
	const double RunSpeeds[] = { 20.0, 40.0, 90.0 };
	/** So many who stand in the way are tried at each speed, one after another; of the other kinds one. */
	constexpr int32 RunRounds = 4;
	const TCHAR* const RunKinds[] = { TEXT("standing"), TEXT("sitting"), TEXT("in a scene"), TEXT("of the crowd"), TEXT("running away") };
}

namespace BCNextCheck
{
	struct FFence
	{
		const TCHAR* Name;
		double Strands[3];
		double Thick;
		bool bCross;
	};
	/** The heights of UBCWorldBuilder::BuildFences. */
	const FFence FenceList[] = {
		{ TEXT("barbed wire"), { 53.0, 84.0, 116.0 }, 0.44, true }, { TEXT("split rails"), { 40.0, 79.0, 118.0 }, 9.0, true }, { TEXT("a half buried fence"), { 20.0, 43.0, 68.0 }, 0.44, true },
		{ TEXT("an iron fence"), { 40.0, 100.0, 158.0 }, 3.0, false }, { TEXT("a single post"), { 0.0, 0.0, 0.0 }, 12.0, false }
	};
}

FBCNextCheck::EResult FBCNextCheck::Fences()
{
	constexpr int32 Num = UE_ARRAY_COUNT(BCNextCheck::FenceList);
	constexpr double Away = 230.0;
	const auto Clear = [this]()
	{
		for (const TWeakObjectPtr<AActor>& One : FenceParts)
		{
			if (AActor* Piece = One.Get())
			{
				Piece->Destroy();
			}
		}
		FenceParts.Reset();
	};
	if (Part == 0)
	{
		// Six free metres over flat ground
		RunFaults.Reset();
		const FVector Here = Me()->GetActorLocation();
		for (int32 Turn = 0; Turn < 96; ++Turn)
		{
			const FVector Way = FRotator(0.0, Turn * 15.0, 0.0).Vector();
			FVector Start = Here + FRotator(0.0, Turn * 47.0, 0.0).Vector() * (Turn / 24 * 700.0);
			FVector End = Start + Way * 600.0;
			FHitResult Hit;
			FCollisionQueryParams Query(SCENE_QUERY_STAT(BCFenceCheck), false, Me());
			if (BCMissionWorld::HasFloor(World(), Start) && BCMissionWorld::HasFloor(World(), End) && FMath::Abs(Start.Z - End.Z) < 12.0
				&& !World()->SweepSingleByChannel(Hit, Start + FVector(0.0, 0.0, 95.0), End + FVector(0.0, 0.0, 95.0), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(70.f), Query))
			{
				RunSpot = Start;
				RunWay = Way;
				Next();
				return EResult::Going;
			}
		}
		Note = TEXT("no free place for a fence");
		return EResult::No;
	}
	if (Part == 1)
	{
		Clear();
		if (Count >= Num)
		{
			Note = RunFaults.IsEmpty() ? FString(TEXT("over wire, rails and a buried fence, and not over an iron fence or a post")) : TEXT("WRONG: ") + RunFaults;
			return RunFaults.IsEmpty() ? EResult::Yes : EResult::No;
		}
		const BCNextCheck::FFence& Fence = BCNextCheck::FenceList[Count];
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		const FVector Foot = RunSpot + RunWay * Away;
		const FVector Side(-RunWay.Y, RunWay.X, 0.0);
		const auto Beam = [this, Cube, &Foot](const FVector& Middle, const FVector& Size)
		{
			AStaticMeshActor* Piece = World()->SpawnActor<AStaticMeshActor>(Foot + Middle, RunWay.Rotation());
			if (Piece && Cube)
			{
				Piece->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
				Piece->GetStaticMeshComponent()->SetStaticMesh(Cube);
				Piece->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BCBuilding"));
				Piece->SetActorScale3D(Size * 0.01);
				FenceParts.Add(Piece);
			}
		};
		if (Fence.Strands[2] <= 0.0)
		{
			Beam(FVector(0.0, 0.0, 60.0), FVector(Fence.Thick, Fence.Thick, 120.0));
		}
		else
		{
			for (const double Height : Fence.Strands)
			{
				Beam(FVector(0.0, 0.0, Height), FVector(Fence.Thick, 400.0, Fence.Thick));
			}
			for (const double End : { -200.0, 200.0 })
			{
				Beam(Side * End + FVector(0.0, 0.0, Fence.Strands[2] * 0.5 + 5.0), FVector(12.0, 12.0, Fence.Strands[2] + 10.0));
			}
		}
		Put(RunSpot, RunSpot + RunWay * 500.0);
		LookAt(RunSpot + RunWay * 800.0 + FVector(0.0, 0.0, 100.0));
		Next();
	}
	else if (Part == 2 && T() > 0.8)
	{
		Key(EKeys::W, true);
		Next();
	}
	else if (Part == 3)
	{
		const double Along = FVector::DotProduct(Me()->GetActorLocation() - RunSpot, RunWay);
		if (Along > Away - 85.0 || T() > 2.0)
		{
			Key(EKeys::SpaceBar, true);
			Next();
		}
	}
	else if (Part == 4)
	{
		if (T() > 0.12)
		{
			Key(EKeys::SpaceBar, false);
		}
		if (T() > 0.6)
		{
			Key(EKeys::W, false);
		}
		if (T() > 2.0)
		{
			const BCNextCheck::FFence& Fence = BCNextCheck::FenceList[Count];
			const double Beyond = FVector::DotProduct(Me()->GetActorLocation() - RunSpot, RunWay) - Away;
			const bool bAcross = Beyond > 25.0 && FMath::Abs(FVector::DotProduct(Me()->GetActorLocation() - RunSpot, FVector(-RunWay.Y, RunWay.X, 0.0))) < 190.0;
			// A single post is walked round, which is as it should be.
			if (Fence.bCross != bAcross && Fence.Strands[2] > 0.0)
			{
				RunFaults += FString::Printf(TEXT("%s: %s, %.0f cm beyond it; "), Fence.Name, Fence.bCross ? TEXT("not over it") : TEXT("over it"), Beyond);
			}
			else if (FMath::Abs(Beyond) < 24.0)
			{
				RunFaults += FString::Printf(TEXT("%s: stands in it; "), Fence.Name);
			}
			AllUp();
			++Count;
			Part = 1;
			PartSince = FPlatformTime::Seconds();
		}
	}
	return EResult::Going;
}

FBCNextCheck::EResult FBCNextCheck::RunOver()
{
	constexpr int32 NumSpeeds = UE_ARRAY_COUNT(BCNextCheck::RunSpeeds);
	constexpr int32 NumKinds = UE_ARRAY_COUNT(BCNextCheck::RunKinds);
	IBCAIService* People = IBCAIService::Get(World());
	UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(World());
	IConsoleVariable* MaxFPS = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"));
	if (!People || !Vehicles)
	{
		return EResult::Going;
	}
	if (Part == 0)
	{
		Car = BCNextCheck::FindCar(Vehicles, *Me(), 6000.0);
		IBCVehicleInterface* Motor = Cast<IBCVehicleInterface>(Car.Get());
		if (Motor)
		{
			// Nobody gets in from across the street.
			const FVector Door = Motor->GetDoorTransform(0).GetLocation();
			Put(Door + (Door - Car->GetActorLocation()).GetSafeNormal2D() * 60.0, Car->GetActorLocation());
		}
		if (!Motor || !Motor->TryEnter(Me(), 0))
		{
			Note = TEXT("no car to sit in within 60 m");
			return EResult::No;
		}
		RunFrom = Car->GetActorTransform();
		RunFaults.Reset();
		for (int32 Index = 0; Index < NumSpeeds; ++Index)
		{
			RunTried[Index] = RunOverOf[Index] = 0;
		}
		for (int32 Index = 0; Index < 2; ++Index)
		{
			RunOthers[Index] = RunOthersHit[Index] = 0;
		}
		Measured[2] = 0.0;
		Count = 0;
		Before = 0;
		Next();
		return EResult::Going;
	}
	UPrimitiveComponent* Hull = Car.IsValid() ? Cast<UPrimitiveComponent>(Car->GetRootComponent()) : nullptr;
	if (!Hull)
	{
		Note = TEXT("the car is gone");
		return EResult::No;
	}
	const int32 Kind = FMath::Max(0, Count / NumSpeeds - (BCNextCheck::RunRounds - 1));
	// At 20 km/h nobody catches up with somebody who runs.
	const double Speed = (Kind == 4 && Count % NumSpeeds == 0 ? 60.0 : BCNextCheck::RunSpeeds[Count % NumSpeeds]) / 0.036;
	if (Part == 1)
	{
		if (T() < 3.0)
		{
			return EResult::Going;
		}
		if (!Hull->IsSimulatingPhysics())
		{
			Note = TEXT("the car does not wake up with somebody at the wheel");
			return T() > 10.0 ? EResult::No : EResult::Going;
		}
		Next();
	}
	else if (Part == 2)
	{
		if (Kind >= NumKinds)
		{
			if (MaxFPS)
			{
				MaxFPS->Set(60.f, ECVF_SetByCode);
			}
			// The next step wants a car as well.
			Car->SetActorTransform(RunFrom, false, nullptr, ETeleportType::TeleportPhysics);
			if (IBCVehicleInterface* Motor = Cast<IBCVehicleInterface>(Car.Get()))
			{
				Motor->TryExit(Me(), true);
			}
			Note = FString::Printf(TEXT("who stood there: %d of %d at 20 km/h, %d of %d at 40, %d of %d at 90; %d of %d of the crowd, %d of %d who ran away; all together %d of %d run over, %d got away%s%s"), RunOverOf[0], RunTried[0], RunOverOf[1], RunTried[1], RunOverOf[2], RunTried[2],
				RunOthersHit[0], RunOthers[0], RunOthersHit[1], RunOthers[1], static_cast<int32>(Before), Count, static_cast<int32>(Measured[2]), RunFaults.IsEmpty() ? TEXT("") : TEXT(". WRONG: "), *RunFaults);
			return RunFaults.IsEmpty() && RunOverOf[1] >= 3 && RunOverOf[2] >= BCNextCheck::RunRounds && RunOthersHit[0] > 0 && RunOthersHit[1] > 0 ? EResult::Yes : EResult::No;
		}
		if (Kind == 3 && T() > 0.5 && GFrameCounter % 20 != 0)
		{
			// Waits for somebody to come along; one look in twenty frames is enough.
			return EResult::Going;
		}
		// Friends of the last one must not shoot at the driver.
		Sweep();
		if (IBCCombatantInterface* Driver = IBCCombatantInterface::Get(Me()))
		{
			Driver->RestoreHealth(Driver->GetMaxHealth());
		}
		IBCVehicleInterface* Wheel = Cast<IBCVehicleInterface>(Car.Get());
		if (!Wheel || BCMissionWorld::IsWrecked(Car.Get()))
		{
			Note = FString::Printf(TEXT("the car did not last: gone or a wreck after %d of the meetings. "), Count) + RunFaults;
			return EResult::No;
		}
		Wheel->Repair(1.f, true);
		if (BCMissionWorld::VehicleOf(Me()) != Car.Get())
		{
			// Thrown out, or shot at the wheel: in again, tried every six seconds. The walk to the door and the clip of getting in take three.
			if (Measured[3] < 1.0 || T() > 6.0)
			{
				if ((Measured[3] += 1.0) > 5.0)
				{
					Note = FString::Printf(TEXT("the driver does not stay in the car, after %d of the meetings. "), Count) + RunFaults;
					return EResult::No;
				}
				const FVector Door = Wheel->GetDoorTransform(0).GetLocation();
				Put(Door + (Door - Car->GetActorLocation()).GetSafeNormal2D() * 60.0, Car->GetActorLocation());
				Wheel->TryEnter(Me(), 0);
				PartSince = FPlatformTime::Seconds();
			}
			return EResult::Going;
		}
		Measured[3] = 0.0;
		// The place where the car stood, turned until there is a free way of 24 m.
		FVector Ahead = RunFrom.GetRotation().GetForwardVector().GetSafeNormal2D();
		FVector Start = RunFrom.GetLocation();
		FVector Spot = FVector::ZeroVector;
		bool bPlace = false;
		for (int32 Turn = 0; Turn < 24 && !bPlace; ++Turn)
		{
			// At 90 m there are 23 m between two directions: for the crowd each look is turned a little further, or most people are never seen.
			const FVector Way = Ahead.RotateAngleAxis(Turn * 15.0 + (Kind == 3 ? (GFrameCounter / 20 % 5) * 3.0 : 0.0), FVector::UpVector);
			const FVector Eye = RunFrom.GetLocation() + FVector(0.0, 0.0, 60.0);
			FCollisionQueryParams Query(SCENE_QUERY_STAT(BCRunOver), false, Car.Get());
			Query.AddIgnoredActor(Me());
			if (Kind == 3)
			{
				// Only a picture: nobody has made a person of them yet.
				if (!People->FindCrowdOnRay(Eye, Eye + Way * 9000.0, 250.f, Spot))
				{
					continue;
				}
				// From any side on which there is room for 14 m of street, and a little behind them. They walk between houses, posts and porches.
				for (int32 Side = 0; Side < 24 && !bPlace; ++Side)
				{
					const FVector To = (Spot - RunFrom.GetLocation()).GetSafeNormal2D().RotateAngleAxis(Side * 15.0, FVector::UpVector);
					const FVector Far = Spot - To * 1400.0;
					FHitResult Street;
					FHitResult Wall;
					if (!World()->LineTraceSingleByChannel(Street, Far + FVector(0.0, 0.0, 250.0), Far - FVector(0.0, 0.0, 400.0), ECC_WorldStatic, Query) || Street.ImpactNormal.Z < 0.9 || FMath::Abs(Street.ImpactPoint.Z - Spot.Z) > 120.0)
					{
						continue;
					}
					const FVector Hood = Street.ImpactPoint + FVector(0.0, 0.0, 70.0);
					if (!World()->SweepSingleByChannel(Wall, Hood + FVector(0.0, 0.0, 45.0), FVector(Spot.X, Spot.Y, Hood.Z + 45.0) + To * 200.0, To.ToOrientationQuat(), ECC_WorldStatic, FCollisionShape::MakeBox(FVector(200.0, 85.0, 45.0)), Query)
						&& !World()->OverlapBlockingTestByChannel(Hood + FVector(0.0, 0.0, 45.0), To.ToOrientationQuat(), ECC_Vehicle, FCollisionShape::MakeBox(FVector(260.0, 95.0, 45.0)), Query))
					{
						Start = Street.ImpactPoint;
						Ahead = To;
						bPlace = true;
					}
				}
				continue;
			}
			else
			{
				Spot = Start + Way * 1400.0;
				Ahead = Way;
			}
			FHitResult Hit;
			const FVector Low = Start + FVector(0.0, 0.0, 60.0);
			bPlace = BCMissionWorld::HasFloor(World(), Spot) && FMath::Abs(Spot.Z - Start.Z) < 160.0 && !World()->LineTraceSingleByChannel(Hit, Low, Low + Ahead * 2400.0, ECC_WorldStatic, Query);
			if (!bPlace)
			{
				Ahead = RunFrom.GetRotation().GetForwardVector().GetSafeNormal2D();
				Start = RunFrom.GetLocation();
			}
		}
		if (!bPlace && Kind == 3 && T() < 25.0)
		{
			return EResult::Going;
		}
		if (!bPlace)
		{
			RunFaults += FString::Printf(TEXT("no room for %s at %.0f km/h; "), BCNextCheck::RunKinds[Kind], Speed * 0.036);
			++Count;
			PartSince = FPlatformTime::Seconds();
			return EResult::Going;
		}
		Clerk = nullptr;
		if (Kind != 3)
		{
			FBCAISpawn One;
			One.Transform = FTransform((Kind == 4 ? Ahead : -Ahead).Rotation(), Spot);
			One.Seed = 7000 + Count;
			One.Bravery = 0.5f;
			One.bPersistent = false;
			Clerk = People->SpawnNPC(One);
		}
		RunWay = Ahead;
		RunSpot = Spot;
		Car->SetActorLocationAndRotation(Start + FVector(0.0, 0.0, 12.0), Ahead.Rotation(), false, nullptr, ETeleportType::TeleportPhysics);
		Hull->SetPhysicsLinearVelocity(FVector::ZeroVector);
		Hull->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		bRunHit = bRunInside = false;
		RunStill = -1.0;
		RunRest = 0.0;
		RunFalls = BCFall::GetLast().Falls;
		Measured[0] = Measured[1] = 0.0;
		if (MaxFPS)
		{
			// At 90 km/h with long frames, two and a half metres each.
			MaxFPS->Set(Count % NumSpeeds == NumSpeeds - 1 ? 10.f : 60.f, ECVF_SetByCode);
		}
		Next();
	}
	else if (Part == 3 && T() > 0.5)
	{
		IBCAIPerson* Body = Cast<IBCAIPerson>(Clerk.Get());
		if (Kind != 3 && !Body)
		{
			Note = TEXT("nobody can be put there");
			return EResult::No;
		}
		if (Body && Kind == 4)
		{
			// As after a shot: away from whoever is at the wheel, and with their own head from there on.
			Body->CommandBehavior(EBCAIBehavior::Flee, Me());
			Body->SetCommandSoft();
		}
		else if (Body && Kind > 0)
		{
			Body->PlayPairClip(Kind == 1 ? TEXT("sit") : TEXT("talk"), static_cast<float>((-RunWay).Rotation().Yaw), true);
		}
		RunBegan = World()->GetTimeSeconds();
		RunNoticedAt = -1.0;
		RunCame = 0.0;
		Next();
	}
	else if (Part == 4)
	{
		const FVector Nose = Car->GetActorLocation();
		if (Kind >= 3 && !bRunHit && FVector::Dist2D(Nose, RunSpot) > 500.0 && FVector::DotProduct(RunSpot - Nose, RunWay) > 0.0)
		{
			// Whoever walks or runs is not where they were. A player steers at them, and the last five metres go straight on.
			FVector Seen;
			if (Clerk.IsValid())
			{
				RunSpot = Clerk->GetActorLocation();
			}
			else if (Kind == 3 && People->FindCrowdOnRay(Nose + FVector(0.0, 0.0, 60.0), Nose + FVector(0.0, 0.0, 60.0) + RunWay * 2500.0, 300.f, Seen))
			{
				RunSpot = Seen;
			}
			const double Turn = FMath::Clamp(FMath::FindDeltaAngleDegrees(Car->GetActorRotation().Yaw, (RunSpot - Nose).Rotation().Yaw) * 5.0, -120.0, 120.0);
			Hull->SetPhysicsAngularVelocityInDegrees(FVector(0.0, 0.0, Turn));
			RunWay = Car->GetActorForwardVector().GetSafeNormal2D();
		}
		const double Along = FVector::DotProduct(Nose - RunSpot, RunWay);
		if (!bRunHit && Along < 500.0)
		{
			Hull->SetPhysicsLinearVelocity(RunWay * Speed + FVector(0.0, 0.0, FMath::Min(Hull->GetPhysicsLinearVelocity().Z, 0.0)));
		}
		if (Kind == 3 && !Clerk.IsValid())
		{
			// Whoever has become a person before the bumper.
			for (TActorIterator<APawn> It(World()); It; ++It)
			{
				if (Cast<IBCAIPerson>(*It) && FVector::Dist2D(It->GetActorLocation(), RunSpot) < 260.0)
				{
					Clerk = *It;
					break;
				}
			}
		}
		if (APawn* Person = Clerk.Get())
		{
			const FVector Local = Car->GetActorTransform().InverseTransformPosition(Person->GetActorLocation());
			const bool bLies = BCNextCheck::IsLying(*Person);
			// Well inside the outline of every car, and on their feet
			bRunInside |= !bLies && FMath::Abs(Local.X) < 140.0 && FMath::Abs(Local.Y) < 55.0;
			if (bLies && !bRunHit)
			{
				bRunHit = true;
				RunHitAt = BodyOf(*Person);
				RunHitWhen = T();
			}
			if (bRunHit)
			{
				RunRest = FVector::Dist2D(BodyOf(*Person), RunHitAt);
				Measured[0] = FMath::Max(Measured[0], RunRest);
				if (Kind == 0 && Count % NumSpeeds == 1 && T() > RunHitWhen + 0.3)
				{
					Moment();
				}
				if (RunStill < 0.0 && T() > RunHitWhen + 0.3 && (BCFall::GetLast().Falls != RunFalls || !bLies))
				{
					// Lies still, or stands again.
					RunStill = T();
				}
			}
			else
			{
				const IBCAIPerson* Mind = Cast<IBCAIPerson>(Person);
				if (RunNoticedAt < 0.0 && Mind && Mind->GetCarNoticed().X >= RunBegan)
				{
					RunNoticedAt = FMath::Max(0.0, -Along);
				}
				if (Along < 300.0)
				{
					RunCame = FMath::Max(RunCame, FMath::Abs(FVector::DotProduct(Person->GetActorLocation() - RunSpot, FVector(-RunWay.Y, RunWay.X, 0.0))));
				}
				// How fast anybody gets out of the way
				Measured[1] = FMath::Max(Measured[1], Person->GetVelocity().Size2D());
			}
		}
		// Nobody waits for a body that lies still, or for a car that has gone past.
		if (T() > 1400.0 / Speed + 5.0 || (bRunHit ? RunStill >= 0.0 && T() > RunStill + 0.2 && Along > 0.0 : Along > 700.0))
		{
			const FString Who = FString::Printf(TEXT("%s at %.0f km/h: "), BCNextCheck::RunKinds[Kind], Speed * 0.036);
			if (Kind == 3 && !Clerk.IsValid())
			{
				RunFaults += Who + TEXT("stayed a picture; ");
			}
			if (bRunInside)
			{
				RunFaults += Who + TEXT("stands in the car; ");
			}
			if (Kind != 4 && Measured[1] > 620.0)
			{
				RunFaults += Who + FString::Printf(TEXT("jumped aside at %.1f m/s; "), Measured[1] * 0.01);
			}
			// Fallen by physics, and still again within four seconds.
			const FBCFallReport& Last = BCFall::GetLast();
			if (bRunHit && RunRest > FMath::Max(BCNextCheck::FarthestFall, Speed * 1.12))
			{
				RunFaults += Who + FString::Printf(TEXT("lies %.0f m from where they were hit; "), RunRest * 0.01);
			}
			if (bRunHit && FApp::CanEverRender() && RunStill < 0.0)
			{
				RunFaults += Who + TEXT("does not come to rest; ");
			}
			else if (bRunHit && Last.Falls != RunFalls && Last.RestAfter > 4.0)
			{
				RunFaults += Who + FString::Printf(TEXT("came to rest only after %.1f s; "), Last.RestAfter);
			}
			if (bRunHit && Speed > 1000.0 && Measured[0] < 150.0)
			{
				RunFaults += Who + FString::Printf(TEXT("thrown only %.1f m; "), Measured[0] * 0.01);
			}
			if (Kind == 0)
			{
				++RunTried[Count % NumSpeeds];
				RunOverOf[Count % NumSpeeds] += bRunHit ? 1 : 0;
			}
			else if (Kind >= 3)
			{
				++RunOthers[Kind - 3];
				RunOthersHit[Kind - 3] += bRunHit ? 1 : 0;
			}
			if (!bRunHit)
			{
				const IBCAIPerson* Mind = Cast<IBCAIPerson>(Clerk.Get());
				const FVector2D Noticed = Mind ? Mind->GetCarNoticed() : FVector2D::ZeroVector;
				Write(RunNoticedAt < 0.0 ? FString::Printf(TEXT("    never noticed the car, and came %.1f m aside"), RunCame * 0.01)
					: FString::Printf(TEXT("    noticed the car %.2f s after it set off, when it was %.1f m away; %s; had come %.1f m aside when it was there"), Noticed.X - RunBegan, RunNoticedAt * 0.01,
						*(Noticed.Y > 0.0 ? FString::Printf(TEXT("started %.2f s later"), Noticed.Y - Noticed.X) : FString(TEXT("did not start at all"))), RunCame * 0.01));
			}
			Before += bRunHit ? 1 : 0;
			Measured[2] += bRunHit ? 0.0 : 1.0;
			Write(FString::Printf(TEXT("  %s%s, lies %.1f m from there, at rest after %.1f s, fastest before that %.1f m/s"), *Who, bRunHit ? TEXT("run over") : TEXT("got away"), RunRest * 0.01, Last.Falls == RunFalls ? -1.0 : Last.RestAfter, Measured[1] * 0.01));
			Hull->SetPhysicsLinearVelocity(FVector::ZeroVector);
			if (Kind != 3 && Clerk.IsValid())
			{
				Clerk->Destroy();
			}
			Clerk = nullptr;
			++Count;
			Part = 2;
			PartSince = FPlatformTime::Seconds();
		}
	}
	return EResult::Going;
}

namespace BCNextCheck
{
	struct FMove
	{
		const TCHAR* Name;
		/** Seconds from the key to the first picture, and between two pictures. */
		double Lead;
		double Every;
		double Distance;
	};
	const FMove MoveList[] = {
		{ TEXT("walk"), 1.0, 0.18, 340.0 }, { TEXT("turn"), 0.15, 0.18, 340.0 }, { TEXT("stop"), 0.0, 0.12, 340.0 }, { TEXT("draw"), 0.05, 0.14, 280.0 },
		{ TEXT("aim"), 0.03, 0.10, 280.0 }, { TEXT("hit"), 0.03, 0.08, 300.0 }, { TEXT("fall"), 0.05, 0.16, 380.0 }, { TEXT("get up"), 0.0, 0.32, 380.0 },
		{ TEXT("talk"), 0.4, 0.50, 200.0 }, { TEXT("door"), 0.1, 0.30, 300.0 }, { TEXT("car"), 0.1, 0.34, 330.0 }, { TEXT("wheel"), 1.2, 0.40, 170.0 }
	};
}

FBCNextCheck::EResult FBCNextCheck::Moves()
{
	constexpr int32 Num = UE_ARRAY_COUNT(BCNextCheck::MoveList);
	if (!FApp::CanEverRender())
	{
		Note = TEXT("no pictures without a screen");
		return EResult::Yes;
	}
	if (!Strip.IsValid())
	{
		Strip = MakeShared<FBCMoveStrip>(Num, BCNextCheck::Folder() / TEXT("moves.jpg"));
	}
	const int32 Move = Part / 2;
	if (Move >= Num)
	{
		if (T() < 0.4)
		{
			return EResult::Going;
		}
		const int32 Taken = Strip->CountTaken();
		const bool bSaved = Strip->Save();
		if (IBCCombatantInterface* Arms = IBCCombatantInterface::Get(Me()))
		{
			Arms->SetHolstered(true);
			Arms->Heal(100.f);
		}
		Note = FString::Printf(TEXT("%d of %d pictures in moves.jpg. From above: walk, turn, stop, draw, aim, hit, fall, get up, talk, door, car, wheel"), Taken, Num * FBCMoveStrip::Columns);
		return bSaved && Taken > Num * FBCMoveStrip::Columns / 2 ? EResult::Yes : EResult::No;
	}
	const BCNextCheck::FMove& Now = BCNextCheck::MoveList[Move];
	if (Part % 2 == 0)
	{
		// Falling and getting up are one movement, and the turn and the stop follow the walk.
		const bool bGoesOn = Move == 1 || Move == 2 || Move == 4 || Move == 7 || Move == 11;
		if (!bGoesOn && T() < 0.9)
		{
			return EResult::Going;
		}
		Count = 0;
		BeginMove(Move);
		Strip->Aim(*Player(), *Me(), Now.Distance);
		Next();
		return EResult::Going;
	}
	GoOnMove(Move, T());
	Strip->Follow(*Me());
	if (T() >= Now.Lead + Count * Now.Every)
	{
		if (Count < FBCMoveStrip::Columns)
		{
			Strip->Take(Move, Count++);
		}
		else
		{
			// What the next one does not go on with
			if (Move != 0 && Move != 1 && Move != 3 && Move != 6 && Move != 10)
			{
				AllUp();
			}
			Next();
		}
	}
	return EResult::Going;
}

void FBCNextCheck::BeginMove(int32 Move)
{
	IBCCombatantInterface* Arms = IBCCombatantInterface::Get(Me());
	IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Me());
	if (!Arms || !Body)
	{
		return;
	}
	switch (Move)
	{
	case 0:
		Arms->GiveWeapon(TEXT("revolver"), 24, true);
		Arms->SetHolstered(true);
		Key(EKeys::W, true);
		break;
	case 1: Sight = Player()->GetControlRotation(); break;
	case 2: AllUp(); break;
	case 3: Arms->SetHolstered(false); break;
	case 4: Key(EKeys::RightMouseButton, true); break;
	case 5:
		if (IBCCombatWorldInterface* Combat = IBCCombatWorldInterface::Get(World()))
		{
			// From the left into the shoulder; not enough to go down.
			FBCDamageInfo Blow;
			Blow.Amount = 12.f;
			Blow.Part = EBCBodyPart::Arm;
			Blow.Weapon = TEXT("revolver");
			Blow.Direction = (Me()->GetActorRightVector() - Me()->GetActorForwardVector() * 0.5).GetSafeNormal();
			Blow.Location = Me()->GetActorLocation() + FVector(0.0, 0.0, 45.0) - Me()->GetActorRightVector() * 18.0;
			Blow.Normal = Blow.Direction * -1.0;
			Blow.Distance = 500.f;
			Combat->DealDamage(Me(), Blow);
		}
		break;
	case 6:
		Arms->SetHolstered(true);
		Body->KnockDown(Me()->GetActorForwardVector() * -220.0, 1.4f);
		break;
	case 8:
		// Raised, with a mood and a gesture of its own in faces.json.
		Body->SpeakLine(TEXT("You said there would be no shooting! You promised me, Buck!"), 3.4f);
		break;
	case 9:
	{
		const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World());
		if (const FBCPlace* Place = Things ? Things->FindPlace(BCNextCheck::Store) : nullptr)
		{
			const FVector Door = Place->GetDoorLocation();
			const FVector Out = (Door - Place->Transform.GetLocation()).GetSafeNormal2D();
			Put(Door + Out * 150.0, Door);
			LookAt(Door - Out * 300.0 + FVector(0.0, 0.0, 130.0));
		}
		break;
	}
	case 10:
	{
		UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(World());
		Car = BCNextCheck::FindCar(Vehicles, *Me(), 8000.0);
		if (const IBCVehicleInterface* Motor = Cast<IBCVehicleInterface>(Car.Get()))
		{
			const FVector Door = Motor->GetDoorTransform(0).GetLocation();
			Put(Door + (Door - Car->GetActorLocation()).GetSafeNormal2D() * 60.0, Car->GetActorLocation());
			LookAt(Car->GetActorLocation() + FVector(0.0, 0.0, 60.0));
		}
		break;
	}
	case 11:
		Key(EKeys::W, true);
		break;
	default: break;
	}
}

void FBCNextCheck::GoOnMove(int32 Move, double Time)
{
	if (Move == 1)
	{
		Player()->SetControlRotation(FRotator(0.0, Sight.Yaw + 130.0 * FMath::Clamp(Time / 0.7, 0.0, 1.0), 0.0));
	}
	else if (Move == 9 || Move == 10)
	{
		// Half a second to look at it, then a press of the key; through the door they walk.
		Key(EKeys::E, Time > 0.5 && Time < 0.65);
		if (Move == 9)
		{
			Key(EKeys::W, Time > 1.0);
		}
	}
	else if (Move == 11)
	{
		// To the right, back, and to the left
		Key(EKeys::D, Time > 1.0 && Time < 2.2);
		Key(EKeys::A, Time > 2.2 && Time < 3.6);
	}
}

FBCNextCheck::EResult FBCNextCheck::Shop()
{
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World());
	const FBCPlace* Place = Things ? Things->FindPlace(BCNextCheck::Store) : nullptr;
	if (!Place)
	{
		Note = TEXT("the store is not in the map data");
		return EResult::Going;
	}
	const FVector Door = Place->GetDoorLocation();
	const FVector Out = (Door - Place->Transform.GetLocation()).GetSafeNormal2D();
	if (Part == 0)
	{
		if (ABCGameState* Clock = World()->GetGameState<ABCGameState>(); Clock && (Clock->Hour < 9.f || Clock->Hour > 17.f))
		{
			Clock->SetClock(Clock->Day, 10.f);
		}
		Put(Door + Out * 230.0, Door);
		Next();
		return EResult::Going;
	}
	LookAt(Door - Out * 300.0 + FVector(0.0, 0.0, 130.0));
	if (Part == 1 && T() > 1.5)
	{
		const FBCDoorInfo* Main = Place->MainDoor();
		if (Main && !Things->IsDoorOpen(Main->Id))
		{
			Key(EKeys::E, true);
		}
		Next();
	}
	else if (Part == 2 && T() > 0.15)
	{
		Key(EKeys::E, false);
		if (T() > 1.0)
		{
			Key(EKeys::W, true);
			Next();
		}
	}
	else if (Part == 3)
	{
		if (Place->Contains(Me()->GetActorLocation(), -60.f))
		{
			Note = FString::Printf(TEXT("goes in through the door of the store in %.1f s"), T());
			return EResult::Yes;
		}
		if (T() > 7.0)
		{
			AllUp();
			Note = FString::Printf(TEXT("the door of the store does not let anybody in, %d tries"), Count + 1);
			if (++Count > 2)
			{
				return EResult::No;
			}
			// People go in and out here as well.
			Part = 0;
		}
	}
	return EResult::Going;
}

/** Where a customer stands: before the counter, as the plan of the house has it, with a free line to the clerk and room for the camera. Not where the clerk looks. */
static FVector BCCustomerSpot(const UWorld* World, const FBCPlace& Place, const APawn& Clerk, const APawn* Me)
{
	const FVector There = Clerk.GetActorLocation();
	const FBCMark* Till = nullptr;
	// The side of the customers first, then the till, which one uses from behind.
	const auto Cost = [&There](const FBCMark& One) { return FVector::Dist2D(One.Location, There) + (One.Kind == TEXT("counter") ? 0.0 : 1000.0); };
	for (const FBCMark& Mark : Place.Marks)
	{
		const bool bFits = Mark.Kind == TEXT("counter") || Mark.Kind == TEXT("register");
		if (bFits && FMath::Abs(Mark.Location.Z - There.Z) < 200.0 && (!Till || Cost(Mark) < Cost(*Till)))
		{
			Till = &Mark;
		}
	}
	if (!Till)
	{
		return There + Clerk.GetActorForwardVector() * 260.0;
	}
	const FVector Way = FRotator(0.0, Till->Yaw, 0.0).Vector();
	const bool bCounter = Till->Kind == TEXT("counter");
	// Away from the counter.
	const FVector Out = bCounter ? -Way : Way;
	const FVector Middle = FVector(Till->Location.X, Till->Location.Y, There.Z) + Out * (bCounter ? 0.0 : 160.0);
	const FVector Across(-Way.Y, Way.X, 0.0);
	FCollisionQueryParams Query(SCENE_QUERY_STAT(BCCustomerSpot), false, Me);
	Query.AddIgnoredActor(&Clerk);
	FVector Best = Middle + Out * 60.0;
	double BestRoom = -1.0;
	for (const double Back : { 60.0, 100.0, 20.0 })
	{
		for (const double Side : { 0.0, 70.0, -70.0 })
		{
			const FVector Spot = Middle + Out * Back + Across * Side;
			const FVector Eye = Spot + FVector(0.0, 0.0, 62.0);
			FHitResult Hit;
			if (World->OverlapBlockingTestByChannel(Spot + FVector(0.0, 0.0, 10.0), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(30.f, 70.f), Query)
				|| World->LineTraceSingleByChannel(Hit, Eye, There + FVector(0.0, 0.0, 50.0), ECC_Visibility, Query))
			{
				continue;
			}
			const FVector Behind = (Spot - There).GetSafeNormal2D() * 320.0;
			const double Room = World->LineTraceSingleByChannel(Hit, Eye, Eye + Behind, ECC_Visibility, Query) ? static_cast<double>(Hit.Distance) : 320.0;
			if (Room > BestRoom + 20.0)
			{
				BestRoom = Room;
				Best = Spot;
			}
		}
	}
	return Best;
}

FBCNextCheck::EResult FBCNextCheck::Rob()
{
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World());
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(World());
	const FBCPlace* Place = Things ? Things->FindPlace(BCNextCheck::Store) : nullptr;
	IBCCombatantInterface* Arms = IBCCombatantInterface::Get(Me());
	if (!Place || !Economy || !Arms)
	{
		return EResult::Going;
	}
	const FBCRobberyView* Job = Economy->GetRobberies().FindByPredicate([](const FBCRobberyView& View) { return View.Place == BCNextCheck::Store; });
	if (Part == 0)
	{
		if (ABCGameState* Clock = World()->GetGameState<ABCGameState>(); Clock && Count == 0 && (Clock->Hour < 14.3f || Clock->Hour > 17.f))
		{
			// Mr. Hobbs serves from two to seven. At noon he talks, and on Monday morning he is at the bank.
			Clock->SetClock(Clock->Day, 14.5f);
		}
		if (!Place->Contains(Me()->GetActorLocation(), 0.f))
		{
			Put(Place->Transform.GetLocation(), Place->GetDoorLocation());
		}
		Arms->GiveWeapon(TEXT("revolver"), 24, true);
		Note = TEXT("there is nobody behind the counter");
		Next();
	}
	else if (Part == 1 && T() > 2.0)
	{
		for (TActorIterator<APawn> It(World()); It && !Clerk.IsValid(); ++It)
		{
			const IBCAIPerson* Person = Cast<IBCAIPerson>(*It);
			// The keeper is a person with a name, and is no clerk by trade when he got his body at another hour.
			if (Person && Person->IsAliveAndUp() && (Person->GetAIRole() == EBCAIRole::Clerk || Person->GetPersonId() == TEXT("abner_hobbs")) && Place->Contains(It->GetActorLocation(), 0.f)
				// There are offices over the store, with clerks of their own: only whoever stands on the floor of the counter.
				&& !Place->Marks.ContainsByPredicate([&It](const FBCMark& Mark) { return Mark.Kind == TEXT("counter") && FMath::Abs(Mark.Location.Z - It->GetActorLocation().Z) > 200.0; }))
			{
				Clerk = *It;
			}
		}
		if (!Clerk.IsValid() && T() > 14.0 && Count == 0)
		{
			// Nobody appears before one's eyes: out into the street for a while, and in again.
			Count = 1;
			const FVector Door = Place->GetDoorLocation();
			Put(Door + (Door - Place->Transform.GetLocation()).GetSafeNormal2D() * 1400.0, Door);
			PartSince = FPlatformTime::Seconds();
			return EResult::Going;
		}
		if (!Clerk.IsValid() && T() > 14.0 && Count == 1)
		{
			Count = 2;
			Part = 0;
			return EResult::Going;
		}
		if (Clerk.IsValid())
		{
			const FVector There = Clerk->GetActorLocation();
			Put(BCCustomerSpot(World(), *Place, *Clerk, Me()) - FVector(0.0, 0.0, 90.0), There);
			Note = TEXT("a gun pointed at the clerk does not begin a robbery");
			Count = 0;
			Next();
		}
	}
	else if (Part == 2)
	{
		if (Clerk.IsValid())
		{
			LookAt(Clerk->GetActorLocation() + FVector(0.0, 0.0, 25.0));
		}
		if (T() > 1.0)
		{
			Key(EKeys::RightMouseButton, true);
		}
		if (Job)
		{
			Note = TEXT("the clerk does not fill the bag by themselves");
		}
		if (Job && Job->Taken > 0)
		{
			Note = FString::Printf(TEXT("points a gun at the clerk, who puts $%.2f in the bag without any other key, after %.1f s"), Job->Taken / 100.0, T() - 1.0);
			Moment();
			AllUp();
			Arms->SetHolstered(true);
			return EResult::Yes;
		}
		if (T() > 35.0)
		{
			AllUp();
			Arms->SetHolstered(true);
			return EResult::No;
		}
	}
	return EResult::Going;
}

APawn* FBCNextCheck::FindStranger(double Radius) const
{
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World());
	APawn* Best = nullptr;
	for (TActorIterator<APawn> It(World()); It; ++It)
	{
		const IBCAIPerson* Person = Cast<IBCAIPerson>(*It);
		const double Away = FVector::Dist2D(It->GetActorLocation(), Me()->GetActorLocation());
		// In the street, on their feet, and nobody whom a job needs.
		if (Person && Away < Radius && Person->IsAliveAndUp() && Person->GetAIRole() == EBCAIRole::Civilian && !Person->IsEssential() && !BCMissionWorld::VehicleOf(*It) && !Asked.Contains(*It)
			&& (!Things || !Things->FindPlaceAt(It->GetActorLocation(), 0.f)))
		{
			Radius = Away;
			Best = *It;
		}
	}
	return Best;
}

FBCNextCheck::EResult FBCNextCheck::Mug()
{
	IBCCombatantInterface* Arms = IBCCombatantInterface::Get(Me());
	const ABCPlayerState* Mine = Player()->GetPlayerState<ABCPlayerState>();
	const IBCAIPerson* Victim = Cast<IBCAIPerson>(Clerk.Get());
	if (!Arms || !Mine)
	{
		return EResult::Going;
	}
	if (Part == 0)
	{
		Clerk = FindStranger(9000.0);
		if (!Clerk.IsValid() && T() > 3.0 && Asked.Num() < 4)
		{
			// The street may be empty for a while.
			Clerk = MakeStranger(400.0);
		}
		if (!Clerk.IsValid() || Asked.Num() >= 4)
		{
			Note = Asked.IsEmpty() ? TEXT("nobody is in the street") : Note;
			return Asked.Num() >= 4 || T() > 20.0 ? EResult::No : EResult::Going;
		}
		Asked.Add(Clerk);
		Arms->GiveWeapon(TEXT("revolver"), 24, true);
		const FVector There = Clerk->GetActorLocation();
		Put(There + Clerk->GetActorForwardVector() * 230.0 - FVector(0.0, 0.0, 90.0), There);
		Before = Mine->Money;
		Measured[0] = 0.0;
		Thing = nullptr;
		Note = TEXT("a gun pointed at somebody in the street does not raise their hands");
		Next();
	}
	else if (!Victim || !Victim->IsAliveAndUp())
	{
		AllUp();
		Part = 0;
		PartSince = FPlatformTime::Seconds();
	}
	else if (Part == 1)
	{
		LookAt(Clerk->GetActorLocation() + FVector(0.0, 0.0, 25.0));
		if (T() > 0.6)
		{
			Key(EKeys::RightMouseButton, true);
		}
		if (Victim->GetBehavior() == EBCAIBehavior::Surrender)
		{
			Note = TEXT("the hands are up, but no wallet falls");
			if (T() > Measured[0] + 0.25)
			{
				Measured[0] = T();
				Thing = nullptr;
				for (TActorIterator<AActor> It(World()); It; ++It)
				{
					if (It->GetClass()->GetFName() == TEXT("BCPickup") && FVector::Dist2D(It->GetActorLocation(), Clerk->GetActorLocation()) < 250.0)
					{
						Thing = *It;
					}
				}
			}
			if (Thing.IsValid())
			{
				Note = TEXT("the wallet lies on the ground, but walking over it does not take it");
				Next();
				return EResult::Going;
			}
		}
		if (T() > 10.0)
		{
			AllUp();
			Part = 0;
			PartSince = FPlatformTime::Seconds();
		}
	}
	else if (Part == 2)
	{
		LookAt(Thing.IsValid() ? Thing->GetActorLocation() + FVector(0.0, 0.0, 80.0) : Clerk->GetActorLocation() + FVector(0.0, 0.0, 25.0));
		if (T() > 0.4)
		{
			Moment();
		}
		if (T() > 0.6)
		{
			Key(EKeys::W, true);
		}
		if (Mine->Money > Before)
		{
			Note = FString::Printf(TEXT("points a gun at somebody in the street, they drop their wallet, and walking over it gives $%.2f"), (Mine->Money - Before) / 100.0);
			AllUp();
			Arms->SetHolstered(true);
			return EResult::Yes;
		}
		if (T() > 7.0)
		{
			// The next one: this one may have had nothing.
			AllUp();
			Part = 0;
			PartSince = FPlatformTime::Seconds();
		}
	}
	return EResult::Going;
}

FBCNextCheck::EResult FBCNextCheck::Jack()
{
	IBCVehicleInterface* Motor = Cast<IBCVehicleInterface>(Car.Get());
	if (Part == 0)
	{
		Car = BCNextCheck::FindCar(UBCVehicleServiceBase::Get(World()), *Me(), 9000.0);
		Motor = Cast<IBCVehicleInterface>(Car.Get());
		Clerk = FindStranger(9000.0);
		if (!Clerk.IsValid() && T() > 3.0)
		{
			Clerk = MakeStranger(400.0);
		}
		if (!Motor || !Clerk.IsValid())
		{
			Note = Motor ? TEXT("nobody is there who could sit in the car") : TEXT("no empty car within 90 m");
			return T() > 20.0 ? EResult::No : EResult::Going;
		}
		Note = TEXT("nobody can be put at the wheel");
		Count = 0;
		Next();
	}
	else if (!Motor)
	{
		Note = TEXT("the car is gone");
		return EResult::No;
	}
	else if (Part == 1)
	{
		// First somebody has to sit there, or the check would only get into an empty car.
		if (Motor->GetOccupant(0) == Clerk.Get() && Clerk.IsValid() && Motor->GetSeatPhase(0) == EBCSeatPhase::Seated)
		{
			const FVector Door = Motor->GetDoorTransform(0).GetLocation();
			Put(Door + (Door - Car->GetActorLocation()).GetSafeNormal2D() * 60.0, Car->GetActorLocation());
			Note = TEXT("E does not get the driver out");
			Next();
		}
		else if (Count < 6 && T() > Count + 0.2 && Clerk.IsValid() && !Motor->GetOccupant(0))
		{
			// Nobody gets in from across the street: beside the door first. Tried once a second.
			++Count;
			const FVector Door = Motor->GetDoorTransform(0).GetLocation();
			FVector Feet = Door + (Door - Car->GetActorLocation()).GetSafeNormal2D() * 60.0;
			BCMissionWorld::HasFloor(World(), Feet);
			Clerk->TeleportTo(Feet + FVector(0.0, 0.0, 95.0), (Car->GetActorLocation() - Feet).GetSafeNormal2D().Rotation(), false, true);
			Motor->TryEnter(Clerk.Get(), 0);
		}
		else if (Count == 6 && T() > 9.0)
		{
			// Then a car that comes with its driver.
			++Count;
			IBCAIService* People = IBCAIService::Get(World());
			FTransform Road;
			FBCAISpawn One;
			One.Seed = 7301;
			One.bPersistent = false;
			if (APawn* Other = People && People->FindRoadPoint(Me()->GetActorLocation() + Me()->GetActorForwardVector() * 1500.0, 6000.f, Road) ? People->SpawnDrivenVehicle(TEXT("ford_model_a"), Road, One) : nullptr)
			{
				Car = Other;
				Clerk = Cast<IBCVehicleInterface>(Other) ? Cast<IBCVehicleInterface>(Other)->GetOccupant(0) : nullptr;
			}
		}
		else if (T() > 16.0)
		{
			return EResult::No;
		}
	}
	else if (Part == 2)
	{
		LookAt(Car->GetActorLocation() + FVector(0.0, 0.0, 60.0));
		if (T() > 1.2)
		{
			Key(EKeys::E, T() < 1.35);
		}
		if (T() > 2.0)
		{
			Moment();
		}
		if (Motor->GetOccupant(0) == Me() && Motor->GetSeatPhase(0) == EBCSeatPhase::Seated)
		{
			AllUp();
			Note = FString::Printf(TEXT("one press of E: the driver is out and the player sits at the wheel after %.1f s"), T() - 1.2);
			Motor->TryExit(Me(), true);
			return EResult::Yes;
		}
		if (T() > 14.0)
		{
			AllUp();
			return EResult::No;
		}
	}
	return EResult::Going;
}

FBCNextCheck::EResult FBCNextCheck::Arrest(bool bWait)
{
	IBCLawInterface* Law = IBCLawInterface::Get(World());
	ABCPlayerState* Mine = Player()->GetPlayerState<ABCPlayerState>();
	IBCLawPlayerInterface* File = Mine ? IBCLawPlayerInterface::Get(Mine) : nullptr;
	if (!Law || !File)
	{
		return EResult::Going;
	}
	const EBCCustody Custody = Law->GetCustody(Mine);
	if (Part == 0)
	{
		if (const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World()))
		{
			if (const FBCPlace* Place = Things->FindPlaceAt(Me()->GetActorLocation(), 100.f))
			{
				// Out in the street, where officers can come.
				const FVector Door = Place->GetDoorLocation();
				Put(Door + (Door - Place->Transform.GetLocation()).GetSafeNormal2D() * 900.0, Door);
			}
		}
		Law->SetSuppressed(BCNextCheck::LawReason, false, Mine);
		Law->SetHeat(Mine, 1.6f);
		if (!bWait)
		{
			Law->SpawnPolice(TEXT("deputy"), Me()->GetActorLocation(), 1);
		}
		Note = TEXT("nobody comes to arrest somebody who has the hands up");
		Next();
	}
	else if (Part == 1 && T() > 2.0)
	{
		if (IBCCombatantInterface* Hands = IBCCombatantInterface::Get(Me()))
		{
			// As the menu does it.
			Hands->RequestSurrender(true);
		}
		Next();
	}
	else if (Part == 2)
	{
		if (Custody != EBCCustody::Free)
		{
			Measured[0] = T();
			Note = TEXT("in handcuffs, but never in a cell");
			Next();
		}
		else if (T() > 5.0 && Law->GetHeat(Mine) < 0.5f)
		{
			Note = FString::Printf(TEXT("nobody came: free to go after %.0f s with the hands up"), T());
			return EResult::No;
		}
	}
	else if (Part == 3)
	{
		if (T() > 0.8)
		{
			Moment();
		}
		if (Custody == EBCCustody::Held && T() > 3.0 && Count == 0 && !bWait)
		{
			Count = 1;
			File->RequestArrestChoice(EBCArrestChoice::GoQuietly);
		}
		if (BCTestMap::IsTownGame(World()) && Custody == EBCCustody::Free)
		{
			// No cell in Grapevine: out in the street after five seconds.
			Measured[1] = Measured[3] = T();
			Note = TEXT("let go, but cannot walk");
			Part = 4;
			Next();
			return EResult::Going;
		}
		if (Custody == EBCCustody::Jailed)
		{
			Measured[1] = T();
			Note = bWait ? TEXT("in the cell, and the time there does not end") : TEXT("in the cell, but the fine does not open it");
			Next();
			Count = 0;
		}
	}
	else if (Part == 4)
	{
		const FBCJailState& Cell = File->GetJail();
		const AGameStateBase* Clock = World()->GetGameState();
		if (Custody == EBCCustody::Jailed && Clock && Cell.Fine > 0)
		{
			// What is still to be served, and what has been served already.
			Measured[2] = Cell.ReleaseTime - Clock->GetServerWorldTimeSeconds() + T();
			Measured[3] = Cell.Fine / 100.0;
		}
		if (Custody == EBCCustody::Free && T() > 1.0 && bWait)
		{
			Measured[3] = T();
			Count = 0;
			Note = TEXT("out of jail, but cannot walk");
			Next();
			return EResult::Going;
		}
		if (Custody == EBCCustody::Free && T() > 1.0)
		{
			if (FString Missing; !HudShows(false, false, Missing))
			{
				Note = TEXT("out of the cell, but the screen does not show ") + Missing;
				return EResult::Going;
			}
			Law->ClearHeat(Mine);
			Law->SetSuppressed(BCNextCheck::LawReason, true, Mine);
			Note = FString::Printf(TEXT("hands up, handcuffs after %.0f s, cell %.0f s later, sentence %.0f s, fine $%.0f paid after %.0f s, and free again"), Measured[0], Measured[1], Measured[2], Measured[3], T());
			return EResult::Yes;
		}
		if (!bWait && T() > 6.0 + 4.0 * Count)
		{
			// Not before the photograph and the questions are over: asked again until it is heard.
			++Count;
			Mine->SetMoney(FMath::Max<int64>(Mine->Money, 100000));
			File->RequestJailChoice(EBCJailChoice::PayFine);
		}
	}
	else if (Part == 5 && T() > 1.5)
	{
		// In the street, with the feet free.
		From = Me()->GetActorLocation();
		Key(EKeys::W, true);
		Next();
	}
	else if (Part == 6 && T() > 2.0)
	{
		AllUp();
		if (FVector::Dist2D(Me()->GetActorLocation(), From) < 100.0)
		{
			// Perhaps a wall: a quarter turn, and again.
			Player()->SetControlRotation(FRotator(0.0, Player()->GetControlRotation().Yaw + 90.0, 0.0));
			Part = 4;
			Next();
			return EResult::Going;
		}
		Law->ClearHeat(Mine);
		Law->SetSuppressed(BCNextCheck::LawReason, true, Mine);
		if (BCTestMap::IsTownGame(World()))
		{
			Note = FString::Printf(TEXT("hands up, handcuffs after %.0f s, in the street again %.0f s later, and walks"), Measured[0], Measured[1]);
			return Measured[1] < 12.0 ? EResult::Yes : EResult::No;
		}
		Note = FString::Printf(TEXT("nobody helped and nothing was paid: hands up, taken after %.0f s, in the cell %.0f s later, out after %.0f s, and walks in the street again after %.0f s in all"),
			Measured[0], Measured[1], Measured[3], FPlatformTime::Seconds() - StepSince);
		return EResult::Yes;
	}
	return EResult::Going;
}

FBCNextCheck::EResult FBCNextCheck::Shot()
{
	IBCLawInterface* Law = IBCLawInterface::Get(World());
	IBCCombatWorldInterface* Combat = IBCCombatWorldInterface::Get(World());
	const IBCCombatantInterface* Body = IBCCombatantInterface::Get(Me());
	UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Player());
	const APlayerState* Mine = Player()->PlayerState;
	const IBCLawPlayerInterface* File = Mine ? IBCLawPlayerInterface::Get(Mine) : nullptr;
	if (!Law || !Combat || !Body || !Screen || !File)
	{
		return EResult::Going;
	}
	const EBCCustody Custody = Law->GetCustody(Mine);
	if (Part == 0)
	{
		if (const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World()))
		{
			if (const FBCPlace* Place = Things->FindPlaceAt(Me()->GetActorLocation(), 100.f))
			{
				const FVector Door = Place->GetDoorLocation();
				Put(Door + (Door - Place->Transform.GetLocation()).GetSafeNormal2D() * 900.0, Door);
			}
		}
		Law->SetSuppressed(BCNextCheck::LawReason, false, Mine);
		Law->SetHeat(Mine, 1.6f);
		Law->SpawnPolice(TEXT("deputy"), Me()->GetActorLocation(), 1);
		Note = TEXT("the police do not come");
		Next();
	}
	else if (Part == 1)
	{
		bool bNear = false;
		for (TActorIterator<APawn> It(World()); It && !bNear; ++It)
		{
			const IBCLawWitnessInterface* Badge = BCLaw::Find<IBCLawWitnessInterface>(*It);
			bNear = Badge && Badge->IsLawman() && FVector::Dist(It->GetActorLocation(), Me()->GetActorLocation()) < 8000.0;
		}
		if (bNear || Body->GetCondition() == EBCCondition::Down || Body->GetCondition() == EBCCondition::Dead)
		{
			FBCDamageInfo Blow;
			Blow.Amount = 500.f;
			Blow.Location = Me()->GetActorLocation();
			Combat->DealDamage(Me(), Blow);
			Note = BCTestMap::IsTownGame(World()) ? TEXT("shot, but not at the doctor's, or still wanted there") : TEXT("shot, but not in a cell");
			Next();
		}
	}
	else if (Part == 2)
	{
		if (T() > 0.8)
		{
			Moment();
		}
		if (BCTestMap::IsTownGame(World()) && Body->GetCondition() == EBCCondition::Able && T() > 3.0 && Law->GetHeat(Mine) < 1.f)
		{
			AllUp();
			Measured[0] = T();
			Measured[1] = Measured[2] = 0.0;
			Note = TEXT("at the doctor's, but cannot walk");
			Count = 0;
			Part = 6;
			Next();
			From = Me()->GetActorLocation();
			return EResult::Going;
		}
		if (BCTestMap::IsTownGame(World()) && Body->GetCondition() == EBCCondition::Down)
		{
			Note = TEXT("lies there and bleeds, although nobody else plays");
			return EResult::No;
		}
		// As the page of the bleeding says: hold E.
		if (Body->GetCondition() == EBCCondition::Down && T() > 1.5 && Count == 0)
		{
			Count = 1;
			Key(EKeys::E, true);
		}
		if (Custody == EBCCustody::Jailed)
		{
			AllUp();
			Note = TEXT("in the cell, but cannot walk there");
			Next();
			Count = 0;
			From = Me()->GetActorLocation();
		}
	}
	else if (Part == 3)
	{
		// Forwards and back: the cell is small.
		const int32 Turn = static_cast<int32>(T());
		if (Turn != Count)
		{
			Count = Turn;
			AllUp();
			if (Screen->GetPage() == EBCUIPage::Choice)
			{
				Note = TEXT("a page opened by itself in the cell");
				return EResult::No;
			}
			Key(Turn % 4 == 0 ? EKeys::W : Turn % 4 == 1 ? EKeys::S : Turn % 4 == 2 ? EKeys::A : EKeys::D, true);
		}
		// The place itself is reached a moment after the word.
		if (T() < 1.0)
		{
			From = Me()->GetActorLocation();
		}
		else if (FVector::Dist2D(Me()->GetActorLocation(), From) > 30.0)
		{
			AllUp();
			Measured[0] = T();
			Next();
		}
		else if (T() > 12.0)
		{
			return EResult::No;
		}
	}
	else if (Part == 4)
	{
		// Nothing opens by itself. Then the page is fetched by hand.
		if (Screen->GetPage() == EBCUIPage::Choice)
		{
			Note = TEXT("a page opened by itself in the cell");
			return EResult::No;
		}
		if (T() > 8.0)
		{
			Screen->OpenPage(EBCUIPage::Choice);
			Measured[1] = T();
			Note = TEXT("Esc does not close the page of the cell");
			Next();
			Count = 0;
		}
	}
	else if (Part == 5)
	{
		if (T() > 1.0 && Count != -1)
		{
			// With the keys, as somebody without a mouse.
			Count = -1;
			FSlateApplication& Slate = FSlateApplication::Get();
			const FKeyEvent Escape(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0);
			Slate.ProcessKeyDownEvent(Escape);
			Slate.ProcessKeyUpEvent(Escape);
		}
		if (Count == -1 && T() > 3.0)
		{
			if (Screen->GetPage() == EBCUIPage::Choice)
			{
				return EResult::No;
			}
			Note = TEXT("the page came back after Esc, or the time in the cell does not end");
			Next();
			Count = 0;
		}
	}
	else if (Part == 6)
	{
		if (Screen->GetPage() == EBCUIPage::Choice)
		{
			return EResult::No;
		}
		if (Custody == EBCCustody::Free && T() > 1.0)
		{
			Measured[2] = T();
			Note = TEXT("out of jail, but cannot walk");
			Next();
			From = Me()->GetActorLocation();
		}
	}
	else if (Part == 7)
	{
		const int32 Turn = static_cast<int32>(T() / 2.0) + 1;
		if (Turn != Count)
		{
			Count = Turn;
			AllUp();
			Key(Turn % 4 == 1 ? EKeys::W : Turn % 4 == 2 ? EKeys::S : Turn % 4 == 3 ? EKeys::A : EKeys::D, true);
		}
		if (T() < 1.0)
		{
			From = Me()->GetActorLocation();
		}
		else if (FVector::Dist2D(Me()->GetActorLocation(), From) > 100.0)
		{
			AllUp();
			Law->ClearHeat(Mine);
			Law->SetSuppressed(BCNextCheck::LawReason, true, Mine);
			const double Whole = Measured[0] + Measured[1] + Measured[2] + 3.0;
			if (BCTestMap::IsTownGame(World()))
			{
				Note = FString::Printf(TEXT("shot, at the doctor's after %.0f s, no stars, and walks"), Measured[0]);
				return Measured[0] < 15.0 ? EResult::Yes : EResult::No;
			}
			Note = FString::Printf(TEXT("shot, walked in the cell after %.0f s, no page for %.0f s, Esc closed the one that was fetched, and in the street %.0f s after waking up"), Measured[0], Measured[1], Whole);
			return Whole < 60.0 ? EResult::Yes : EResult::No;
		}
	}
	return EResult::Going;
}

bool FBCNextCheck::HudShows(bool bGun, bool bCar, FString& OutMissing) const
{
	OutMissing.Reset();
	const UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Player());
	if (!FApp::CanEverRender() || !Screen)
	{
		// Without a window nothing is painted.
		return true;
	}
	TArray<FString> Words;
	bool bMap = false;
	const double Age = Screen->GetPainted(Words, bMap);
	if (Age < 0.0 || Age > 1.0)
	{
		OutMissing = Age < 0.0 ? TEXT("anything: the instruments were never painted") : TEXT("anything: the instruments are no longer painted");
		return false;
	}
	const auto Has = [&Words](const TCHAR* Part) { return Words.ContainsByPredicate([Part](const FString& One) { return One.Contains(Part); }); };
	const auto Want = [&OutMissing](bool bThere, const TCHAR* What)
	{
		if (!bThere)
		{
			OutMissing += (OutMissing.IsEmpty() ? FString() : FString(TEXT(", "))) + What;
		}
	};
	Want(bMap, TEXT("the small map"));
	const int32 Pieces = Screen->GetTextPieces();
	Want(Pieces <= 3, *FString::Printf(TEXT("only three pieces of text: there are %d"), Pieces));
	Want(!bGun || Has(TEXT("/ ")), TEXT("the ammunition"));
	return OutMissing.IsEmpty();
}

FBCNextCheck::EResult FBCNextCheck::Screen()
{
	UBCUIServiceBase* Interface = UBCUIServiceBase::Get(Player());
	IBCCombatantInterface* Arms = IBCCombatantInterface::Get(Me());
	if (!Interface || !Arms)
	{
		return EResult::Going;
	}
	if (!FApp::CanEverRender())
	{
		Note = TEXT("no window, so nothing is painted: NOT checked");
		return EResult::Yes;
	}
	const auto Judge = [this](const TCHAR* When, bool bGun, bool bCar)
	{
		FString Missing;
		if (HudShows(bGun, bCar, Missing))
		{
			// The words of a wait that has gone well.
			Note.Reset();
			Next();
			return true;
		}
		Note = FString(When) + TEXT(" the screen does not show ") + Missing;
		return false;
	};
	if (Part == 0)
	{
		Arms->SetHolstered(true);
		if (T() > 2.0 && Judge(TEXT("on foot"), false, false))
		{
			Arms->GiveWeapon(TEXT("revolver"), 24, true);
			Arms->SetHolstered(false);
		}
	}
	else if (Part == 1 && T() > 1.2 && T() <= 1.5)
	{
		Moment();
	}
	else if (Part == 1 && T() > 1.5)
	{
		if (Judge(TEXT("with a gun in the hand"), true, false))
		{
			Car = BCNextCheck::FindCar(UBCVehicleServiceBase::Get(World()), *Me(), 6000.0);
			IBCVehicleInterface* Motor = Cast<IBCVehicleInterface>(Car.Get());
			if (Motor)
			{
				// Nobody gets in from across the street.
				const FVector Door = Motor->GetDoorTransform(0).GetLocation();
				Put(Door + (Door - Car->GetActorLocation()).GetSafeNormal2D() * 60.0, Car->GetActorLocation());
			}
			if (!Motor || !Motor->TryEnter(Me(), 0))
			{
				Note = TEXT("no car within 60 m to sit in");
				return EResult::No;
			}
		}
	}
	else if (Part == 2 && T() > 5.0)
	{
		if (Judge(TEXT("at the wheel"), false, true))
		{
			if (IBCVehicleInterface* Motor = Cast<IBCVehicleInterface>(Car.Get()))
			{
				Motor->TryExit(Me(), true);
			}
			// Somebody hides the screen and never comes back.
			Interface->SetHudHidden(TEXT("next_check"), true, true);
		}
	}
	else if (Part == 3 && T() > 5.0)
	{
		if (Judge(TEXT("after a scene that never gave the screen back"), false, false))
		{
			Arms->Kill(nullptr);
		}
	}
	else if (Part == 4 && T() > 3.0)
	{
		if (Arms->GetCondition() == EBCCondition::Able && Judge(TEXT("after death"), false, false))
		{
			// Four things whose owner is gone at once: a black screen, a hider, the words of somebody who does not exist any more, and a title without an end.
			FActorSpawnParameters Parameters;
			Parameters.ObjectFlags |= RF_Transient;
			AActor* Speaker = World()->SpawnActor<AActor>(AActor::StaticClass(), FTransform(Me()->GetActorLocation()), Parameters);
			Interface->ShowSubtitle(TEXT("Nobody"), TEXT("next check: words without an owner"), 25.f, Speaker);
			Interface->ShowTitleCard(TEXT("next check: title"), FString(), 3.f);
			Interface->SetHudHidden(TEXT("next_check"), true, true);
			Interface->SetFade(1.f, 0.f);
			if (Speaker)
			{
				Speaker->Destroy();
			}
		}
	}
	else if (Part == 5 && T() > 6.0)
	{
		TArray<FString> There;
		Interface->GetOnScreen(There);
		FString Left;
		for (const FString& One : There)
		{
			if (One == TEXT("black") || One.StartsWith(TEXT("hidden")) || One.Contains(TEXT("next check")))
			{
				Left += One + TEXT("; ");
			}
		}
		if (!Left.IsEmpty())
		{
			Note = TEXT("still on the screen 6 s after its owner has gone: ") + Left;
			return EResult::No;
		}
		if (IBCMinigameService* Tables = IBCMinigameService::Get(World()))
		{
			Tables->RequestMinigame(Player(), EBCMinigame::Dice, nullptr);
		}
		Count = 0;
		Next();
	}
	else if (Part == 6 || Part == 7)
	{
		// A game on the ground: Esc puts it away the first time, walking off the second time.
		IBCMinigameService* Tables = IBCMinigameService::Get(World());
		const bool bThere = Tables && Tables->FindSessionOf(Player()->PlayerState);
		if (Count == 0 && T() > 2.0)
		{
			if (!bThere)
			{
				// Dice cannot be played everywhere. Said, and not counted as a mistake of the screen.
				Note += TEXT("no dice could be started here, so Esc in a game is NOT checked; ");
				Count = 2;
			}
			else
			{
				Count = 1;
				if (Part == 7)
				{
					const FVector Away = Me()->GetActorLocation() + FVector(3000.0, 0.0, 0.0);
					Put(Away, Away + FVector(100.0, 0.0, 0.0));
				}
			}
		}
		else if (Count == 1 && Part == 6 && bThere && FMath::Fmod(T(), 1.0) < 0.5)
		{
			Key(EKeys::Escape, true);
		}
		else
		{
			Key(EKeys::Escape, false);
		}
		if (Count == 2 || (Count > 0 && T() > 9.0))
		{
			AllUp();
			if (bThere || Interface->GetPage() != EBCUIPage::None)
			{
				Note = Part == 6 ? TEXT("Esc did not put the dice away, or it opened a page as well") : TEXT("the dice stayed on the screen after walking away");
				return EResult::No;
			}
			if (Part == 6 && Tables)
			{
				Tables->RequestMinigame(Player(), EBCMinigame::Dice, nullptr);
			}
			Count = 0;
			Next();
		}
	}
	else if (Part == 8)
	{
		// Every page with paper: 40 steps of the wheel down and 40 up. The paper is always there, and Esc closes the page.
		static const EBCUIPage Papers[] = { EBCUIPage::Pause, EBCUIPage::Map, EBCUIPage::Journal, EBCUIPage::Newspaper, EBCUIPage::Crew, EBCUIPage::Settings, EBCUIPage::Pockets, EBCUIPage::Keys, EBCUIPage::MoreKeys, EBCUIPage::About };
		if (Count >= UE_ARRAY_COUNT(Papers))
		{
			Note += TEXT("the map is painted on foot, with a gun, at the wheel, after a scene and after death; nothing stays without an owner; the paper of every page stays while the wheel turns, and Esc closes each");
			return EResult::Yes;
		}
		FSlateApplication& Slate = FSlateApplication::Get();
		if (Wheeled < 0)
		{
			Interface->OpenPage(Papers[Count]);
			Wheeled = 0;
			PartSince = FPlatformTime::Seconds();
		}
		else if (T() > 1.0 && Wheeled < 80)
		{
			const double Paper = Interface->GetPaperAge();
			if (Interface->GetPage() != Papers[Count] || Paper < 0.0 || Paper > 0.25)
			{
				Note = FString::Printf(TEXT("page %d: no paper after step %d of the wheel (%.2f s)"), static_cast<int32>(Papers[Count]), Wheeled, Paper);
				return EResult::No;
			}
			if (const TSharedPtr<SWindow> Window = GEngine->GameViewport ? GEngine->GameViewport->GetWindow() : nullptr)
			{
				const FVector2D Middle = FVector2D(Window->GetPositionInScreen()) + FVector2D(Window->GetSizeInScreen()) * 0.45;
				const FPointerEvent Turn(0, Middle, Middle, TSet<FKey>(), EKeys::MouseWheelAxis, Wheeled < 40 ? -1.f : 1.f, FModifierKeysState());
				Slate.ProcessMouseWheelOrGestureEvent(Turn, nullptr);
			}
			++Wheeled;
			PartSince = FPlatformTime::Seconds() - 1.001;
		}
		else if (Wheeled == 80)
		{
			const FKeyEvent Escape(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0);
			Slate.ProcessKeyDownEvent(Escape);
			Slate.ProcessKeyUpEvent(Escape);
			Wheeled = 81;
			PartSince = FPlatformTime::Seconds();
		}
		else if (Wheeled == 81 && T() > 0.8)
		{
			if (Interface->GetPage() != EBCUIPage::None)
			{
				Note = FString::Printf(TEXT("page %d: Esc does not close it"), static_cast<int32>(Papers[Count]));
				return EResult::No;
			}
			Wheeled = -1;
			++Count;
		}
	}
	return EResult::Going;
}

FBCNextCheck::EResult FBCNextCheck::Street()
{
	const UBCInteractionServiceBase* Buildings = UBCInteractionServiceBase::Get(World());
	const IBCPromptInterface* Hands = BCInteract::Find<IBCPromptInterface>(Player());
	const FBCPlace* Store = Buildings ? Buildings->FindPlace(BCNextCheck::Store) : nullptr;
	if (!Buildings || !Hands || !Store)
	{
		return EResult::Going;
	}
	if (Part == 0)
	{
		// The front doors around the store, twelve of them, whether one can go in or not.
		Doors.Reset();
		TArray<const FBCPlace*> Near;
		const FVector Middle = Store->GetDoorLocation();
		Buildings->GetPlacesNear(Middle, 9000.f, Near);
		Near.Sort([Middle](const FBCPlace& A, const FBCPlace& B) { return FVector::DistSquared2D(A.GetDoorLocation(), Middle) < FVector::DistSquared2D(B.GetDoorLocation(), Middle); });
		for (const FBCPlace* Place : Near)
		{
			const FBCDoorInfo* Front = Place->MainDoor();
			if (Front && Front->bOutside && Doors.Num() < 12)
			{
				Doors.Add(Front->Id);
			}
		}
		Count = 0;
		Before = 0;
		RunFaults.Reset();
		Next();
		return Doors.IsEmpty() ? EResult::No : EResult::Going;
	}
	const FBCDoorInfo* Door = Doors.IsValidIndex(Count) ? Buildings->FindDoor(Doors[Count]) : nullptr;
	if (!Door)
	{
		Note = FString::Printf(TEXT("%d front doors, %lld things within 3 m, all listed above"), Doors.Num(), Before);
		if (!RunFaults.IsEmpty())
		{
			Note += TEXT(". WRONG: ") + RunFaults;
			return EResult::No;
		}
		return EResult::Yes;
	}
	const FBCPlace& House = Buildings->GetPlaces()[Door->Building];
	if (Part == 1)
	{
		const FVector Out = House.Transform.GetUnitAxis(EAxis::X);
		const FVector Side = FVector::DotProduct(Door->Location - House.Transform.GetLocation(), Out) >= 0.0 ? Out : -Out;
		Put(Door->Location + Side * 180.0, Door->Location);
		SeenThings.Reset();
		Next();
	}
	else if (Part <= 5)
	{
		// Once around, a quarter at a time.
		if (T() < 0.2)
		{
			const FVector Eyes = Me()->GetActorLocation();
			Player()->SetControlRotation(FRotator(-8.0, (Door->Location - Eyes).Rotation().Yaw + 90.0 * (Part - 2), 0.0));
		}
		else if (T() > (Part == 2 ? 1.8 : 0.5))
		{
			TArray<FBCThingView> Near;
			Hands->FindThings(300.0, Near);
			for (const FBCThingView& One : Near)
			{
				bool bKnown = false;
				SeenThings.Add(One.Fixture != 0 ? FString::Printf(TEXT("%u"), One.Fixture) : GetNameSafe(One.Actor.Get()), &bKnown);
				if (bKnown)
				{
					continue;
				}
				++Before;
				const FString Reason = One.First.Refusal.IsEmpty() ? FString() : TEXT(" [grey: ") + One.First.Refusal.ToString() + TEXT("]");
				Write(FString::Printf(TEXT("  %s: %s%s: %s%s%s"), *House.Name, One.Fixture == Door->Id ? TEXT("(its door) ") : TEXT(""), *One.Name.ToString(), One.First.Hold > 0.f ? TEXT("Hold E ") : TEXT("E "), *One.First.Label.ToString(), *Reason));
				if (One.First.Label.IsEmpty() || One.First.Action.IsNone())
				{
					RunFaults += House.Name + TEXT(": something without words; ");
				}
			}
			// Who must have one: everybody who stands there calmly.
			const FVector Here = Me()->GetActorLocation();
			FVector Eye;
			FRotator Looking;
			Player()->GetPlayerViewPoint(Eye, Looking);
			for (TActorIterator<APawn> It(World()); It; ++It)
			{
				const IBCAIPerson* Person = Cast<IBCAIPerson>(*It);
				const FVector There = It->GetActorLocation();
				if (!Person || !Person->IsAliveAndUp() || FVector::Dist(There, Here) > 270.0 || FVector::DotProduct((There - Eye).GetSafeNormal(), Looking.Vector()) < 0.75)
				{
					continue;
				}
				const EBCAIBehavior Does = Person->GetBehavior();
				FHitResult Hit;
				FCollisionQueryParams Query(SCENE_QUERY_STAT(BCStreetCheck), false, Me());
				Query.AddIgnoredActor(*It);
				if (Does == EBCAIBehavior::Combat || Does == EBCAIBehavior::Flee || Does == EBCAIBehavior::Cower || Does == EBCAIBehavior::Phone
					|| World()->LineTraceSingleByChannel(Hit, Me()->GetPawnViewLocation(), There, ECC_Visibility, Query))
				{
					continue;
				}
				if (!SeenThings.Contains(GetNameSafe(*It)))
				{
					RunFaults += Person->GetPersonName() + TEXT(" cannot be talked to; ");
				}
			}
			Next();
		}
	}
	else
	{
		if (!SeenThings.Contains(FString::Printf(TEXT("%u"), Door->Id)))
		{
			RunFaults += House.Name + TEXT(": the front door shows nothing; ");
		}
		++Count;
		Part = 1;
		PartSince = FPlatformTime::Seconds();
	}
	return EResult::Going;
}

FBCNextCheck::EResult FBCNextCheck::Save()
{
	UBCOnlineServiceBase* Online = UBCOnlineServiceBase::Get(World());
	ABCPlayerState* Mine = Player()->GetPlayerState<ABCPlayerState>();
	if (!Online || !Mine)
	{
		return EResult::Going;
	}
	if (Part == 0)
	{
		// A sum that nobody has by chance
		SavedMoney = 4711;
		Mine->SetMoney(SavedMoney);
		// One of each thing that somebody would miss the next day.
		if (IBCCombatantInterface* Arms = IBCCombatantInterface::Get(Me()))
		{
			Arms->GiveWeapon(TEXT("thompson"), 37, true);
			Arms->SetHolstered(true);
			Arms->RestoreHealth(61.f);
		}
		if (IBCEconomyInterface* Shops = IBCEconomyInterface::Get(World()))
		{
			Shops->GiveItem(Mine, TEXT("bandage"), 2);
		}
		if (IBCMissionsInterface* Work = IBCMissionsInterface::Get(World()))
		{
			Work->SetFlag(TEXT("check_choice"), TEXT("kept"));
		}
		Car = nullptr;
		if (UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(World()))
		{
			FBCVehicleSpawn Own;
			Own.Model = TEXT("ford_v8_b400");
			Own.Owner = TEXT("player");
			Own.Fuel = 0.37f;
			// On the street, where there is room. Seven metres ahead of a new game is the porch of the store, and from there loading rightly takes it to the kerb.
			FVector Street = Me()->GetActorLocation();
			float Yaw = 0.f;
			BCMissionWorld::Ground(World(), Street, EBCPlaceSlot::Road, Yaw, true);
			const FRotator Way(0.0, Yaw, 0.0);
			for (int32 Step = 0; Step < 9; ++Step)
			{
				FVector Try = Street + Way.Vector() * ((Step + 1) / 2 * (Step % 2 == 0 ? 500.0 : -500.0));
				float Turn = Yaw;
				BCMissionWorld::Ground(World(), Try, EBCPlaceSlot::Road, Turn, true);
				Own.Transform = FTransform(FRotator(0.0, Turn, 0.0), Try + FVector(0.0, 0.0, 10.0));
				if (!World()->OverlapBlockingTestByChannel(Try + FVector(0.0, 0.0, 105.0), Own.Transform.GetRotation(), ECC_Vehicle, FCollisionShape::MakeBox(FVector(270.0, 110.0, 60.0))))
				{
					break;
				}
			}
			Car = Vehicles->SpawnVehicle(Own);
		}
		if (UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World()); Things && Car.IsValid())
		{
			FBCBagContents Sack;
			Sack.Cents = 12345;
			Sack.Weight = 3.f;
			Things->SpawnBag(Sack, Car->GetActorLocation(), Car.Get());
		}
		GEngine->Exec(World(), TEXT("BC.Weather Rain 600 now"));
		GEngine->Exec(World(), TEXT("BC.Time 17.3"));
		Next();
	}
	else if (T() > 6.0)
	{
		const bool bSaved = Online->SaveGame();
		TArray<FBCSavedGame> Games;
		Online->GetSavedGames(Games);
		Note = FString::Printf(TEXT("%s, %d saved games in the list"), bSaved ? TEXT("saved") : TEXT("the game cannot be saved"), Games.Num());
		return bSaved && Games.Num() > 0 ? EResult::Yes : EResult::No;
	}
	return EResult::Going;
}

FBCNextCheck::EResult FBCNextCheck::Load()
{
	UBCOnlineServiceBase* Online = UBCOnlineServiceBase::Get(World());
	if (!Online)
	{
		return EResult::Going;
	}
	if (Part == 0)
	{
		TArray<FBCSavedGame> Games;
		Online->GetSavedGames(Games);
		Games.Sort([](const FBCSavedGame& A, const FBCSavedGame& B) { return A.SavedAt > B.SavedAt; });
		if (Games.IsEmpty())
		{
			Note = TEXT("there is no saved game to load");
			return T() > 5.0 ? EResult::No : EResult::Going;
		}
		if (ABCPlayerState* Mine = Me() ? Player()->GetPlayerState<ABCPlayerState>() : nullptr)
		{
			Mine->SetMoney(1);
		}
		OldWorld = World();
		Note = TEXT("the saved game does not open");
		Online->StartGame(Games[0].Id, EBCJoinAccess::Solo);
		Next();
	}
	else if (World() != OldWorld.Get() && BCNextCheck::IsOpen(*Online, *World()) && Me())
	{
		if (Part == 1)
		{
			Next();
			return EResult::Going;
		}
		const ABCPlayerState* Mine = Player()->GetPlayerState<ABCPlayerState>();
		const int64 Money = Mine ? Mine->Money : -1;
		if (T() > 15.0)
		{
			int32 Different = -1;
			const FString Compared = Online->CompareWithLoaded(Different);
			// After a crash between the two steps the sum is not known: then more than a new game has is not asked for.
			const bool bSame = Money == 4711 || (SavedMoney == 0 && Money > 1);
			Note = FString::Printf(TEXT("the saved game opens with $%.2f (saved with $47.11), %s"), Money / 100.0, InScene() ? TEXT("but the opening plays again") : TEXT("without the opening")) + TEXT("; ") + Compared;
			return bSame && Different == 0 && !InScene() ? EResult::Yes : EResult::No;
		}
	}
	return EResult::Going;
}

bool FBCNextCheck::WasTold(const TCHAR* Words) const
{
	const UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Player());
	return Screen && Screen->GetLastToast().Contains(Words);
}

FBCNextCheck::EResult FBCNextCheck::Keys()
{
	UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Player());
	UBCOnlineServiceBase* Online = UBCOnlineServiceBase::Get(World());
	UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World());
	UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(World());
	IBCLawInterface* Law = IBCLawInterface::Get(World());
	IBCAIService* People = IBCAIService::Get(World());
	ABCPlayerState* Mine = Player()->GetPlayerState<ABCPlayerState>();
	if (!Screen || !Online || !Things || !Vehicles || !Law || !People || !Mine)
	{
		Note = TEXT("a module does not answer");
		return EResult::Going;
	}
	const IBCVehicleInterface* Ride = Cast<IBCVehicleInterface>(Car.Get());

	// 0 to 3: a tap where only holding does something
	if (Part == 0)
	{
		Law->SetSuppressed(BCNextCheck::LawReason, true, Mine);
		if (IBCCombatantInterface* Arms = IBCCombatantInterface::Get(Me()))
		{
			Arms->SetHolstered(true);
		}
		if (const FBCPlace* Place = Things->FindPlace(BCNextCheck::Store))
		{
			const FVector Door = Place->GetDoorLocation();
			Put(Door + (Door - Place->Transform.GetLocation()).GetSafeNormal2D() * 900.0, Door);
		}
		Car = nullptr;
		Next();
	}
	else if (Part == 1 && T() > 1.0)
	{
		From = Me()->GetActorLocation() + FRotator(0.0, Player()->GetControlRotation().Yaw, 0.0).Vector() * 110.0;
		Thing = Things->SpawnPrompt(TEXT("next_check"), FText::FromString(TEXT("Try the key")), From, 1.2f, 260.f, nullptr);
		Note = TEXT("there is no prompt at a thing to hold E at");
		Next();
	}
	else if (Part == 2)
	{
		LookAt(From);
		const IBCPromptInterface* Prompt = BCInteract::Find<IBCPromptInterface>(Player());
		if (T() > 0.8 && Prompt && Thing.IsValid() && Prompt->GetPrompt().Target.Actor == Thing.Get())
		{
			Key(EKeys::E, true);
			Note = TEXT("a tap at a thing that takes time does not begin it");
			Next();
		}
	}
	else if (Part == 3)
	{
		LookAt(From);
		if (T() > 0.1)
		{
			Key(EKeys::E, false);
		}
		const IBCPromptInterface* Prompt = BCInteract::Find<IBCPromptInterface>(Player());
		if (T() > 0.3 && Prompt && Prompt->GetPrompt().Progress > 0.2f)
		{
			Note = TEXT("the bar does not fill by itself");
			Next();
		}
		else if (T() > 3.0)
		{
			return EResult::No;
		}
	}
	else if (Part == 4)
	{
		LookAt(From);
		const IBCPromptInterface* Prompt = BCInteract::Find<IBCPromptInterface>(Player());
		if (Prompt && Prompt->GetPrompt().Progress > 0.4f)
		{
			AllUp();
			if (Thing.IsValid())
			{
				Thing->Destroy();
			}
			FVector Where = Me()->GetActorLocation();
			float Yaw = 0.f;
			BCMissionWorld::Ground(World(), Where, EBCPlaceSlot::Road, Yaw, true);
			FBCVehicleSpawn Spawn;
			Spawn.Model = TEXT("ford_v8_b400");
			Spawn.Transform = FTransform(FRotator(0.0, Yaw, 0.0), Where + FVector(0.0, 0.0, 30.0));
			Car = Vehicles->SpawnVehicle(Spawn);
			Note = TEXT("a car cannot be filled with people");
			Next();
		}
		else if (T() > 4.0)
		{
			return EResult::No;
		}
	}

	// 5 to 9: a full, a moving and a burning car
	else if (Part >= 5 && Part <= 9 && !Ride)
	{
		Note = TEXT("the car is gone");
		return EResult::No;
	}
	else if (Part == 5 && T() > 1.0)
	{
		int32 Free = INDEX_NONE;
		for (int32 Seat = 0; Seat < Ride->GetNumSeats() && Free == INDEX_NONE; ++Seat)
		{
			Free = Ride->GetSeatPhase(Seat) == EBCSeatPhase::Free ? Seat : INDEX_NONE;
		}
		if (Free != INDEX_NONE)
		{
			// One person a frame
			if (T() > 12.0)
			{
				return EResult::No;
			}
			FBCAISpawn Spawn;
			Spawn.Transform = Car->GetActorTransform();
			Spawn.Transform.AddToTranslation(FVector(0.0, 0.0, 120.0));
			Spawn.Seed = 100 + Free;
			if (IBCAIPerson* Guest = Cast<IBCAIPerson>(People->SpawnNPC(Spawn)))
			{
				Guest->SetVehicle(Car.Get(), Free);
			}
			return EResult::Going;
		}
		Vehicles->RequestEnter(Car.Get(), 1);
		Note = TEXT("a full car does not say why nobody can get in");
		Next();
	}
	else if (Part == 6)
	{
		if (WasTold(TEXT("no free seat")))
		{
			TArray<FVector> Path;
			Path.Add(Car->GetActorLocation() + Car->GetActorForwardVector() * 9000.0);
			Vehicles->DriveAlong(Car.Get(), Path, 1100.f, true, false);
			Note = TEXT("the car does not drive off");
			Next();
		}
		else if (T() > 3.0)
		{
			return EResult::No;
		}
	}
	else if (Part == 7)
	{
		if (Car->GetVelocity().Size() > 450.0)
		{
			Vehicles->RequestEnter(Car.Get(), 1);
			Note = TEXT("a moving car does not say why nobody can get in");
			Next();
		}
		else if (T() > 12.0)
		{
			return EResult::No;
		}
	}
	else if (Part == 8)
	{
		if (WasTold(TEXT("too fast")))
		{
			Vehicles->StopDriving(Car.Get());
			Note = TEXT("the car does not burn");
			Next();
		}
		else if (T() > 3.0)
		{
			return EResult::No;
		}
	}
	else if (Part == 9)
	{
		FBCVehicleReadout Readout;
		Ride->GetReadout(Readout);
		if (WasTold(TEXT("on fire")))
		{
			Car->Destroy();
			Note = TEXT("the game cannot be saved");
			Next();
			return EResult::Going;
		}
		if (T() > 8.0)
		{
			return EResult::No;
		}
		if (Readout.bBurning)
		{
			Note = TEXT("a burning car does not say why nobody can get in");
			// Asked once: the server believes only so many a second.
			if (Count == 0)
			{
				Count = 1;
				Vehicles->RequestEnter(Car.Get(), 1);
			}
		}
		else if (IBCCombatWorldInterface* Combat = IBCCombatWorldInterface::Get(World()))
		{
			FBCDamageInfo Flame;
			Flame.Amount = 0.1f;
			Flame.Kind = EBCDamageKind::Fire;
			Flame.Location = Car->GetActorLocation();
			Combat->DealDamage(Car.Get(), Flame);
		}
	}

	// 10 to 14: a saved game is loaded in the middle of a scene, and then E, Q and Enter
	else if (Part == 10)
	{
		if (!Online->SaveGame())
		{
			return T() > 8.0 ? EResult::No : EResult::Going;
		}
		GEngine->Exec(World(), TEXT("BC.Mission.Start gv_opening"));
		Note = TEXT("no scene begins");
		Next();
	}
	else if (Part == 11)
	{
		if (!InScene())
		{
			return T() > 15.0 ? EResult::No : EResult::Going;
		}
		// The keys of the scene are awake a moment after it begins.
		if (++Count < 60)
		{
			return EResult::Going;
		}
		TArray<FBCSavedGame> Games;
		Online->GetSavedGames(Games);
		Games.Sort([](const FBCSavedGame& A, const FBCSavedGame& B) { return A.SavedAt > B.SavedAt; });
		if (Games.IsEmpty())
		{
			Note = TEXT("there is no saved game to load");
			return EResult::No;
		}
		OldWorld = World();
		Online->StartGame(Games[0].Id, EBCJoinAccess::Solo);
		Note = TEXT("the saved game does not open during a scene");
		Count = 0;
		Next();
	}
	else if (Part == 12)
	{
		if (World() != OldWorld.Get() && BCNextCheck::IsOpen(*Online, *World()) && T() > 3.0 && IsReady())
		{
			Next();
		}
	}
	else if (Part == 13)
	{
		const FKey Buttons[3] = { EKeys::E, EKeys::SpaceBar, EKeys::C };
		static const TCHAR* const Names[3] = { TEXT("E"), TEXT("Space"), TEXT("C") };
		const FName Actions[3] = { BCInput::Interact, BCInput::Jump, BCInput::Crouch };
		if (Count >= 3)
		{
			Note = TEXT("nobody comes to arrest somebody who has the hands up");
			Next();
			return EResult::Going;
		}
		Key(Buttons[Count], true);
		const UBCInputSubsystem* Inputs = UBCInputSubsystem::Get(World());
		const UInputAction* Action = Inputs ? Inputs->GetAction(Actions[Count]) : nullptr;
		const UEnhancedPlayerInput* Hands = Cast<UEnhancedPlayerInput>(Player()->PlayerInput);
		if (Action && Hands && Hands->GetActionValue(Action).IsNonZero())
		{
			AllUp();
			++Count;
			PartSince = FPlatformTime::Seconds();
		}
		else if (T() > 1.5)
		{
			AllUp();
			Note = FString::Printf(TEXT("after loading during a scene %s is dead"), Names[Count]);
			return EResult::No;
		}
	}

	// 14 to 17: an officer asks while the map is open, and somebody else closes his question
	else if (Part == 14)
	{
		Law->SetSuppressed(BCNextCheck::LawReason, false, Mine);
		Law->SetHeat(Mine, 1.6f);
		Law->SpawnPolice(TEXT("deputy"), Me()->GetActorLocation(), 1);
		Next();
	}
	else if (Part == 15)
	{
		if (IBCCombatantInterface* Hands = T() > 2.0 ? IBCCombatantInterface::Get(Me()) : nullptr; Hands && Hands->GetCondition() == EBCCondition::Able)
		{
			Hands->RequestSurrender(true);
		}
		if (T() > 2.6)
		{
			Screen->OpenPage(EBCUIPage::Map);
			Next();
		}
	}
	else if (Part == 16)
	{
		// Alone the map stops the game. With friends it does not, and there this happens.
		UGameplayStatics::SetGamePaused(World(), false);
		if (Law->GetCustody(Mine) != EBCCustody::Held)
		{
			PartSince = FPlatformTime::Seconds();
			return EResult::Going;
		}
		Note = TEXT("the question of the officer stays under the map");
		if (Screen->GetPage() == EBCUIPage::Choice)
		{
			Screen->ClosePage(EBCUIPage::Choice);
			Note = TEXT("a question that somebody else has closed does not come back at once");
			Next();
		}
		else if (T() > 2.0)
		{
			return EResult::No;
		}
	}
	else if (Part == 17 && T() > 0.5)
	{
		if (Screen->GetPage() == EBCUIPage::Choice)
		{
			Note = FString::Printf(TEXT("a tap, three shut cars, a load during a scene and an officer over the map: every key answers (%.0f s)"), FPlatformTime::Seconds() - StepSince);
			return EResult::Yes;
		}
		return T() > 1.5 ? EResult::No : EResult::Going;
	}
	return EResult::Going;
}

// ---------------------------------------------------------------- hands and eyes

UWorld* FBCNextCheck::World() const
{
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		UWorld* One = Context.World();
		if (One && Context.WorldType == EWorldType::Game && !One->bIsTearingDown)
		{
			return One;
		}
	}
	return nullptr;
}

APlayerController* FBCNextCheck::Player() const
{
	const UWorld* Here = World();
	return Here ? Here->GetFirstPlayerController() : nullptr;
}

APawn* FBCNextCheck::Me() const
{
	const APlayerController* Local = Player();
	return Local && Local->PlayerState ? BCMissionWorld::PersonOf(Local->PlayerState) : nullptr;
}

bool FBCNextCheck::InScene(FName* OutMission) const
{
	const IBCMissionsInterface* Work = IBCMissionsInterface::Get(World());
	const APlayerController* Local = Player();
	FBCMissionView View;
	const bool bIn = Work && Local && Local->PlayerState && Work->GetMissionView(Local->PlayerState, View) && View.bInCutscene;
	if (OutMission)
	{
		*OutMission = View.Id;
	}
	return bIn;
}

double FBCNextCheck::T() const
{
	return FPlatformTime::Seconds() - PartSince;
}

void FBCNextCheck::Next()
{
	++Part;
	PartSince = FPlatformTime::Seconds();
}

void FBCNextCheck::Key(const FKey& Which, bool bDown)
{
	APlayerController* Local = Player();
	if (Local && bDown != Held.Contains(Which))
	{
		Local->InputKey(FInputKeyEventArgs::CreateSimulated(Which, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f));
		if (bDown)
		{
			Held.Add(Which);
		}
		else
		{
			Held.Remove(Which);
		}
	}
}

void FBCNextCheck::AllUp()
{
	const TArray<FKey> Keys = Held;
	for (const FKey& Which : Keys)
	{
		Key(Which, false);
	}
	Held.Reset();
}

void FBCNextCheck::LookAt(const FVector& Target) const
{
	if (const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Me()))
	{
		FVector Eye;
		FVector Direction;
		Body->GetAimRay(Eye, Direction);
		Player()->SetControlRotation((Target - Eye).Rotation());
	}
}

void FBCNextCheck::Put(const FVector& Feet, const FVector& Look) const
{
	if (IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Me()))
	{
		FVector Spot = Feet;
		BCMissionWorld::HasFloor(World(), Spot);
		Spot = BCMissionWorld::FreeSpot(World(), Spot, Me());
		Body->TeleportCharacter(Spot + FVector(0.0, 0.0, 96.0), (Look - Spot).GetSafeNormal2D().Rotation());
	}
}

bool FBCNextCheck::PressButton(const TCHAR* Words) const
{
	const TSharedPtr<SWindow> Window = FSlateApplication::IsInitialized() && GEngine->GameViewport ? GEngine->GameViewport->GetWindow() : nullptr;
	const TSharedPtr<SWidget> Button = Window.IsValid() ? BCNextCheck::FindButton(Window.ToSharedRef(), Words, 0) : nullptr;
	if (!Button.IsValid())
	{
		return false;
	}
	const FKeyEvent Event(EKeys::Enter, FModifierKeysState(), 0, false, 0, 0);
	FSlateApplication::Get().SetAllUserFocus(Button, EFocusCause::SetDirectly);
	if (Button->HasAnyUserFocus().IsSet())
	{
		FSlateApplication::Get().ProcessKeyDownEvent(Event);
		FSlateApplication::Get().ProcessKeyUpEvent(Event);
	}
	else
	{
		// Without a window nothing has the focus: straight to the button.
		Button->OnKeyDown(Button->GetCachedGeometry(), Event);
		Button->OnKeyUp(Button->GetCachedGeometry(), Event);
	}
	return true;
}

#endif

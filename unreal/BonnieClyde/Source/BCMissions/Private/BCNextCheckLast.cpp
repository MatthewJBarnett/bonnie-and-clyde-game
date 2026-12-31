// The steps intro, job2 and fear of Scripts/check_next.sh: the first scene, the second job and a robbery with customers.

#include "BCNextCheck.h"

#if !UE_BUILD_SHIPPING

#include "BCGameFramework.h"
#include "EngineUtils.h"
#include "BCGroundRescue.h"
#include "BCMissionRun.h"
#include "BCMissionWorld.h"
#include "BCMissionsComponent.h"
#include "BCTestMap.h"
#include "BCVoiceLines.h"
#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCOnlineInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace BCLastCheck
{
	const FName Opening(TEXT("gv_opening"));
	const FName Knuckles(TEXT("giver_bk_grapevine"));
	const FName SecondJob(TEXT("sm_bounty_dead_only"));
	const FName Safe(TEXT("next_check"));
	/** The dark before the first picture may last this long, seconds. */
	constexpr double LongestDark = 4.5;
	/** Mean brightness of a face, of 255: below this one sees a dark patch. */
	constexpr double DarkFace = 30.0;

	const USkeletalMeshComponent* BodyWithHead(const AActor& Person)
	{
		TInlineComponentArray<USkeletalMeshComponent*> All(&Person);
		for (const USkeletalMeshComponent* One : All)
		{
			if (One->GetBoneIndex(TEXT("head")) != INDEX_NONE)
			{
				return One;
			}
		}
		return nullptr;
	}

	/** The middle of the face, about. */
	FVector HeadOf(const AActor& Person)
	{
		const USkeletalMeshComponent* Body = BodyWithHead(Person);
		return Body ? Body->GetBoneLocation(TEXT("head")) + FVector(0.0, 0.0, 6.0) : Person.GetActorLocation() + FVector(0.0, 0.0, 72.0);
	}

	void Add(FString& Faults, const FString& What)
	{
		if (!Faults.Contains(What))
		{
			Faults += (Faults.IsEmpty() ? TEXT("") : TEXT("; ")) + What;
		}
	}

	bool IsWritten(const UBCUIServiceBase& Screen, const TCHAR* Kind, const FString& Words)
	{
		TArray<FString> All;
		Screen.GetOnScreen(All);
		return All.ContainsByPredicate([Kind, &Words](const FString& One) { return One.StartsWith(Kind) && One.Contains(Words); });
	}

	bool HasButton(APlayerController* Player, const TCHAR* Words)
	{
		const IBCPromptInterface* Hands = BCInteract::Find<IBCPromptInterface>(Player);
		return Hands && Hands->GetPrompt().Options.ContainsByPredicate([Words](const FBCInteractOption& One) { return One.Label.ToString().Contains(Words); });
	}
}

bool FBCNextCheck::StandsWell(const UWorld& World, const APlayerController& Player, FString& OutWhat)
{
	const APawn* Person = Player.PlayerState ? BCMissionWorld::PersonOf(Player.PlayerState) : nullptr;
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(&World);
	const FBCPlace* Bank = Things && BCTestMap::IsTownGame(&World) ? Things->FindPlace(TEXT("grapevine_bank")) : nullptr;
	if (!Person || !Player.PlayerCameraManager)
	{
		OutWhat = TEXT("there is no body or no camera");
		return false;
	}
	const FVector Here = Person->GetActorLocation();
	const FVector Eye = Player.PlayerCameraManager->GetCameraLocation();
	if (BCGroundRescue::IsLost(&World, Here) || !BCGroundRescue::IsSolid(&World, Here, 0.0, 200.0, Person))
	{
		OutWhat = TEXT("the player has no floor, at ") + Here.ToCompactString();
		return false;
	}
	if (BCGroundRescue::IsLost(&World, Eye) || !BCGroundRescue::IsSolid(&World, Eye, 0.0, 3000.0, Person))
	{
		OutWhat = TEXT("the camera is under the ground, at ") + Eye.ToCompactString();
		return false;
	}
	if (Bank)
	{
		const FVector Middle = Bank->Transform.GetLocation() + FVector(0.0, 0.0, 170.0);
		const FVector Out = (Bank->GetDoorLocation() - Bank->Transform.GetLocation()).GetSafeNormal2D();
		int32 Seen = 0;
		for (TActorIterator<AActor> It(&World); It; ++It)
		{
			Seen += It->GetClass()->GetFName() == TEXT("BCBuildingPart") && !It->IsHidden() && FVector::Dist2D(It->GetActorLocation(), Middle) < 3000.0 ? 1 : 0;
		}
		// Somewhere in the front there is a wall, also beside the door and the windows.
		bool bWall = false;
		for (const double Side : { -400.0, -200.0, 200.0, 400.0 })
		{
			const FVector Along = FVector::CrossProduct(FVector::UpVector, Out) * Side;
			bWall |= World.LineTraceTestByChannel(Middle + Along + Out * 1300.0, Middle + Along, ECC_WorldStatic);
		}
		if (Seen == 0 || !bWall)
		{
			OutWhat = Seen == 0 ? TEXT("the bank is not there") : TEXT("the bank is there, but its walls are not solid");
			return false;
		}
	}
	return true;
}

FBCNextCheck::~FBCNextCheck()
{
	StopLooking();
}

// ---------------------------------------------------------------- pictures that are looked at

void FBCNextCheck::Picture(const FString& Name, const TArray<FVector2D>& Faces)
{
	if (!FApp::CanEverRender() || !Steps.IsValidIndex(At))
	{
		return;
	}
	const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("CheckNext") / (Steps[At].ToString() + TEXT("_") + Name + TEXT(".png")));
	bPictured = true;
	StopLooking();
	if (!Faces.IsEmpty())
	{
		LookedFile = File;
		LookedFaces = Faces;
		LookedLight.Reset();
		// As long as this is bound the engine writes no pictures of its own: OnLooked does it.
		Looked = UGameViewportClient::OnScreenshotCaptured().AddRaw(this, &FBCNextCheck::OnLooked);
	}
	FScreenshotRequest::RequestScreenshot(File, true, false);
}

void FBCNextCheck::OnLooked(int32 Width, int32 Height, const TArray<FColor>& Colours)
{
	if (LookedFile.IsEmpty() || Width <= 0 || Height <= 0 || Colours.Num() < Width * Height)
	{
		return;
	}
	for (const FVector2D& Face : LookedFaces)
	{
		const int32 Half = FMath::Max(3, Height / 60);
		const int32 MidX = FMath::RoundToInt32(Face.X * Width);
		const int32 MidY = FMath::RoundToInt32(Face.Y * Height);
		double Sum = 0.0;
		int32 Dots = 0;
		for (int32 Y = FMath::Max(0, MidY - Half); Y <= FMath::Min(Height - 1, MidY + Half); ++Y)
		{
			for (int32 X = FMath::Max(0, MidX - Half); X <= FMath::Min(Width - 1, MidX + Half); ++X)
			{
				const FColor& Dot = Colours[Y * Width + X];
				Sum += 0.2126 * Dot.R + 0.7152 * Dot.G + 0.0722 * Dot.B;
				++Dots;
			}
		}
		LookedLight.Add(Dots > 0 ? Sum / Dots : 0.0);
	}
	TArray<FColor> Whole(Colours.GetData(), Width * Height);
	for (FColor& Dot : Whole)
	{
		Dot.A = 255;
	}
	FImageUtils::SaveImageByExtension(*LookedFile, FImageView(Whole.GetData(), Width, Height, EGammaSpace::sRGB), 90);
	LookedFile.Reset();
}

void FBCNextCheck::StopLooking()
{
	if (Looked.IsValid())
	{
		UGameViewportClient::OnScreenshotCaptured().Remove(Looked);
		Looked.Reset();
	}
	LookedFile.Reset();
}

void FBCNextCheck::JudgeLight()
{
	for (const double Light : LookedLight)
	{
		if (Light < BCLastCheck::DarkFace)
		{
			BCLastCheck::Add(TalkFaults, FString::Printf(TEXT("a face in picture %d is too dark (%.0f of 255)"), Count + 1, Light));
		}
	}
	LookedLight.Reset();
}

bool FBCNextCheck::SeesFace(const AActor* Person, const TCHAR* Who, const TArray<const AActor*>& People, FVector2D& OutFace)
{
	using namespace BCLastCheck;
	if (!Person || !Player()->PlayerCameraManager)
	{
		Add(TalkFaults, FString(Who) + TEXT(" is not there"));
		return false;
	}
	if (!FApp::CanEverRender())
	{
		return false;
	}
	const FVector Head = HeadOf(*Person);
	int32 Width = 0;
	int32 Height = 0;
	Player()->GetViewportSize(Width, Height);
	FVector2D Middle(0.0, 0.0);
	FVector2D Top(0.0, 0.0);
	const bool bAhead = Width > 0 && Height > 0 && Player()->ProjectWorldLocationToScreen(Head, Middle, false) && Player()->ProjectWorldLocationToScreen(Head + FVector(0.0, 0.0, 18.0), Top, false);
	OutFace = bAhead ? FVector2D(Middle.X / Width, Middle.Y / Height) : FVector2D(-1.0, -1.0);
	if (!bAhead || OutFace.X < 0.03 || OutFace.X > 0.97 || OutFace.Y > 0.97 || Top.Y < 0.02 * Height)
	{
		Add(TalkFaults, FString::Printf(TEXT("the head of %s is not inside the picture (%.0f, %.0f of 100)"), Who, OutFace.X * 100.0, OutFace.Y * 100.0));
		return false;
	}
	FCollisionQueryParams Query(SCENE_QUERY_STAT(BCSeesFace), false);
	for (const AActor* One : People)
	{
		if (One)
		{
			Query.AddIgnoredActor(One);
		}
	}
	FHitResult Hit;
	if (World()->LineTraceSingleByChannel(Hit, Player()->PlayerCameraManager->GetCameraLocation(), Head, ECC_Visibility, Query))
	{
		Add(TalkFaults, FString::Printf(TEXT("%s stands before %s"), Hit.GetActor() ? *Hit.GetActor()->GetName() : TEXT("something"), Who));
		return false;
	}
	return true;
}

// ---------------------------------------------------------------- the first scene

// Parts: 0 the dark of the first new game, 1 its scene, 2 one plays, 3 the dark of the second, 4 and 5 it is skipped.
FBCNextCheck::EResult FBCNextCheck::Intro()
{
	using namespace BCLastCheck;
	UBCOnlineServiceBase* Online = UBCOnlineServiceBase::Get(World());
	UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Player());
	UBCMissionsComponent* Work = UBCMissionsComponent::Get(World());
	if (!Online || !Screen)
	{
		return EResult::Going;
	}
	const bool bOpen = Online->GetState() == EBCOnlineState::Hosting || (Online->GetState() == EBCOnlineState::Offline && World()->GetNetMode() == NM_ListenServer);
	ABCMissionRun* Run = Work && Player()->PlayerState ? Work->FindRunOf(Player()->PlayerState) : nullptr;
	const bool bOurs = Run && Run->MissionId == BCLastCheck::Opening;
	const bool bPictures = bOurs && Run->Scene.Serial != 0 && Run->Scene.Shots.Num() > 0 && Run->GetServerTime() >= Run->Scene.Start;

	if (Part == 0 || Part == 3)
	{
		if (Part == 0 && !bOpen)
		{
			// After a crash, or when this step runs alone.
			IsReady();
			StepSince = PartSince = FPlatformTime::Seconds();
			return FPlatformTime::Seconds() - AskedAt < 200.0 || AskedAt < 0.0 ? EResult::Going : EResult::No;
		}
		if (Part == 0 && Count == 0)
		{
			Count = 1;
			TalkFaults.Reset();
		}
		if (Part == 3 && (World() == OldWorld.Get() || !bOpen || !World()->HasBegunPlay()))
		{
			Note = TEXT("no second new game opens");
			Measured[0] = FPlatformTime::Seconds();
			return EResult::Going;
		}
		if (Me() && !Run && !Screen->IsInTitle() && Screen->GetPage() == EBCUIPage::None && CastWorld.Get() != World())
		{
			// Without the title page the game does not show the page of the characters, and a player always sees it: the world loads behind it.
			TArray<FBCCrewMember> Crew;
			Online->GetCrew(Crew);
			if (Crew.Num() > 0)
			{
				Screen->OpenPage(EBCUIPage::Cast);
			}
		}
		if (!Me() || Screen->IsInTitle() || Screen->GetPage() != EBCUIPage::None)
		{
			if (Screen->GetPage() == EBCUIPage::Cast)
			{
				CastWorld = World();
				// Nobody chooses a character in no time: two seconds, as a quick player. The dark is measured from there.
				CastSince = CastSince > 0.0 ? CastSince : FPlatformTime::Seconds();
				if (FPlatformTime::Seconds() - CastSince > 2.0)
				{
					Screen->ClosePage(EBCUIPage::Cast);
					CastSince = 0.0;
				}
			}
			Measured[0] = FPlatformTime::Seconds();
			return EResult::Going;
		}
		if (Measured[0] <= 0.0)
		{
			Measured[0] = FPlatformTime::Seconds();
		}
		Note = TEXT("no scene begins");
		if (bPictures)
		{
			const double Dark = FPlatformTime::Seconds() - Measured[0];
			if (Dark > LongestDark)
			{
				Add(TalkFaults, FString::Printf(TEXT("%s game: it is dark for %.1f s before the first picture"), Part == 0 ? TEXT("first") : TEXT("second"), Dark));
			}
			Measured[2] = FMath::Max(Measured[2], Dark);
			Note = TEXT("the scene does not end");
			// Which picture was looked at last
			Count = -1;
			TalkTimes = TalkSkips = TalkKind = 0;
			TitleFrom = TitleTo = -1.0;
			TalkLine.Reset();
			Next();
		}
		return EResult::Going;
	}

	if (Part == 1)
	{
		if (!bPictures)
		{
			if (TalkTimes < 3)
			{
				Add(TalkFaults, FString::Printf(TEXT("only %d of 3 lines were said"), TalkTimes));
			}
			if (FApp::CanEverRender() && Measured[3] < 5.0)
			{
				Add(TalkFaults, FString::Printf(TEXT("Knuckles does not nod: the head turns by %.0f degrees"), Measured[3]));
			}
			AllUp();
			Next();
			return EResult::Going;
		}
		// Which picture, and how far in it
		const float Elapsed = Run->GetServerTime() - Run->Scene.Start;
		float Begins = 0.f;
		int32 Shot = 0;
		while (Shot < Run->Scene.Shots.Num() - 1 && Elapsed >= Begins + Run->Scene.Shots[Shot].Duration)
		{
			Begins += Run->Scene.Shots[Shot].Duration;
			++Shot;
		}
		const float Share = (Elapsed - Begins) / FMath::Max(0.1f, Run->Scene.Shots[Shot].Duration);
		const AActor* Partner = Run->FindActor(TEXT("partner"));
		const AActor* Boss = Run->FindActor(Knuckles);
		const TArray<const AActor*> People = { Me(), Partner, Boss };

		if (Run->Speech.Serial != 0 && Run->Speech.Text != TalkLine && Run->GetServerTime() > Run->Speech.Start + 0.4f)
		{
			TalkLine = Run->Speech.Text;
			++TalkTimes;
			if (!Run->Speech.bVoiced)
			{
				Add(TalkFaults, FString::Printf(TEXT("\"%s\" has no recording"), *TalkLine));
			}
			if (FApp::CanEverRender() && !IsWritten(*Screen, TEXT("words "), TalkLine.Left(20)))
			{
				Add(TalkFaults, FString::Printf(TEXT("\"%s\" is not written on the screen"), *TalkLine));
			}
		}
		const bool bTitle = IsWritten(*Screen, TEXT("title "), TEXT("GRAPEVINE"));
		if (Shot == 0 && bTitle)
		{
			TitleFrom = TitleFrom < 0.0 ? Elapsed : TitleFrom;
			TitleTo = Elapsed;
			if (IsWritten(*Screen, TEXT("black"), TEXT("black")))
			{
				Add(TalkFaults, TEXT("the title stands in the dark"));
			}
		}
		if (Shot > 0 && TalkSkips == 0)
		{
			TalkSkips = 1;
			if (FApp::CanEverRender() && TitleFrom < 0.0)
			{
				Add(TalkFaults, TEXT("no title during the first picture"));
			}
			else if (FApp::CanEverRender() && (TitleFrom > 1.3 || TitleTo - TitleFrom < 3.0))
			{
				Add(TalkFaults, FString::Printf(TEXT("the title stands over the first picture from %.1f to %.1f s"), TitleFrom, TitleTo));
			}
		}
		if (Shot == 2 && Boss)
		{
			if (const USkeletalMeshComponent* Body = BodyWithHead(*Boss))
			{
				const FQuat Now = Body->GetBoneQuaternion(TEXT("head"));
				if (TalkKind == 0)
				{
					TalkKind = 1;
					Sight = Now.Rotator();
				}
				Measured[3] = FMath::Max(Measured[3], FMath::RadiansToDegrees(Now.AngularDistance(Sight.Quaternion())));
			}
		}
		if (Shot > Count && Share > 0.55f)
		{
			JudgeLight();
			Count = Shot;
			TArray<FVector2D> Faces;
			FVector2D Face(0.0, 0.0);
			if (Shot == 1)
			{
				if (SeesFace(Me(), TEXT("the player"), People, Face))
				{
					Faces.Add(Face);
				}
				if (SeesFace(Partner, TEXT("the partner"), People, Face))
				{
					Faces.Add(Face);
				}
			}
			else if (Shot >= 2 && SeesFace(Boss, TEXT("Knuckles"), People, Face))
			{
				Faces.Add(Face);
			}
			Picture(FString::Printf(TEXT("%d"), Shot + 1), Faces);
		}
		return EResult::Going;
	}

	if (Part == 2)
	{
		if (T() < 1.5 || !Me())
		{
			return EResult::Going;
		}
		JudgeLight();
		if (FString Wrong; !StandsWell(*World(), *Player(), Wrong))
		{
			Add(TalkFaults, TEXT("after the scene ") + Wrong);
		}
		const AActor* Boss = Work ? Work->FindGiver(TEXT("bk_grapevine")) : nullptr;
		if (!Boss)
		{
			Add(TalkFaults, TEXT("Knuckles is not there when the game begins"));
		}
		else
		{
			const double Off = FMath::Abs(FMath::FindDeltaAngleDegrees(Player()->GetControlRotation().Yaw, (Boss->GetActorLocation() - Me()->GetActorLocation()).Rotation().Yaw));
			if (Off > 30.0)
			{
				Add(TalkFaults, FString::Printf(TEXT("the game begins looking %.0f degrees past Knuckles"), Off));
			}
		}
		if (const IBCPlayerInterface* Controls = Cast<IBCPlayerInterface>(Player()); Controls && Controls->IsInputBlocked())
		{
			Add(TalkFaults, TEXT("the keys do nothing after the scene"));
		}
		if (Count < 100)
		{
			// The picture first, the new world a second later.
			Picture(TEXT("4_play"), {});
			Count = 100;
			Measured[1] = T();
			return EResult::Going;
		}
		if (T() > Measured[1] + 1.0)
		{
			OldWorld = World();
			// The clock of the dark was still that of the first game: 41.8 s, and it was six.
			Measured[0] = 0.0;
			Next();
			Online->StartGame(FString(), EBCJoinAccess::Solo);
		}
		return EResult::Going;
	}

	// The second time it is skipped as soon as it is there.
	if (Part == 4 && T() > 0.4)
	{
		Key(EKeys::SpaceBar, true);
		Next();
	}
	else if (Part == 5)
	{
		double Took = T();
		if (IsWritten(*Screen, TEXT("title "), TEXT("GRAPEVINE")))
		{
			TitleFrom = TitleFrom < 0.0 ? Took : TitleFrom;
			TitleTo = Took;
		}
		if (!InScene())
		{
			AllUp();
			SkipTook = SkipTook < 0.0 ? Took : SkipTook;
			if (FApp::CanEverRender() && Took < SkipTook + 6.0 && (TitleFrom < 0.0 || TitleTo - TitleFrom < 3.0))
			{
				// Whoever skips reads the name of the town as well.
				return EResult::Going;
			}
			if (FApp::CanEverRender() && (TitleFrom < 0.0 || TitleTo - TitleFrom < 3.0))
			{
				Add(TalkFaults, FString::Printf(TEXT("after skipping the title stands for %.1f s"), TitleFrom < 0.0 ? 0.0 : TitleTo - TitleFrom));
			}
			Took = SkipTook;
			if (Took > 3.0)
			{
				Add(TalkFaults, FString::Printf(TEXT("skipping takes %.1f s"), Took));
			}
			Note = TalkFaults.IsEmpty() ? FString::Printf(TEXT("dark for %.1f s at most, the title, both faces, three lines, Knuckles nods, and the game begins with a look at Knuckles. The second time skipped with Space after %.1f s"), Measured[2], Took) : TalkFaults;
			return TalkFaults.IsEmpty() ? EResult::Yes : EResult::No;
		}
		if (Took > 1.6)
		{
			// Held first, then tapped.
			Key(EKeys::SpaceBar, FMath::Fmod(Took, 1.0) < 0.5);
		}
		if (Took > 12.0)
		{
			Add(TalkFaults, TEXT("Space does not skip the scene"));
			Note = TalkFaults;
			return EResult::No;
		}
	}
	return EResult::Going;
}

// ---------------------------------------------------------------- the second job

bool FBCNextCheck::ShootThem(ABCMissionRun& Run, const TArray<FName>& Keys)
{
	const double Now = FPlatformTime::Seconds();
	IBCCombatantInterface* Arms = IBCCombatantInterface::Get(Me());
	AActor* Target = nullptr;
	for (const FName Name : Keys)
	{
		const FBCMissionSlot* Slot = Run.FindSlot(Name);
		if (!Target && Slot && !Run.IsSlotBeaten(*Slot))
		{
			Target = Run.FindActor(Name);
			if (!Target)
			{
				// Still coming.
				return false;
			}
		}
	}
	if (!Target || !Arms)
	{
		Key(EKeys::LeftMouseButton, false);
		Key(EKeys::RightMouseButton, false);
		Key(EKeys::R, false);
		return true;
	}
	if (Target != Thing.Get() || Now - JobMoved > 6.0)
	{
		// To where nobody else stands in the line of fire.
		Thing = Target;
		JobMoved = Now;
		Key(EKeys::LeftMouseButton, false);
		const FVector There = Target->GetActorLocation();
		TArray<const AActor*> Others;
		for (const FName Name : { FName(TEXT("finn")), FName(TEXT("teddy")), FName(TEXT("crisp")) })
		{
			Others.Add(Run.FindActor(Name));
		}
		FCollisionQueryParams Query(SCENE_QUERY_STAT(BCLineOfFire), false, Me());
		Query.AddIgnoredActor(Target);
		for (int32 Turn = 0; Turn < 16; ++Turn)
		{
			FVector Spot = There + FRotator(0.0, Turn * 22.5, 0.0).Vector() * 600.0 - FVector(0.0, 0.0, 90.0);
			const FVector Eye = Spot + FVector(0.0, 0.0, 150.0);
			const FVector Beyond = There + (There - Eye).GetSafeNormal() * 800.0;
			const bool bOthers = Others.ContainsByPredicate([&Eye, &Beyond](const AActor* One) { return One && FMath::PointDistToSegment(One->GetActorLocation(), Eye, Beyond) < 150.0; });
			FHitResult Hit;
			if (!bOthers && BCMissionWorld::HasFloor(World(), Spot) && FMath::Abs(Spot.Z - There.Z + 90.0) < 100.0 && !World()->LineTraceSingleByChannel(Hit, Eye, There, ECC_Visibility, Query))
			{
				Put(Spot, There);
				break;
			}
		}
		return false;
	}
	LookAt(Target->GetActorLocation() + FVector(0.0, 0.0, 20.0));
	Key(EKeys::RightMouseButton, true);
	if (Arms->GetClip() == 0)
	{
		Key(EKeys::LeftMouseButton, false);
		Key(EKeys::R, FMath::Fmod(Now, 1.0) < 0.3);
	}
	else if (Now - JobMoved > 1.0)
	{
		Key(EKeys::R, false);
		Key(EKeys::LeftMouseButton, FMath::Fmod(Now, 0.5) < 0.12);
	}
	return false;
}

// Parts: 0 before it, 1 to Opal Reeves, 2 E, 3 the job, 4 the pay. Count: 0 with the keys, 1 by somebody who shoots first.
FBCNextCheck::EResult FBCNextCheck::JobTwo()
{
	using namespace BCLastCheck;
	const double Now = FPlatformTime::Seconds();
	UBCMissionsComponent* Work = UBCMissionsComponent::Get(World());
	UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Player());
	IBCCombatantInterface* Arms = IBCCombatantInterface::Get(Me());
	IBCLawInterface* Law = IBCLawInterface::Get(World());
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World());
	const ABCPlayerState* Mine = Player()->GetPlayerState<ABCPlayerState>();
	if (!Work || !Screen || !Arms || !Mine)
	{
		return EResult::Going;
	}
	ABCMissionRun* Run = Work->FindRunOf(Mine);
	const bool bShooter = Count == 1;
	const FString Way = bShooter ? TEXT("shoots first: ") : TEXT("with the keys: ");
	const FString Tag = bShooter ? TEXT("b") : TEXT("a");

	if (Part == 0)
	{
		// It opens after the bank job, which has a test of its own.
		Work->SetFlag(TEXT("town_open"), TEXT("true"));
		// One does not know how well a check shoots: its body bears more. How hard the fight is, it says at the end.
		Arms->SetDamageTakenScale(Safe, 0.25f);
		Arms->RestoreHealth(Arms->GetMaxHealth());
		Arms->GiveWeapon(TEXT("colt45"), 120, true);
		Arms->SetHolstered(true);
		if (Law)
		{
			Law->ClearHeat(Mine);
			// Here one wants to know whether they come.
			Law->SetSuppressed(Safe, false, Mine);
		}
		Before = Mine->Money;
		JobStage = INDEX_NONE;
		JobTries = 0;
		JobMoved = 0.0;
		bJobPassed = false;
		Thing = nullptr;
		Next();
		if (bShooter)
		{
			GEngine->Exec(World(), *(TEXT("BC.Mission.Start ") + SecondJob.ToString()));
			Part = 3;
		}
		return EResult::Going;
	}
	if (Part == 1)
	{
		const FBCMissionOffer* Offer = Work->GetOffers().FindByPredicate([](const FBCMissionOffer& One) { return One.Id == SecondJob; });
		APawn* Giver = Offer ? Cast<APawn>(Offer->Giver.Get()) : nullptr;
		Note = !Offer ? FString(TEXT("the second job is not offered")) : !Giver ? FString(TEXT("Opal Reeves is not there")) : TEXT("Opal Reeves has it, but not now: ") + Offer->Refusal;
		if (Offer && !Giver && Now - JobMoved > 8.0)
		{
			JobMoved = Now;
			Put(FVector(Offer->Position) + FVector(300.0, 300.0, 0.0), FVector(Offer->Position));
		}
		if (Giver && Offer->Refusal.IsEmpty() && Giver->GetVelocity().Size2D() < 10.0 && T() > 2.0)
		{
			Clerk = Giver;
			Put(Giver->GetActorLocation() + Giver->GetActorForwardVector() * 150.0 - FVector(0.0, 0.0, 90.0), Giver->GetActorLocation());
			Next();
			return EResult::Going;
		}
		return T() > 45.0 ? EResult::No : EResult::Going;
	}
	if (Part == 2)
	{
		if (Clerk.IsValid())
		{
			LookAt(Clerk->GetActorLocation() + FVector(0.0, 0.0, 30.0));
		}
		Note = TEXT("E at Opal Reeves does not begin the job");
		if (T() > 1.0 && JobTries == 0)
		{
			JobTries = 1;
			Picture(TEXT("a1_opal"), {});
		}
		if (T() > 1.4)
		{
			Key(EKeys::E, FMath::Fmod(T() - 1.4, 3.0) < 0.15);
		}
		if (Run && Run->MissionId == SecondJob)
		{
			AllUp();
			Next();
			return EResult::Going;
		}
		return T() > 11.0 ? EResult::No : EResult::Going;
	}
	if (Part == 4)
	{
		if (T() < 4.0)
		{
			return EResult::Going;
		}
		const double Paid = (Mine->Money - Before) / 100.0;
		Screen->ClosePage(EBCUIPage::None);
		Arms->SetDamageTakenScale(Safe, 1.f);
		if (!(bJobPassed || Work->IsMissionDone(SecondJob)) || Paid < 99.5)
		{
			Note = Way + FString::Printf(TEXT("the job is %s, and it pays $%.2f"), bJobPassed ? TEXT("done") : TEXT("over without being done"), Paid);
			return EResult::No;
		}
		if (!bShooter)
		{
			Measured[2] = Paid;
			Sweep();
			Count = 1;
			Part = 0;
			PartSince = Now;
			return EResult::Going;
		}
		Arms->SetHolstered(true);
		Note = FString::Printf(TEXT("from Opal Reeves to the pay with the keys, $%.2f, %.1f stars at most; and by somebody who shoots first, $%.2f, %.1f stars at most. The three fake deputies would have cost %.0f of 100 health"),
			Measured[2], Measured[0], Paid, Measured[1], Measured[3]);
		return EResult::Yes;
	}

	// The job itself
	bJobPassed |= Run && Run->Phase == EBCRunPhase::Passed;
	if (Law)
	{
		Measured[Count] = FMath::Max(Measured[Count], static_cast<double>(Law->GetHeat(Mine)));
	}
	if (const float Lost = Arms->GetMaxHealth() - Arms->GetHealth(); Lost > 0.4f * Arms->GetMaxHealth())
	{
		// The job is on trial, not the aim of the check.
		Measured[3] += Lost / 0.25;
		Arms->RestoreHealth(Arms->GetMaxHealth());
	}
	if (!Run || Run->MissionId != SecondJob || Run->Phase == EBCRunPhase::Passed || Run->Phase == EBCRunPhase::Over)
	{
		if (JobStage == INDEX_NONE && T() < 5.0)
		{
			return EResult::Going;
		}
		AllUp();
		Measured[3] += FMath::Max(0.f, Arms->GetMaxHealth() - Arms->GetHealth()) / 0.25;
		Picture(Tag + TEXT("5_done"), {});
		Next();
		return EResult::Going;
	}
	if (Run->Phase == EBCRunPhase::Failed)
	{
		Note = Way + TEXT("the job fails: ") + Run->Result.Text + TEXT(" It was at: ") + ABCMissionRun::NoStars(Run->GetObjectiveText());
		Arms->SetDamageTakenScale(Safe, 1.f);
		return EResult::No;
	}
	const FBCStageDef* Def = Run->GetStage();
	if (!Def || Run->Phase != EBCRunPhase::Playing)
	{
		return EResult::Going;
	}
	if (Run->StageIndex != JobStage)
	{
		AllUp();
		JobStage = Run->StageIndex;
		JobSince = Now;
		JobTries = 0;
		JobMoved = 0.0;
		Thing = nullptr;
	}
	const double S = Now - JobSince;
	Note = Way + TEXT("it stops at \"") + ABCMissionRun::NoStars(Run->GetObjectiveText()) + TEXT("\"");
	if (S > 75.0)
	{
		Arms->SetDamageTakenScale(Safe, 1.f);
		return EResult::No;
	}
	if (Def->Type == EBCStageType::Dialogue)
	{
		const AActor* With = Run->FindActor(Def->With);
		const FVector There = With ? With->GetActorLocation() : Run->Markers.Num() > 0 ? FVector(Run->Markers[0].Position) : Me()->GetActorLocation();
		const bool bBeside = FVector::Dist(There, Me()->GetActorLocation()) < 380.0;
		if (S > 1.5 && !bBeside && Now - JobMoved > 6.0)
		{
			JobMoved = Now;
			Put(There + (With ? With->GetActorForwardVector() : FVector::ForwardVector) * 160.0 - FVector(0.0, 0.0, 90.0), There);
		}
		LookAt(There + FVector(0.0, 0.0, 30.0));
		if (JobTries == 0 && JobStage > 0 && bBeside && Now - JobMoved > 1.0)
		{
			JobTries = 1;
			Picture(Tag + TEXT("4_back"), {});
		}
		if (bShooter && S > 1.0)
		{
			Key(EKeys::SpaceBar, FMath::Fmod(S, 1.2) < 0.15);
		}
	}
	else if (Def->Type == EBCStageType::Goto)
	{
		if (S > 2.0 && Now - JobMoved > 8.0)
		{
			JobMoved = Now;
			const FBCPlace* Bank = Things ? Things->FindPlace(TEXT("grapevine_bank")) : nullptr;
			const FVector Out = Bank ? (Bank->GetDoorLocation() - Bank->Transform.GetLocation()).GetSafeNormal2D() : FVector::ForwardVector;
			Put(Run->Goal + Out * 800.0 + FVector::CrossProduct(FVector::UpVector, Out) * 500.0, Run->Goal);
		}
	}
	else if (Def->Type == EBCStageType::Photograph)
	{
		if (Run->UseDone == 1)
		{
			Key(EKeys::E, false);
			Key(EKeys::SpaceBar, bShooter && FMath::Fmod(S, 1.2) < 0.15);
			return EResult::Going;
		}
		if (bShooter && !ShootThem(*Run, { FName(TEXT("rent_a")), FName(TEXT("rent_b")), FName(TEXT("rent_c")) }))
		{
			// Before the job asks for it. The picture can be taken all the same.
			return EResult::Going;
		}
		LookAt(Run->Goal + FVector(0.0, 0.0, 110.0));
		if (!HasButton(Player(), TEXT("Take picture")))
		{
			Note += TEXT(": there is no button \"Take picture\"");
		}
		else if (JobTries == 0)
		{
			JobTries = 1;
			JobMoved = Now;
			Picture(Tag + TEXT("2_button"), {});
		}
		else if (Now - JobMoved > 0.6)
		{
			Key(EKeys::E, FMath::Fmod(Now - JobMoved - 0.6, 2.0) < 0.15);
		}
	}
	else if (Def->Type == EBCStageType::Eliminate)
	{
		if (JobTries == 0 && S > 0.8)
		{
			JobTries = 1;
			Picture(Tag + TEXT("3_marks"), {});
		}
		if (S > 1.4)
		{
			ShootThem(*Run, Def->Keys);
		}
	}
	return EResult::Going;
}

// ---------------------------------------------------------------- a robbery with customers

// Parts: 0 and 1 to the counter, 2 the customers come, 3 the gun, 4 what is left.
FBCNextCheck::EResult FBCNextCheck::Fear()
{
	using namespace BCLastCheck;
	const FName Store(TEXT("grapevine_store"));
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World());
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(World());
	IBCAIService* People = IBCAIService::Get(World());
	IBCCombatantInterface* Arms = IBCCombatantInterface::Get(Me());
	const FBCPlace* Place = Things ? Things->FindPlace(Store) : nullptr;
	if (!Place || !Economy || !People || !Arms)
	{
		return EResult::Going;
	}
	if (Part < 2)
	{
		// To the counter as in the step rob, but with the gun in the coat.
		const EResult Began = Rob();
		Arms->SetHolstered(true);
		Asked.Reset();
		return Began;
	}
	if (Part == 2)
	{
		if (!Clerk.IsValid())
		{
			Note = TEXT("the clerk is gone");
			return EResult::No;
		}
		if (Asked.IsEmpty() && T() > 0.3)
		{
			const FVector There = Clerk->GetActorLocation() - FVector(0.0, 0.0, 90.0);
			const FVector Ahead = Clerk->GetActorForwardVector();
			const FVector Side = Clerk->GetActorRightVector();
			Asked.Add(Clerk);
			const TCHAR* const Looks[] = { TEXT("woman_town"), TEXT("man_town"), TEXT("worker") };
			const FVector Spots[] = { There + Ahead * 280.0 + Side * 190.0, There + Ahead * 280.0 - Side * 190.0, There + Ahead * 420.0 + Side * 60.0 };
			for (int32 Index = 0; Index < 3; ++Index)
			{
				FVector Spot = Spots[Index];
				if (!BCMissionWorld::HasFloor(World(), Spot))
				{
					continue;
				}
				Spot = BCMissionWorld::FreeSpot(World(), Spot, nullptr);
				if (!Place->Contains(Spot + FVector(0.0, 0.0, 90.0), 0.f))
				{
					continue;
				}
				FBCAISpawn One;
				One.Transform = FTransform((-Ahead).Rotation(), Spot + FVector(0.0, 0.0, 95.0));
				One.Look = Looks[Index];
				One.Seed = 8200 + Index;
				One.Bravery = 0.2f;
				One.bPersistent = false;
				if (APawn* Customer = People->SpawnNPC(One))
				{
					Asked.Add(Customer);
				}
			}
		}
		if (T() > 3.0)
		{
			if (Asked.Num() < 3)
			{
				Note = TEXT("there is no room for two customers in the store");
				return EResult::No;
			}
			FearAt.Init(-1.0, Asked.Num());
			FearLines.Reset();
			for (const TWeakObjectPtr<APawn>& One : Asked)
			{
				const IBCAIPerson* Person = Cast<IBCAIPerson>(One.Get());
				FearLines.Add(Person ? Person->GetLastLine() : FString());
			}
			TalkFaults.Reset();
			TalkSince = 0.0;
			TalkTimes = 0;
			Count = 0;
			Next();
		}
		return EResult::Going;
	}
	const FBCRobberyView* Job = Economy->GetRobberies().FindByPredicate([Store](const FBCRobberyView& View) { return View.Place == Store; });
	if (Part == 3)
	{
		if (Clerk.IsValid())
		{
			LookAt(Clerk->GetActorLocation() + FVector(0.0, 0.0, 25.0));
		}
		Key(EKeys::RightMouseButton, T() > 0.3);
		int32 Afraid = 0;
		for (int32 Index = 0; Index < Asked.Num(); ++Index)
		{
			const IBCAIPerson* Person = Cast<IBCAIPerson>(Asked[Index].Get());
			if (!Person)
			{
				continue;
			}
			const EBCAIBehavior Does = Person->GetBehavior();
			if (FearAt[Index] < 0.0 && (Does == EBCAIBehavior::Surrender || Does == EBCAIBehavior::Cower))
			{
				FearAt[Index] = T();
			}
			Afraid += FearAt[Index] >= 0.0 ? 1 : 0;
			if (Person->GetLastLine() != FearLines[Index])
			{
				FearLines[Index] = Person->GetLastLine();
				if (!Person->GetLastVoice().IsNone())
				{
					const FBCVoiceLine* Voice = BCVoiceLines::FindKind(FearLines[Index], Person->GetLastVoice());
					// Six tenths of a second into the last word of another is still one after the other.
					if (T() < TalkSince - 0.6)
					{
						Add(TalkFaults, FString::Printf(TEXT("two speak at once: \"%s\""), *FearLines[Index]));
					}
					TalkSince = FMath::Max(TalkSince, T() + (Voice ? Voice->Seconds : 1.5f));
					++TalkTimes;
				}
			}
		}
		if (Afraid > Count && Count < 2)
		{
			// One after the other: a picture of the first, and one of the next.
			++Count;
			Picture(FString::FromInt(Count), {});
		}
		if (Job && Job->Taken > 0 && Job->DrawersLeft == 0)
		{
			Measured[0] = T();
			Next();
		}
		else if (T() > 45.0)
		{
			Note = Job ? FString::Printf(TEXT("the drawer is not empty after 45 s: $%.2f taken, %d drawers left"), Job->Taken / 100.0, static_cast<int32>(Job->DrawersLeft)) : FString(TEXT("the gun does not begin a robbery"));
			Arms->SetHolstered(true);
			return EResult::No;
		}
		return EResult::Going;
	}
	if (T() < 0.8)
	{
		return EResult::Going;
	}
	Picture(TEXT("3_end"), {});
	AllUp();
	Arms->SetHolstered(true);
	TArray<double> Sorted;
	int32 Calm = 0;
	for (int32 Index = 0; Index < Asked.Num(); ++Index)
	{
		const APawn* One = Asked[Index].Get();
		const IBCAIPerson* Person = Cast<IBCAIPerson>(One);
		if (FearAt[Index] >= 0.0)
		{
			Sorted.Add(FearAt[Index]);
		}
		if (!Person || !Person->IsAliveAndUp())
		{
			continue;
		}
		const EBCAIBehavior Does = Person->GetBehavior();
		Calm += Index > 0 && FearAt[Index] < 0.0 && (Does == EBCAIBehavior::Idle || Does == EBCAIBehavior::Stroll || Does == EBCAIBehavior::Work || Does == EBCAIBehavior::Talk) ? 1 : 0;
		// A small ball at the hips: it touches the counter or a shelf only when the body is in it.
		FCollisionQueryParams Query(SCENE_QUERY_STAT(BCInFurniture), false, One);
		if (World()->OverlapAnyTestByObjectType(One->GetActorLocation() - FVector(0.0, 0.0, 10.0), FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeSphere(12.f), Query))
		{
			Add(TalkFaults, FString::Printf(TEXT("%s stands in the furniture"), Index == 0 ? TEXT("the clerk") : TEXT("a customer")));
		}
	}
	Sorted.Sort();
	double Nearest = 100.0;
	for (int32 Index = 1; Index < Sorted.Num(); ++Index)
	{
		Nearest = FMath::Min(Nearest, Sorted[Index] - Sorted[Index - 1]);
	}
	if (Nearest < 0.1)
	{
		Add(TalkFaults, FString::Printf(TEXT("two raise their hands within %.2f s"), Nearest));
	}
	if (Calm > 0)
	{
		Add(TalkFaults, FString::Printf(TEXT("%d go on shopping"), Calm));
	}
	Note = TalkFaults.IsEmpty() ? FString::Printf(TEXT("%d people take fright one after the other, at least %.1f s apart, %d voices and never two at once, nobody in the furniture, and the drawers are empty after %.0f s"), Sorted.Num(), Sorted.Num() > 1 ? Nearest : 0.0, TalkTimes, Measured[0]) : TalkFaults;
	return TalkFaults.IsEmpty() ? EResult::Yes : EResult::No;
}

#endif

#include "BCStoryTest.h"

#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCLog.h"
#include "BCMissionProp.h"
#include "BCMissionRun.h"
#include "BCMissionWorld.h"
#include "BCMissionsComponent.h"
#include "BCTestMap.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCMinigamesInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

namespace
{
	const FName TestReason = TEXT("story_test");
	/** From the hips to the soles, and a little air. */
	constexpr double Hips = 96.0;

	FString StatePath() { return FPaths::ProjectSavedDir() / TEXT("StoryTest.state"); }
}

FBCStoryPlayer::FBCStoryPlayer(UWorld* InWorld, const FString& InWhat, bool bInResume)
	: World(InWorld)
	, What(InWhat.IsEmpty() ? FString(TEXT("story")) : InWhat)
	, bResume(bInResume)
{
	bStory = What == TEXT("story") || What.StartsWith(TEXT("st_"));
	bStreams = InWorld && InWorld->GetWorldPartition() != nullptr;
	RealBegan = FPlatformTime::Seconds();
	RealSeen = RealBegan;
	Next = InWorld ? InWorld->GetTimeSeconds() + 4.0 : 0.0;
	float Minutes = 90.f;
	FParse::Value(FCommandLine::Get(), TEXT("BCStoryMinutes="), Minutes);
	RealLimit = FMath::Max(1.f, Minutes) * 60.0;
	FParse::Value(FCommandLine::Get(), TEXT("BCStoryAnswer="), Answer);
	Path = FPaths::ProjectSavedDir() / TEXT("StoryTest.txt");
	if (bResume)
	{
		FFileHelper::LoadFileToString(Text, *Path);
	}
}

FBCStoryPlayer::~FBCStoryPlayer() = default;

// ---------------------------------------------------------------- lines

void FBCStoryPlayer::Say(const FString& Line)
{
	UE_LOG(LogBC, Display, TEXT("STORY %s"), *Line);
	Text += Line + LINE_TERMINATOR;
	// Written at once: a crash must not take the lines with it.
	FFileHelper::SaveStringToFile(Text, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

FString FBCStoryPlayer::NameOf(const FBCStageDef& Of) const
{
	const ABCMissionRun* Run = RunNow.Get();
	FString Words = Of.Type == EBCStageType::Choice ? Of.Prompt : (Of.Type == EBCStageType::Cutscene ? Of.Title : (Run ? Run->GetObjectiveText() : Of.Objective));
	if (Words.Len() > 70)
	{
		Words = Words.Left(67) + TEXT("...");
	}
	return FString::Printf(TEXT("%s %02d %s"), Def ? *Def->Id.ToString() : TEXT("-"), Stage, *FBCStageDef::TypeName(Of.Type).ToString()) + (Words.IsEmpty() ? FString() : TEXT(": ") + Words);
}

void FBCStoryPlayer::CloseLine()
{
	if (Stage == INDEX_NONE)
	{
		return;
	}
	const FBCStageDef* Was = Def && Def->Stages.IsValidIndex(Stage) ? &Def->Stages[Stage] : nullptr;
	if (Was && Was->Type == EBCStageType::Switch && !bHelped)
	{
		const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Me());
		if (Body && Body->GetCastId() != Was->To)
		{
			bHelped = true;
			Doubt = FString::Printf(TEXT("the player is still %s"), *Body->GetCastId().ToString());
		}
	}
	KeyUp();
	if (const ABCMissionRun* Run = RunNow.Get(); Run && Run->LostParts > LostSeen && !bHelped && !bElsewhere)
	{
		// The time ran out or somebody noticed, and the story went on another way. That is not done.
		bHelped = true;
		Doubt = TEXT("lost, and the story goes on without it. ") + Doubt;
	}
	const float Took = static_cast<float>((World.IsValid() ? World->GetTimeSeconds() : 0.0) - StageSince);
	if (bHelped || bAided)
	{
		HelpedAt.Add(FString::Printf(TEXT("%02d %s"), Stage, bHelped ? (Doubt.IsEmpty() ? TEXT("no reason known") : *Doubt) : *Remark));
	}
	if (bElsewhere)
	{
		++Elsewhere;
		Say(FString::Printf(TEXT("PLACE %s  [not on this map]"), *Name));
	}
	else if (bHelped)
	{
		++Faults;
		++MissionFaults;
		Say(FString::Printf(TEXT("NO    %s  [%s]"), *Name, Doubt.IsEmpty() ? TEXT("no reason known") : *Doubt));
	}
	else if (bAided)
	{
		++Aided;
		Say(FString::Printf(TEXT("HELP  %s  [%s]"), *Name, *Remark));
	}
	else
	{
		++Good;
		Say(FString::Printf(TEXT("yes   %s  (%.0f s)%s"), *Name, Took, Remark.IsEmpty() ? TEXT("") : *(TEXT("  but: ") + Remark)));
	}
	++Stages;
	Stage = INDEX_NONE;
}

void FBCStoryPlayer::Save(FName Now) const
{
	// First line: the mission being played, so that a crash can be put down to it. Second: those that crashed. The rest is the game so far.
	const UBCMissionsComponent* Owner = Missions();
	FString Names;
	for (const FName Id : Crashed)
	{
		Names += Id.ToString() + TEXT(",");
	}
	const ABCGameState* State = World.IsValid() ? World->GetGameState<ABCGameState>() : nullptr;
	const FString All = (Now.IsNone() ? FString(TEXT("-")) : Now.ToString()) + TEXT("\n") + Names + TEXT("\n") + FString::FromInt(State ? State->Day : 0) + TEXT("\n") + (Owner ? Owner->ExportSave() : FString());
	FFileHelper::SaveStringToFile(All, *StatePath(), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

// ---------------------------------------------------------------- hands and feet

UBCMissionsComponent* FBCStoryPlayer::Missions() const
{
	return World.IsValid() ? UBCMissionsComponent::Get(World.Get()) : nullptr;
}

APlayerState* FBCStoryPlayer::Player() const
{
	const AGameStateBase* State = World.IsValid() ? World->GetGameState() : nullptr;
	if (State)
	{
		for (APlayerState* Item : State->PlayerArray)
		{
			if (Item && !Item->IsInactive() && BCMissionWorld::PersonOf(Item))
			{
				return Item;
			}
		}
	}
	return nullptr;
}

APawn* FBCStoryPlayer::Me() const
{
	return BCMissionWorld::PersonOf(Player());
}

bool FBCStoryPlayer::Every(double Seconds)
{
	const double Now = World->GetTimeSeconds();
	if (Now - Acted < Seconds)
	{
		return false;
	}
	Acted = Now;
	return true;
}

bool FBCStoryPlayer::HasGround(const FVector& Where) const
{
	FVector Point = Where;
	if (BCMissionWorld::HasFloor(World.Get(), Point))
	{
		return true;
	}
	Point = Where;
	float Yaw = 0.f;
	return BCMissionWorld::Ground(World.Get(), Point, EBCPlaceSlot::Open, Yaw, false);
}

bool FBCStoryPlayer::Put(const FVector& Ground, const FVector& Look)
{
	APawn* Person = Me();
	IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person);
	if (!Body)
	{
		return false;
	}
	if (IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(BCMissionWorld::VehicleOf(Person)))
	{
		Car->TryExit(Person, true);
	}
	FVector Feet = Ground;
	const bool bFloor = BCMissionWorld::HasFloor(World.Get(), Feet);
	if (bFloor)
	{
		Feet = BCMissionWorld::FreeSpot(World.Get(), Feet, Person);
	}
	else if (!bStreams)
	{
		// Nothing to stand on: better where they are than for ever down.
		return false;
	}
	const FVector Toward = (Look - Feet).GetSafeNormal2D();
	Body->TeleportCharacter(Feet + FVector(0.0, 0.0, Hips), Toward.IsNearlyZero() ? Person->GetActorRotation() : Toward.Rotation());
	return bFloor;
}

bool FBCStoryPlayer::PutActor(AActor* Actor, const FVector& Ground) const
{
	FVector Feet = Ground;
	if (!Actor || !BCMissionWorld::HasFloor(World.Get(), Feet))
	{
		return false;
	}
	Feet = BCMissionWorld::FreeSpot(World.Get(), Feet, Actor) + FVector(0.0, 0.0, Hips);
	if (IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Actor))
	{
		if (IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(BCMissionWorld::VehicleOf(Actor)))
		{
			Car->TryExit(Cast<APawn>(Actor), true);
		}
		Body->TeleportCharacter(Feet, Actor->GetActorRotation());
	}
	else
	{
		if (IBCAIPerson* Mind = BCMissionWorld::VehicleOf(Actor) ? Cast<IBCAIPerson>(Actor) : nullptr)
		{
			Mind->SetVehicle(nullptr, INDEX_NONE);
		}
		Actor->TeleportTo(Feet, Actor->GetActorRotation(), false, true);
	}
	return true;
}

bool FBCStoryPlayer::Sit(APawn* Wanted, const FVector& Near)
{
	APawn* Person = Me();
	APawn* Ride = BCMissionWorld::VehicleOf(Person);
	if (!Person || (Ride && (!Wanted || Ride == Wanted) && BCMissionWorld::IsDriving(Person)))
	{
		return Person != nullptr;
	}
	const double Now = World->GetTimeSeconds();
	if (Now < SeatNext)
	{
		return false;
	}
	APawn* Car = Wanted;
	UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(World.Get());
	if (!Car && Vehicles)
	{
		Car = Vehicles->FindVehicle(Near, 3000.f);
		const IBCVehicleInterface* Found = Cast<IBCVehicleInterface>(Car);
		if (!Found || Found->GetOccupant(0) || BCMissionWorld::IsWrecked(Car))
		{
			FVector Where = Near;
			float Yaw = 0.f;
			BCMissionWorld::Ground(World.Get(), Where, EBCPlaceSlot::Road, Yaw, true);
			FBCVehicleSpawn Spawn;
			Spawn.Model = TEXT("ford_v8_sedan");
			Spawn.Transform = FTransform(FRotator(0.0, Yaw, 0.0), Where + FVector(0.0, 0.0, 30.0));
			Spawn.bPersistent = false;
			Car = Vehicles->SpawnVehicle(Spawn);
		}
	}
	IBCVehicleInterface* Motor = Cast<IBCVehicleInterface>(Car);
	if (!Motor)
	{
		Doubt = TEXT("there is no car to be had");
		SeatNext = Now + 3.0;
		return false;
	}
	if (SeatPart == 0)
	{
		// Seats are taken from beside the car.
		const FVector Door = Motor->GetDoorTransform(0).GetLocation();
		Put(Door + (Door - Car->GetActorLocation()).GetSafeNormal2D() * 60.0, Car->GetActorLocation());
		SeatPart = 1;
		SeatNext = Now + 0.9;
		return false;
	}
	if (APawn* Other = Motor->GetOccupant(0); Other && Other != Person)
	{
		Doubt = FString::Printf(TEXT("%s sits at the wheel"), *Other->GetName());
	}
	else if (!Motor->TryEnter(Person, 0))
	{
		Doubt = TEXT("the car lets nobody in");
	}
	SeatPart = 0;
	SeatNext = Now + 6.0;
	return false;
}

void FBCStoryPlayer::MoveCar(const FVector& Where) const
{
	APawn* Car = BCMissionWorld::VehicleOf(Me());
	if (!Car)
	{
		return;
	}
	FVector Point = Where;
	BCMissionWorld::HasFloor(World.Get(), Point);
	Car->SetActorLocation(Point + FVector(0.0, 0.0, 60.0), false, nullptr, ETeleportType::ResetPhysics);
}

void FBCStoryPlayer::DriveTo(const FVector& Where)
{
	FVector Point = Where;
	if (BCMissionWorld::HasFloor(World.Get(), Point))
	{
		if (Every(3.0))
		{
			MoveCar(Where);
		}
		return;
	}
	// The road is still loading, and it loads around whoever is there. This time is not on the account of the task.
	if (Every(0.4))
	{
		MoveCar(Where);
	}
	if (FPlatformTime::Seconds() - RealStage < 60.0)
	{
		StageSince = World->GetTimeSeconds() - 1.0;
	}
	Doubt = TEXT("the road at the goal does not load");
}

void FBCStoryPlayer::Help(const FString& Why, bool bFault)
{
	if (bFault)
	{
		bHelped = true;
		Doubt = Why;
	}
	else
	{
		bAided = true;
		Remark = Why;
	}
}

void FBCStoryPlayer::KeyUp()
{
	const APlayerState* State = Player();
	APlayerController* Controller = State ? State->GetPlayerController() : nullptr;
	if (bKeyDown && Controller)
	{
		Controller->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::E, IE_Released, 0.f));
	}
	bKeyDown = false;
	KeyPart = 0;
}

bool FBCStoryPlayer::TickKey(const AActor& Thing)
{
	const double Now = World->GetTimeSeconds();
	const APlayerState* State = Player();
	APlayerController* Controller = State ? State->GetPlayerController() : nullptr;
	const IBCPromptInterface* Prompt = BCInteract::Find<IBCPromptInterface>(Controller);
	if (!Controller || !Prompt)
	{
		Doubt = TEXT("this player has no key E");
		return false;
	}
	LookAt(Thing.GetActorLocation() + FVector(0.0, 0.0, Cast<APawn>(&Thing) ? 35.0 : Thing.IsA<ABCMissionProp>() ? 50.0 : 60.0));
	const FBCPromptView& View = Prompt->GetPrompt();
	if (KeyPart == 0)
	{
		if (View.Target.Actor == &Thing && View.Options.Num() > 0)
		{
			KeyHold = View.Options[0].Hold;
			Controller->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::E, IE_Pressed, 1.f));
			bKeyDown = true;
			KeyPart = 1;
			KeySince = Now;
			return true;
		}
		Doubt = View.Options.Num() > 0 ? FString::Printf(TEXT("E means something else here: %s"), *View.Options[0].Label.ToString()) : FString(TEXT("no prompt for E here"));
		return Now - KeySince < 1.5;
	}
	if (KeyPart == 1)
	{
		// One press is enough. What takes time goes on by itself.
		if (bKeyDown && Now - KeySince > 0.1)
		{
			const double Pressed = KeySince;
			KeyUp();
			KeyPart = 1;
			KeySince = Pressed;
		}
		if (Now - KeySince > (KeyHold > 0.f ? KeyHold + 0.7 : 0.1))
		{
			KeyUp();
			KeyPart = 2;
			KeySince = Now;
		}
		return true;
	}
	Doubt = TEXT("E does nothing here, although the prompt is there");
	return Now - KeySince < 0.8;
}

void FBCStoryPlayer::LookAt(const FVector& Target) const
{
	const APlayerState* State = Player();
	APlayerController* Controller = State ? State->GetPlayerController() : nullptr;
	const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Me());
	if (Controller && Body)
	{
		FVector From;
		FVector Direction;
		Body->GetAimRay(From, Direction);
		Controller->SetControlRotation((Target - From).Rotation());
	}
}

// ---------------------------------------------------------------- the course

bool FBCStoryPlayer::Tick(float DeltaSeconds)
{
	if (Part == EPart::End || !World.IsValid())
	{
		return false;
	}
	const double Real = FPlatformTime::Seconds();
	if (Real - RealBegan > RealLimit)
	{
		// The mission of the moment is saved with the rest and goes on next time.
		Save(NAME_None);
		Finish(FString::Printf(TEXT("the time is up after %.0f minutes. RESUME=1 goes on from here"), RealLimit / 60.0));
		return false;
	}
	APawn* Person = Me();
	if (!Missions() || !Person)
	{
		if (Real - RealSeen > 120.0)
		{
			++Faults;
			Finish(TEXT("NO, there has been no player in the world for two minutes"));
			return false;
		}
		return true;
	}
	RealSeen = Real;
	const APlayerState* Reader = Player();
	if (UBCUIServiceBase* Screen = Reader ? UBCUIServiceBase::Get(Reader->GetPlayerController()) : nullptr)
	{
		// The page of a new job, a result, a character. Alone it stops the clock of the game, and with it every task. Questions do not, and are answered below.
		if (const EBCUIPage Page = Screen->GetPage(); Page != EBCUIPage::None && Page != EBCUIPage::Choice)
		{
			Screen->ClosePage(EBCUIPage::None);
			return true;
		}
	}
	if (World->GetTimeSeconds() < Next)
	{
		return true;
	}
	// Nobody dies, and nobody is arrested, for the sake of a test of the story. The person may be another one now.
	if (Part != EPart::Ready)
	{
		if (IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person))
		{
			Combatant->SetDamageTakenScale(TestReason, 0.f);
			if (!Safe.Contains(TWeakObjectPtr<AActor>(Person)))
			{
				Safe.Add(Person);
			}
		}
	}
	switch (Part)
	{
	case EPart::Ready:
		Begin();
		break;
	case EPart::Pick:
		Pick();
		break;
	case EPart::Start:
		StartMission();
		break;
	case EPart::Play:
		Play(DeltaSeconds);
		break;
	default:
		break;
	}
	return Part != EPart::End;
}

void FBCStoryPlayer::Begin()
{
	UBCMissionsComponent* Owner = Missions();
	Owner->SetEncountersBlocked(TestReason, true);
	if (IBCLawInterface* Law = IBCLawInterface::Get(World.Get()))
	{
		Law->SetSuppressed(TestReason, true, Player());
	}
	float Speed = 2.f;
	FParse::Value(FCommandLine::Get(), TEXT("BCStorySpeed="), Speed);
	World->GetWorldSettings()->SetTimeDilation(FMath::Clamp(Speed, 0.5f, 6.f));

	const FString Map = World->GetOutermost()->GetName();
	FString State;
	TArray<FString> Lines;
	if (bResume && FFileHelper::LoadFileToString(State, *StatePath()))
	{
		for (int32 Index = 0; Index < 3; ++Index)
		{
			FString Head;
			FString Rest;
			if (State.Split(TEXT("\n"), &Head, &Rest))
			{
				Lines.Add(Head.TrimStartAndEnd());
				State = Rest;
			}
		}
	}
	if (Lines.Num() == 3)
	{
		TArray<FString> Names;
		Lines[1].ParseIntoArray(Names, TEXT(","));
		for (const FString& Item : Names)
		{
			Crashed.Add(FName(*Item));
		}
		Owner->ImportSave(State);
		if (ABCGameState* Clock = World->GetGameState<ABCGameState>())
		{
			Clock->SetClock(FCString::Atoi(*Lines[2]), 9.f, true);
		}
		if (Lines[0] != TEXT("-"))
		{
			++Faults;
			Crashed.Add(FName(*Lines[0]));
			Troubled.Add(Lines[0] + TEXT(" (the program ended)"));
			FString LastStep = TEXT("before the first step");
			TArray<FString> Said;
			Text.ParseIntoArrayLines(Said);
			for (int32 Index = Said.Num() - 1; Index >= 0; --Index)
			{
				const int32 Found = Said[Index].Find(Lines[0] + TEXT(" "));
				const FString Step = Found != INDEX_NONE ? Said[Index].Mid(Found + Lines[0].Len() + 1, 2) : FString();
				if (Step.Len() == 2 && Step.IsNumeric())
				{
					LastStep = TEXT("after step ") + Step;
					break;
				}
			}
			Say(FString::Printf(TEXT("NO    %s  [the program ended while this was being played. It counts as done, and the story goes on]"), *Lines[0]));
			Say(FString::Printf(TEXT("CHAPTER %-28s stopped %s: the program ended"), *Lines[0], *LastStep));
		}
		Say(FString::Printf(TEXT("goes on, on %s"), *Map));
	}
	else
	{
		// Nothing is done and nothing is known, whatever this map was made for.
		Text.Reset();
		Owner->ImportSave(TEXT("{}"));
		Say(FString::Printf(TEXT("%s, on %s%s"), *What, *Map, bStreams ? TEXT("") : TEXT(" (a part of the map: other places are reported as PLACE)")));
	}
	for (const FName Id : Crashed)
	{
		if (const FBCMissionDef* Lost = Owner->GetLibrary().Find(Id))
		{
			Tried.Add(Id);
			Owner->RecordDone(*Lost, NAME_None, 0, 1.f, Player());
		}
	}
	for (const FString& Problem : Owner->GetLibrary().GetProblems())
	{
		++Faults;
		Say(TEXT("NO    data: ") + Problem);
	}
	Part = EPart::Pick;
	Next = World->GetTimeSeconds() + 1.0;
}

const FBCMissionDef* FBCStoryPlayer::FindNext()
{
	UBCMissionsComponent* Owner = Missions();
	const FBCMissionDef* Best = nullptr;
	if (!bStory || What != TEXT("story"))
	{
		for (const TSharedPtr<FBCMissionDef>& Item : Owner->GetLibrary().GetMissions())
		{
			if (!Tried.Contains(Item->Id) && (What == TEXT("side") ? !Item->bStory : Item->Id.ToString().Contains(What)))
			{
				return Item.Get();
			}
		}
		return nullptr;
	}
	for (const TSharedPtr<FBCMissionDef>& Item : Owner->GetLibrary().GetMissions())
	{
		if (Item->bStory && !Tried.Contains(Item->Id) && !Owner->IsMissionDone(Item->Id) && Owner->HasGrounds(*Item) && (!Best || Item->AfterDay < Best->AfterDay))
		{
			Best = Item.Get();
		}
	}
	if (Best)
	{
		return Best;
	}
	// The story has ended. Another road through it is open to those who did other things: the test opens it by hand.
	for (const TSharedPtr<FBCMissionDef>& Item : Owner->GetLibrary().GetMissions())
	{
		const bool bReached = Item->bStory && !Tried.Contains(Item->Id) && !Forced.Contains(Item->Id) && !Item->NeedFlags.IsEmpty()
			&& !Item->NeedMissions.ContainsByPredicate([Owner](FName Id) { return !Owner->IsMissionDone(Id); });
		if (bReached)
		{
			Forced.Add(Item->Id);
			for (const TPair<FName, FString>& Pair : Item->NeedFlags)
			{
				Owner->SetFlag(Pair.Key, Pair.Value.IsEmpty() ? FString(TEXT("true")) : Pair.Value);
			}
			Say(FString::Printf(TEXT("%s was closed by what was done before. Opened by hand"), *Item->Id.ToString()));
			return Item.Get();
		}
	}
	return nullptr;
}

void FBCStoryPlayer::Prepare(const FBCMissionDef& Wanted)
{
	UBCMissionsComponent* Owner = Missions();
	for (const FName Id : Wanted.NeedMissions)
	{
		const FBCMissionDef* Other = Owner->GetLibrary().Find(Id);
		if (Other && !Owner->IsMissionDone(Id))
		{
			Owner->RecordDone(*Other, NAME_None, 0, 1.f, Player());
		}
	}
	for (const TPair<FName, FString>& Pair : Wanted.NeedFlags)
	{
		Owner->SetFlag(Pair.Key, Pair.Value.IsEmpty() ? FString(TEXT("true")) : Pair.Value);
	}
}

void FBCStoryPlayer::SetDay(const FBCMissionDef& Wanted) const
{
	if (ABCGameState* State = World->GetGameState<ABCGameState>())
	{
		int32 Day = FMath::Max(State->Day, Wanted.AfterDay);
		if (!bStory && Wanted.BeforeDay >= 0 && Day > Wanted.BeforeDay)
		{
			Day = FMath::Max(0, Wanted.AfterDay);
		}
		State->SetClock(Day, Wanted.Setup.Hour >= 0.f ? Wanted.Setup.Hour : State->Hour, true);
	}
}

void FBCStoryPlayer::Pick()
{
	Def = FindNext();
	if (!Def)
	{
		if (What == TEXT("story"))
		{
			for (const TSharedPtr<FBCMissionDef>& Item : Missions()->GetLibrary().GetMissions())
			{
				if (Item->bStory && !Missions()->IsMissionDone(Item->Id))
				{
					FString Needs;
					for (const FName Id : Item->NeedMissions)
					{
						Needs += Missions()->IsMissionDone(Id) ? FString() : TEXT(" ") + Id.ToString();
					}
					++Faults;
					Say(FString::Printf(TEXT("NO    %s  [never opened. Missing:%s]"), *Item->Id.ToString(), Needs.IsEmpty() ? TEXT(" flags") : *Needs));
				}
			}
		}
		Finish(FString());
		return;
	}
	Tried.Add(Def->Id);
	++Begun;
	RunNow.Reset();
	Stage = INDEX_NONE;
	Stages = 0;
	MissionFaults = 0;
	Failures = 0;
	Trial = ETrial::None;
	bRetryTried = false;
	bLoadTried = false;
	bAgain = false;
	HelpedAt.Reset();
	Save(Def->Id);
	if (What != TEXT("story"))
	{
		Prepare(*Def);
	}
	SetDay(*Def);
	BCMissionWorld::SetHeat(Player(), 0.f);
	if (IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Me()))
	{
		if (Combatant->GetCondition() != EBCCondition::Able)
		{
			Combatant->Revive(Combatant->GetMaxHealth());
		}
		Combatant->Heal(Combatant->GetMaxHealth());
	}
	const APlayerState* State = Player();
	if (ABCPlayerState* Purse = const_cast<ABCPlayerState*>(Cast<ABCPlayerState>(State)); Purse && Purse->Money < 5000)
	{
		Purse->AddMoney(5000);
	}
	// To the one who gives it, as anybody would go.
	const FVector Giver = Missions()->GiverPlace(*Def);
	if (Def->bHasGiver && !Giver.IsZero() && (bStreams || HasGround(Giver)))
	{
		FVector Where = Giver + FVector(300.0, 0.0, 0.0);
		float Yaw = 0.f;
		BCMissionWorld::Ground(World.Get(), Where, Def->GiverAt.Slot, Yaw, false);
		Put(Where, Giver);
	}
	Since = World->GetTimeSeconds();
	RealMission = FPlatformTime::Seconds();
	Next = Since + 1.5;
	Part = EPart::Start;
}

void FBCStoryPlayer::StartMission()
{
	UBCMissionsComponent* Owner = Missions();
	const double Now = World->GetTimeSeconds();
	if (ABCMissionRun* Other = Owner->FindRunOf(Player()))
	{
		if (Other->MissionId != Def->Id)
		{
			// Whatever began by itself makes room.
			Other->GiveUp();
			Next = Now + 0.5;
			return;
		}
		RunNow = Other;
	}
	else
	{
		// In the real country somebody has to stand there with the work. On a part of the map only one mission is offered.
		const bool bGiverDue = Def->bHasGiver && !BCTestMap::Is(World.Get()) && !BCTestMap::IsSlice(World.Get()) && (bStreams || HasGround(Owner->GiverPlace(*Def)));
		if (bGiverDue && !Owner->FindGiver(Def->Id) && Now - Since < 20.0)
		{
			Next = Now + 0.5;
			return;
		}
		if (bGiverDue && !Owner->FindGiver(Def->Id))
		{
			++Faults;
			++MissionFaults;
			Say(FString::Printf(TEXT("NO    %s giver  [nobody stands there with this work: %s]"), *Def->Id.ToString(), *Def->GiverName));
		}
		FString Refusal;
		const bool bOpen = Owner->IsAvailable(*Def, Player(), Refusal);
		if (!Owner->StartMission(Def->Id, Player()))
		{
			if (Now - Since < 24.0 && bOpen && Refusal.IsEmpty())
			{
				Next = Now + 1.0;
				return;
			}
			// A refusal by character or company is right for one player with one partner: only the story must never refuse.
			if (bStory)
			{
				++Faults;
				++MissionFaults;
				Say(FString::Printf(TEXT("NO    %s start  [%s]"), *Def->Id.ToString(), !bOpen ? TEXT("not open, although what it needs is done") : (Refusal.IsEmpty() ? TEXT("refused without a reason") : *Refusal)));
			}
			Owner->StartRun(*Def, Player(), { Player() }, Me()->GetActorLocation());
		}
		RunNow = Owner->FindRunOf(Player());
	}
	if (!RunNow.IsValid())
	{
		EndMission(false, TEXT("it does not start"));
		return;
	}
	RunNow->SetPaper(!bStreams);
	Say(FString::Printf(TEXT("----- %s, %s"), *Def->Id.ToString(), *Def->Title));
	Stage = INDEX_NONE;
	Since = Now;
	StageSince = Now;
	RealStage = FPlatformTime::Seconds();
	Part = EPart::Play;
}

void FBCStoryPlayer::EndMission(bool bWon, const FString& Why)
{
	CloseLine();
	UBCMissionsComponent* Owner = Missions();
	const FBCMissionRecord* Record = Owner->FindRecord(Def->Id);
	if (bWon && Record)
	{
		++Passed;
		if (!Record->Ending.IsNone())
		{
			Endings.Add(Def->Id.ToString() + TEXT("/") + Record->Ending.ToString());
		}
	}
	else
	{
		++Faults;
		++MissionFaults;
		Owner->RecordDone(*Def, NAME_None, 0, 1.f, Player());
	}
	if (MissionFaults > 0)
	{
		Troubled.Add(FString::Printf(TEXT("%s (%d)"), *Def->Id.ToString(), MissionFaults));
	}
	Say(FString::Printf(TEXT("===== %s %s: %d stages, %d NO, %.0f s%s%s"), *Def->Id.ToString(), bWon ? TEXT("passed") : TEXT("NOT PASSED"), Stages, MissionFaults, FPlatformTime::Seconds() - RealMission,
		Why.IsEmpty() ? TEXT("") : *(TEXT(". ") + Why), Record && !Record->Ending.IsNone() ? *(TEXT(", ending ") + Record->Ending.ToString()) : TEXT("")));
	FString Verdict;
	if (!bWon)
	{
		Verdict = FString::Printf(TEXT("stopped at %s: %s"), HelpedAt.Num() > 0 ? *HelpedAt.Last().Left(2) : TEXT("the beginning"), *Why) + (HelpedAt.Num() > 0 ? TEXT(". ") + HelpedAt.Last().Mid(3) : FString());
	}
	else if (HelpedAt.IsEmpty())
	{
		Verdict = MissionFaults > 0 ? TEXT("alone, but a trial or its beginning failed") : TEXT("alone");
	}
	else
	{
		// The first reasons in full, so that one line is enough to begin with.
		Verdict = FString::Printf(TEXT("with help at %d of %d steps: "), HelpedAt.Num(), Stages);
		for (int32 Index = 0; Index < HelpedAt.Num() && Index < 4; ++Index)
		{
			Verdict += (Index > 0 ? TEXT("; ") : TEXT("")) + HelpedAt[Index].Left(90);
		}
		Verdict += HelpedAt.Num() > 4 ? TEXT("; ...") : TEXT("");
	}
	Say(FString::Printf(TEXT("CHAPTER %-28s %s"), *Def->Id.ToString(), *Verdict));
	RunNow.Reset();
	Save(NAME_None);
	Part = EPart::Pick;
	Next = World->GetTimeSeconds() + 1.0;
}

void FBCStoryPlayer::Finish(const FString& Why)
{
	if (Part == EPart::End)
	{
		return;
	}
	Part = EPart::End;
	if (!Why.IsEmpty())
	{
		Say(Why);
	}
	for (const FString& Item : Troubled)
	{
		Say(TEXT("look at: ") + Item);
	}
	if (Endings.Num() > 0 && bStory)
	{
		Say(TEXT("endings: ") + FString::Join(Endings, TEXT(", ")));
	}
	Say(FString::Printf(TEXT("result: %d of %d missions passed, stages: %d yes, %d HELP, %d PLACE, %d NO in all, %.0f minutes"), Passed, Begun, Good, Aided, Elsewhere, Faults, (FPlatformTime::Seconds() - RealBegan) / 60.0));
	if (!World.IsValid())
	{
		return;
	}
	if (ABCMissionRun* Run = RunNow.Get())
	{
		Run->GiveUp();
	}
	World->GetWorldSettings()->SetTimeDilation(1.f);
	if (UBCMissionsComponent* Owner = Missions())
	{
		Owner->SetEncountersBlocked(TestReason, false);
	}
	if (IBCLawInterface* Law = IBCLawInterface::Get(World.Get()))
	{
		Law->SetSuppressed(TestReason, false, Player());
	}
	for (const TWeakObjectPtr<AActor>& Item : Safe)
	{
		if (IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Item.Get()))
		{
			Combatant->SetDamageTakenScale(TestReason, 1.f);
		}
	}
}

// ---------------------------------------------------------------- failure, second try, saved game

bool FBCStoryPlayer::TryTrial(ABCMissionRun& Run)
{
	const FBCStageDef* Now = Run.GetStage();
	if (!Now || bElsewhere || (bRetryTried && bLoadTried) || Stages < (bRetryTried ? 6 : 3) || !Run.GetCheckpoint().bValid || Run.GetCheckpoint().Stage == 0)
	{
		return false;
	}
	switch (Now->Type)
	{
	case EBCStageType::Goto:
	case EBCStageType::Interact:
	case EBCStageType::Collect:
	case EBCStageType::Enter:
		break;
	default:
		return false;
	}
	const ABCPlayerState* State = Cast<ABCPlayerState>(Player());
	const FBCMissionCheckpoint& Point = Run.GetCheckpoint();
	TrialStage = Point.Stage;
	TrialSince = World->GetTimeSeconds();
	if (!bRetryTried)
	{
		bRetryTried = true;
		Trial = ETrial::Retry;
		Run.Fail(TEXT("A trial of failing"), true);
		return true;
	}
	if (!State || Point.People.Num() != 1 || Point.People[0].CastId != State->CastId)
	{
		// The saved game of the whole program would bring this person back. This part of it does not.
		return false;
	}
	bLoadTried = true;
	Trial = ETrial::Load;
	const FString Saved = Missions()->ExportSave();
	RunNow.Reset();
	if (!Missions()->ImportSave(Saved))
	{
		Trial = ETrial::None;
		++Faults;
		++MissionFaults;
		Say(FString::Printf(TEXT("NO    %s save and load  [the saved text cannot be read]"), *Def->Id.ToString()));
	}
	return true;
}

void FBCStoryPlayer::TickTrial(ABCMissionRun* Run)
{
	const double T = World->GetTimeSeconds() - TrialSince;
	const TCHAR* const Word = Trial == ETrial::Retry ? TEXT("fail and try again") : TEXT("save and load");
	if (Trial == ETrial::Retry && Run && Run->Phase == EBCRunPhase::Failed)
	{
		if (Run->Ballot.Kind == EBCBallotKind::Retry && T > 1.0)
		{
			Run->CastVote(Player(), Run->Ballot.Serial, 0);
		}
	}
	else if (Trial == ETrial::Load && !Run)
	{
		RunNow = Missions()->FindRunOf(Player());
		if (RunNow.IsValid())
		{
			RunNow->SetPaper(!bStreams);
		}
	}
	const bool bBack = Run && Run->Phase == EBCRunPhase::Playing && Run->MissionId == Def->Id && Run->StageIndex >= 0 && T > 1.5;
	const double Limit = Trial == ETrial::Retry ? 15.0 : 40.0;
	if (!bBack && T < Limit)
	{
		return;
	}
	// A turn or a label may lie between the point and the stage that opens: the same stage or one just after it.
	const bool bRight = bBack && Run->StageIndex >= TrialStage && Run->StageIndex <= TrialStage + 3;
	Trial = ETrial::None;
	Stage = INDEX_NONE;
	if (bRight)
	{
		++Good;
		Say(FString::Printf(TEXT("yes   %s %s, back at %02d"), *Def->Id.ToString(), Word, Run->StageIndex));
		return;
	}
	++Faults;
	++MissionFaults;
	Say(FString::Printf(TEXT("NO    %s %s  [%s]"), *Def->Id.ToString(), Word, bBack ? *FString::Printf(TEXT("back at %02d instead of %02d"), Run->StageIndex, TrialStage) : TEXT("the mission does not come back")));
	if (!bBack)
	{
		if (Run)
		{
			Run->GiveUp();
		}
		if (bAgain)
		{
			EndMission(false, TEXT("lost by the trial"));
			return;
		}
		// The trial is one fault, and the rest of the chapter shall be seen all the same: once more from the beginning, without trials.
		bAgain = bRetryTried = bLoadTried = true;
		RunNow.Reset();
		Say(FString::Printf(TEXT("%s begins once more, without trials"), *Def->Id.ToString()));
		Since = World->GetTimeSeconds();
		Next = Since + 1.0;
		Part = EPart::Start;
	}
}

// ---------------------------------------------------------------- playing

double FBCStoryPlayer::LimitOf(const FBCStageDef& Of) const
{
	switch (Of.Type)
	{
	case EBCStageType::Cutscene:
	case EBCStageType::Dialogue:
	case EBCStageType::Race:
	case EBCStageType::Lose:
	case EBCStageType::Rescue:
	case EBCStageType::Minigame:
		return 60.0;
	case EBCStageType::Follow:
		return 240.0;
	case EBCStageType::Defend:
	case EBCStageType::Survive:
	case EBCStageType::Wait:
		return 40.0 + Of.Seconds;
	case EBCStageType::Collect:
	case EBCStageType::Eliminate:
	case EBCStageType::Destroy:
		return 60.0 + 6.0 * Of.Keys.Num();
	default:
		return 45.0;
	}
}

bool FBCStoryPlayer::WhereIs(ABCMissionRun& Run, const FBCStageDef& Of, FVector& Out) const
{
	if (Of.Type == EBCStageType::Race && Run.Gates.Num() > 0)
	{
		Out = Run.Gates[FMath::Clamp<int32>(Run.Count, 0, Run.Gates.Num() - 1)];
		return true;
	}
	TArray<FName> Keys = Of.Keys;
	Keys.Append({ Of.Key, Of.With, Of.Ped, Of.Vehicle });
	const bool bPlaceFirst = Of.At.IsSet() && Of.At.Kind != FBCPlaceDef::EKind::Actor && Of.Type != EBCStageType::Rescue && Of.Type != EBCStageType::Deliver;
	if (bPlaceFirst)
	{
		Out = Run.Goal;
		return true;
	}
	for (const FName Key : Keys)
	{
		TArray<FBCMissionSlot*> Found;
		Run.FindSlots(Key, Found);
		for (const FBCMissionSlot* Slot : Found)
		{
			if (Slot->State == FBCMissionSlot::EState::Waiting || Slot->State == FBCMissionSlot::EState::Live)
			{
				Out = Slot->Place;
				return true;
			}
		}
	}
	if (Of.At.IsSet())
	{
		Out = Run.Goal;
		return true;
	}
	if (Of.Type == EBCStageType::Cutscene && Of.Shots.Num() > 0 && Of.Shots[0].At.Kind != FBCPlaceDef::EKind::Actor)
	{
		Out = Run.GroundOf(Of.Shots[0].At);
		return true;
	}
	return false;
}

void FBCStoryPlayer::Play(float DeltaSeconds)
{
	ABCMissionRun* Run = RunNow.Get();
	const double Now = World->GetTimeSeconds();
	if (Trial != ETrial::None)
	{
		TickTrial(Run);
		return;
	}
	if (!Run || Run->Phase == EBCRunPhase::Over)
	{
		const bool bDone = Missions()->IsMissionDone(Def->Id);
		EndMission(bDone, bDone ? FString() : FString(TEXT("it ended by itself")));
		return;
	}
	if (Run->Phase == EBCRunPhase::Passed)
	{
		CloseLine();
		// "Continue" on the result page.
		Run->VoteSkip(Player(), Run->SkipSerial);
		return;
	}
	if (Run->Phase == EBCRunPhase::Failed)
	{
		if (Stage != INDEX_NONE)
		{
			++Failures;
			bHelped = true;
			Doubt = FString::Printf(TEXT("failed: %s"), *Run->Result.Text);
			CloseLine();
		}
		if (Failures > 8)
		{
			Run->GiveUp();
			EndMission(false, TEXT("failed again and again"));
		}
		else if (Run->Ballot.Kind == EBCBallotKind::Retry)
		{
			// From the third time on there is a way past this part.
			Run->CastVote(Player(), Run->Ballot.Serial, Run->Ballot.Options.Num() > 2 ? 2 : 0);
			Next = Now + 0.5;
		}
		return;
	}
	if (FPlatformTime::Seconds() - RealMission > 1500.0)
	{
		Run->GiveUp();
		bHelped = true;
		Doubt = TEXT("25 minutes are enough");
		EndMission(false, TEXT("it took too long"));
		return;
	}
	if (Run->Phase == EBCRunPhase::Playing && Run->Ballot.Kind == EBCBallotKind::Wait)
	{
		CloseLine();
		Run->CastVote(Player(), Run->Ballot.Serial, 0);
		return;
	}
	const FBCStageDef* Of = Run->GetStage();
	if (Run->Phase != EBCRunPhase::Playing || !Of || Run->PassUntil != INDEX_NONE)
	{
		if (FPlatformTime::Seconds() - RealStage > 90.0)
		{
			Run->GiveUp();
			EndMission(false, TEXT("nothing begins"));
		}
		return;
	}
	if (Run->StageIndex != Stage)
	{
		CloseLine();
		if (Stages > 400)
		{
			Run->GiveUp();
			EndMission(false, TEXT("it goes round in circles"));
			return;
		}
		Stage = Run->StageIndex;
		StageSince = Now;
		RealStage = FPlatformTime::Seconds();
		Acted = 0.0;
		Tries = 0;
		Hand = 0;
		KeyTries = 0;
		KeyThing.Reset();
		LostSeen = Run->LostParts;
		bAided = false;
		SeatPart = 0;
		SeatNext = 0.0;
		bHelped = false;
		bElsewhere = false;
		bGroundSeen = false;
		Doubt.Reset();
		Remark.Reset();
		Name = NameOf(*Of);
		return;
	}
	const double T = Now - StageSince;
	if (T < 0.3)
	{
		return;
	}
	const int32 Option = Of->Options.Num() > 0 ? Answer % Of->Options.Num() : 0;
	if (!bGroundSeen)
	{
		FVector Where;
		if (!WhereIs(*Run, *Of, Where) || HasGround(Where))
		{
			Acted = 0.0;
			bGroundSeen = true;
		}
		else if (!bStreams)
		{
			bElsewhere = true;
			Run->DebugCompleteStage(Option);
			return;
		}
		else if (T > 45.0)
		{
			bHelped = true;
			Doubt = FString::Printf(TEXT("the ground at %.0f, %.0f never loads"), Where.Y / 100.0, -Where.X / 100.0);
			Run->DebugCompleteStage(Option);
			return;
		}
		else if (Every(0.5))
		{
			// The country loads around whoever stands there, and until then there is nothing to stand on: lifted again before they fall far.
			Put(Where, Where + FVector(100.0, 0.0, 0.0));
			return;
		}
		else
		{
			return;
		}
	}
	if (TryTrial(*Run))
	{
		return;
	}
	if (Run->bHeld)
	{
		Doubt = TEXT("under arrest, although the law was told to look away");
	}
	else
	{
		Act(*Run, *Of, DeltaSeconds);
	}
	// Whoever acted may have ended the stage or the mission.
	Run = RunNow.Get();
	if (!Run || Run->Phase != EBCRunPhase::Playing || Run->StageIndex != Stage)
	{
		return;
	}
	// The same in real time: with long frames the clock of the game runs slowly.
	const double Limit = LimitOf(*Of);
	if (T > Limit || FPlatformTime::Seconds() - RealStage > Limit * 2.0 + 60.0)
	{
		bHelped = true;
		if (Doubt.IsEmpty())
		{
			Doubt = FString::Printf(TEXT("not done after %.0f s"), T);
		}
		Run->DebugCompleteStage(Option);
	}
}

void FBCStoryPlayer::Act(ABCMissionRun& Run, const FBCStageDef& Of, float DeltaSeconds)
{
	const double T = World->GetTimeSeconds() - StageSince;
	if (Run.UseDone == 1 && Of.SpeaksAfterwards())
	{
		// Done. What they say about it is not listened to in full.
		KeyUp();
		if (Of.Type == EBCStageType::Plant && Hand != 9)
		{
			Hand = 9;
			Put(Run.Goal + FVector(1500.0, 0.0, 0.0), Run.Goal);
		}
		Run.SpeechEnd = FMath::Min(Run.SpeechEnd, World->GetTimeSeconds() + 0.3);
		return;
	}
	switch (Of.Type)
	{
	case EBCStageType::Goto:
	case EBCStageType::Sneak:
		ActGoto(Run, Of);
		break;
	case EBCStageType::Cutscene:
		ActScene(Run, Of);
		break;
	case EBCStageType::Dialogue:
		ActTalk(Run, Of);
		break;
	case EBCStageType::Choice:
		if (Of.Options.Num() > 0 && Every(1.0))
		{
			Run.CastVote(Player(), Run.Ballot.Serial, Answer % Of.Options.Num());
		}
		break;
	case EBCStageType::Enter:
	case EBCStageType::Steal:
		ActEnter(Run, Of);
		break;
	case EBCStageType::Deliver:
		ActDeliver(Run, Of);
		break;
	case EBCStageType::Collect:
		ActCollect(Run, Of);
		break;
	case EBCStageType::Eliminate:
	case EBCStageType::Destroy:
		ActFight(Run, Of);
		break;
	case EBCStageType::Defend:
	case EBCStageType::Survive:
	case EBCStageType::Wait:
		if (Hand == 0 && Of.Type == EBCStageType::Defend)
		{
			Hand = 1;
			Put(Run.Goal, Run.Goal + FVector(100.0, 0.0, 0.0));
			if (IBCCombatantInterface* Ward = IBCCombatantInterface::Get(Run.FindActor(Of.Key)))
			{
				Ward->SetDamageTakenScale(TestReason, 0.f);
				Safe.Add(Run.FindActor(Of.Key));
			}
		}
		// All the waves come, only sooner. The first seconds run as they are, to see that the clock moves.
		if (T > 3.0)
		{
			if (Run.Clock <= 0.f)
			{
				Doubt = TEXT("the clock does not move");
				break;
			}
			Run.Clock += DeltaSeconds * 6.f;
			Run.SpeechEnd = FMath::Min(Run.SpeechEnd, World->GetTimeSeconds() + 0.6);
		}
		break;
	case EBCStageType::Escape:
		// How the law loses sight of somebody is tested by BC.Slice. Here: that the story goes on when it has.
		if (T > 4.0)
		{
			Help(TEXT("the police were told to forget them"), false);
			BCMissionWorld::SetHeat(Player(), 0.f);
		}
		break;
	case EBCStageType::Lose:
	case EBCStageType::Chase:
	case EBCStageType::Follow:
		ActPursuit(Run, Of);
		break;
	case EBCStageType::Escort:
		ActEscort(Run, Of);
		break;
	case EBCStageType::Rescue:
		if (Run.Step == 0)
		{
			ActUse(Run, Of);
		}
		else
		{
			ActEscort(Run, Of);
		}
		break;
	case EBCStageType::Rob:
		ActRob(Run, Of);
		break;
	case EBCStageType::Race:
		ActRace(Run, Of);
		break;
	case EBCStageType::Minigame:
		ActGame(Run, Of);
		break;
	case EBCStageType::Interact:
	case EBCStageType::HoldUp:
	case EBCStageType::Plant:
		ActUse(Run, Of);
		break;
	case EBCStageType::Photograph:
		ActLook(Run, Of);
		break;
	case EBCStageType::Buy:
		if (Hand == 0 && Of.At.IsSet())
		{
			Hand = 1;
			Put(Run.Goal, Run.Goal + FVector(100.0, 0.0, 0.0));
			Acted = World->GetTimeSeconds();
		}
		else if (Every(3.0))
		{
			// The till is tested with the shops. Here: that the story sees what they carry.
			Help(TEXT("the thing was given, not bought"), false);
			if (!BCMissionWorld::ChangeItem(Player(), Of.Item, Of.Count))
			{
				Doubt = FString::Printf(TEXT("%s does not go into the pockets"), *Of.Item.ToString());
			}
		}
		break;
	default:
		break;
	}
}

void FBCStoryPlayer::ActGoto(ABCMissionRun& Run, const FBCStageDef& Of)
{
	if (Of.bInVehicle)
	{
		if (Sit(nullptr, bStreams || HasGround(Me()->GetActorLocation()) ? Me()->GetActorLocation() : Run.Goal))
		{
			const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World.Get());
			FBCRoadPoint Road;
			if (Map && Map->IsReady() && !Map->FindNearestRoad(Run.Goal, 8000.f, Road))
			{
				Remark = TEXT("a drive to a place 80 m from any road");
			}
			DriveTo(Run.Goal);
		}
		return;
	}
	if (!Every(3.0))
	{
		return;
	}
	const double Reach = (Of.Radius > 0.f ? FMath::Max(2.5f, Of.Radius) : (Of.Type == EBCStageType::Sneak ? 5.f : 8.f)) * 100.0;
	Put(Run.Goal, Run.Goal + FVector(100.0, 0.0, 0.0));
	const FVector Here = Me()->GetActorLocation();
	if (++Tries > 1)
	{
		Doubt = FString::Printf(TEXT("stands %.1f m beside and %.1f m above the goal, which reaches %.1f m"), FVector::Dist2D(Here, Run.Goal) / 100.0, (Here.Z - Hips - Run.Goal.Z) / 100.0, Reach / 100.0);
	}
}

void FBCStoryPlayer::ActScene(ABCMissionRun& Run, const FBCStageDef& Of)
{
	if (Run.Scene.Serial == 0)
	{
		Doubt = TEXT("the scene does not begin");
		return;
	}
	if (Hand == 0)
	{
		Hand = 1;
		Acted = World->GetTimeSeconds();
		for (int32 Index = 0; Index < Of.Shots.Num() && Index < Run.Scene.Shots.Num(); ++Index)
		{
			const FBCShotDef& Wanted = Of.Shots[Index];
			const FBCMissionShot& Made = Run.Scene.Shots[Index];
			if ((Wanted.At.Kind == FBCPlaceDef::EKind::Actor && !Made.At) || (Wanted.Look.Kind == FBCPlaceDef::EKind::Actor && !Made.Look))
			{
				Remark = FString::Printf(TEXT("shot %d shows nobody, %s is not there"), Index + 1, *(Made.At ? Wanted.Look.Id : Wanted.At.Id).ToString());
			}
		}
		if (Run.Scene.Viewers.IsEmpty())
		{
			Remark = TEXT("the player is too far away to see it");
		}
	}
	else if (Every(1.2))
	{
		Doubt = TEXT("the scene cannot be skipped");
		Run.VoteSkip(Player(), Run.Scene.Serial);
	}
}

void FBCStoryPlayer::ActTalk(ABCMissionRun& Run, const FBCStageDef& Of)
{
	if (Run.Step > 0)
	{
		if (Every(0.35))
		{
			Doubt = TEXT("the talk does not end");
			Run.VoteSkip(Player(), Run.SkipSerial);
		}
		return;
	}
	if (Of.With.IsNone() || !Every(3.0))
	{
		return;
	}
	const AActor* With = Run.FindActor(Of.With);
	if (!With)
	{
		Doubt = FString::Printf(TEXT("%s is not there"), *Of.With.ToString());
		FVector Where;
		if (WhereIs(Run, Of, Where))
		{
			Put(Where + FVector(0.0, 250.0, 0.0), Where);
		}
		return;
	}
	const FVector There = With->GetActorLocation();
	const double Side = Tries++ % 2 == 0 ? 170.0 : -170.0;
	const bool bTheirCar = BCMissionWorld::VehicleOf(With) && BCMissionWorld::VehicleOf(With) == BCMissionWorld::VehicleOf(Me());
	if (!bTheirCar)
	{
		Put(There + With->GetActorForwardVector() * Side - FVector(0.0, 0.0, 90.0), There);
		Doubt = FString::Printf(TEXT("beside %s, and nobody begins to talk"), *Of.With.ToString());
	}
}

void FBCStoryPlayer::ActUse(ABCMissionRun& Run, const FBCStageDef& Of)
{
	if (Of.bInVehicle && Of.Type == EBCStageType::Interact)
	{
		if (Sit(nullptr, Me()->GetActorLocation()))
		{
			DriveTo(Run.Goal);
		}
		return;
	}
	const bool bPerson = !Of.Key.IsNone();
	AActor* Thing = bPerson ? Run.FindActor(Of.Key) : Run.UsePoint.Get();
	if (Hand == 2)
	{
		if (!Thing || Thing != KeyThing.Get())
		{
			KeyUp();
			Hand = 0;
			return;
		}
		if (TickKey(*Thing))
		{
			return;
		}
		// Whoever gets here has pressed, and the task still stands there.
		KeyUp();
		Hand = 0;
		Acted = 0.0;
		if (++KeyTries >= 3)
		{
			Help(Doubt, true);
			Run.HandleUse(Thing, Me());
		}
		return;
	}
	if (Hand == 1 && Thing && World->GetTimeSeconds() - Acted > 0.7)
	{
		Hand = 0;
		if (bPerson && !Run.FindUse(Thing))
		{
			Doubt = FString::Printf(TEXT("%s offers nothing to do"), *Of.Key.ToString());
			return;
		}
		if (const double Gap = FVector::Dist(Thing->GetActorLocation(), Me()->GetActorLocation()); Gap > 330.0)
		{
			Doubt = FString::Printf(TEXT("nobody can stand nearer than %.1f m"), Gap / 100.0);
			if (Tries < 4)
			{
				return;
			}
			bHelped = true;
			Run.HandleUse(Thing, Me());
			return;
		}
		KeyThing = Thing;
		KeyPart = 0;
		KeySince = World->GetTimeSeconds();
		Hand = 2;
		return;
	}
	if (!Every(Hand == 1 ? 3.0 : 1.0))
	{
		return;
	}
	if (!Thing)
	{
		Doubt = bPerson ? Of.Key.ToString() + TEXT(" is not there") : FString(TEXT("no prompt appears"));
	}
	FVector There = Thing ? Thing->GetActorLocation() - FVector(0.0, 0.0, bPerson ? 90.0 : 0.0) : Run.Goal;
	if (!Thing && bPerson)
	{
		WhereIs(Run, Of, There);
	}
	// In front of it, then from the other sides.
	const FVector Side = FRotator(0.0, (Thing ? Thing->GetActorRotation().Yaw : 0.0) + 90.0 * Tries, 0.0).Vector();
	Put(There + Side * (bPerson ? 130.0 : 75.0), There);
	++Tries;
	Hand = 1;
}

void FBCStoryPlayer::ActCollect(ABCMissionRun& Run, const FBCStageDef& Of)
{
	if (Of.Keys.IsEmpty())
	{
		Doubt = FString::Printf(TEXT("%s was never in anybody's hands"), *Of.Item.ToString());
		return;
	}
	if (Hand == 2)
	{
		AActor* Wanted = KeyThing.Get();
		if (IsValid(Wanted) && TickKey(*Wanted))
		{
			return;
		}
		KeyUp();
		Hand = 0;
		if (!IsValid(Wanted))
		{
			// In the pocket.
			KeyTries = 0;
			Tries = 0;
			Doubt.Reset();
		}
		else if (++KeyTries >= 3)
		{
			Help(Doubt, true);
			KeyTries = 0;
			Run.HandleUse(Wanted, Me());
		}
		else
		{
			++Tries;
		}
		return;
	}
	if (!Every(0.5))
	{
		return;
	}
	for (const FName Key : Of.Keys)
	{
		TArray<FBCMissionSlot*> Found;
		Run.FindSlots(Key, Found);
		for (const FBCMissionSlot* Slot : Found)
		{
			if (Slot->State == FBCMissionSlot::EState::Waiting)
			{
				Doubt = FString::Printf(TEXT("%s does not appear"), *Slot->Key.ToString());
				Put(Slot->Place + FVector(120.0, 0.0, 0.0), Slot->Place);
				return;
			}
			AActor* Thing = Slot->State == FBCMissionSlot::EState::Live ? Slot->Actor.Get() : nullptr;
			if (!Thing)
			{
				continue;
			}
			const FVector There = Thing->GetActorLocation();
			if (Hand == 0)
			{
				Hand = 1;
				Put(There + FRotator(0.0, 90.0 * Tries, 0.0).Vector() * 80.0, There);
				return;
			}
			Hand = 0;
			const double Gap = FVector::Dist(There, Me()->GetActorLocation());
			if (Gap > 330.0 && ++Tries < 5)
			{
				Doubt = FString::Printf(TEXT("nobody can stand nearer than %.1f m to %s"), Gap / 100.0, *Slot->Key.ToString());
				return;
			}
			if (Gap > 330.0)
			{
				bHelped = true;
				Tries = 0;
				Run.HandleUse(Thing, Me());
				return;
			}
			KeyThing = Thing;
			KeyPart = 0;
			KeySince = World->GetTimeSeconds();
			Hand = 2;
			return;
		}
	}
}

void FBCStoryPlayer::ActEnter(ABCMissionRun& Run, const FBCStageDef& Of)
{
	const bool bAny = Of.Vehicle == TEXT("any");
	APawn* Car = bAny ? nullptr : Cast<APawn>(Run.FindActor(Of.Vehicle));
	const FBCMissionSlot* Slot = bAny ? nullptr : Run.FindSlot(Of.Vehicle);
	if (Slot && !Car && Slot->State == FBCMissionSlot::EState::Waiting)
	{
		if (Every(3.0))
		{
			Doubt = FString::Printf(TEXT("the car %s does not appear"), *Of.Vehicle.ToString());
			Put(Slot->Place + FVector(0.0, 400.0, 0.0), Slot->Place);
		}
		return;
	}
	if (Car && Tries++ == 0)
	{
		const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World.Get());
		FBCRoadPoint Road;
		if (Map && Map->IsReady() && !Map->FindNearestRoad(Car->GetActorLocation(), 8000.f, Road))
		{
			Remark = TEXT("this car stands 80 m from any road");
		}
	}
	if (Sit(Car, Me()->GetActorLocation()) && Run.Step == 1)
	{
		DriveTo(Run.Goal);
	}
}

void FBCStoryPlayer::ActDeliver(ABCMissionRun& Run, const FBCStageDef& Of)
{
	if (!Of.Vehicle.IsNone())
	{
		AActor* Car = Run.FindActor(Of.Vehicle);
		if (Car && Sit(Cast<APawn>(Car), Me()->GetActorLocation()))
		{
			DriveTo(Run.Goal);
		}
		else if (!Car && Every(3.0))
		{
			Doubt = FString::Printf(TEXT("the car %s is not there"), *Of.Vehicle.ToString());
			FVector Where;
			if (WhereIs(Run, Of, Where))
			{
				Put(Where + FVector(0.0, 400.0, 0.0), Where);
			}
		}
		return;
	}
	if (!Of.Ped.IsNone())
	{
		ActEscort(Run, Of);
		return;
	}
	if (Every(3.0))
	{
		Put(Run.Goal, Run.Goal + FVector(100.0, 0.0, 0.0));
		if (++Tries > 1)
		{
			Doubt = Run.HasItem(Of.Item, Of.Count) ? FString(TEXT("they stand there with it, and nothing happens")) : FString::Printf(TEXT("%s was never in anybody's hands"), *Of.Item.ToString());
		}
	}
}

void FBCStoryPlayer::ActFight(ABCMissionRun& Run, const FBCStageDef& Of)
{
	if (!Every(0.8))
	{
		return;
	}
	for (const FName Key : Of.Keys)
	{
		TArray<FBCMissionSlot*> Found;
		Run.FindSlots(Key, Found);
		for (const FBCMissionSlot* Slot : Found)
		{
			if (Slot->State == FBCMissionSlot::EState::Waiting)
			{
				Doubt = FString::Printf(TEXT("%s does not appear"), *Slot->Key.ToString());
				Put(Slot->Place + FVector(600.0, 0.0, 0.0), Slot->Place);
				return;
			}
			AActor* Thing = Slot->State == FBCMissionSlot::EState::Live ? Slot->Actor.Get() : nullptr;
			if (!Thing || Run.IsSlotBeaten(*Slot))
			{
				continue;
			}
			Doubt = FString::Printf(TEXT("%s cannot be beaten"), *Slot->Key.ToString());
			if (Of.Type == EBCStageType::Destroy)
			{
				Put(Thing->GetActorLocation() + FVector(220.0, 0.0, 0.0), Thing->GetActorLocation());
				if (Run.FindUse(Thing))
				{
					Run.HandleUse(Thing, Me());
					// Fire needs its time.
					Acted += 4.0;
				}
			}
			else if (IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Thing))
			{
				Combatant->Kill(Me());
			}
			else if (IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Thing))
			{
				Car->Explode(Me());
			}
			return;
		}
	}
}

void FBCStoryPlayer::ActPursuit(ABCMissionRun& Run, const FBCStageDef& Of)
{
	const double T = World->GetTimeSeconds() - StageSince;
	const FBCMissionSlot* Slot = Run.FindSlot(Of.Key);
	const AActor* Target = Run.FindActor(Of.Key);
	if (!Target)
	{
		if (Slot && Every(3.0))
		{
			Doubt = FString::Printf(TEXT("%s does not appear"), *Of.Key.ToString());
			Put(Slot->Place + FVector(1500.0, 0.0, 0.0), Slot->Place);
		}
		return;
	}
	const FVector There = Target->GetActorLocation() - FVector(0.0, 0.0, 90.0);
	if (Of.Type == EBCStageType::Lose)
	{
		if (T < 3.0 || !Every(4.0))
		{
			return;
		}
		Doubt = TEXT("they cannot be shaken off");
		const bool bRide = BCMissionWorld::VehicleOf(Me()) != nullptr;
		for (int32 Turn = 0; Turn < 8; ++Turn)
		{
			FVector Away = There + FRotator(0.0, 45.0 * (Turn + Tries), 0.0).Vector() * (Of.Distance * 100.0 + 5000.0);
			float Yaw = 0.f;
			if (BCMissionWorld::Ground(World.Get(), Away, bRide ? EBCPlaceSlot::Road : EBCPlaceSlot::Open, Yaw, false) && FVector::Dist2D(Away, There) > Of.Distance * 100.0 + 1000.0)
			{
				++Tries;
				if (bRide)
				{
					MoveCar(Away);
				}
				else
				{
					Put(Away, There);
				}
				return;
			}
		}
		Doubt = TEXT("this map has no ground far enough away");
		return;
	}
	if (Of.Type == EBCStageType::Chase)
	{
		if (Every(0.4))
		{
			Doubt = TEXT("beside them, and they do not stop");
			Put(There - Target->GetVelocity().GetSafeNormal2D() * 60.0 + Target->GetActorRightVector() * 180.0, There);
		}
		return;
	}
	if (!Every(0.7))
	{
		return;
	}
	// Behind them, at the distance the data asks for.
	const bool bGuide = Of.MinDistance < 5.f;
	const double Gap = (bGuide ? 3.0 : 0.5 * (Of.MinDistance + FMath::Max(Of.MinDistance + 4.f, Of.MaxDistance))) * 100.0;
	const FVector Back = Target->GetVelocity().IsNearlyZero(20.0) ? -Target->GetActorForwardVector() : -Target->GetVelocity().GetSafeNormal2D();
	for (int32 Turn = 0; Turn < 6; ++Turn)
	{
		FVector Spot = There + FRotator(0.0, 35.0 * ((Turn + 1) / 2) * (Turn % 2 ? 1.0 : -1.0), 0.0).RotateVector(Back) * Gap;
		float Yaw = 0.f;
		if (BCMissionWorld::Ground(World.Get(), Spot, EBCPlaceSlot::Open, Yaw, false))
		{
			Put(Spot, There);
			break;
		}
	}
	const double Left = Slot && Slot->Route.Num() > 0 ? FVector::Dist2D(There, Slot->Route.Last()) / 100.0 : -1.0;
	Doubt = Left >= 0.0 ? FString::Printf(TEXT("%s is still %.0f m from the end of the way"), *Of.Key.ToString(), Left) : FString::Printf(TEXT("%s has no way to go"), *Of.Key.ToString());
}

void FBCStoryPlayer::ActEscort(ABCMissionRun& Run, const FBCStageDef& Of)
{
	const FName Who = Of.Ped.IsNone() ? Of.Key : Of.Ped;
	AActor* Person = Run.FindActor(Who);
	const FBCMissionSlot* Slot = Run.FindSlot(Who);
	if (!Every(3.0))
	{
		return;
	}
	if (!Person && Slot && Slot->State == FBCMissionSlot::EState::Waiting)
	{
		Doubt = Who.ToString() + TEXT(" does not appear");
		Put(Slot->Place + FVector(200.0, 0.0, 0.0), Slot->Place);
		return;
	}
	if (Hand == 0 && Person && Person != Me())
	{
		// Together first, then to the end of the way together.
		Hand = 1;
		Put(Person->GetActorLocation() + FVector(250.0, 0.0, -90.0), Person->GetActorLocation());
		return;
	}
	Put(Run.Goal, Run.Goal + FVector(100.0, 0.0, 0.0));
	if (Person && Person != Me())
	{
		PutActor(Person, Run.Goal + FVector(150.0, 0.0, 0.0));
	}
	if (++Tries > 1)
	{
		Doubt = Person ? FString::Printf(TEXT("%s stands %.0f m from the goal, and it does not count"), *Who.ToString(), FVector::Dist2D(Person->GetActorLocation(), Run.Goal) / 100.0) : Who.ToString() + TEXT(" is not there");
	}
}

void FBCStoryPlayer::ActRace(ABCMissionRun& Run, const FBCStageDef& Of)
{
	if (Run.Gates.IsEmpty() || (Of.bInVehicle && !Sit(nullptr, Me()->GetActorLocation())) || !Every(0.6))
	{
		return;
	}
	const int32 Gate = FMath::Clamp<int32>(Run.Count, 0, Run.Gates.Num() - 1);
	const FVector There = Run.Gates[Gate];
	if (!bStreams && !HasGround(There))
	{
		bElsewhere = true;
		Run.DebugCompleteStage(0);
		return;
	}
	Doubt = FString::Printf(TEXT("gate %d of %d does not count"), Gate + 1, Run.Gates.Num());
	if (BCMissionWorld::VehicleOf(Me()) && !Of.bOnFoot)
	{
		MoveCar(There);
	}
	else
	{
		Put(There, There + FVector(100.0, 0.0, 0.0));
	}
}

void FBCStoryPlayer::ActLook(ABCMissionRun& Run, const FBCStageDef& Of)
{
	const AActor* Subject = Of.Key.IsNone() ? nullptr : Run.FindActor(Of.Key);
	if (!Of.Key.IsNone() && !Subject)
	{
		if (Every(3.0))
		{
			Doubt = Of.Key.ToString() + TEXT(" is not there");
			FVector Where;
			if (WhereIs(Run, Of, Where))
			{
				Put(Where + FVector(500.0, 0.0, 0.0), Where);
			}
		}
		return;
	}
	const FVector There = Subject ? Subject->GetActorLocation() : Run.Goal + FVector(0.0, 0.0, 120.0);
	// First from where the story has put them, then from all sides.
	if (Hand == 0)
	{
		Hand = 1;
		Acted = World->GetTimeSeconds();
	}
	else if (Every(4.0))
	{
		const FVector Floor = Subject ? There - FVector(0.0, 0.0, 90.0) : Run.Goal;
		FVector Spot = Floor + FRotator(0.0, 60.0 * Tries, 0.0).Vector() * (Tries % 2 == 0 ? 260.0 : 700.0);
		Put(Spot, There);
		++Tries;
		Remark = TEXT("only from another place than the one the story gives");
		Doubt = TEXT("nothing can be seen of it from any side");
	}
	LookAt(There);
}

void FBCStoryPlayer::ActRob(ABCMissionRun& Run, const FBCStageDef& Of)
{
	IBCEconomyInterface* Economy = IBCEconomyInterface::Get(World.Get());
	if (!Economy)
	{
		ActUse(Run, Of);
		return;
	}
	const FName Place = Of.At.Id;
	const FBCRobberyView* Robbery = Economy->GetRobberies().FindByPredicate([Place](const FBCRobberyView& View) { return View.Place == Place; });
	if (Hand == 0)
	{
		Hand = 1;
		Put(Run.Goal, Run.Goal + FVector(100.0, 0.0, 0.0));
		Acted = World->GetTimeSeconds();
	}
	else if (Hand == 1 && Every(2.0))
	{
		if (!Robbery && Economy->StartRobbery(Place, Me(), EBCRobberyMode::HoldUp, FMath::RoundToInt64(Of.MinMoney * 100.0)) == 0)
		{
			Doubt = FString::Printf(TEXT("%s cannot be robbed"), *Place.ToString());
			return;
		}
		Hand = 2;
	}
	else if (Hand == 2 && Every(3.0))
	{
		if (!Robbery)
		{
			Doubt = TEXT("the robbery begins and is gone");
			return;
		}
		if (Robbery->DrawersLeft == 0 && Robbery->LoadsLeft == 0 && Robbery->Taken == 0)
		{
			Doubt = TEXT("there is nothing to take");
			return;
		}
		// Emptying drawers with the keys is what BC.Slice tests.
		Help(TEXT("the robbery began; the drawers were not emptied"), false);
		Run.DebugCompleteStage(0);
	}
}

void FBCStoryPlayer::ActGame(ABCMissionRun& Run, const FBCStageDef& Of)
{
	if (IsValid(Run.GameSession))
	{
		if (Hand != 5)
		{
			Hand = 5;
			Acted = World->GetTimeSeconds();
		}
		else if (Every(1.5))
		{
			// It has opened. The games have tests of their own.
			Help(FString::Printf(TEXT("the game %s opened and was not played"), *Of.Game.ToString()), false);
			Run.DebugCompleteStage(0);
		}
		return;
	}
	if (Run.GameState == 3)
	{
		Doubt = FString::Printf(TEXT("the game %s does not open"), *Of.Game.ToString());
		return;
	}
	if (!Every(3.0))
	{
		return;
	}
	const AActor* Car = Run.FindActor(Run.GetWiredCar(Of));
	if (Car)
	{
		const IBCVehicleInterface* Motor = Cast<IBCVehicleInterface>(Car);
		Put(Motor ? Motor->GetDoorTransform(0).GetLocation() : Car->GetActorLocation() + FVector(200.0, 0.0, 0.0), Car->GetActorLocation());
	}
	else if (Of.At.IsSet())
	{
		Put(Run.Goal + FRotator(0.0, 90.0 * Tries, 0.0).Vector() * (Tries == 0 ? 0.0 : 100.0), Run.Goal);
		++Tries;
	}
	Doubt = FString::Printf(TEXT("beside it, and the game %s does not begin"), *Of.Game.ToString());
}

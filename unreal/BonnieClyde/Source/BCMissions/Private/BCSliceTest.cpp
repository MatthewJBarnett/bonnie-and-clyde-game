#include "BCSliceTest.h"
#include "BCNextCheck.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BCGameFramework.h"
#include "BCLog.h"
#include "BCMissionPlayerComponent.h"
#include "BCMissionProp.h"
#include "BCMissionRun.h"
#include "BCMissionWorld.h"
#include "BCMissionsComponent.h"
#include "BCTestMap.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Layout/Children.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "InputKeyEventArgs.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "Misc/App.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Tests/AutomationCommon.h"
#include "UnrealClient.h"
#include "Widgets/SWindow.h"

namespace
{
	const TCHAR* const BankStage = TEXT("/Game/Generated/Slice/L_Grapevine");
	const TCHAR* const StoryStage = TEXT("/Game/Generated/Slice/L_WestDallas");
	/** Real seconds after which a test gives up, whatever happens. */
	constexpr double WholeLimit = 1800.0;

	/** The page on top: our pages are the widgets SBC...Page. The last one found is the topmost. */
	TSharedPtr<SWidget> FindTopPage(const TSharedRef<SWidget>& From, int32 Depth)
	{
		TSharedPtr<SWidget> Found;
		const FString Type = From->GetTypeAsString();
		if (Type.StartsWith(TEXT("SBC")) && Type.EndsWith(TEXT("Page")) && From->SupportsKeyboardFocus())
		{
			Found = From;
		}
		FChildren* Children = Depth < 60 ? From->GetChildren() : nullptr;
		for (int32 Index = 0; Children && Index < Children->Num(); ++Index)
		{
			const TSharedPtr<SWidget> Below = FindTopPage(Children->GetChildAt(Index), Depth + 1);
			Found = Below.IsValid() ? Below : Found;
		}
		return Found;
	}

	/** The first button that can be pressed: on our pages the one that Enter means. */
	TSharedPtr<SWidget> FindFirstButton(const TSharedRef<SWidget>& From, int32 Depth)
	{
		if (From->GetTypeAsString() == TEXT("SBCButton") && From->IsEnabled())
		{
			return From;
		}
		FChildren* Children = Depth < 60 ? From->GetChildren() : nullptr;
		for (int32 Index = 0; Children && Index < Children->Num(); ++Index)
		{
			if (const TSharedPtr<SWidget> Below = FindFirstButton(Children->GetChildAt(Index), Depth + 1); Below.IsValid())
			{
				return Below;
			}
		}
		return nullptr;
	}
}

FBCSliceBot::FBCSliceBot(FAutomationTestBase& InTest, const FString& InTestName, EBCSliceWay InCourse, bool bInTwo, bool bInGuest)
	: Test(InTest), TestName(InTestName), Course(InCourse), bTwo(bInTwo), bGuest(bInGuest)
{
}

FBCSliceBot::~FBCSliceBot()
{
	if (GuestGame.IsValid())
	{
		if (FPlatformProcess::IsProcRunning(GuestGame))
		{
			FPlatformProcess::TerminateProc(GuestGame);
		}
		FPlatformProcess::CloseProc(GuestGame);
	}
}

// ---------------------------------------------------------------- telling

void FBCSliceBot::Say(bool bYes, const FString& What)
{
	++Number;
	const FString Line = FString::Printf(TEXT("SLICE %s %02d %s  %s"), bGuest ? TEXT("guest") : (bTwo ? TEXT("host ") : TEXT("alone")), Number, bYes ? TEXT("yes") : TEXT("NO "), *What);
	UE_LOG(LogBC, Display, TEXT("%s"), *Line);
	if (!bYes)
	{
		++No;
		Test.AddError(Line);
		if (FApp::CanEverRender())
		{
			FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Slice_%s_%02d.png"), bGuest ? TEXT("guest") : TEXT("host"), Number), true, false);
		}
	}
}

// ---------------------------------------------------------------- looking

UWorld* FBCSliceBot::World() const
{
	return AutomationCommon::GetAnyGameWorld();
}

double FBCSliceBot::Clock() const
{
	const UWorld* Here = World();
	// A page pauses the game of a single player, and the test has to go on to close it.
	return Here ? Here->GetUnpausedTimeSeconds() : 0.0;
}

APlayerController* FBCSliceBot::Player() const
{
	const UWorld* Here = World();
	return Here ? Here->GetFirstPlayerController() : nullptr;
}

APawn* FBCSliceBot::Mine() const
{
	const APlayerController* Local = Player();
	return Local && Local->PlayerState ? BCMissionWorld::PersonOf(Local->PlayerState) : nullptr;
}

ABCMissionRun* FBCSliceBot::Run() const
{
	const APlayerController* Local = Player();
	const UBCMissionsComponent* Missions = Local ? UBCMissionsComponent::Get(Local) : nullptr;
	return Missions && Local->PlayerState ? Missions->FindRunOf(Local->PlayerState) : nullptr;
}

const FBCPlace* FBCSliceBot::Bank() const
{
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World());
	return Things ? Things->FindPlace(TEXT("grapevine_bank")) : nullptr;
}

const FBCMark* FBCSliceBot::NearestMark(FName Kind, const FVector& To, double Limit) const
{
	const FBCPlace* Place = Bank();
	const FBCMark* Best = nullptr;
	double BestDistance = FMath::Square(Limit);
	for (int32 Index = 0; Place && Index < Place->Marks.Num(); ++Index)
	{
		const FBCMark& Mark = Place->Marks[Index];
		const double Distance = FVector::DistSquared2D(Mark.Location, To);
		if (Mark.Kind == Kind && Distance < BestDistance)
		{
			Best = &Mark;
			BestDistance = Distance;
		}
	}
	return Best;
}

FString FBCSliceBot::PromptText() const
{
	const IBCPromptInterface* Prompt = BCInteract::Find<IBCPromptInterface>(Player());
	if (!Prompt)
	{
		return TEXT("no prompt component");
	}
	FString Text;
	for (const FBCInteractOption& Option : Prompt->GetPrompt().Options)
	{
		if (!Text.IsEmpty())
		{
			Text += TEXT(" | ");
		}
		Text += Option.Label.ToString();
		if (!Option.Refusal.IsEmpty())
		{
			Text += TEXT(" (") + Option.Refusal.ToString() + TEXT(")");
		}
	}
	return Text.IsEmpty() ? FString(TEXT("no prompt")) : TEXT("prompt: ") + Text;
}

// ---------------------------------------------------------------- doing

void FBCSliceBot::Press(const FKey& Key)
{
	APlayerController* Local = Player();
	if (Local && !Held.Contains(Key))
	{
		Local->InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Pressed, 1.f));
		Held.Add(Key);
	}
}

void FBCSliceBot::Release(const FKey& Key)
{
	APlayerController* Local = Player();
	if (Held.Remove(Key) > 0 && Local)
	{
		Local->InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Released, 0.f));
	}
}

void FBCSliceBot::ReleaseAll()
{
	const TArray<FKey> Keys = Held;
	for (const FKey& Key : Keys)
	{
		Release(Key);
	}
}

void FBCSliceBot::TapPage(const FKey& Key) const
{
	// Pages and questions are Slate and never see the keys of the player controller.
	if (FSlateApplication::IsInitialized())
	{
		const FKeyEvent Event(Key, FModifierKeysState(), 0, false, 0, 0);
		const TSharedPtr<SWindow> Window = GEngine->GameViewport ? GEngine->GameViewport->GetWindow() : nullptr;
		const TSharedPtr<SWidget> Page = Window.IsValid() ? FindTopPage(Window.ToSharedRef(), 0) : nullptr;
		if (Page.IsValid() && !Page->HasFocusedDescendants())
		{
			// Without a window, or behind another one, no page ever gets the focus by itself.
			const TSharedPtr<SWidget> Button = FindFirstButton(Page.ToSharedRef(), 0);
			const TSharedPtr<SWidget> Target = Button.IsValid() ? Button : Page;
			FSlateApplication::Get().SetAllUserFocus(Target, EFocusCause::SetDirectly);
			if (!Target->HasAnyUserFocus().IsSet())
			{
				// Not even that: straight to the widget that would have heard it.
				const TSharedPtr<SWidget> Ear = Key == EKeys::Enter ? Target : Page;
				Ear->OnKeyDown(Ear->GetCachedGeometry(), Event);
				Ear->OnKeyUp(Ear->GetCachedGeometry(), Event);
				return;
			}
		}
		FSlateApplication::Get().ProcessKeyDownEvent(Event);
		FSlateApplication::Get().ProcessKeyUpEvent(Event);
	}
}

void FBCSliceBot::CloseWrongPage() const
{
	// E may have opened something else than the mission wanted. An open page would swallow every key from then on.
	const TSharedPtr<SWindow> Window = FSlateApplication::IsInitialized() && GEngine->GameViewport ? GEngine->GameViewport->GetWindow() : nullptr;
	const ABCMissionRun* Now = Run();
	const UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Player());
	if (Screen && Screen->GetPage() == EBCUIPage::Choice && Now && (Now->Ballot.Kind == EBCBallotKind::Choice || Now->Ballot.Kind == EBCBallotKind::Wait))
	{
		// The question of the next step. Put away, it would come back only after 20 seconds, and its number key would seem dead.
		return;
	}
	if (Window.IsValid() && FindTopPage(Window.ToSharedRef(), 0).IsValid())
	{
		UE_LOG(LogBC, Display, TEXT("Slice: a page was open that nobody asked for, closed. %s"), *Seen);
		TapPage(EKeys::Escape);
	}
}

bool FBCSliceBot::UseKey(double T, double From, bool bHold, double Seconds)
{
	if (Part == 1 && T > From)
	{
		Seen = PromptText();
		Press(EKeys::E);
		Part = 2;
	}
	else if (Part == 2 && T > From + 0.1)
	{
		// One press is enough, also for what takes time: held, the key does something else.
		Release(EKeys::E);
		if (T > From + (bHold ? 0.6 + Seconds : 0.1))
		{
			Part = 3;
			return true;
		}
	}
	return false;
}

bool FBCSliceBot::TryWheel()
{
	const APawn* Car = BCMissionWorld::VehicleOf(Mine());
	if (bWheelTried || !Car)
	{
		return true;
	}
	const IBCVehicleInterface* Motor = Cast<IBCVehicleInterface>(Car);
	FBCVehicleReadout Readout;
	if (Motor)
	{
		Motor->GetReadout(Readout);
	}
	const double T = Clock() - WheelSince;
	if (WheelPart == 0)
	{
		WheelSince = Clock();
		WheelPart = 1;
	}
	else if (WheelPart == 1 && ((Readout.bEngineOn && Motor && Motor->GetSeatPhase(0) == EBCSeatPhase::Seated) || T > 25.0))
	{
		// A car without its key takes a quarter of a minute with the wires.
		Say(Readout.bEngineOn, FString::Printf(TEXT("the engine runs (%.0f s after sitting down)"), T));
		Start = Car->GetActorLocation();
		WheelSince = Clock();
		WheelPart = 2;
		Press(EKeys::W);
	}
	else if ((WheelPart == 2 || WheelPart == 3) && T > 3.0)
	{
		ReleaseAll();
		const double Way = FVector::Dist2D(Car->GetActorLocation(), Start);
		if (Way < 100.0 && WheelPart == 2)
		{
			// Perhaps something stands before it.
			WheelSince = Clock();
			WheelPart = 3;
			Press(EKeys::S);
			return false;
		}
		Say(Way > 100.0, FString::Printf(TEXT("%s drives the car (%.1f m)"), WheelPart == 2 ? TEXT("W") : TEXT("only S"), Way * 0.01));
		bWheelTried = true;
	}
	return bWheelTried;
}

bool FBCSliceBot::PlayArrest(const ABCMissionRun& Now)
{
	const IBCLawInterface* Law = IBCLawInterface::Get(World());
	ABCPlayerState* Me = Player()->GetPlayerState<ABCPlayerState>();
	const EBCCustody Custody = Law && Me ? Law->GetCustody(Me) : EBCCustody::Free;
	IBCLawPlayerInterface* File = Me ? Cast<IBCLawPlayerInterface>(Me->FindComponentByInterface(UBCLawPlayerInterface::StaticClass())) : nullptr;
	const double T = Clock() - ArrestSince;
	if (ArrestPart == 0)
	{
		if (Custody == EBCCustody::Free || !File)
		{
			return false;
		}
		ReleaseAll();
		UE_LOG(LogBC, Display, TEXT("SLICE arrested during: %s"), *Name);
		ArrestSince = Clock();
		ArrestPart = 1;
	}
	else if (ArrestPart == 1 && Custody == EBCCustody::Held && T > 2.0)
	{
		if (BCTestMap::IsTownGame(World()))
		{
			// No cell in Grapevine: five seconds, then "Try again" for whoever plays alone.
			UE_LOG(LogBC, Display, TEXT("SLICE in handcuffs"));
		}
		File->RequestArrestChoice(EBCArrestChoice::GoQuietly);
		ArrestPart = 2;
	}
	else if (ArrestPart <= 2 && Custody == EBCCustody::Jailed && T > 6.0)
	{
		// With a friend who is still free it goes on without a pause.
		Say(Now.Phase == EBCRunPhase::Playing && (Now.bHeld || Now.Members.Num() > 1), TEXT("an arrest stops the job for a while and does not end it"));
		Me->AddMoney(50000);
		File->RequestJailChoice(EBCJailChoice::PayFine);
		ArrestSince = Clock();
		ArrestPart = 3;
	}
	else if (ArrestPart > 0 && Custody == EBCCustody::Free)
	{
		// Again from the start of this step.
		ArrestPart = 0;
		Part = 0;
		Piece.Reset();
		Vehicle.Reset();
		StageSince = Clock();
		return false;
	}
	else if (ArrestPart >= 3 && ArrestPart < 12 && T > 4.0 * (ArrestPart - 2))
	{
		// The desk listens only when the photograph and the questions are over.
		++ArrestPart;
		File->RequestJailChoice(EBCJailChoice::PayFine);
	}
	else if (ArrestPart >= 12 && T > 50.0)
	{
		Say(false, TEXT("paying the fine opens the door"));
		Go(EPhase::End);
	}
	return true;
}

void FBCSliceBot::LookAt(const FVector& Target) const
{
	APlayerController* Local = Player();
	const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Mine());
	if (Local && Person)
	{
		FVector From;
		FVector Direction;
		Person->GetAimRay(From, Direction);
		Local->SetControlRotation((Target - From).Rotation());
	}
}

void FBCSliceBot::MoveAll(const FVector& Spot, const FVector& Look)
{
	const APawn* Me = Mine();
	const FVector Away = (Spot - Look).GetSafeNormal2D();
	int32 Behind = 0;
	const auto Everybody = World()->GetGameState()->PlayerArray;
	for (const APlayerState* State : Everybody)
	{
		APawn* Person = BCMissionWorld::PersonOf(State);
		Behind += Person && Person != Me ? 1 : 0;
		MoveOne(Person, Person == Me ? Spot : Spot + Away * (90.0 * Behind), Look);
	}
	Moved = Clock();
}

void FBCSliceBot::MoveOne(APawn* Person, FVector Feet, const FVector& Look) const
{
	IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person);
	if (!Body)
	{
		return;
	}
	if (IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(BCMissionWorld::VehicleOf(Person)))
	{
		Car->TryExit(Person, true);
	}
	BCMissionWorld::HasFloor(World(), Feet);
	Feet = BCMissionWorld::FreeSpot(World(), Feet, Person);
	Body->TeleportCharacter(Feet + FVector(0.0, 0.0, 96.0), (Look - Feet).GetSafeNormal2D().Rotation());
}

APawn* FBCSliceBot::BringCar(const FVector& Near) const
{
	UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(World());
	if (!Vehicles)
	{
		return nullptr;
	}
	APawn* Close = Vehicles->FindVehicle(Near, 2500.f);
	const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Close);
	if (Car && !BCMissionWorld::IsWrecked(Close) && !Car->GetOccupant(0) && !Car->IsTeam())
	{
		return Close;
	}
	FVector Where = Near;
	float Yaw = 0.f;
	BCMissionWorld::Ground(World(), Where, EBCPlaceSlot::Road, Yaw, true);
	FBCVehicleSpawn Spawn;
	Spawn.Model = TEXT("ford_v8_b400");
	Spawn.Transform = FTransform(FRotator(0.0, Yaw, 0.0), Where + FVector(0.0, 0.0, 30.0));
	return Vehicles->SpawnVehicle(Spawn);
}

// ---------------------------------------------------------------- the course

void FBCSliceBot::MeasurePolice()
{
	const APlayerState* Me = Player() ? ToRawPtr(Player()->PlayerState) : nullptr;
	const IBCLawPlayerInterface* File = Me ? IBCLawPlayerInterface::Get(Me) : nullptr;
	if (!File)
	{
		return;
	}
	const double Now = Clock();
	float Metres = 0.f;
	float Bearing = 0.f;
	if (File->GetStars() >= 1.f)
	{
		StarsAt = StarsAt > 0.0 ? StarsAt : Now;
		OfficerAt = OfficerAt <= 0.0 && File->GetLawWarning(Metres, Bearing) ? Now : OfficerAt;
	}
	else if (StarsAt > 0.0)
	{
		// No verdict: numbers only.
		UE_LOG(LogBC, Display, TEXT("SLICE measured: the stars fell %.0f s after they came, the first officer was near after %.0f s"), Now - StarsAt, OfficerAt > 0.0 ? OfficerAt - StarsAt : -1.0);
		StarsAt = OfficerAt = 0.0;
	}
}

bool FBCSliceBot::Tick()
{
	const double Real = FPlatformTime::Seconds();
	if (Began < 0.0)
	{
		Began = Real;
		PhaseReal = Real;
	}
	if (Real - Began > WholeLimit && Phase != EPhase::End)
	{
		Say(false, TEXT("the test took too long"));
		Go(EPhase::End);
	}
	if (Phase != EPhase::Open && Phase != EPhase::End && (!World() || !World()->GetGameState() || !Player()))
	{
		Say(false, TEXT("the game went away"));
		Go(EPhase::End);
	}
	switch (Phase)
	{
	case EPhase::Open:
		TickOpen(Real);
		break;
	case EPhase::Ready:
		TickReady();
		break;
	case EPhase::Friend:
		TickFriend(Real);
		break;
	case EPhase::Offer:
		TickOffer();
		break;
	case EPhase::Mission:
		if (bGuest)
		{
			TickWatching();
		}
		else
		{
			TickMission();
			MeasurePolice();
		}
		break;
	case EPhase::Drive:
		TickDrive();
		break;
	case EPhase::Cell:
		TickCell();
		break;
	case EPhase::Prison:
		TickPrison();
		break;
	case EPhase::End:
		return TickEnd(Real);
	}
	return false;
}

void FBCSliceBot::Go(EPhase Next)
{
	ReleaseAll();
	if (Next == EPhase::End && Phase != EPhase::End && FApp::CanEverRender())
	{
		// One picture of how it ended, whatever came out.
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("SliceEnd_%s_%s.png"), *TestName.RightChop(9), bGuest ? TEXT("guest") : TEXT("host")), true, false);
	}
	Phase = Next;
	PhaseReal = FPlatformTime::Seconds();
	Since = Clock();
	Part = 0;
}

void FBCSliceBot::NextPart()
{
	++Part;
	Since = Clock();
}

void FBCSliceBot::TickOpen(double Real)
{
	if (!bGuest && !bOpened)
	{
		bOpened = true;
		const TCHAR* const SliceTestMap = Course == EBCSliceWay::Opening ? StoryStage : BankStage;
		if (!FPackageName::DoesPackageExist(SliceTestMap))
		{
			Say(false, FString::Printf(TEXT("the map %s exists. Build it: build_all.run(['slice']) in the editor"), SliceTestMap));
			Go(EPhase::End);
			return;
		}
		const FString Command = FString(TEXT("Open ")) + SliceTestMap + TEXT("?game=/Script/BCOnline.BCOnlineGameMode") + (bTwo ? TEXT("?listen") : TEXT(""));
		GEngine->Exec(World(), *Command);
		return;
	}
	const bool bHere = World() && BCTestMap::IsSlice(World()) && Mine() && Clock() > 3.0;
	if (bHere || Real - PhaseReal > 180.0)
	{
		Say(bHere, bGuest ? TEXT("joins the host and has a body") : TEXT("the map opens and the player has a body"));
		Go(bHere ? EPhase::Ready : EPhase::End);
	}
}

void FBCSliceBot::TickReady()
{
	const double T = Clock() - Since;
	const APawn* Me = Mine();
	if (!Me)
	{
		return;
	}
	if (Part == 0 && T > 4.0)
	{
		Say(FMath::Abs(Me->GetVelocity().Z) < 10.0, TEXT("stands on the ground"));
		Start = Me->GetActorLocation();
		Press(EKeys::W);
		Part = 1;
	}
	else if (Part == 1 && T > 5.6)
	{
		ReleaseAll();
		const double Way = FVector::Dist2D(Me->GetActorLocation(), Start);
		Say(Way > 80.0, FString::Printf(TEXT("W walks (%.0f cm)"), Way));
		if (!bGuest && Course != EBCSliceWay::Opening)
		{
			const FBCPlace* Place = Bank();
			const FVector Middle = Place ? Place->Transform.GetLocation() : FVector::ZeroVector;
			Say(Place != nullptr, TEXT("the bank is in the map data"));
			Say(NearestMark(TEXT("work"), Middle, 5000.0) && NearestMark(TEXT("safe"), Middle, 5000.0), TEXT("it has a teller's place and a safe"));
		}
		const EPhase First = Course == EBCSliceWay::Drive ? EPhase::Drive : EPhase::Offer;
		Go(bGuest ? (Course == EBCSliceWay::Cell ? EPhase::Prison : EPhase::Mission) : (bTwo ? EPhase::Friend : First));
	}
}

void FBCSliceBot::TickFriend(double Real)
{
	if (Part == 0)
	{
		int32 Lag = 50;
		FParse::Value(FCommandLine::Get(), TEXT("BCLag="), Lag);
		const FString Arguments = FString::Printf(
			TEXT("\"%s\" 127.0.0.1?Cast=%s -game -BCGuest -BCSkipTitle -PktLag=%d -PktIncomingLagMin=%d -PktIncomingLagMax=%d -PktLoss=1 -unattended -nosound -nosplash %s -abslog=\"%s\" -ExecCmds=\"Automation RunTests %s;Quit\""),
			*FPaths::ConvertRelativePathToFull(FPaths::GetProjectFilePath()), Course == EBCSliceWay::Opening ? TEXT("clyde") : TEXT("bonnie"), Lag, Lag, Lag,
			FApp::CanEverRender() ? TEXT("-windowed -ResX=960 -ResY=540 -WinX=200 -WinY=300") : TEXT("-nullrhi"),
			*FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Logs/SliceGuest.log")), *TestName);
		GuestGame = FPlatformProcess::CreateProc(FPlatformProcess::ExecutablePath(), *Arguments, true, false, false, nullptr, 0, nullptr, nullptr);
		Part = 1;
		return;
	}
	int32 People = 0;
	for (const APlayerState* State : World()->GetGameState()->PlayerArray)
	{
		People += BCMissionWorld::PersonOf(State) ? 1 : 0;
	}
	if (Part == 1 && (People > 1 || Real - PhaseReal > 200.0))
	{
		Say(People > 1, TEXT("the second player joins (its log: Saved/Logs/SliceGuest.log)"));
		Part = 2;
		Since = Clock();
	}
	else if (Part == 2 && Clock() - Since > 12.0)
	{
		// The guest has made its own first steps by now.
		Go(Course == EBCSliceWay::Cell ? EPhase::Cell : EPhase::Offer);
	}
}

void FBCSliceBot::TickOffer()
{
	UBCMissionsComponent* Missions = UBCMissionsComponent::Get(Player());
	const FName Id = BCTestMap::GetSliceMission(World());
	const FBCMissionOffer* Offer = Missions ? Missions->GetOffers().FindByPredicate([Id](const FBCMissionOffer& Item) { return Item.Id == Id; }) : nullptr;
	const double T = Clock() - Since;
	if (const ABCMissionRun* Taken = Run())
	{
		if (Course == EBCSliceWay::Opening)
		{
			Say(true, FString::Printf(TEXT("the story begins by itself after %.0f s"), Clock() - Since));
			const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Mine());
			Say(Body && Body->GetCastId() == TEXT("bonnie"), TEXT("the player is Bonnie"));
			if (bTwo)
			{
				Say(Taken->Members.Num() > 1, TEXT("the friend who came late is in the story too"));
				Say(Cast<IBCCharacterInterface>(Taken->FindActor(TEXT("clyde"))) != nullptr, TEXT("there is a Clyde, and the friend plays him"));
			}
			Stage = INDEX_NONE;
			StageSince = Clock();
			Go(EPhase::Mission);
			return;
		}
		// From part 4 on it needed Enter, or had to be started directly.
		Say(Part < 4, Part < 4 ? FString(TEXT("E at the giver begins the job, without a page")) : TEXT("E at the giver begins the job, without a page. It needed more than that. At the giver: ") + Seen);
		SayPaid();
		if (bTwo)
		{
			Say(Taken->Members.Num() > 1, TEXT("the friend beside them is in it too"));
		}
		Stage = INDEX_NONE;
		StageSince = Clock();
		Go(EPhase::Mission);
		return;
	}
	if (Course == EBCSliceWay::Opening)
	{
		// Nobody has to be asked: the game begins with it.
		if (T > 60.0)
		{
			Say(false, TEXT("the story begins by itself"));
			Go(EPhase::End);
		}
		return;
	}
	const AActor* Giver = Offer ? Offer->Giver.Get() : nullptr;
	if (Part == 0)
	{
		if (Offer && !Giver && T > 1.0 && Clock() - Moved > 8.0)
		{
			// Whoever offers a job is made when somebody comes within 140 m. The mark leads there; the test goes at once.
			FVector Place = Offer->Position;
			float Yaw = 0.f;
			BCMissionWorld::Ground(World(), Place, EBCPlaceSlot::Open, Yaw, false);
			MoveAll(Place + FVector(300.0, 300.0, 0.0), Place);
		}
		// Where a player looks they come walking out of a house: first they have to stand where they wait.
		if ((Giver && Offer->Refusal.IsEmpty() && Giver->GetVelocity().Size2D() < 10.0) || T > 45.0)
		{
			Say(Offer != nullptr, TEXT("the job is offered"));
			Say(Giver != nullptr, TEXT("the one who offers it is there ") + (Offer ? Offer->Refusal : FString()));
			if (Giver)
			{
				MoveAll(Giver->GetActorLocation() + Giver->GetActorForwardVector() * 140.0 - FVector(0.0, 0.0, 90.0), Giver->GetActorLocation());
			}
			Part = 1;
			Since = Clock();
		}
		return;
	}
	if (Giver)
	{
		LookAt(Giver->GetActorLocation() + FVector(0.0, 0.0, 30.0));
	}
	if (Part == 1 && T > 1.8)
	{
		Seen = PromptText();
		Press(EKeys::E);
		Part = 2;
	}
	else if (Part == 2 && T > 1.9)
	{
		Release(EKeys::E);
		Part = 3;
	}
	else if (Part == 3 && T > 5.0)
	{
		TapPage(EKeys::Enter);
		Part = 4;
	}
	else if (Part == 4 && T > 9.0)
	{
		if (Missions)
		{
			Missions->StartMission(Id, Player()->PlayerState);
		}
		Part = 5;
	}
	else if (Part == 5 && T > 25.0)
	{
		Say(false, TEXT("the mission starts. At the giver: ") + Seen);
		Go(EPhase::End);
	}
}

// ---------------------------------------------------------------- the host plays

void FBCSliceBot::TickMission()
{
	ABCMissionRun* Now = Run();
	if (!Now || Now->Phase == EBCRunPhase::Passed || Now->Phase == EBCRunPhase::Over)
	{
		const UBCMissionsComponent* Missions = UBCMissionsComponent::Get(Player());
		const bool bPassed = Missions && Missions->IsMissionDone(BCTestMap::GetSliceMission(World()));
		if (bPassed || !Now || Clock() - StageSince > 60.0)
		{
			if (bPassed && Course != EBCSliceWay::Opening && !SayPaid())
			{
				return;
			}
			CloseStep();
			Say(bPassed, TEXT("the job is done and paid"));
			Go(EPhase::End);
		}
		return;
	}
	if (Now->Phase == EBCRunPhase::Failed && ArrestPart > 0 && Now->Ballot.Kind == EBCBallotKind::Retry)
	{
		// Arrested: "Try again", and from the checkpoint as after a death.
		if (ArrestPart < 50)
		{
			ArrestPart = 50;
			Say(true, TEXT("after an arrest the job offers to try again"));
		}
		// Every tick until it is heard. Once it plays again, PlayArrest begins the step anew.
		Answer(*Now, 0);
		return;
	}
	if (Now->Phase == EBCRunPhase::Failed)
	{
		// Enough to tell a fall through the ground from a blow or a car.
		const APawn* Me = Mine();
		const FVector At = Me ? Me->GetActorLocation() : FVector::ZeroVector;
		const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World());
		const double Above = Me && Map && Map->IsReady() ? At.Z - Map->GetGroundHeight(At.X, At.Y) : 0.0;
		const APawn* Ride = BCMissionWorld::VehicleOf(Me);
		Say(false, FString::Printf(TEXT("the mission goes on. It failed at stage %d after %.1f s, %s: %s [at %s, %.0f cm above the land, falling %.0f cm/s, condition %d, %s, car at %.0f%%]"), Stage, Clock() - StageSince, *Name, *Now->Result.Text,
			*At.ToCompactString(), Above, Me ? -Me->GetVelocity().Z : 0.0, Me ? static_cast<int32>(BCMissionWorld::ConditionOf(Me)) : -1, Ride ? TEXT("in a car") : TEXT("on foot"), Ride ? BCMissionWorld::VehicleHealth(Ride) * 100.f : 0.f));
		Go(EPhase::End);
		return;
	}
	const FBCStageDef* Def = Now->GetStage();
	if (Now->Phase == EBCRunPhase::Playing && Now->Ballot.Kind == EBCBallotKind::Wait)
	{
		// The night has to be waited for. Everything else goes on at once: the test does not wait for noon.
		const FBCMissionDef* Whole = Now->GetDef();
		const bool bNight = Whole && Whole->Stages.IsValidIndex(Now->WaitingStage) && Whole->Stages[Now->WaitingStage].Hour > 20.f;
		Answer(*Now, bNight ? 0 : 1);
		StageSince = Clock();
		return;
	}
	if (Now->Phase != EBCRunPhase::Playing || !Def || Def->IsControl())
	{
		return;
	}
	if (Now->StageIndex != Stage)
	{
		CloseStep();
		Stage = Now->StageIndex;
		StageSince = Clock();
		Part = 0;
		Tries = 0;
		Drawer = INDEX_NONE;
		Vehicle.Reset();
		Piece.Reset();
		bHelped = false;
		Doubt.Reset();
		Name = StageWord(*Def) + TEXT(": ") + (Def->Type == EBCStageType::Choice ? Now->Ballot.Question : Now->GetObjectiveText());
		return;
	}
	if (PlayArrest(*Now))
	{
		return;
	}
	if (Phase != EPhase::Mission)
	{
		return;
	}
	if (WatchWay(*Now))
	{
		return;
	}
	Play(*Now, *Def);
	if (Def->Type == EBCStageType::Rob && !bPictured && Clock() - StageSince > 4.0 && FApp::CanEverRender())
	{
		bPictured = true;
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("SliceMoney_%s.png"), bGuest ? TEXT("guest") : TEXT("host")), true, false);
	}
	const double Limit = LimitOf(*Def);
	if (Clock() - StageSince > Limit && Now->Phase == EBCRunPhase::Playing && Now->StageIndex == Stage)
	{
		bHelped = true;
		Doubt = FString::Printf(TEXT("not done after %.0f s, %s. "), Limit, *PromptText()) + Doubt;
		StageSince = Clock();
		Now->DebugCompleteStage(PickOption(*Def));
	}
}

bool FBCSliceBot::SayPaid()
{
	const ABCPlayerState* Me = Player() ? Player()->GetPlayerState<ABCPlayerState>() : nullptr;
	if (!Me)
	{
		return true;
	}
	if (MoneyBefore < 0)
	{
		// The first call, when the job begins, only looks into the pocket.
		MoneyBefore = Me->Money;
		return false;
	}
	if (DoneAt < 0.0)
	{
		DoneAt = Clock();
	}
	if (Clock() - DoneAt < 3.0)
	{
		// A guest hears of the money a moment after the end.
		return false;
	}
	Say(Me->Money > MoneyBefore, FString::Printf(TEXT("has been paid: $%.2f before the job, $%.2f after it"), MoneyBefore / 100.0, Me->Money / 100.0));
	return true;
}

bool FBCSliceBot::WatchWay(const ABCMissionRun& Now)
{
	UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Player());
	if (!Screen || !FApp::CanEverRender() || !FSlateApplication::IsInitialized() || !FSlateApplication::Get().IsActive())
	{
		// Nothing is painted.
		return false;
	}
	FVector At = FVector::ZeroVector;
	double Age = 0.0;
	if (Screen->GetPage() == EBCUIPage::None && Screen->GetGoalPainted(3, At, Age) && Age < 0.3)
	{
		WayAt = At;
		WayStage = Stage;
	}
	if (WayDone == Stage)
	{
		return false;
	}
	if (!Now.Markers.ContainsByPredicate([](const FBCMissionMarker& One) { return One.Kind != EBCMarkerKind::Danger; }))
	{
		// Talks and questions have no place.
		return false;
	}
	static const TCHAR* const Names[] = { TEXT("the compass"), TEXT("the small map"), TEXT("the big map"), TEXT("the mark in the world") };
	const auto Judge = [&](int32 Where)
	{
		FVector Place = FVector::ZeroVector;
		double Old = 0.0;
		if (!Screen->GetGoalPainted(Where, Place, Old) || Old > 0.5)
		{
			WayFaults += FString::Printf(TEXT("%s shows nothing; "), Names[Where]);
			return;
		}
		// Each must name a place of this step, and all of them the same one.
		const bool bOfStep = Now.Markers.ContainsByPredicate([&Place](const FBCMissionMarker& One)
		{
			const FVector Real = One.Actor ? One.Actor->GetActorLocation() : FVector(One.Position);
			return One.Kind != EBCMarkerKind::Danger && FVector::Dist2D(Real, Place) < 500.0;
		});
		if (!bOfStep || (Where > 0 && FVector::Dist2D(Place, WayFirst) > 500.0))
		{
			WayFaults += FString::Printf(TEXT("%s shows another place; "), Names[Where]);
		}
		WayFirst = Where == 0 ? Place : WayFirst;
	};
	if (WayPart == 0)
	{
		if (Clock() - StageSince < 1.2 || Screen->GetPage() != EBCUIPage::None)
		{
			return false;
		}
		WayFaults.Reset();
		Judge(0);
		Judge(1);
		Judge(3);
		if (!bTwo)
		{
			// With two the world does not stop for a page.
			ReleaseAll();
			Screen->OpenPage(EBCUIPage::Map);
			WayPart = 1;
			WaySince = FPlatformTime::Seconds();
			return true;
		}
	}
	else
	{
		if (FPlatformTime::Seconds() - WaySince < 0.8)
		{
			return true;
		}
		Judge(2);
		Screen->ClosePage(EBCUIPage::Map);
	}
	WayPart = 0;
	WayDone = Stage;
	Say(WayFaults.IsEmpty(), (WayFaults.IsEmpty() ? FString(TEXT("compass, maps and the mark in the world name the same place: ")) : TEXT("the way to go: ") + WayFaults) + Name);
	return false;
}

void FBCSliceBot::CloseStep()
{
#if !UE_BUILD_SHIPPING
	if (FString Wrong; Stage != INDEX_NONE && World() && Player() && BCMissionWorld::ConditionOf(Mine()) == EBCCondition::Able && !FBCNextCheck::StandsWell(*World(), *Player(), Wrong))
	{
		Say(false, FString::Printf(TEXT("the ground after stage %d: %s"), Stage, *Wrong));
	}
#endif
	if (Stage != INDEX_NONE && WayStage == Stage && !bHelped && Mine())
	{
		const FBCMissionDef* Whole = Run() ? Run()->GetDef() : nullptr;
		if (Whole && Whole->Stages.IsValidIndex(Stage) && Whole->Stages[Stage].Type == EBCStageType::Goto)
		{
			const double Off = FVector::Dist2D(Mine()->GetActorLocation(), WayAt) / 100.0;
			Say(Off < 25.0, FString::Printf(TEXT("whoever goes to the mark gets there: the step was done %.0f m from it"), Off));
		}
	}
	WayPart = 0;
	ReleaseAll();
	if (const ABCMissionRun* Now = Run(); Now && Stage != INDEX_NONE && Now->LostParts > LostSeen)
	{
		// The time ran out, and the story went on another way. That is not done.
		bHelped = true;
		Doubt += TEXT("lost, and the story goes on without it. ") + Seen;
	}
	LostSeen = Run() ? Run()->LostParts : 0;
	if (Stage != INDEX_NONE && bHelped)
	{
		CloseWrongPage();
	}
	if (Stage != INDEX_NONE)
	{
		Say(!bHelped, bHelped ? Name + TEXT("  [") + Doubt + TEXT("]") : Name);
	}
	Stage = INDEX_NONE;
}

FString FBCSliceBot::StageWord(const FBCStageDef& Def)
{
	switch (Def.Type)
	{
	case EBCStageType::Interact:
		return TEXT("use");
	case EBCStageType::Photograph:
		return TEXT("look at");
	case EBCStageType::Choice:
		return TEXT("choose");
	case EBCStageType::HoldUp:
		return TEXT("hold up");
	case EBCStageType::Rob:
		return TEXT("rob");
	case EBCStageType::Enter:
		return TEXT("get in");
	case EBCStageType::Escape:
		return TEXT("lose the law");
	case EBCStageType::Dialogue:
		return TEXT("listen");
	case EBCStageType::Cutscene:
		return TEXT("watch");
	case EBCStageType::Collect:
		return TEXT("collect");
	case EBCStageType::Race:
	case EBCStageType::Lose:
		return TEXT("drive");
	case EBCStageType::Goto:
		return TEXT("go");
	case EBCStageType::Sneak:
		return TEXT("sneak");
	case EBCStageType::Minigame:
		return TEXT("open");
	default:
		return TEXT("stage");
	}
}

double FBCSliceBot::LimitOf(const FBCStageDef& Def)
{
	switch (Def.Type)
	{
	case EBCStageType::Dialogue:
	case EBCStageType::Cutscene:
		return 120.0;
	case EBCStageType::Race:
	case EBCStageType::Collect:
		return 75.0;
	case EBCStageType::Escape:
		// The police come in waves: a search has to run out, and a second wave may come in between.
		return 200.0;
	case EBCStageType::Rob:
		return 90.0;
	case EBCStageType::Survive:
	case EBCStageType::Wait:
		return Def.Seconds + 40.0;
	default:
		return 50.0;
	}
}

int32 FBCSliceBot::PickOption(const FBCStageDef&) const
{
	// The bank asks nothing. In the chapters the first answer will do.
	return 0;
}

void FBCSliceBot::Answer(const ABCMissionRun& Now, int32 Option)
{
	if (AnsweredBallot != Now.Ballot.Serial)
	{
		AnsweredBallot = Now.Ballot.Serial;
		AnswerSince = Clock();
		AnswerPart = 0;
		return;
	}
	const double T = Clock() - AnswerSince;
	static const FKey Keys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four };
	if (AnswerPart == 0 && T > 1.5)
	{
		TapPage(Keys[FMath::Clamp(Option, 0, 3)]);
		AnswerPart = 1;
	}
	else if (AnswerPart == 1 && T > 4.5)
	{
		// Something may lie over the question: away with it, and once more with the key.
		const APlayerState* Voter = Player()->PlayerState;
		AnswerPart = 2;
		if (Now.Ballot.Kind != EBCBallotKind::None && !Now.Ballot.Votes.ContainsByPredicate([Voter](const FBCMissionVote& Vote) { return Vote.Player == Voter; }))
		{
			CloseWrongPage();
		}
	}
	else if (AnswerPart == 2 && T > 5.5)
	{
		AnswerPart = 3;
		const APlayerState* Voter = Player()->PlayerState;
		if (Now.Ballot.Kind != EBCBallotKind::None && !Now.Ballot.Votes.ContainsByPredicate([Voter](const FBCMissionVote& Vote) { return Vote.Player == Voter; }))
		{
			TapPage(Keys[FMath::Clamp(Option, 0, 3)]);
		}
	}
	else if (AnswerPart == 3 && T > 8.5)
	{
		AnswerPart = 4;
		const APlayerState* Me = Player()->PlayerState;
		if (Now.Ballot.Kind != EBCBallotKind::None && !Now.Ballot.Votes.ContainsByPredicate([Me](const FBCMissionVote& Vote) { return Vote.Player == Me; }))
		{
			Doubt = TEXT("the number key did not answer, a direct vote did");
			bHelped = true;
			if (bGuest)
			{
				Say(false, TEXT("answers a question with the number key"));
			}
			if (UBCMissionPlayerComponent* Component = UBCMissionPlayerComponent::Get(Player()))
			{
				Component->ServerVote(Now.Serial, Now.Ballot.Serial, static_cast<uint8>(Option));
			}
		}
	}
}

void FBCSliceBot::Play(ABCMissionRun& Now, const FBCStageDef& Def)
{
	if (!Mine() || BCMissionWorld::ConditionOf(Mine()) != EBCCondition::Able)
	{
		Doubt = TEXT("the player is down");
		return;
	}
	switch (Def.Type)
	{
	case EBCStageType::Choice:
		Answer(Now, PickOption(Def));
		break;
	case EBCStageType::Interact:
		PlayUse(Now, Def);
		break;
	case EBCStageType::Dialogue:
		PlayTalk(Now, Def);
		break;
	case EBCStageType::Goto:
	case EBCStageType::Sneak:
		PlayGoto(Now, Def);
		break;
	case EBCStageType::Minigame:
		PlayGame(Now, Def);
		break;
	case EBCStageType::Photograph:
		PlayLook(Now);
		break;
	case EBCStageType::HoldUp:
		PlayHoldUp(Now, Def);
		break;
	case EBCStageType::Rob:
		PlayRob(Now, Def);
		break;
	case EBCStageType::Enter:
	case EBCStageType::Steal:
		PlayEnter(&Now, &Def);
		break;
	case EBCStageType::Collect:
		PlayCollect(Now, Def);
		break;
	case EBCStageType::Race:
		PlayRace(Now);
		break;
	case EBCStageType::Lose:
		PlayLose(Now, Def);
		break;
	case EBCStageType::Escape:
		PlayEscape();
		break;
	default:
		break;
	}
}

void FBCSliceBot::SeatFriends() const
{
	IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(BCMissionWorld::VehicleOf(Mine()));
	const APawn* Me = Mine();
	int32 Seat = 1;
	for (const APlayerState* State : World()->GetGameState()->PlayerArray)
	{
		APawn* Person = BCMissionWorld::PersonOf(State);
		if (Car && Person && Person != Me && !BCMissionWorld::VehicleOf(Person) && Seat < Car->GetNumSeats())
		{
			// Seats are taken from beside the car.
			if (IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person))
			{
				Body->TeleportCharacter(Car->GetDoorTransform(Seat).GetLocation() + FVector(0.0, 0.0, 40.0), Person->GetActorRotation());
			}
			Car->TryEnter(Person, Seat);
			++Seat;
		}
	}
}

void FBCSliceBot::PlayGoto(const ABCMissionRun& Now, const FBCStageDef& Def)
{
	const double T = Clock() - StageSince;
	if (Def.bInVehicle)
	{
		if (Part == 0)
		{
			if (!BCMissionWorld::VehicleOf(Mine()))
			{
				// Seats are taken from beside the car: first there, then in.
				Vehicle = BringCar(Mine()->GetActorLocation());
				if (const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Vehicle.Get()))
				{
					const FVector Door = Car->GetDoorTransform(0).GetLocation();
					MoveOne(Mine(), Door + (Door - Vehicle->GetActorLocation()).GetSafeNormal2D() * 60.0 - FVector(0.0, 0.0, 60.0), Vehicle->GetActorLocation());
				}
			}
			Moved = Clock();
			Part = 5;
		}
		else if (Part == 5 && Clock() - Moved > 1.0)
		{
			if (IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Vehicle.Get()); Car && !BCMissionWorld::VehicleOf(Mine()))
			{
				Car->TryEnter(Mine(), 0);
			}
			SeatFriends();
			Part = 1;
		}
		else if (Part == 1 && T > 6.0)
		{
			if (!BCMissionWorld::VehicleOf(Mine()))
			{
				Doubt = TEXT("could not get into a car");
				Part = T < 35.0 ? 0 : 2;
				return;
			}
			if (!TryWheel())
			{
				StageSince = FMath::Max(StageSince, Clock() - 20.0);
				return;
			}
			// Those who were too late for the first try.
			SeatFriends();
			if (APawn* Car = BCMissionWorld::VehicleOf(Mine()))
			{
				Car->SetActorLocation(Now.Goal + FVector(0.0, 0.0, 60.0), false, nullptr, ETeleportType::ResetPhysics);
			}
			Part = 2;
		}
		return;
	}
	if (Part == 0)
	{
		// The way there is not the test. The last metres are.
		const double Away = (Def.Radius > 0.f ? FMath::Max(2.5f, Def.Radius) : 8.f) * 100.0 + 250.0;
		const FBCPlace* Place = Bank();
		const FVector Chest(0.0, 0.0, 120.0);
		FVector Best = Now.Goal + FVector(Away, 0.0, 0.0);
		for (int32 Turn = 0; Turn < 8; ++Turn)
		{
			FVector Spot = Now.Goal + FRotator(0.0, (Turn + Tries * 3) * 45.0, 0.0).Vector() * Away;
			if (BCMissionWorld::HasFloor(World(), Spot) && !(Place && Place->Contains(Spot, 60.f)) && !World()->LineTraceTestByChannel(Spot + Chest, Now.Goal + Chest, ECC_Visibility))
			{
				Best = Spot;
				break;
			}
		}
		MoveAll(Best, Now.Goal);
		Part = 1;
	}
	else if (Part == 1 && T > 1.5)
	{
		LookAt(Now.Goal + FVector(0.0, 0.0, 100.0));
		Press(EKeys::W);
		if (T > 14.0)
		{
			ReleaseAll();
			CloseWrongPage();
			if (Tries == 0)
			{
				// Once more from another side before anybody is lifted.
				++Tries;
				StageSince = Clock();
				Part = 0;
				return;
			}
			Doubt = TEXT("walking did not get there, put there");
			bHelped = true;
			MoveAll(Now.Goal, Now.Goal + FVector(100.0, 0.0, 0.0));
			Part = 2;
		}
	}
}

void FBCSliceBot::PlayUse(const ABCMissionRun& Now, const FBCStageDef& Def)
{
	const bool bPerson = !Def.Key.IsNone();
	const AActor* Thing = nullptr;
	if (bPerson)
	{
		Thing = Now.FindActor(Def.Key);
	}
	else
	{
		Thing = Now.UsePoint.Get();
	}
	if (Now.UseDone == 1)
	{
		return; // they are talking about it
	}
	if (!Thing)
	{
		Doubt = bPerson ? TEXT("the person is not there") : TEXT("there is nothing to use");
		if (Clock() - StageSince > 3.0 && Clock() - Moved > 12.0)
		{
			// People exist only where somebody is near: to the mark, as anybody would go.
			const FVector Mark = Now.Markers.Num() > 0 ? FVector(Now.Markers[0].Position) : Now.Goal;
			MoveAll(Mark + FVector(0.0, 160.0, 0.0), Mark);
		}
		return;
	}
	const FVector There = Thing->GetActorLocation();
	const double T = Clock() - Moved;
	if (Part == 0)
	{
		const FVector Feet = There - FVector(0.0, 0.0, bPerson ? 90.0 : 0.0);
		const FVector Side = bPerson ? Thing->GetActorForwardVector() * 130.0 : (Mine()->GetActorLocation() - There).GetSafeNormal2D() * 70.0;
		// In front of it, at the counter if there is one, then from the other side.
		const FBCMark* Counter = bPerson ? NearestMark(TEXT("counter"), There, 260.0) : nullptr;
		FVector Spot = Feet + (Tries % 2 == 0 ? Side : -Side);
		if (Counter && Tries % 2 == 0)
		{
			Spot = Counter->Location;
		}
		MoveAll(Spot, There);
		Part = 1;
		return;
	}
	LookAt(There + FVector(0.0, 0.0, bPerson ? 35.0 : 60.0));
	const double Hold = FMath::Max(0.f, Def.Hold);
	if (Part == 1 || Part == 2)
	{
		UseKey(T, 1.5, Hold > 0.0, Hold + 0.4);
	}
	else if (Part == 3 && T > 5.0 + Hold)
	{
		Doubt = TEXT("E did nothing, ") + Seen;
		CloseWrongPage();
		++Tries;
		Part = 0;
	}
}

void FBCSliceBot::PlayTalk(const ABCMissionRun& Now, const FBCStageDef& Def)
{
	if (Def.With.IsNone() || (Part > 0 && Clock() - Moved < 25.0) || Clock() - StageSince < 1.0)
	{
		return;
	}
	// They speak to somebody who comes up to them.
	const AActor* With = Now.FindActor(Def.With);
	const APawn* Me = Mine();
	if (!With)
	{
		Doubt = TEXT("the one to talk to is not there");
		const FVector Mark = Now.Markers.Num() > 0 ? FVector(Now.Markers[0].Position) : Me->GetActorLocation();
		MoveAll(Mark + FVector(0.0, 200.0, 0.0), Mark);
		Part = 1;
		return;
	}
	if (FVector::Dist(With->GetActorLocation(), Me->GetActorLocation()) > 400.0 && (BCMissionWorld::VehicleOf(Me) == nullptr || BCMissionWorld::VehicleOf(Me) != BCMissionWorld::VehicleOf(With)))
	{
		const FVector There = With->GetActorLocation();
		MoveAll(There + With->GetActorForwardVector() * (Tries % 2 == 0 ? 150.0 : -150.0) - FVector(0.0, 0.0, 90.0), There);
		++Tries;
	}
	Moved = Clock();
	Part = 1;
}

void FBCSliceBot::PlayLook(const ABCMissionRun& Now)
{
	if (Part == 0)
	{
		const FBCMark* Counter = NearestMark(TEXT("counter"), Now.Goal, 1500.0);
		MoveAll(Counter ? Counter->Location : Now.Goal + FVector(200.0, 0.0, 0.0), Now.Goal);
		Part = 1;
	}
	LookAt(Now.Goal + FVector(0.0, 0.0, 120.0));
}

void FBCSliceBot::PlayHoldUp(const ABCMissionRun& Now, const FBCStageDef& Def)
{
	const AActor* Target = Now.FindActor(Def.Key);
	if (!Target)
	{
		Doubt = TEXT("the guard is not there");
		return;
	}
	const FVector There = Target->GetActorLocation();
	if (Part == 0)
	{
		const FBCPlace* Place = Bank();
		const FVector Middle = Place ? Place->Transform.GetLocation() : Mine()->GetActorLocation();
		MoveAll(There + (Middle - There).GetSafeNormal2D() * 280.0 - FVector(0.0, 0.0, 60.0), There);
		Part = 1;
	}
	LookAt(There + FVector(0.0, 0.0, 25.0));
	const double T = Clock() - Moved;
	if (T > 1.2)
	{
		Press(EKeys::RightMouseButton);
	}
	const IBCCombatantInterface* Gun = IBCCombatantInterface::Get(Mine());
	if (T > 4.0 && Gun && !Gun->IsAimingWeapon())
	{
		Doubt = TEXT("the right button does not aim a gun");
		if (FMath::Fmod(T, 4.0) < 0.3)
		{
			// As a person would: let go and press it again.
			Release(EKeys::RightMouseButton);
		}
	}
}

void FBCSliceBot::PlayRob(const ABCMissionRun& Now, const FBCStageDef& Def)
{
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(World());
	const FName Where = Def.At.Id;
	const FBCRobberyView* Robbery = Economy ? Economy->GetRobberies().FindByPredicate([Where](const FBCRobberyView& View) { return View.Place == Where; }) : nullptr;
	const FBCPlace* Place = Bank();
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World());
	if (!Place || !Things)
	{
		Doubt = TEXT("no bank");
		return;
	}
	const AActor* Clerk = Now.FindActor(TEXT("frye"));
	const double T = Clock() - Moved;
	if (Part == 0)
	{
		const FVector Behind = Clerk ? Clerk->GetActorLocation() : Place->Transform.GetLocation();
		const FBCMark* Counter = NearestMark(TEXT("counter"), Behind, 1500.0);
		MoveAll(Counter ? Counter->Location : Behind, Behind);
		Part = 1;
		return;
	}
	if (Part == 1)
	{
		// The gun on the clerk, and nothing else: he fills the bag by himself, drawer after drawer.
		if (Clerk)
		{
			LookAt(Clerk->GetActorLocation() + FVector(0.0, 0.0, 25.0));
		}
		if (T > 1.0)
		{
			Press(EKeys::RightMouseButton);
			const IBCCombatantInterface* Gun = IBCCombatantInterface::Get(Mine());
			if (T > 4.0 && Gun && !Gun->IsAimingWeapon() && FMath::Fmod(T, 4.0) < 0.3)
			{
				// As a person would: let go and press it again.
				UE_LOG(LogBC, Display, TEXT("SLICE note: the right button is held and nobody aims, %.0f s"), T);
				Release(EKeys::RightMouseButton);
			}
		}
		const bool bFilled = Robbery && Robbery->Taken > 0 && Robbery->Taken >= FMath::RoundToInt64(Def.MinMoney * 100.0);
		if (bFilled || T > 40.0)
		{
			ReleaseAll();
			Say(Robbery != nullptr, TEXT("a gun pointed inside the bank begins the robbery"));
			Say(bFilled, FString::Printf(TEXT("the clerk fills the bag by himself while the gun points at him: $%.2f after %.0f s"), Robbery ? Robbery->Taken / 100.0 : 0.0, T));
			Part = 2;
			Drawer = INDEX_NONE;
			Tries = 0;
		}
		return;
	}
	if (Part != 2)
	{
		return;
	}
	const bool bEnough = Robbery && Robbery->Taken > 0 && Robbery->Taken >= FMath::RoundToInt64(Def.MinMoney * 100.0);
	if (Drawer != INDEX_NONE && T < 5.0 && !bEnough)
	{
		const FBCMark& Till = Place->Marks[Drawer];
		LookAt(Till.Location + FRotator(0.0, Till.Yaw, 0.0).Vector() * 60.0 + FVector(0.0, 0.0, 95.0));
		if (T > 1.2)
		{
			if (T < 1.35 && !Held.Contains(EKeys::E))
			{
				Seen = PromptText();
				Press(EKeys::E);
			}
			else if (T >= 1.35)
			{
				Release(EKeys::E);
			}
		}
		return;
	}
	ReleaseAll();
	int32 Next = Drawer + 1; // INDEX_NONE is -1
	while (Place->Marks.IsValidIndex(Next) && (Place->Marks[Next].Kind != TEXT("register") || (Things->GetMarkBits(Place->Marks[Next].Id) & 1) != 0))
	{
		++Next;
	}
	const bool bLast = !Place->Marks.IsValidIndex(Next);
	if (bEnough || (bLast && Tries > 0))
	{
		Say(bEnough, FString::Printf(TEXT("the drawers give the money: $%.2f of $%.2f, "), Robbery ? Robbery->Taken / 100.0 : 0.0, static_cast<double>(Def.MinMoney)) + Seen);
		const FVector Door = Place->GetDoorLocation();
		// 15 m along the street and not across it: over there stands the next house.
		const FVector Out = (Door - Place->Transform.GetLocation()).GetSafeNormal2D();
		const FVector Along(-Out.Y, Out.X, 0.0);
		const UBCBuildingService* Buildings = UBCBuildingService::Get(World());
		FVector Spot = Door + Out * 600.0 + Along * 1350.0;
		if (Buildings && Buildings->GetBuildingAt(Spot + FVector(0.0, 0.0, 100.0)))
		{
			Spot = Door + Out * 600.0 - Along * 1350.0;
		}
		MoveAll(Spot, Door);
		Part = 3;
	}
	else if (bLast)
	{
		++Tries;
		Drawer = INDEX_NONE;
	}
	else
	{
		Drawer = Next;
		const FBCMark& Till = Place->Marks[Next];
		MoveAll(Till.Location, Till.Location + FRotator(0.0, Till.Yaw, 0.0).Vector() * 100.0);
	}
}

void FBCSliceBot::PlayCollect(ABCMissionRun& Now, const FBCStageDef& Def)
{
	const double T = Clock() - Moved;
	if (Part > 0 && Piece.IsValid() && T < 3.2)
	{
		LookAt(Piece->GetActorLocation() + FVector(0.0, 0.0, 15.0));
		if (T > 1.0)
		{
			if (!Held.Contains(EKeys::E) && T < 1.08)
			{
				Seen = PromptText();
				Press(EKeys::E);
			}
			else if (T > 1.1)
			{
				Release(EKeys::E);
			}
		}
		return;
	}
	ReleaseAll();
	if (Piece.IsValid())
	{
		// Still there after a try.
		Doubt = TEXT("E does not pick it up, ") + Seen;
		CloseWrongPage();
		++Tries;
	}
	Piece.Reset();
	TArray<AActor*> Left;
	for (const FName Key : Def.Keys)
	{
		TArray<FBCMissionSlot*> Found;
		Now.FindSlots(Key, Found);
		for (const FBCMissionSlot* Slot : Found)
		{
			if (Slot->State == FBCMissionSlot::EState::Live && Slot->Actor.IsValid())
			{
				Left.Add(Slot->Actor.Get());
			}
		}
	}
	if (Left.Num() > 0)
	{
		Piece = Left[Tries % Left.Num()];
		const FVector There = Piece->GetActorLocation();
		const FVector Side = FRotator(0.0, 90.0 * Tries, 0.0).Vector();
		MoveAll(There + Side * 85.0, There);
		Part = 1;
	}
}

void FBCSliceBot::PlayRace(const ABCMissionRun& Now)
{
	APawn* Car = BCMissionWorld::VehicleOf(Mine());
	const double T = Clock() - StageSince;
	if (!bCompanySeen && Course == EBCSliceWay::Opening && T > 8.0)
	{
		bCompanySeen = true;
		const APawn* Theirs = BCMissionWorld::VehicleOf(Now.FindActor(bTwo ? TEXT("clyde") : TEXT("clyde_guest")));
		Say(Car && Theirs == Car, TEXT("Clyde rides along"));
	}
	const FBCMissionMarker* Gate = Now.Markers.FindByPredicate([](const FBCMissionMarker& Marker) { return Marker.Kind == EBCMarkerKind::Gate; });
	if (!Gate || T < 9.0 || Clock() - Moved < 3.0)
	{
		return;
	}
	// From gate to gate. Driving has a test of its own.
	Moved = Clock();
	const FVector There = Gate->Position;
	if (Car)
	{
		Car->SetActorLocation(There + FVector(0.0, 0.0, 60.0), false, nullptr, ETeleportType::ResetPhysics);
	}
	else
	{
		MoveAll(There, There + FVector(100.0, 0.0, 0.0));
	}
}

void FBCSliceBot::PlayLose(const ABCMissionRun& Now, const FBCStageDef& Def)
{
	const AActor* Hunter = Now.FindActor(Def.Key);
	APawn* Car = BCMissionWorld::VehicleOf(Mine());
	const double T = Clock() - StageSince;
	if (Part == 0 && (Hunter || T > 20.0))
	{
		Say(Hunter != nullptr, TEXT("somebody is after them"));
		Part = 1;
	}
	else if (Part == 1 && T > 8.0 && Hunter)
	{
		Part = 2;
		FVector Away = Hunter->GetActorLocation() + FVector(-32000.0, 0.0, 0.0);
		float Yaw = 0.f;
		BCMissionWorld::Ground(World(), Away, EBCPlaceSlot::Road, Yaw, true);
		if (Car)
		{
			Car->SetActorLocation(Away + FVector(0.0, 0.0, 60.0), false, nullptr, ETeleportType::ResetPhysics);
		}
		else
		{
			MoveAll(Away, Away + FVector(100.0, 0.0, 0.0));
		}
	}
}

void FBCSliceBot::PlayEnter(const ABCMissionRun* Now, const FBCStageDef* Def)
{
	const double T = Clock() - Moved;
	if (Part == 0 || !Vehicle.IsValid())
	{
		Vehicle = Now && Def && Def->Vehicle != TEXT("any") ? Cast<APawn>(Now->FindActor(Def->Vehicle)) : nullptr;
		if (Now && Def && Def->Vehicle == TEXT("any") && Tries == 0)
		{
			// "Get to the car": there is one with the mark over it. A car that the test brings would hide that there is none.
			Vehicle = Now->Markers.Num() > 0 ? Cast<APawn>(Now->Markers[0].Actor) : nullptr;
			Say(Vehicle.IsValid(), TEXT("a car of their own stands there and has the mark"));
		}
		if (!Vehicle.IsValid())
		{
			Vehicle = BringCar(Mine()->GetActorLocation());
		}
		const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Vehicle.Get());
		if (!Car)
		{
			Doubt = TEXT("there is no car");
			return;
		}
		const FVector Middle = Vehicle->GetActorLocation();
		const FVector Door = Car->GetDoorTransform(0).GetLocation();
		MoveAll(Door + (Door - Middle).GetSafeNormal2D() * 60.0 - FVector(0.0, 0.0, 60.0), Middle);
		Part = 1;
		return;
	}
	if (Part == 1)
	{
		LookAt(Vehicle->GetActorLocation() + FVector(0.0, 0.0, 60.0));
		if (T > 1.5)
		{
			Seen = PromptText();
			Press(EKeys::E);
			// With a sack in the arms: held, the sack goes in first. Tapped, one gets in.
			Part = Seen.Contains(TEXT("Put the sack")) ? 5 : 2;
		}
	}
	else if (Part == 5 && T > 2.6)
	{
		Release(EKeys::E);
		Part = 6;
	}
	else if (Part == 6 && T > 3.6)
	{
		LookAt(Vehicle->GetActorLocation() + FVector(0.0, 0.0, 60.0));
		const FString Second = PromptText();
		if (Second.Contains(TEXT("Put the sack")) && T < 6.0)
		{
			return;
		}
		Seen += TEXT(", then ") + Second;
		Press(EKeys::E);
		Moved = Clock() - 1.5;
		Part = 2;
	}
	else if (Part == 2 && T > 1.6)
	{
		Release(EKeys::E);
		Part = 3;
	}
	else if (Part == 3 && bTwo && Course == EBCSliceWay::Opening && T > 5.0 && BCMissionWorld::VehicleOf(Mine()) == Vehicle.Get())
	{
		// The friend has no hands of their own in this test.
		IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Vehicle.Get());
		int32 Seat = 1;
		const auto Everybody = World()->GetGameState()->PlayerArray;
		for (const APlayerState* State : Everybody)
		{
			APawn* Person = BCMissionWorld::PersonOf(State);
			if (Car && Person && Person != Mine() && !BCMissionWorld::VehicleOf(Person))
			{
				Car->TryEnter(Person, Seat++);
			}
		}
		Part = 4;
	}
	else if (Part == 3 && T > 9.0 && !BCMissionWorld::VehicleOf(Mine()))
	{
		Doubt = TEXT("E does not open the car, ") + Seen;
		CloseWrongPage();
		if (Tries++ == 0)
		{
			Part = 0;
			return;
		}
		bHelped = true;
		if (IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Vehicle.Get()))
		{
			Car->TryEnter(Mine(), 0);
		}
		Part = 4;
	}
}

void FBCSliceBot::PlayEscape()
{
	const double T = Clock() - StageSince;
	if (Part == 0)
	{
		// The wheel was tried on the way here.
		Part = 2;
	}
	else if (Part == 2 && T > 6.0)
	{
		const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World());
		if (const FBCPlace* Hideout = Things ? Things->FindPlace(TEXT("barrow_station")) : nullptr)
		{
			// Inside: whoever stands in the street before it is seen again by everybody who drives by.
			MoveAll(Hideout->Transform.GetLocation(), Hideout->GetDoorLocation());
		}
		Part = 3;
	}
	else if (Part == 3 && T > 165.0)
	{
		Doubt = FString::Printf(TEXT("heat was still %.1f after two and a half minutes in the hideout, taken away"), BCMissionWorld::HeatOf(Player()->PlayerState));
		bHelped = true;
		if (IBCLawInterface* Law = IBCLawInterface::Get(World()))
		{
			for (const APlayerState* State : World()->GetGameState()->PlayerArray)
			{
				Law->ClearHeat(State);
			}
		}
		Part = 4;
	}
}

void FBCSliceBot::PlayGame(ABCMissionRun& Now, const FBCStageDef& Def)
{
	const double T = Clock() - Moved;
	if (Part == 0)
	{
		const FBCPlace* Place = Bank();
		const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World());
		if (Def.At.Door.IsNone() && Place && Things)
		{
			// The safe comes after the door, which the first game has opened.
			bool bOpen = false;
			for (const FBCDoorInfo& Door : Place->Doors)
			{
				bOpen |= Door.Kind == TEXT("back") && Things->IsDoorOpen(Door.Id);
			}
			Say(bOpen, TEXT("the back door stands open"));
		}
		const FVector Side = (Mine()->GetActorLocation() - Now.Goal).GetSafeNormal2D();
		MoveAll(Now.Goal + Side * 60.0, Now.Goal);
		Doubt = TEXT("the lock game does not open");
		Part = 1;
	}
	else if (Part == 1 && T > 1.5 && IsValid(Now.GameSession))
	{
		Part = 2;
		Moved = Clock();
	}
	else if (Part == 2 && T > 2.5)
	{
		// It opened, and that is what counts here. The games have tests of their own.
		Part = 3;
		Now.DebugCompleteStage(0);
	}
}

// ---------------------------------------------------------------- at the wheel

void FBCSliceBot::TickDrive()
{
	if (!Mine())
	{
		return;
	}
	const APawn* Car = BCMissionWorld::VehicleOf(Mine());
	const double T = Clock() - Since;
	if (Route.IsEmpty())
	{
		if (!Car)
		{
			if (T > 40.0)
			{
				Say(false, TEXT("sits in a car. ") + Doubt);
				Go(EPhase::End);
				return;
			}
			PlayEnter(nullptr, nullptr);
			return;
		}
		if (T < 6.0)
		{
			return;
		}
		if (!bWheelTried)
		{
			if (WheelPart == 0)
			{
				Say(!bHelped, TEXT("E gets into the car. ") + Doubt);
			}
			TryWheel();
			return;
		}
		ReleaseAll();
		const UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(World());
		const FBCPlace* Place = Bank();
		const bool bRoad = Vehicles && Place && Vehicles->FindRoute(Car->GetActorLocation(), Place->GetDoorLocation(), Route) && Route.Num() > 2;
		Say(bRoad, FString::Printf(TEXT("there is a road to Grapevine (%d points)"), Route.Num()));
		if (!bRoad)
		{
			Go(EPhase::End);
			return;
		}
		// Eight hundred metres are enough to know.
		double Length = 0.0;
		for (int32 Index = 1; Index < Route.Num(); ++Index)
		{
			Length += FVector::Dist2D(Route[Index], Route[Index - 1]);
			if (Length > 80000.0)
			{
				Route.SetNum(Index + 1);
				break;
			}
		}
		RouteAt = 0;
		Stopped = Clock();
		Since = Clock();
		return;
	}
	if (!Car)
	{
		Say(false, TEXT("stays in the car"));
		Go(EPhase::End);
		return;
	}

	const FVector Here = Car->GetActorLocation();
	const double Speed = BCMissionWorld::SpeedOf(Car);
	// The nearest point, then one ahead to steer for.
	while (RouteAt + 1 < Route.Num() && FVector::DistSquared2D(Route[RouteAt + 1], Here) <= FVector::DistSquared2D(Route[RouteAt], Here))
	{
		++RouteAt;
	}
	int32 Aim = RouteAt;
	double Ahead = 0.0;
	const double Sight = 900.0 + Speed * 0.7;
	while (Aim + 1 < Route.Num() && Ahead < Sight)
	{
		Ahead += FVector::Dist2D(Route[Aim + 1], Route[Aim]);
		++Aim;
	}
	const double Left = FVector::Dist2D(Here, Route.Last());
	if (Left < 2500.0 || T > 240.0)
	{
		ReleaseAll();
		Say(Left < 2500.0, FString::Printf(TEXT("drives to the end with W, A, S, D: %.0f s, held up %d times, %.0f m left, car at %.0f%%"), T, Stops, Left * 0.01, BCMissionWorld::VehicleHealth(Car) * 100.f));
		Go(EPhase::End);
		return;
	}
	const double Off = FMath::FindDeltaAngleDegrees(Car->GetActorRotation().Yaw, (Route[Aim] - Here).Rotation().Yaw);
	const FKey Towards = Off > 0.0 ? EKeys::D : EKeys::A;
	const FKey Opposite = Off > 0.0 ? EKeys::A : EKeys::D;
	if (Clock() < BackUntil)
	{
		// Backwards, with the wheel the other way.
		Release(EKeys::W);
		Press(EKeys::S);
		Release(Towards);
		Press(Opposite);
		Stopped = Clock();
		return;
	}
	const double Wish = FMath::Abs(Off) > 35.0 ? 450.0 : (FMath::Abs(Off) > 14.0 ? 800.0 : 1400.0);
	if (Speed < Wish)
	{
		Release(EKeys::S);
		Press(EKeys::W);
	}
	else
	{
		Release(EKeys::W);
		if (Speed > Wish + 350.0)
		{
			Press(EKeys::S);
		}
		else
		{
			Release(EKeys::S);
		}
	}
	Release(Opposite);
	if (FMath::Abs(Off) > 4.0)
	{
		Press(Towards);
	}
	else
	{
		Release(Towards);
	}
	if (Speed > 80.0)
	{
		Stopped = Clock();
	}
	else if (Clock() - Stopped > 4.0)
	{
		++Stops;
		BackUntil = Clock() + 2.2;
	}
}

// ---------------------------------------------------------------- an arrest, and a friend at the cell door

void FBCSliceBot::TickCell()
{
	const APlayerState* Friend = nullptr;
	for (const APlayerState* State : World()->GetGameState()->PlayerArray)
	{
		if (State != Player()->PlayerState && BCMissionWorld::PersonOf(State))
		{
			Friend = State;
		}
	}
	IBCLawInterface* Law = IBCLawInterface::Get(World());
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World());
	if (!Friend || !Law || !Things)
	{
		Say(false, TEXT("the friend, the law and the doors are there"));
		Go(EPhase::End);
		return;
	}
	const FVector There = BCMissionWorld::PersonOf(Friend)->GetActorLocation();
	const EBCCustody Custody = Law->GetCustody(Friend);
	const double T = Clock() - Since;
	if (Part == 0)
	{
		// Out of the way: an officer who has to choose would make this a different test.
		MoveOne(Mine(), There + FVector(0.0, 4500.0, 0.0), There);
		Law->SetHeat(Friend, 1.6f);
		Law->SpawnPolice(TEXT("deputy"), There, 1);
		NextPart();
	}
	else if (Part == 1 && (Custody != EBCCustody::Free || T > 100.0))
	{
		Say(Custody != EBCCustody::Free, FString::Printf(TEXT("an officer comes and arrests the friend (%.0f s)"), T));
		if (Custody == EBCCustody::Free)
		{
			Go(EPhase::End);
			return;
		}
		NextPart();
	}
	else if (Part == 2 && (Custody != EBCCustody::Held || T > 40.0))
	{
		if (BCTestMap::IsTownGame(World()))
		{
			Say(Custody == EBCCustody::Free && T < 12.0, FString::Printf(TEXT("the friend is let go after %.0f s, without a cell"), T));
			Say(Law->GetHeat(Friend) < 1.f, TEXT("the friend has no stars any more"));
			Go(EPhase::End);
			return;
		}
		const FBCPlace* House = Things->FindPlaceAt(There, 200.f);
		Say(Custody == EBCCustody::Jailed, FString::Printf(TEXT("the friend is taken to a cell (now in: %s)"), House ? *House->Name : TEXT("no house")));
		if (Custody != EBCCustody::Jailed)
		{
			Go(EPhase::End);
			return;
		}
		NextPart();
	}
	else if (Part == 3 && T > 28.0)
	{
		// The friend has been searched and questioned by now.
		const FBCPlace* House = Things->FindPlaceAt(There, 200.f);
		const FBCDoorInfo* Cell = nullptr;
		for (int32 Index = 0; House && Index < House->Doors.Num(); ++Index)
		{
			const FBCDoorInfo& Door = House->Doors[Index];
			if (Door.Kind == TEXT("cell") && (!Cell || FVector::DistSquared(Door.Location, There) < FVector::DistSquared(Cell->Location, There)))
			{
				Cell = &Door;
			}
		}
		Say(Cell && Things->IsDoorLocked(Cell->Id), TEXT("the cell has a door, and it is locked"));
		if (!Cell)
		{
			Go(EPhase::End);
			return;
		}
		Start = Cell->Location + FVector(0.0, 0.0, 105.0);
		MoveOne(Mine(), Cell->Location + (Cell->Location - There).GetSafeNormal2D() * 62.0, Cell->Location);
		NextPart();
	}
	else if (Part == 4)
	{
		LookAt(Start);
		if (T > 1.5 && T < 1.65 && !Held.Contains(EKeys::E))
		{
			Seen = PromptText();
			Press(EKeys::E);
		}
		else if (T >= 1.65)
		{
			Release(EKeys::E);
		}
		if (Custody == EBCCustody::Free || T > 14.0)
		{
			ReleaseAll();
			Say(Custody == EBCCustody::Free, FString::Printf(TEXT("E at the cell door gets the friend out (%.0f s), "), T) + Seen);
			Go(EPhase::End);
		}
	}
}

void FBCSliceBot::TickPrison()
{
	const APlayerState* Me = Player()->PlayerState;
	const IBCLawInterface* Law = IBCLawInterface::Get(World());
	const APawn* Body = Mine();
	if (!Law || !Me || !Body)
	{
		return;
	}
	const EBCCustody Custody = Law->GetCustody(Me);
	const IBCLawPlayerInterface* File = Cast<IBCLawPlayerInterface>(Me->FindComponentByInterface(UBCLawPlayerInterface::StaticClass()));
	const FBCJailState Jail = File ? File->GetJail() : FBCJailState();
	const double T = Clock() - Since;
	if (T > 180.0)
	{
		Say(false, FString::Printf(TEXT("goes through an arrest. It stopped at part %d"), Part));
		Go(EPhase::End);
		return;
	}
	if (Part == 0 && Law->GetHeat(Me) > 0.9f && T > 2.0)
	{
		Say(true, TEXT("is wanted, and sees it"));
		if (IBCCombatantInterface* Hands = IBCCombatantInterface::Get(Body))
		{
			// As the menu does it.
			Hands->RequestSurrender(true);
		}
		NextPart();
	}
	else if (Part == 1 && T > 0.3)
	{
		ReleaseAll();
		if (T > 2.0)
		{
			Say(Custody != EBCCustody::Free || BCMissionWorld::ConditionOf(Body) == EBCCondition::Surrendered, TEXT("puts the hands up"));
			NextPart();
		}
	}
	else if (Part == 2 && Custody != EBCCustody::Free)
	{
		Say(true, TEXT("is held by an officer"));
		NextPart();
	}
	else if (Part == 3 && BCTestMap::IsTownGame(World()))
	{
		// Nothing to choose and no cell: five seconds, then the street.
		if (Custody == EBCCustody::Free || T > 15.0)
		{
			Say(Custody == EBCCustody::Free && Law->GetHeat(Me) < 1.f, FString::Printf(TEXT("is let go after %.0f s, without stars"), T));
			Part = Custody == EBCCustody::Free ? 9 : Part;
			if (Part == 3)
			{
				Go(EPhase::End);
				return;
			}
			NextPart();
		}
	}
	else if (Part == 3 && (T > 2.0 || Custody == EBCCustody::Jailed))
	{
		// "Go quietly"
		TapPage(EKeys::One);
		NextPart();
	}
	else if (Part == 4 && Custody == EBCCustody::Jailed && T > 3.0)
	{
		Say(FMath::Abs(Body->GetVelocity().Z) < 10.0, TEXT("stands in a cell"));
		NextPart();
	}
	else if (Part == 5 && (Jail.Step == EBCBookStep::Question || T > 12.0))
	{
		Say(Jail.Step == EBCBookStep::Question, TEXT("is searched, photographed, fingerprinted and asked: ") + Jail.Words);
		// "Say nothing"
		TapPage(EKeys::One);
		NextPart();
	}
	else if (Part == 6 && T > 2.5)
	{
		Say(Jail.Step == EBCBookStep::Cell, TEXT("one answer ends the questions: ") + Jail.Words);
		Seen = Jail.Words;
		// "Talk to the next cell"
		TapPage(EKeys::Two);
		NextPart();
	}
	else if (Part == 7 && T > 2.0)
	{
		Say(Jail.Words != Seen, TEXT("has company in the cell: ") + Jail.Words);
		// "Up to the window"
		TapPage(EKeys::Three);
		NextPart();
	}
	else if (Part == 8 && T > 1.5)
	{
		if (!Jail.bWindow)
		{
			// The neighbour has something to sell, and the window is one row lower.
			TapPage(EKeys::Four);
		}
		NextPart();
	}
	else if (Part == 9 && T > 1.5)
	{
		Say(Jail.bWindow, TEXT("sees the street from the window"));
		NextPart();
	}
	else if (Part == 10 && Custody == EBCCustody::Free)
	{
		Say(true, TEXT("is free again"));
		Start = Body->GetActorLocation();
		NextPart();
	}
	else if (Part == 11 && T > 1.0)
	{
		Press(EKeys::S);
		if (T > 3.0)
		{
			const double Walked = FVector::Dist2D(Body->GetActorLocation(), Start);
			Say(Walked > 40.0, FString::Printf(TEXT("can walk again (%.0f cm)"), Walked));
			Go(EPhase::End);
		}
	}
}

// ---------------------------------------------------------------- the guest watches and votes

void FBCSliceBot::TickWatching()
{
	const UBCMissionsComponent* Missions = UBCMissionsComponent::Get(Player());
	if (Missions && Missions->IsMissionDone(BCTestMap::GetSliceMission(World())))
	{
		if (Course != EBCSliceWay::Opening && !SayPaid())
		{
			return;
		}
		Say(true, TEXT("sees that the job is done"));
		Go(EPhase::End);
		return;
	}
	if (!BCTestMap::IsSlice(World()))
	{
		Say(false, TEXT("stays with the host"));
		Go(EPhase::End);
		return;
	}
	const ABCMissionRun* Now = Run();
	if (!Now)
	{
		if (Part == 0 && Clock() - Since > 120.0)
		{
			Say(false, TEXT("is taken along into the mission"));
			Go(EPhase::End);
		}
		return;
	}
	if (Part == 0)
	{
		SayPaid();
		Say(true, TEXT("is taken along into the mission"));
		Part = 1;
	}
	const FBCStageDef* Def = Now->GetStage();
	if (Now->Ballot.Kind == EBCBallotKind::Wait)
	{
		Answer(*Now, 1);
	}
	else if (Now->Ballot.Kind == EBCBallotKind::Choice && Def)
	{
		Answer(*Now, PickOption(*Def));
	}
	if (!Def || Def->IsControl())
	{
		return;
	}
	if (Now->StageIndex != Stage)
	{
		Stage = Now->StageIndex;
		StageSince = Clock();
		bChecked = false;
		return;
	}
	if (bChecked || Clock() - StageSince < 4.0)
	{
		return;
	}
	bChecked = true;
	const APawn* Me = Mine();
	bool bFriend = false;
	for (const APlayerState* State : World()->GetGameState()->PlayerArray)
	{
		const APawn* Person = BCMissionWorld::PersonOf(State);
		bFriend |= Me && Person && Person != Me && FVector::Dist(Person->GetActorLocation(), Me->GetActorLocation()) < 15000.0;
	}
	const FString Task = Def->Type == EBCStageType::Choice ? Now->Ballot.Question : Now->GetObjectiveText();
	Say(bFriend && !Task.IsEmpty(), FString::Printf(TEXT("sees the friend (%s) and the task: "), bFriend ? TEXT("yes") : TEXT("no")) + Task);
}

// ---------------------------------------------------------------- the end

bool FBCSliceBot::TickEnd(double Real)
{
	if (GuestGame.IsValid())
	{
		if (FPlatformProcess::IsProcRunning(GuestGame) && Real - PhaseReal < 60.0)
		{
			return false;
		}
		int32 Code = -1;
		const bool bClosed = FPlatformProcess::GetProcReturnCode(GuestGame, &Code);
		Say(bClosed && Code == 0, TEXT("every line of the guest says yes"));
	}
	ReleaseAll();
	UE_LOG(LogBC, Display, TEXT("SLICE %s result: %d lines, %d NO"), bGuest ? TEXT("guest") : (bTwo ? TEXT("host ") : TEXT("alone")), Number, No);
	return true;
}

// ---------------------------------------------------------------- the tests

namespace
{
	bool RunSlice(FAutomationTestBase& Test, const TCHAR* Name, EBCSliceWay Course, bool bTwo)
	{
		// Without a screen the game runs at thousands of frames a second, where character movement no longer works.
		IConsoleVariable* MaxFPS = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"));
		const float Before = MaxFPS ? MaxFPS->GetFloat() : 0.f;
		if (MaxFPS)
		{
			MaxFPS->Set(60.f, ECVF_SetByCode);
		}
		const TSharedRef<FBCSliceBot> Bot = MakeShared<FBCSliceBot>(Test, Name, Course, bTwo, bTwo && FParse::Param(FCommandLine::Get(), TEXT("BCGuest")));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Bot, MaxFPS, Before]
		{
			if (!Bot->Tick())
			{
				return false;
			}
			if (MaxFPS)
			{
				MaxFPS->Set(Before, ECVF_SetByCode);
			}
			return true;
		}));
		return true;
	}
}

/** Plays the bank of Grapevine through the front door with real key presses, and says yes or NO for every step. Scripts/test_slice.sh runs it. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBCSliceAloneTest, "BC.Slice.Alone", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FBCSliceAloneTest::RunTest(const FString&)
{
	return RunSlice(*this, TEXT("BC.Slice.Alone"), EBCSliceWay::Door, false);
}

/** The same with a second copy of the game that joins, over a line with 50 ms each way and one lost packet in a hundred (-BCLag=<ms>). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBCSliceTwoPlayersTest, "BC.Slice.TwoPlayers", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FBCSliceTwoPlayersTest::RunTest(const FString&)
{
	return RunSlice(*this, TEXT("BC.Slice.TwoPlayers"), EBCSliceWay::Door, true);
}

// As the bank examiner and by night: not in the small game, so there is nothing to walk on this map (docs/unreal/INTUITIVE.md 105, 106).

/** Eight hundred metres of road at the wheel, without help. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBCSliceDriveTest, "BC.Slice.Drive", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FBCSliceDriveTest::RunTest(const FString&)
{
	return RunSlice(*this, TEXT("BC.Slice.Drive"), EBCSliceWay::Drive, false);
}

/** The guest is arrested and the host opens the cell. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBCSliceCellTest, "BC.Slice.Cell", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FBCSliceCellTest::RunTest(const FString&)
{
	return RunSlice(*this, TEXT("BC.Slice.Cell"), EBCSliceWay::Cell, true);
}

/** st_01_hot_chocolate, alone, from the first second. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBCSliceOpeningTest, "BC.Slice.Opening", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FBCSliceOpeningTest::RunTest(const FString&)
{
	return RunSlice(*this, TEXT("BC.Slice.Opening"), EBCSliceWay::Opening, false);
}

/** The same while a friend comes in through the door in the middle of the first scene, as Clyde. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBCSliceStoryTwoTest, "BC.Slice.StoryTwo", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FBCSliceStoryTwoTest::RunTest(const FString&)
{
	return RunSlice(*this, TEXT("BC.Slice.StoryTwo"), EBCSliceWay::Opening, true);
}

#endif

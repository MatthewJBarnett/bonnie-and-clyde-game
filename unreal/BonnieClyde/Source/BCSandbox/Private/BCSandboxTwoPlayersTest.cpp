#if WITH_DEV_AUTOMATION_TESTS

#include "BCSandboxCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Tests/AutomationCommon.h"
#include "UnrealClient.h"

/**
 * Two copies of the game on one computer. This one hosts the test map and starts the second, which joins and runs the same test as the guest.
 * Each presses its own keys and checks what it sees of the other. Run: Automation RunTests BC.Sandbox.TwoPlayers
 * The guest's connection is slowed by 50 ms each way and loses one packet in a hundred. -BCLag=<ms> changes the delay.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBCSandboxTwoPlayersTest, "BC.Sandbox.TwoPlayers", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FBCSandboxTwoPlayersTest::RunTest(const FString&)
{
	struct FState
	{
		bool bGuest = false;
		FProcHandle GuestGame;
		FString ReportPath;
		TArray<FString> Report;
		bool bGaveUp = false;

		double StepStarted = -1.;
		double Zero = 0.;

		// How evenly the other player moves on this screen.
		bool bWatching = false;
		double LastWatch = 0.;
		FVector LastSeen = FVector::ZeroVector;
		float WorstJerk = 0.f;
		FBox Foot = FBox(ForceInit);

		static UWorld* World() { return AutomationCommon::GetAnyGameWorld(); }
		APlayerController* Player() const { return World() ? World()->GetFirstPlayerController() : nullptr; }
		ABCSandboxCharacter* Mine() const { return Player() ? Cast<ABCSandboxCharacter>(Player()->GetPawn()) : nullptr; }
		ABCSandboxCharacter* Other() const
		{
			for (TActorIterator<ABCSandboxCharacter> It(World()); It; ++It)
			{
				if (*It != Mine())
				{
					return *It;
				}
			}
			return nullptr;
		}
		bool HasBoth() const { return World() && Mine() && Other(); }
		void Press(const FKey& Key) const { Player()->InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Pressed, 1.f)); }
		void Release(const FKey& Key) const { Player()->InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Released, 0.f)); }
		void Face(float Yaw) const { Player()->SetControlRotation(FRotator(-10.f, Yaw, 0.f)); }
		void Photograph(const TCHAR* Name) const
		{
			if (FApp::CanEverRender())
			{
				FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Two_%s_%s.png"), bGuest ? TEXT("Guest") : TEXT("Host"), Name), false, false);
			}
		}
		void Watch()
		{
			if (bWatching && HasBoth())
			{
				const double Now = World()->GetTimeSeconds();
				const FVector Seen = Other()->GetMesh()->GetComponentLocation();
				if (LastWatch > 0. && Now > LastWatch)
				{
					WorstJerk = FMath::Max(WorstJerk, FMath::Abs(static_cast<float>(FVector::Dist2D(Seen, LastSeen) - Other()->GetVelocity().Size2D() * (Now - LastWatch))));
				}
				Foot += Other()->GetMesh()->GetBoneLocation(TEXT("foot_l"), EBoneSpaces::ComponentSpace);
				LastWatch = Now;
				LastSeen = Seen;
			}
		}
	};
	const TSharedRef<FState> State = MakeShared<FState>();
	State->bGuest = FParse::Param(FCommandLine::Get(), TEXT("BCGuest"));
	State->ReportPath = FPaths::ProjectSavedDir() / TEXT("SandboxGuest.txt");

	const auto Until = [this, State](const TCHAR* What, double Limit, TFunction<bool()> Ready)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State, What, Limit, Ready = MoveTemp(Ready)]
		{
			const double Now = FPlatformTime::Seconds();
			if (State->StepStarted < 0.)
			{
				State->StepStarted = Now;
			}
			const bool bReady = State->bGaveUp || Ready();
			if (!bReady && Now - State->StepStarted < Limit)
			{
				return false;
			}
			if (!bReady)
			{
				AddError(FString::Printf(TEXT("Waited too long: %s"), What));
				State->bGaveUp = true;
			}
			State->StepStarted = -1.;
			return true;
		}));
	};
	/** Time is counted from the host's jump, which both games see. */
	const auto At = [this, State](double Time, TFunction<void()> Step)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State, Time, Step = MoveTemp(Step)]
		{
			if (State->bGaveUp)
			{
				return true;
			}
			if (!State->HasBoth())
			{
				AddError(FString::Printf(TEXT("A player is missing at %.1f s"), Time));
				State->bGaveUp = true;
				return true;
			}
			State->Watch();
			if (FState::World()->GetTimeSeconds() - State->Zero < Time)
			{
				return false;
			}
			Step();
			return true;
		}));
	};
	const auto Wait = [Until, State](double Seconds)
	{
		const TSharedRef<double> End = MakeShared<double>(-1.);
		Until(TEXT("a pause"), 60., [End, Seconds]
		{
			const double Now = FState::World() ? FState::World()->GetTimeSeconds() : 0.;
			if (*End < 0.)
			{
				*End = Now + Seconds;
			}
			return Now >= *End;
		});
	};

	IConsoleVariable* MaxFPS = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"));
	const float OldMaxFPS = MaxFPS->GetFloat();
	MaxFPS->Set(60.f, ECVF_SetByCode);

	const bool bGuest = State->bGuest;
	if (bGuest)
	{
		Until(TEXT("joining the host"), 90., [State] { return State->HasBoth() && FState::World()->GetNetMode() == NM_Client && State->Mine()->GetCharacterMovement()->IsMovingOnGround(); });
		Wait(2.);
		Until(TEXT("own jump"), 5., [State] { State->Press(EKeys::SpaceBar); return true; });
		Wait(0.3);
		Until(TEXT("own jump"), 5., [State] { State->Release(EKeys::SpaceBar); return true; });
		Until(TEXT("seeing the host jump"), 30., [State] { return State->HasBoth() && State->Other()->GetVelocity().Z > 100.; });
	}
	else
	{
		IFileManager::Get().Delete(*State->ReportPath);
		GEngine->Exec(FState::World(), TEXT("Open /Game/Generated/Sandbox/L_Sandbox?listen"));
		Until(TEXT("hosting the map"), 60., [State] { return FState::World() && FState::World()->GetNetMode() == NM_ListenServer && State->Mine(); });
		Until(TEXT("starting the second game"), 5., [this, State]
		{
			int32 Lag = 50;
			FParse::Value(FCommandLine::Get(), TEXT("BCLag="), Lag);
			const FString Arguments = FString::Printf(
				TEXT("\"%s\" 127.0.0.1 -game -BCGuest -PktLag=%d -PktIncomingLagMin=%d -PktIncomingLagMax=%d -PktLoss=1 -unattended -nosound -nosplash %s -abslog=\"%s\" -ExecCmds=\"Automation RunTests BC.Sandbox.TwoPlayers;Quit\""),
				*FPaths::ConvertRelativePathToFull(FPaths::GetProjectFilePath()), Lag, Lag, Lag,
				FApp::CanEverRender() ? TEXT("-windowed -ResX=1280 -ResY=720 -WinX=200 -WinY=300") : TEXT("-nullrhi"),
				*FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Logs/SandboxGuest.log")));
			State->GuestGame = FPlatformProcess::CreateProc(FPlatformProcess::ExecutablePath(), *Arguments, true, false, false, nullptr, 0, nullptr, nullptr);
			TestTrue(TEXT("Starts the second game"), State->GuestGame.IsValid());
			return true;
		});
		Until(TEXT("the guest joining"), 150., [State] { return State->HasBoth(); });
		Until(TEXT("seeing the guest jump"), 60., [State] { return State->HasBoth() && State->Other()->GetVelocity().Z > 100.; });
		Wait(1.5);
		Until(TEXT("placing both"), 5., [State]
		{
			// Side by side, two metres apart, looking north.
			State->Mine()->SetActorLocation(FVector(-1150.f, -60.f, 99.f), false, nullptr, ETeleportType::TeleportPhysics);
			State->Other()->SetActorLocation(FVector(-1150.f, 140.f, 99.f), false, nullptr, ETeleportType::TeleportPhysics);
			return true;
		});
		Wait(2.);
		Until(TEXT("own jump"), 5., [State] { State->Press(EKeys::SpaceBar); return true; });
	}
	Until(TEXT("the start"), 5., [State]
	{
		State->Zero = FState::World()->GetTimeSeconds();
		State->Face(0.f);
		State->Mine()->GetSandboxMovement()->Corrections = 0;
		State->Mine()->GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		if (State->Other())
		{
			State->Other()->GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		}
		return true;
	});
	At(0.4, [State] { State->Release(EKeys::SpaceBar); });

	/** One player walks, then runs, then stops, while the other looks on. */
	const auto WalkThenRun = [this, State, At](double From, bool bMyTurn)
	{
		if (bMyTurn)
		{
			At(From, [State] { State->Press(EKeys::W); });
			At(From + 1.8, [State] { State->Press(EKeys::LeftShift); });
			At(From + 3.2, [this, State] { TestEqual(TEXT("Own running speed"), static_cast<float>(State->Mine()->GetVelocity().Size2D()), ABCSandboxCharacter::RunSpeed, 15.f); });
			At(From + 3.5, [State] { State->Release(EKeys::LeftShift); State->Release(EKeys::W); });
			return;
		}
		At(From + 0.6, [State] { State->bWatching = true; });
		At(From + 1.6, [this, State]
		{
			TestEqual(TEXT("The other is seen walking"), static_cast<float>(State->Other()->GetVelocity().Size2D()), ABCSandboxCharacter::WalkSpeed, 15.f);
			const double Stride = State->Foot.GetSize().GetMax();
			AddInfo(FString::Printf(TEXT("The other's foot swings %.0f cm in a second of walking"), Stride));
			TestTrue(TEXT("The other's legs move"), Stride > 20.);
		});
		At(From + 3.2, [this, State]
		{
			TestEqual(TEXT("The other is seen running"), static_cast<float>(State->Other()->GetVelocity().Size2D()), ABCSandboxCharacter::RunSpeed, 15.f);
			State->bWatching = false;
			AddInfo(FString::Printf(TEXT("Largest uneven step of the other player: %.1f cm"), State->WorstJerk));
			TestTrue(TEXT("The other moves evenly"), State->WorstJerk < 30.f);
		});
	};
	/** Both stand still. The guest writes down where it sees them, and the host compares at the end. */
	const auto NotePlaces = [State, At](double Time)
	{
		At(Time, [State]
		{
			const ABCSandboxCharacter* Host = State->bGuest ? State->Other() : State->Mine();
			const ABCSandboxCharacter* Guest = State->bGuest ? State->Mine() : State->Other();
			State->Report.Add(Host->GetActorLocation().ToString());
			State->Report.Add(Guest->GetActorLocation().ToString());
		});
	};

	WalkThenRun(1.5, !bGuest);
	NotePlaces(6.5);
	WalkThenRun(7., bGuest);
	NotePlaces(12.5);

	// Both at once, back towards their cameras.
	At(13., [State] { State->Press(EKeys::S); State->Press(EKeys::LeftShift); });
	At(14.6, [this, State]
	{
		TestEqual(TEXT("Own speed when both run"), static_cast<float>(State->Mine()->GetVelocity().Size2D()), ABCSandboxCharacter::RunSpeed, 15.f);
		TestEqual(TEXT("The other's speed when both run"), static_cast<float>(State->Other()->GetVelocity().Size2D()), ABCSandboxCharacter::RunSpeed, 15.f);
		State->Photograph(TEXT("Running"));
	});
	At(15., [State] { State->Release(EKeys::LeftShift); State->Release(EKeys::S); });
	At(16.5, [State] { State->Face(State->bGuest ? -90.f : 90.f); });
	At(17.5, [State] { State->Photograph(TEXT("Facing")); });
	NotePlaces(18.);
	At(18.5, [this, State]
	{
		if (State->bGuest)
		{
			const int32 Corrections = State->Mine()->GetSandboxMovement()->Corrections;
			AddInfo(FString::Printf(TEXT("The host moved the guest back %d times, at a ping of %.0f ms"), Corrections, State->Mine()->GetPlayerState()->GetPingInMilliseconds()));
			// A lost packet or a slow frame can cost a few. When running was not shared with the host, this test counted 44.
			TestTrue(TEXT("Host and guest agree about the guest's movement"), Corrections <= 10);
			FFileHelper::SaveStringArrayToFile(State->Report, *State->ReportPath);
		}
	});
	if (!bGuest)
	{
		Until(TEXT("the second game closing"), 40., [State] { return !FPlatformProcess::IsProcRunning(State->GuestGame); });
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]
		{
			if (!State->GuestGame.IsValid())
			{
				return true;
			}
			if (FPlatformProcess::IsProcRunning(State->GuestGame))
			{
				FPlatformProcess::TerminateProc(State->GuestGame);
			}
			int32 Code = -1;
			FPlatformProcess::GetProcReturnCode(State->GuestGame, &Code);
			TestEqual(TEXT("The guest's own checks passed (see Saved/Logs/SandboxGuest.log)"), Code, 0);
			FPlatformProcess::CloseProc(State->GuestGame);

			TArray<FString> Seen;
			FFileHelper::LoadFileToStringArray(Seen, *State->ReportPath);
			if (TestEqual(TEXT("Places noted by both"), Seen.Num(), State->Report.Num()))
			{
				double Worst = 0.;
				for (int32 Index = 0; Index < Seen.Num(); ++Index)
				{
					FVector Here = FVector::ZeroVector;
					FVector There = FVector::ZeroVector;
					Here.InitFromString(State->Report[Index]);
					There.InitFromString(Seen[Index]);
					Worst = FMath::Max(Worst, FVector::Dist(Here, There));
				}
				AddInfo(FString::Printf(TEXT("Largest difference in where the two games put a standing player: %.1f cm"), Worst));
				TestTrue(TEXT("Both games agree where everyone stands"), Worst < 5.);
			}
			return true;
		}));
	}
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([MaxFPS, OldMaxFPS]
	{
		MaxFPS->Set(OldMaxFPS, ECVF_SetByCode);
		return true;
	}));
	return true;
}

#endif

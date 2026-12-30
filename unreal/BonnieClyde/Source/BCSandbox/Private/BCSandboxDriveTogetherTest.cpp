// Needs the real characters and cars; it is left out while they are not in the source.
#if WITH_DEV_AUTOMATION_TESTS && __has_include("BCVehicle.h")

#include "BCCharacter.h"
#include "BCVehicle.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/FileManager.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Misc/App.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Tests/AutomationCommon.h"
#include "UnrealClient.h"

/** Two copies of the game over a slow line. The guest shoots, then drives a car with the host beside them. Each checks what it sees of the other. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBCSandboxDriveTogetherTest, "BC.Sandbox.DriveTogether", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

namespace BCDriveTogether
{
	UWorld* World() { return AutomationCommon::GetAnyGameWorld(); }
	APlayerController* Player() { return World() ? World()->GetFirstPlayerController() : nullptr; }
	ABCCharacter* Mine() { return Player() ? Cast<ABCCharacter>(Player()->GetPawn()) : nullptr; }
	ABCCharacter* Other()
	{
		const AGameStateBase* Game = World() ? World()->GetGameState() : nullptr;
		if (Game)
		{
			for (const APlayerState* Someone : Game->PlayerArray)
			{
				ABCCharacter* Person = Someone ? Cast<ABCCharacter>(Someone->GetPawn()) : nullptr;
				if (Person && Person != Mine()) { return Person; }
			}
		}
		return nullptr;
	}
	IBCCombatantInterface* Arms(const ABCCharacter* Person) { return Person ? Person->FindComponentByInterface<IBCCombatantInterface>() : nullptr; }
	void Key(const FKey& Which, bool bDown) { Player()->InputKey(FInputKeyEventArgs::CreateSimulated(Which, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f)); }
	ABCVehicle* Nearest()
	{
		ABCVehicle* Best = nullptr;
		for (TActorIterator<ABCVehicle> It(World()); It; ++It) { if (!Best || It->GetDistanceTo(Mine()) < Best->GetDistanceTo(Mine())) { Best = *It; } }
		return Best;
	}
	struct FState
	{
		double Started = -1.;
		TWeakObjectPtr<ABCVehicle> Car;
		FProcHandle Guest;
		int32 Clip = 0;
		bool bWatch = false;
		double LastTime = 0.;
		FVector Last = FVector::ZeroVector;
		float Jerk = 0.f, Best = 0.f, Seen = 0.f;
	};
}

bool FBCSandboxDriveTogetherTest::RunTest(const FString&)
{
	using namespace BCDriveTogether;
	const TSharedRef<FState> State = MakeShared<FState>();
	const bool bGuest = FParse::Param(FCommandLine::Get(), TEXT("BCGuest"));
	const FString Report = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("DriveGuest.txt"));
	const auto Step = [this, State](double Limit, TFunction<void()> Start, TFunction<bool()> Ready = nullptr, const TCHAR* What = nullptr)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State, Limit, Start, Ready, What]
		{
			const double Now = FPlatformTime::Seconds();
			if (State->bWatch && State->Car.IsValid())
			{
				// How far the car is from where its own speed would have taken it since the last frame.
				const double Time = World()->GetTimeSeconds();
				const FVector Here = State->Car->GetActorLocation();
				if (State->LastTime > 0. && Time > State->LastTime) { const float Off = FMath::Abs(static_cast<float>(FVector::Dist2D(Here, State->Last) - State->Car->GetVelocity().Size2D() * (Time - State->LastTime))); if (Off > 15.f) { UE_LOG(LogTemp, Display, TEXT("DRIVEJUMP %.1f cm in a frame of %.0f ms at %.0f cm/s"), Off, (Time - State->LastTime) * 1000., State->Car->GetVelocity().Size()); } State->Jerk = FMath::Max(State->Jerk, Off); }
				State->LastTime = Time; State->Last = Here; State->Best = FMath::Max(State->Best, static_cast<float>(State->Car->GetVelocity().Size()));
			}
			if (State->Started < 0.) { State->Started = Now; if (Start) { Start(); } }
			const bool bReady = Ready && Ready();
			if (!bReady && Now - State->Started < Limit) { return false; }
			if (What) { AddInfo(FString::Printf(TEXT("DRIVE %s: %s after %.1f s"), What, bReady ? TEXT("yes") : TEXT("NO"), Now - State->Started)); if (!bReady) { AddError(FString::Printf(TEXT("Did not happen: %s"), What)); } }
			State->Started = -1.;
			return true;
		}));
	};
	const auto Shot = [Step, bGuest](const TCHAR* Name) { Step(0.2, [Name, bGuest] { if (FParse::Param(FCommandLine::Get(), TEXT("BCNoPictures"))) { return; } FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Drive_%s_%s.png"), bGuest ? TEXT("Guest") : TEXT("Host"), Name), false, false); }); };
	const auto Sum = [this, State, Step](const TCHAR* Who) { Step(0., [this, State, Who] { State->bWatch = false; AddInfo(FString::Printf(TEXT("DRIVE as the %s saw it: top speed %.0f cm/s, largest uneven step of the car %.1f cm"), Who, State->Best, State->Jerk)); }); };

	if (bGuest)
	{
		Step(90., nullptr, [] { return Mine() && Other() && World()->GetNetMode() == NM_Client && Arms(Mine()) && Mine()->GetCharacterMovement()->IsMovingOnGround(); }, TEXT("guest joined"));
		Step(3., [] { GEngine->Exec(World(), TEXT("DisableAllScreenMessages")); });
		Step(3., [] { Player()->SetControlRotation(FRotator(-4.f, 180.f, 0.f)); Key(EKeys::RightMouseButton, true); }, [] { return Mine()->IsAimingNow() && !Arms(Mine())->IsHolstered(); }, TEXT("guest aims"));
		Step(1., nullptr);
		for (int32 Round = 0; Round < 2; ++Round)
		{
			Step(1.5, [State] { State->Clip = Arms(Mine())->GetClip(); Key(EKeys::LeftMouseButton, true); }, [State] { return Arms(Mine())->GetClip() == State->Clip - 1; }, TEXT("guest fires"));
			Step(0.6, [] { Key(EKeys::LeftMouseButton, false); });
		}
		Step(0.5, nullptr);
		Step(0.3, [] { Key(EKeys::RightMouseButton, false); });
		Step(25., nullptr, [State] { State->Car = Nearest(); return State->Car.IsValid() && State->Car->GetDistanceTo(Mine()) < 260.f && Mine()->GetActorLocation().Y < -2000.f; }, TEXT("guest stands beside the car"));
		Step(1.5, [State] { Player()->SetControlRotation(FRotator(-8.f, (State->Car->GetActorLocation() - Mine()->GetActorLocation()).Rotation().Yaw, 0.f)); });
		Step(8., [] { Key(EKeys::E, true); }, [State] { return State->Car.IsValid() && State->Car->GetOccupant(0) == Mine() && Mine()->GetSeatVehicle(); }, TEXT("guest is at the wheel"));
		Step(0.2, [] { Key(EKeys::E, false); });
		Step(12., nullptr, [] { return Other() && Other()->GetSeatVehicle(); }, TEXT("guest sees the host get in"));
		Step(1.5, nullptr);
		Step(6., [State] { State->bWatch = true; Key(EKeys::W, true); }, [State] { return State->Car->GetVelocity().Size() > 500.f; }, TEXT("guest drives at 18 km/h"));
		Step(1.6, [] { Key(EKeys::D, true); });
		Shot(TEXT("Driving"));
		Step(0.6, [] { Key(EKeys::D, false); });
		Sum(TEXT("driver"));
		Step(8., [] { Key(EKeys::W, false); Key(EKeys::SpaceBar, true); }, [State] { return State->Car->GetVelocity().Size() < 10.f; }, TEXT("guest stops the car"));
		Step(2., nullptr);
		Step(6., [] { Key(EKeys::SpaceBar, false); Key(EKeys::E, true); }, [] { return !Mine()->GetSeatVehicle(); }, TEXT("guest gets out"));
		Step(3., [] { Key(EKeys::E, false); });
		Step(0., [this, State, Report] { AddInfo(FString::Printf(TEXT("DRIVE ping %.0f ms"), Mine()->GetPlayerState()->GetPingInMilliseconds())); FFileHelper::SaveStringToFile(State->Car->GetActorLocation().ToString(), *Report); });
		return true;
	}

	Step(0., [Report] { IFileManager::Get().Delete(*Report); GEngine->Exec(World(), TEXT("Open /Game/Generated/Sandbox/L_Sandbox?listen?game=/Script/BCOnline.BCOnlineGameMode")); });
	Step(60., nullptr, [] { return World() && World()->GetNetMode() == NM_ListenServer && Mine() && Arms(Mine()); }, TEXT("host opened the map"));
	Step(0., [this, State]
	{
		GEngine->Exec(World(), TEXT("DisableAllScreenMessages"));
		const FString Arguments = FString::Printf(TEXT("\"%s\" 127.0.0.1 -game -BCGuest -BCSkipTitle -PktLag=50 -PktIncomingLagMin=50 -PktIncomingLagMax=50 -PktLoss=1 -unattended -nosound -nosplash %s %s -abslog=\"%s\" -ExecCmds=\"p.NetShowCorrections 1,t.MaxFPS 60,Automation RunTests BC.Sandbox.DriveTogether;Quit\""),
			*FPaths::ConvertRelativePathToFull(FPaths::GetProjectFilePath()), FApp::CanEverRender() ? TEXT("-windowed -ResX=1280 -ResY=720 -WinX=200 -WinY=300") : TEXT("-nullrhi"), FParse::Param(FCommandLine::Get(), TEXT("BCNoPictures")) ? TEXT("-BCNoPictures") : TEXT(""), *FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Logs/DriveGuest.log")));
		State->Guest = FPlatformProcess::CreateProc(FPlatformProcess::ExecutablePath(), *Arguments, true, false, false, nullptr, 0, nullptr, nullptr);
	});
	Step(120., nullptr, [] { return Mine() && Other() && Arms(Other()); }, TEXT("host sees the guest"));
	Step(30., nullptr, [] { return Other()->IsAimingNow(); }, TEXT("host sees the guest aim"));
	Step(10., nullptr, [] { return Arms(Other())->GetClip() == 4; }, TEXT("host counts two shots by the guest"));
	Step(2.5, nullptr);
	Step(2., [State]
	{
		// The car on open ground, the guest at the driver's door, the host at the other one.
		FBCVehicleSpawn Wanted;
		Wanted.Model = TEXT("ford_v8_roadster");
		Wanted.Transform = FTransform(FRotator(0.f, 180.f, 0.f), FVector(-3200.f, -2500.f, 2.f));
		Wanted.Owner = TEXT("player");
		Wanted.bKeys = true;
		Wanted.Fuel = 1.f;
		ABCVehicle* Car = Cast<ABCVehicle>(UBCVehicleServiceBase::Get(World())->SpawnVehicle(Wanted));
		State->Car = Car;
		if (!Car) { return; }
		const FVector Side = Car->GetActorRightVector() * 160.f;
		const FVector Up(0.f, 0.f, 99.f);
		Other()->TeleportCharacter(FVector(-3200.f, -2500.f, 0.f) - Side + Up, Side.Rotation());
		Mine()->TeleportCharacter(FVector(-3200.f, -2500.f, 0.f) + Side + Up, (-Side).Rotation());
		Player()->SetControlRotation(FRotator(-8.f, (-Side).Rotation().Yaw, 0.f));
	});
	Step(20., nullptr, [State] { return State->Car.IsValid() && State->Car->GetOccupant(0) == Other(); }, TEXT("host sees the guest at the wheel"));
	Step(1., nullptr);
	Step(6., [] { Key(EKeys::E, true); }, [] { return Mine()->GetSeatVehicle() != nullptr; }, TEXT("host sits beside"));
	Step(0.2, [] { Key(EKeys::E, false); });
	Step(20., [State] { State->bWatch = true; }, [State] { return State->Car->GetVelocity().Size() > 500.f; }, TEXT("host is driven at 18 km/h"));
	Step(1.2, nullptr);
	Shot(TEXT("Riding"));
	Step(0.8, nullptr);
	Sum(TEXT("passenger on the host"));
	Step(15., nullptr, [State] { return State->Car->GetVelocity().Size() < 10.f; }, TEXT("host feels the car stop"));
	Step(15., nullptr, [] { return !Other() || !Other()->GetSeatVehicle(); }, TEXT("host sees the guest get out"));
	Step(6., [] { Key(EKeys::E, true); }, [] { return !Mine()->GetSeatVehicle(); }, TEXT("host gets out"));
	Step(0.2, [] { Key(EKeys::E, false); });
	Step(40., nullptr, [State] { return !FPlatformProcess::IsProcRunning(State->Guest); }, TEXT("the second game closed"));
	Step(0., [this, State, Report]
	{
		int32 Code = -1;
		FPlatformProcess::GetProcReturnCode(State->Guest, &Code);
		TestEqual(TEXT("The guest's own checks passed"), Code, 0);
		FString There;
		FVector Place = FVector::ZeroVector;
		if (TestTrue(TEXT("The guest noted where the car stands"), FFileHelper::LoadFileToString(There, *Report) && Place.InitFromString(There)) && State->Car.IsValid())
		{
			AddInfo(FString::Printf(TEXT("DRIVE the two games put the parked car %.1f cm apart"), FVector::Dist(Place, State->Car->GetActorLocation())));
			TestTrue(TEXT("Both games agree where the car stands"), FVector::Dist(Place, State->Car->GetActorLocation()) < 15.);
		}
	});
	return true;
}

#endif

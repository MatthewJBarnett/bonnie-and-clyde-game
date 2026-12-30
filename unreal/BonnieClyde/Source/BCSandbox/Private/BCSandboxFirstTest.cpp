// Needs the real characters and cars; it is left out while they are not in the source.
#if WITH_DEV_AUTOMATION_TESTS && __has_include("BCVehicle.h")

#include "BCCharacter.h"
#include "BCVehicle.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Interfaces/BCCombatInterface.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "UnrealClient.h"

/** The first playable, one player, by keys: walk, sprint, aim, shoot, reload, fists, enter a car, drive, leave. Every step runs even if one before it fails. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBCSandboxFirstTest, "BC.Sandbox.First", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FBCSandboxFirstTest::RunTest(const FString&)
{
	struct FState
	{
		double Started = -1.;
		APawn* Car = nullptr;
		FVector From = FVector::ZeroVector;
		float Best = 0.f;
		int32 Clip = 0;
		static UWorld* World() { return AutomationCommon::GetAnyGameWorld(); }
		static APlayerController* Player() { return World() ? World()->GetFirstPlayerController() : nullptr; }
		static ABCCharacter* Person()
		{
			for (TActorIterator<ABCCharacter> It(World()); It; ++It) { if (Player() && (It->GetController() == Player() || Player()->GetPawn() == *It)) { return *It; } }
			return Player() ? Cast<ABCCharacter>(Player()->GetPawn()) : nullptr;
		}
		static IBCCombatantInterface* Arms() { return Person() ? Person()->FindComponentByInterface<IBCCombatantInterface>() : nullptr; }
		static void Key(const FKey& Which, bool bDown) { Player()->InputKey(FInputKeyEventArgs::CreateSimulated(Which, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f)); }
	};
	const TSharedRef<FState> State = MakeShared<FState>();
	/** Runs Start once, then waits until Ready or the time is over. Without Ready it simply waits. */
	const auto Step = [this, State](double Limit, TFunction<void()> Start, TFunction<bool()> Ready = nullptr, const TCHAR* What = nullptr)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State, Limit, Start, Ready, What]
		{
			const double Now = FPlatformTime::Seconds();
			if (State->Started < 0.) { State->Started = Now; if (Start) { Start(); } }
			const bool bReady = Ready && Ready();
			if (!bReady && Now - State->Started < Limit) { return false; }
			if (What) { AddInfo(FString::Printf(TEXT("FIRST %s: %s after %.1f s"), What, bReady ? TEXT("yes") : TEXT("NO"), Now - State->Started)); if (!bReady) { AddError(FString::Printf(TEXT("Did not happen: %s"), What)); } }
			State->Started = -1.;
			return true;
		}));
	};
	const auto Hold = [Step](const FKey& Which, double Seconds) { Step(Seconds, [Which] { FState::Key(Which, true); }); Step(0.1, [Which] { FState::Key(Which, false); }); };
	const auto Shot = [Step](const TCHAR* Name) { Step(0.4, [Name] { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("First_%s.png"), Name), true, false); }); };
	const auto Tell = [this, Step](const TCHAR* When)
	{
		Step(0., [this, When]
		{
			const ABCCharacter* Person = FState::Person();
			const IBCCombatantInterface* Arms = FState::Arms();
			if (!Person || !Arms) { AddError(FString::Printf(TEXT("%s: no person or no combat component"), When)); return; }
			FVector Origin, Aim; Person->GetAimRay(Origin, Aim);
			const FVector Look = FState::Player()->PlayerCameraManager->GetCameraRotation().Vector();
			const FVector Going = Person->GetVelocity().GetSafeNormal2D();
			AddInfo(FString::Printf(TEXT("FIRST %s: speed %.0f, going the way it faces %.2f, weapon %s holstered %d aiming %d reloading %d clip %d reserve %d, aim is %.1f degrees off the camera, seat %s"), When,
				Person->GetVelocity().Size(), FVector::DotProduct(Going, Person->GetActorForwardVector()), *Arms->GetEquipped().ToString(), Arms->IsHolstered(), Person->IsAimingNow(), Arms->IsReloading(), Arms->GetClip(), Arms->GetReserve(),
				FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Look, Aim), -1.f, 1.f))), *GetNameSafe(Person->GetSeatVehicle())));
		});
	};

	Step(0., [] { GEngine->Exec(FState::World(), TEXT("Open /Game/Generated/Sandbox/L_Sandbox?listen?game=/Script/BCOnline.BCOnlineGameMode")); });
	Step(60., nullptr, [] { return FState::World() && FState::World()->GetName() == TEXT("L_Sandbox") && FState::Person() && FState::Arms() && FState::Person()->GetCharacterMovement()->IsMovingOnGround(); }, TEXT("standing on the test map"));
	Step(3., [] { GEngine->Exec(FState::World(), TEXT("DisableAllScreenMessages")); });
	Tell(TEXT("start"));

	Step(1.5, [] { FState::Player()->SetControlRotation(FRotator(-8.f, 180.f, 0.f)); FState::Key(EKeys::W, true); });
	Tell(TEXT("running"));
	Step(1.3, [] { FState::Key(EKeys::LeftShift, true); });
	Tell(TEXT("sprinting"));
	Step(0.8, [] { FState::Key(EKeys::LeftShift, false); FState::Key(EKeys::W, false); });

	Step(3., [] { FState::Key(EKeys::RightMouseButton, true); }, [] { return FState::Person()->IsAimingNow() && !FState::Arms()->IsHolstered(); }, TEXT("aiming with a gun in the hand"));
	Step(0.8, nullptr);
	Tell(TEXT("aiming"));
	Shot(TEXT("Aiming"));
	for (int32 Round = 0; Round < 3; ++Round)
	{
		Step(1.5, [State] { State->Clip = FState::Arms()->GetClip(); FState::Key(EKeys::LeftMouseButton, true); }, [State] { return FState::Arms()->GetClip() == State->Clip - 1; }, TEXT("a shot uses one round"));
		if (Round == 1) { Step(0.05, [] { FScreenshotRequest::RequestScreenshot(TEXT("First_Shooting.png"), true, false); }); }
		Step(0.5, [] { FState::Key(EKeys::LeftMouseButton, false); });
	}
	Tell(TEXT("after three shots"));
	Step(0.4, [] { FState::Key(EKeys::RightMouseButton, false); });
	Step(8., [] { FState::Key(EKeys::R, true); }, [] { return FState::Arms()->GetClip() == 6 && !FState::Arms()->IsReloading(); }, TEXT("reloading fills the clip"));
	Step(0.2, [] { FState::Key(EKeys::R, false); });
	Step(0.15, [] { FState::Key(EKeys::H, true); });
	Step(2., [] { FState::Key(EKeys::H, false); }, [] { return FState::Arms()->IsHolstered(); }, TEXT("putting the gun away"));
	Hold(EKeys::F, 0.15);
	Step(1., nullptr);
	Tell(TEXT("after a blow"));

	// The nearest car, from the left, where the driver gets in.
	Step(0., [this, State]
	{
		double Nearest = 1e9;
		int32 Count = 0;
		for (TActorIterator<APawn> It(FState::World()); It; ++It)
		{
			if (It->GetClass()->GetName().Contains(TEXT("Vehicle")))
			{
				++Count;
				const double Away = FVector::Dist(It->GetActorLocation(), FState::Person()->GetActorLocation());
				if (Away < Nearest) { Nearest = Away; State->Car = *It; }
			}
		}
		AddInfo(FString::Printf(TEXT("FIRST cars on the map: %d, nearest %s at %.0f cm, upright %.2f"), Count, *GetNameSafe(State->Car), Nearest, State->Car ? State->Car->GetActorUpVector().Z : 0.));
		if (!State->Car) { AddError(TEXT("No car on the map")); return; }
		// Open ground, away from the walls, nose towards the open side.
		State->Car->SetActorLocationAndRotation(FVector(-3200.f, -2500.f, State->Car->GetActorLocation().Z + 10.f), FRotator(0.f, 180.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
		const FVector Beside = State->Car->GetActorLocation() - State->Car->GetActorRightVector() * 150.f;
		const FRotator To(0.f, (State->Car->GetActorLocation() - Beside).Rotation().Yaw, 0.f);
		FState::Person()->TeleportCharacter(FVector(Beside.X, Beside.Y, State->Car->GetActorLocation().Z + 60.f), To);
		FState::Player()->SetControlRotation(To);
	});
	Step(2., nullptr);
	Shot(TEXT("Beside"));
	Step(6., [State] { FState::Key(EKeys::E, true); }, [State] { if (FState::Person() && FState::Person()->GetSeatVehicle()) { return true; } return false; }, TEXT("getting into the car"));
	Step(2.5, [] { FState::Key(EKeys::E, false); });
	Tell(TEXT("in the car"));

	Shot(TEXT("Seated"));
	Step(5., [State] { State->From = State->Car ? State->Car->GetActorLocation() : FVector::ZeroVector; FState::Key(EKeys::W, true); }, [State] { return State->Car && State->Car->GetVelocity().Size() > 500.f; }, TEXT("the car reaches 18 km/h"));
	Step(1.2, [] { FState::Key(EKeys::D, true); });
	Step(0., [this, State] { if (State->Car) { AddInfo(FString::Printf(TEXT("FIRST driving: %.0f cm/s, went %.0f cm, turned to %.0f degrees, upright %.2f, along its nose %.2f"), State->Car->GetVelocity().Size(), FVector::Dist(State->From, State->Car->GetActorLocation()), State->Car->GetActorRotation().Yaw, State->Car->GetActorUpVector().Z, FVector::DotProduct(State->Car->GetVelocity().GetSafeNormal(), State->Car->GetActorForwardVector()))); } });
	Shot(TEXT("Driving"));
	Step(8., [] { FState::Key(EKeys::D, false); FState::Key(EKeys::W, false); FState::Key(EKeys::SpaceBar, true); }, [State] { return State->Car && State->Car->GetVelocity().Size() < 20.f; }, TEXT("the car stops"));
	Step(0.3, [] { FState::Key(EKeys::SpaceBar, false); });
	Step(6., [] { FState::Key(EKeys::E, true); }, [] { return FState::Person() && !FState::Person()->GetSeatVehicle(); }, TEXT("getting out"));
	Step(2., [] { FState::Key(EKeys::E, false); });
	Step(3., nullptr, [] { return FState::Person()->GetCharacterMovement()->IsMovingOnGround(); }, TEXT("standing beside the car"));
	Step(1., [State] { FState::Player()->SetControlRotation(FRotator(-8.f, (FState::Person()->GetActorLocation() - State->Car->GetActorLocation()).Rotation().Yaw, 0.f)); FState::Key(EKeys::W, true); });
	Tell(TEXT("running again"));
	Step(0.3, [] { FState::Key(EKeys::W, false); });
	Shot(TEXT("Out"));
	return true;
}

#endif

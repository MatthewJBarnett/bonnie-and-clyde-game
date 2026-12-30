#if WITH_DEV_AUTOMATION_TESTS

#include "BCSandboxCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "UnrealClient.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

/** Opens the test map and plays it with real key presses. Run: Automation RunTests BC.Sandbox */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBCSandboxWalkTest, "BC.Sandbox.Walk",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FBCSandboxWalkTest::RunTest(const FString&)
{
	struct FState
	{
		FVector Start = FVector::ZeroVector;
		FVector Foot = FVector::ZeroVector;
		FRotator View = FRotator::ZeroRotator;
		double StepStarted = -1.;
		double RealStart = 0.;
		uint64 FrameStart = 0;

		APlayerController* Player() const { return AutomationCommon::GetAnyGameWorld()->GetFirstPlayerController(); }
		ABCSandboxCharacter* Body() const { return Player() ? Cast<ABCSandboxCharacter>(Player()->GetPawn()) : nullptr; }
		FVector At() const { return Body()->GetActorLocation(); }
		float Speed() const { return Body()->GetVelocity().Size2D(); }
		void Press(const FKey& Key) const { Player()->InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Pressed, 1.f)); }
		void Release(const FKey& Key) const { Player()->InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Released, 0.f)); }
		void Mouse(const FKey& Key, float Amount) const { Player()->InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Axis, Amount, 1)); }
		/** Goes to Saved/Screenshots, when there is a screen. */
		static void Photograph(const TCHAR* Name)
		{
			if (FApp::CanEverRender())
			{
				FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Sandbox_%s.png"), Name), false, false);
			}
		}
		void Place(const FVector& Feet, float Yaw)
		{
			Body()->GetCharacterMovement()->StopMovementImmediately();
			Body()->SetActorLocation(Feet + FVector(0.f, 0.f, 99.f), false, nullptr, ETeleportType::TeleportPhysics);
			Player()->SetControlRotation(FRotator(-10.f, Yaw, 0.f));
			Start = At();
		}
	};
	const TSharedRef<FState> State = MakeShared<FState>();
	const auto Then = [this, State](float Delay, TFunction<void()> Step)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State, Delay, Step = MoveTemp(Step)]
		{
			// Counted in game time, so that a pause to load something does not cut a step short.
			const double Now = AutomationCommon::GetAnyGameWorld()->GetTimeSeconds();
			if (State->StepStarted < 0.)
			{
				State->StepStarted = Now;
			}
			if (Now - State->StepStarted < Delay)
			{
				return false;
			}
			State->StepStarted = -1.;
			if (State->Body())
			{
				Step();
			}
			else
			{
				AddError(TEXT("The player has no sandbox character."));
			}
			return true;
		}));
	};

	// Without a screen the game runs at thousands of frames a second, where character movement no longer works. Play at a normal rate.
	IConsoleVariable* MaxFPS = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"));
	const float OldMaxFPS = MaxFPS->GetFloat();
	MaxFPS->Set(60.f, ECVF_SetByCode);

	AutomationOpenMap(TEXT("/Game/Generated/Sandbox/L_Sandbox"));

	Then(1.5f, [this, State]
	{
		TestTrue(TEXT("Stands on the ground"), State->Body()->GetCharacterMovement()->IsMovingOnGround());
		TestNotNull(TEXT("Has a body"), State->Body()->GetMesh()->GetSkeletalMeshAsset());
		TestNotNull(TEXT("Has animations"), State->Body()->GetMesh()->GetAnimInstance());
		State->RealStart = FPlatformTime::Seconds();
		State->FrameStart = GFrameCounter;
		// Unreal does not update the pose of bodies that are not drawn.
		State->Body()->GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		State->Player()->SetControlRotation(FRotator(-10.f, 0.f, 0.f));
		State->Start = State->At();
		State->Press(EKeys::W);
	});
	Then(1.2f, [this, State]
	{
		TestEqual(TEXT("Walking speed"), State->Speed(), ABCSandboxCharacter::WalkSpeed, 10.f);
		TestTrue(TEXT("W walks north"), State->At().X - State->Start.X > 130.f);
		State->Foot = State->Body()->GetMesh()->GetBoneLocation(TEXT("foot_l"), EBoneSpaces::ComponentSpace);
	});
	Then(0.45f, [this, State]
	{
		const FVector Foot = State->Body()->GetMesh()->GetBoneLocation(TEXT("foot_l"), EBoneSpaces::ComponentSpace);
		TestTrue(TEXT("Legs move while walking"), FVector::Dist(Foot, State->Foot) > 5.f);
		FState::Photograph(TEXT("Walking"));
		State->Press(EKeys::LeftShift);
	});
	Then(1.f, [this, State]
	{
		TestEqual(TEXT("Running speed"), State->Speed(), ABCSandboxCharacter::RunSpeed, 15.f);
		State->Release(EKeys::LeftShift);
		State->Release(EKeys::W);
	});
	Then(1.2f, [this, State]
	{
		TestTrue(TEXT("Stops when the key is let go"), State->Speed() < 1.f);
		State->Start = State->At();
		State->Press(EKeys::A);
	});
	Then(0.8f, [this, State]
	{
		TestTrue(TEXT("A walks left"), State->At().Y - State->Start.Y < -60.f);
		State->Release(EKeys::A);
		State->Start = State->At();
		State->Press(EKeys::D);
	});
	Then(1.f, [this, State]
	{
		TestTrue(TEXT("D walks right"), State->At().Y - State->Start.Y > 60.f);
		State->Release(EKeys::D);
		State->Start = State->At();
		State->Press(EKeys::S);
	});
	Then(1.f, [this, State]
	{
		TestTrue(TEXT("S walks back"), State->At().X - State->Start.X < -60.f);
		State->Release(EKeys::S);
		State->View = State->Player()->GetControlRotation().GetNormalized();
		State->Mouse(EKeys::MouseX, 100.f);
		State->Mouse(EKeys::MouseY, 50.f);
	});
	Then(0.6f, [this, State]
	{
		const FRotator Turned = (State->Player()->GetControlRotation() - State->View).GetNormalized();
		AddInfo(FString::Printf(TEXT("Mouse 100 right and 50 up turned the view %.1f right, %.1f up"), Turned.Yaw, Turned.Pitch));
		TestTrue(TEXT("Mouse right looks right"), Turned.Yaw > 2.f);
		TestTrue(TEXT("Mouse up looks up"), Turned.Pitch > 1.f);
		State->Place(FVector(-700.f, 0.f, 0.f), 0.f);
	});
	Then(0.6f, [State]
	{
		State->Start = State->At();
		State->Press(EKeys::SpaceBar);
	});
	Then(0.32f, [this, State]
	{
		TestTrue(TEXT("Jumps about half a metre"), FMath::IsWithin(State->At().Z - State->Start.Z, 35.f, 70.f));
		State->Release(EKeys::SpaceBar);
	});
	Then(1.f, [this, State]
	{
		TestEqual(TEXT("Lands again"), State->At().Z, State->Start.Z, 2.);
		State->Place(FVector(480.f, -600.f, 0.f), 0.f);
		State->Press(EKeys::W);
	});
	Then(3.2f, [this, State]
	{
		TestTrue(TEXT("Climbs the steps to the platform"), State->At().Z - State->Start.Z > 125.f);
		FState::Photograph(TEXT("Platform"));
	});
	Then(5.4f, [this, State]
	{
		TestTrue(TEXT("Walks down the ramp to the ground"), State->At().X > 1720.f && State->At().Z - State->Start.Z < 5.f);
		State->Release(EKeys::W);
		// Straight at the shop's south wall, whose face is at X = -50.
		State->Place(FVector(-250.f, 960.f, 0.f), 0.f);
		State->Press(EKeys::W);
	});
	Then(2.5f, [this, State]
	{
		TestTrue(TEXT("Reaches the wall and does not go through it"), FMath::IsWithin(State->At().X, -100.f, -80.f));
		State->Release(EKeys::W);
		State->Place(FVector(300.f, 560.f, 15.f), 90.f);
		State->Press(EKeys::W);
	});
	Then(2.f, [this, State]
	{
		TestTrue(TEXT("Walks in through the door"), State->At().Y > 760.f && State->At().Y < 1240.f);
		FState::Photograph(TEXT("Shop"));
		State->Release(EKeys::W);
		State->Place(FVector(300.f, 760.f, 15.f), -90.f);
		State->Player()->SetControlRotation(FRotator(-10.f, 0.f, 0.f));
	});
	Then(0.8f, [State]
	{
		// Back against the south wall inside, looking north: the camera must stay in the room.
		State->Place(FVector(20.f, 960.f, 15.f), 0.f);
	});
	Then(1.f, [this, State]
	{
		const FVector Eye = State->Body()->GetCamera()->GetComponentLocation();
		TestTrue(TEXT("Camera does not go through walls"), Eye.X > -25.f);
		FState::Photograph(TEXT("Inside"));
	});
	// Leaves time for the last photograph.
	Then(0.5f, [this, State]
	{
		AddInfo(FString::Printf(TEXT("Average %.0f frames a second, limited to 60"), (GFrameCounter - State->FrameStart) / (FPlatformTime::Seconds() - State->RealStart)));
	});
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([MaxFPS, OldMaxFPS]
	{
		MaxFPS->Set(OldMaxFPS, ECVF_SetByCode);
		return true;
	}));
	return true;
}

#endif

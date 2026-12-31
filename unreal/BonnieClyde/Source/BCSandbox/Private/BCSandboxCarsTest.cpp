// Needs the real characters and cars; it is left out while they are not in the source.
#if WITH_DEV_AUTOMATION_TESTS && __has_include("BCVehicle.h")

#include "BCCharacter.h"
#include "BCVehicle.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "ChaosVehicleWheel.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Misc/App.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Tests/AutomationCommon.h"
#include "UnrealClient.h"

/** The ten cars of the 1920s in a row: is each one a real model, what do they cost together, and can a player get in with E, drive with W and get out. -BCNoPictures, -BCOneCar=name (any vehicle), -BCConsole="one|two" (typed before the pictures, to look at one thing alone), -BCPrefix=name (of the pictures). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBCSandboxCarsTest, "BC.Sandbox.Cars", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FBCSandboxCarsTest::RunTest(const FString&)
{
	struct FState
	{
		double Started = -1.;
		TArray<ABCVehicle*> Cars;
		ABCCharacter* Player = nullptr;
		ACameraActor* Camera = nullptr;
		double Frame = 0., Gpu = 0.;
		int32 Frames = 0;
		float Best = 0.f;
		FVector From = FVector::ZeroVector;
	};
	static const TCHAR* Names[] = { TEXT("chevrolet_superior"), TEXT("essex_coach"), TEXT("dodge_touring"), TEXT("studebaker_commander"), TEXT("ford_tt_truck"), TEXT("cadillac_341"), TEXT("lincoln_l_police"), TEXT("packard_roadster"), TEXT("mack_ac"), TEXT("duesenberg_j") };
	const TSharedRef<FState> State = MakeShared<FState>();
	const bool bPictures = !FParse::Param(FCommandLine::Get(), TEXT("BCNoPictures"));
	FString One;
	FParse::Value(FCommandLine::Get(), TEXT("BCOneCar="), One);
	/** Runs Start once, then waits until Ready or the limit. With a name, being late is an error. */
	const auto Step = [this, State](double Limit, TFunction<void()> Start, TFunction<bool()> Ready = nullptr, const FString& What = FString())
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State, Limit, Start, Ready, What]
		{
			const double Now = FPlatformTime::Seconds();
			if (State->Started < 0.) { State->Started = Now; if (Start) { Start(); } }
			const bool bReady = Ready && Ready();
			if (!bReady && Now - State->Started < Limit) { return false; }
			if (!What.IsEmpty()) { AddInfo(FString::Printf(TEXT("CARS %s: %s after %.1f s"), *What, bReady ? TEXT("yes") : TEXT("NO"), Now - State->Started)); if (!bReady) { AddError(TEXT("Did not happen: ") + What); } }
			State->Started = -1.;
			return true;
		}));
	};
	const auto Key = [State](const FKey& Which, bool bDown) { State->Player->GetWorld()->GetFirstPlayerController()->InputKey(FInputKeyEventArgs::CreateSimulated(Which, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f)); };
	const auto Look = [State](const FVector& Eye, const FVector& At, float Fov)
	{
		State->Camera->SetActorLocationAndRotation(Eye, (At - Eye).Rotation());
		State->Camera->GetCameraComponent()->SetFieldOfView(Fov);
	};
	// Runs at the same time write to the same folder, so each can have a prefix of its own.
	FString Prefix = TEXT("Cars");
	FParse::Value(FCommandLine::Get(), TEXT("BCPrefix="), Prefix);
	const auto Shot = [Step, bPictures, Prefix](const FString& Name) { if (bPictures) { Step(0.5, [Name, Prefix] { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s_%s.png"), *Prefix, *Name), false, false); }); } };

	Step(0., [] { GEngine->Exec(AutomationCommon::GetAnyGameWorld(), TEXT("Open /Game/Generated/Sandbox/L_Sandbox?game=/Script/BCOnline.BCOnlineGameMode")); });
	Step(60., nullptr, [State]
	{
		UWorld* World = AutomationCommon::GetAnyGameWorld();
		APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		State->Player = Player ? Cast<ABCCharacter>(Player->GetPawn()) : nullptr;
		return State->Player && World->GetName() == TEXT("L_Sandbox");
	}, TEXT("map is open"));
	const FVector Middle(-6000.f, -4000.f, 0.f);
	Step(3., [this, State, Middle, Look, One]
	{
		UWorld* World = State->Player->GetWorld();
		GEngine->Exec(World, TEXT("DisableAllScreenMessages"));
		UBCVehicleServiceBase* Service = UBCVehicleServiceBase::Get(World);
		for (int32 Index = 0; Service && Index < UE_ARRAY_COUNT(Names); ++Index)
		{
			if (!One.IsEmpty() && Index > 0) { break; }
			FBCVehicleSpawn Car;
			Car.Model = One.IsEmpty() ? FName(Names[Index]) : FName(*One);
			Car.Transform = FTransform(FRotator::ZeroRotator, Middle + FVector(0.f, (Index - 4.5f) * 330.f, 5.f));
			Car.Owner = TEXT("player");
			Car.bKeys = true;
			Car.Fuel = 1.f;
			Car.Dirt = 0.f;
			ABCVehicle* Made = Cast<ABCVehicle>(Service->SpawnVehicle(Car));
			if (Made) { State->Cars.Add(Made); } else { AddError(FString::Printf(TEXT("Could not place %s"), Names[Index])); }
		}
		State->Camera = World->SpawnActor<ACameraActor>();
		State->Camera->GetCameraComponent()->bConstrainAspectRatio = false;
		World->GetFirstPlayerController()->SetViewTarget(State->Camera);
		FString Console;
		if (FParse::Value(FCommandLine::Get(), TEXT("BCConsole="), Console, false))
		{
			TArray<FString> Lines;
			Console.TrimQuotes().ParseIntoArray(Lines, TEXT("|"));
			for (const FString& Line : Lines) { GEngine->Exec(State->Player->GetWorld(), *Line); }
		}
		Look(Middle + FVector(2300.f, -900.f, 520.f), Middle + FVector(0.f, -60.f, 40.f), 72.f);
	});
	Step(8., nullptr);
	Shot(TEXT("All"));
	// The origin of a car lies where its tyres touch the ground.
	const auto Height = [](const ABCVehicle* Car)
	{
		FHitResult Ground;
		FCollisionQueryParams Without;
		Without.AddIgnoredActor(Car);
		const FVector At = Car->GetActorLocation();
		return Car->GetWorld()->LineTraceSingleByChannel(Ground, At + FVector(0.f, 0.f, 200.f), At - FVector(0.f, 0.f, 400.f), ECC_WorldStatic, Without) ? At.Z - Ground.ImpactPoint.Z : -999.;
	};
	Step(0., [this, State, Height]
	{
		for (const ABCVehicle* Car : State->Cars)
		{
			FBCVehicleReadout Readout;
			Car->GetReadout(Readout);
			TArray<UStaticMeshComponent*> Parts;
			Car->GetComponents(Parts);
			int32 Triangles = 0, Real = 0, Nanite = 0;
			for (const UStaticMeshComponent* Part : Parts)
			{
				const UStaticMesh* Mesh = Part->GetStaticMesh();
				if (!Mesh || !Part->IsVisible()) { continue; }
				if (Mesh->GetPathName().Contains(TEXT("/Generated/Art/"))) { ++Real; }
				if (Mesh->HasValidNaniteData()) { ++Nanite; }
				Triangles += Mesh->GetNumTriangles(0);
			}
			const FVector Size = Car->GetComponentsBoundingBox(false).GetSize();
			AddInfo(FString::Printf(TEXT("CARS %s: %d of %d parts are the real model, %d Nanite, %d triangles, %.0f x %.0f x %.0f cm, tilt %.1f, stands %.1f cm above the ground"), *Car->GetName(), Real, Parts.Num(), Nanite, Triangles, Size.X, Size.Y, Size.Z, Car->GetActorUpVector().Z, Height(Car)));
			TestTrue(Car->GetName() + TEXT(" is a real model"), Real > 0);
		}
	});
	for (int32 Turn = 0; Turn < 2; ++Turn)
	{
		const bool bShown = Turn == 0;
		Step(1., [State, bShown] { IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"))->Set(0.f, ECVF_SetByCode); for (ABCVehicle* Car : State->Cars) { Car->SetActorHiddenInGame(!bShown); } });
		Step(3., [State] { State->Frames = 0; State->Frame = State->Gpu = 0.; }, [State] { ++State->Frames; State->Frame += FApp::GetDeltaTime() * 1000.; State->Gpu += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()); return false; });
		Step(0., [this, State, bShown] { const double N = FMath::Max(1, State->Frames); AddInfo(FString::Printf(TEXT("CARS cost, all %s: frame %.2f ms, GPU %.2f"), bShown ? TEXT("shown") : TEXT("hidden"), State->Frame / N, State->Gpu / N)); });
	}
	Step(0.2, [State] { IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"))->Set(60.f, ECVF_SetByCode); for (ABCVehicle* Car : State->Cars) { Car->SetActorHiddenInGame(false); } });
	for (int32 Index = 0; Index < (One.IsEmpty() ? UE_ARRAY_COUNT(Names) : 1); ++Index)
	{
		const FString Name = One.IsEmpty() ? FString(Names[Index]) : One;
		const auto Car = [State, Index] { return State->Cars.IsValidIndex(Index) ? State->Cars[Index] : nullptr; };
		Step(1.2, [State, Car, Look]
		{
			for (ABCVehicle* Each : State->Cars) { Each->SetActorHiddenInGame(Each != Car()); }
			State->Player->SetActorHiddenInGame(true);
			State->Player->GetWorld()->GetFirstPlayerController()->SetViewTarget(State->Camera);
			if (Car()) { const FVector At = Car()->GetActorLocation(); Look(At + FVector(600.f, 480.f, 190.f), At + FVector(0.f, 0.f, 75.f), 46.f); }
		});
		Shot(Name);
		// The player walks up to the driver's door and uses the keys, as anybody would.
		Step(0.6, [State, Car]
		{
			if (!Car()) { return; }
			State->Player->SetActorHiddenInGame(false);
			State->Player->GetWorld()->GetFirstPlayerController()->SetViewTarget(State->Player);
			const FVector Door = Car()->GetDoorTransform(0).GetLocation(), Middle = Car()->GetActorLocation();
			const FVector Side = (FVector(Door.X, Door.Y, 0.f) - FVector(Middle.X, Middle.Y, 0.f)).ProjectOnToNormal(Car()->GetActorRightVector()).GetSafeNormal();
			State->Player->TeleportTo(FVector(Door.X, Door.Y, 105.f) + Side * 45.f, (-Side).Rotation());
			State->Player->GetWorld()->GetFirstPlayerController()->SetControlRotation(FRotator(-10.f, (-Side).Rotation().Yaw, 0.f));
		});
		Step(0.15, [Key] { Key(EKeys::E, true); });
		Step(12., [Key] { Key(EKeys::E, false); }, [State, Car] { return Car() && Car()->GetOccupant(0) == State->Player && Car()->GetSeatPhase(0) == EBCSeatPhase::Seated; }, Name + TEXT(": in the driver's seat"));
		// Where the driver is, seen from the car, against where the seat is.
		const auto Seat = [this, State, Car, Name](const TCHAR* When)
		{
			if (!Car() || Car()->GetOccupant(0) != State->Player) { return; }
			const FVector Hips = Car()->GetActorTransform().InverseTransformPosition(State->Player->GetMesh()->GetBoneLocation(TEXT("hips")));
			const FVector Bench = Car()->GetActorTransform().InverseTransformPosition(Car()->GetSeatTransform(0).GetLocation());
			FBCVehicleReadout Readout;
			Car()->GetReadout(Readout);
			AddInfo(FString::Printf(TEXT("CARS %s %s: hips %s, seat %s, engine %s"), *Name, When, *Hips.ToCompactString(), *Bench.ToCompactString(), Readout.bEngineOn ? TEXT("on") : TEXT("OFF")));
			if (const UChaosWheeledVehicleMovementComponent* Drive = Car()->FindComponentByClass<UChaosWheeledVehicleMovementComponent>())
			{
				UPrimitiveComponent* Hull = Cast<UPrimitiveComponent>(Car()->GetRootComponent());
				FString Text = FString::Printf(TEXT("CARS %s %s: origin %.1f, mass %.0f, awake %d, gear %d, rpm %.0f; wheels"), *Name, When, Car()->GetActorLocation().Z, Hull ? Hull->GetMass() : -1.f, Hull && Hull->IsAnyRigidBodyAwake(), Drive->GetCurrentGear(), Drive->GetEngineRotationSpeed());
				for (int32 i = 0; i < Drive->Wheels.Num(); ++i)
				{
					const FWheelStatus& Now = Drive->GetWheelState(i);
					Text += FString::Printf(TEXT(" [touches %d, length %.2f, spring %.0f, rate %.0f, up %.1f, down %.1f, drive %.0f, brake %.0f]"), Now.bInContact, Now.NormalizedSuspensionLength, Now.SpringForce, Drive->Wheels[i]->SpringRate, Drive->Wheels[i]->SuspensionMaxRaise, Drive->Wheels[i]->SuspensionMaxDrop, Now.DriveTorque, Now.BrakeTorque);
				}
				AddInfo(Text);
			}
			TestTrue(Name + TEXT(": the driver is on the seat ") + When, FVector::Dist2D(Hips, Bench) < 35.f);
		};
		const auto Beside = [State, Car, Look]
		{
			State->Player->GetWorld()->GetFirstPlayerController()->SetViewTarget(State->Camera);
			const FTransform Now = Car() ? Car()->GetActorTransform() : FTransform::Identity;
			Look(Now.TransformPosition(FVector(330.f, 470.f, 175.f)), Now.TransformPosition(FVector(-10.f, 0.f, 95.f)), 48.f);
		};
		Step(1.5, nullptr);
		Step(0., [Seat] { Seat(TEXT("after getting in")); });
		if (bPictures) { Step(0.3, Beside); }
		Shot(Name + TEXT("_in"));
		Step(9., [State, Car, Key] { State->Best = 0.f; if (Car()) { State->From = Car()->GetActorLocation(); } Key(EKeys::W, true); }, [State, Car] { State->Best = FMath::Max(State->Best, Car() ? Car()->GetForwardSpeed() : 0.f); return Car() && FVector::Dist2D(Car()->GetActorLocation(), State->From) > 1500.f; }, Name + TEXT(": 15 m with W"));
		Step(6., [Key] { Key(EKeys::W, false); Key(EKeys::SpaceBar, true); }, [Car] { return Car() && FMath::Abs(Car()->GetForwardSpeed()) < 10.f; }, Name + TEXT(": stops"));
		Step(0., [Seat] { Seat(TEXT("after driving")); });
		Step(0., [this, State, Name] { AddInfo(FString::Printf(TEXT("CARS %s: top speed on the way %.0f cm/s"), *Name, State->Best)); });
		Step(0.5, [Key] { Key(EKeys::SpaceBar, false); });
		Step(0.15, [Key] { Key(EKeys::E, true); });
		Step(8., [Key] { Key(EKeys::E, false); }, [State] { return !State->Player->GetSeatVehicle(); }, Name + TEXT(": out again"));
	}
	return true;
}

#endif

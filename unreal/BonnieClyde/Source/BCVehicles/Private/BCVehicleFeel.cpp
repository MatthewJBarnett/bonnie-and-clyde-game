// BC.Drive.Feel: drives the car the host sits in through the first minute of a new driver and writes one line for each number of docs/unreal/vehicles.md, "How it feels to drive".
#include "BCVehicle.h"
#include "BCVehicleHullComponent.h"
#include "BCVehicleSubsystem.h"
#include "BCVehicleUserComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Containers/Ticker.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING

namespace
{
	enum class EFeelStep : uint8 { Settle, Away, Brake, Gather, Bend, Straighten, Back, Wall, Free, Done };

	struct FDriveFeel
	{
		TWeakObjectPtr<ABCVehicle> Car;
		TWeakObjectPtr<AStaticMeshActor> Wall;
		FTransform Home;
		FVector From = FVector::ZeroVector;
		EFeelStep Step = EFeelStep::Settle;
		/** What comes when the car stands and is back at its place. */
		EFeelStep After = EFeelStep::Done;
		bool bGoHome = false;
		double Since = 0.0;
		double Moved = -1.0;
		double At30 = -1.0;
		double Lean = 1.0;
		int32 Yes = 0;
		int32 All = 0;
		FTSTicker::FDelegateHandle Ticker;
	};

	TSharedPtr<FDriveFeel> FeelRun;

	void SayFeel(FDriveFeel& Run, const TCHAR* What, double Value, const TCHAR* Unit, bool bGood, const TCHAR* Target)
	{
		++Run.All;
		Run.Yes += bGood ? 1 : 0;
		UE_LOG(LogBCVehicles, Display, TEXT("DRIVE %s: %.1f %s, wanted %s: %s"), What, Value, Unit, Target, bGood ? TEXT("yes") : TEXT("NO"));
	}

	void NextFeel(FDriveFeel& Run, EFeelStep Step, bool bHomeFirst)
	{
		Run.bGoHome = bHomeFirst;
		Run.After = Step;
		if (!bHomeFirst)
		{
			Run.Step = Step;
		}
		Run.Since = Run.Car->GetWorld()->GetTimeSeconds();
		Run.From = Run.Car->GetActorLocation();
	}

	void PutFeelWall(FDriveFeel& Run)
	{
		// Eight metres before the bumper, on the ground of the car.
		const FVector Place = Run.Home.TransformPosition(FVector(1000.0, 0.0, 100.0));
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AStaticMeshActor* Wall = Run.Car->GetWorld()->SpawnActor<AStaticMeshActor>(Place, Run.Home.Rotator(), Params);
		if (Wall)
		{
			Wall->SetMobility(EComponentMobility::Movable);
			Wall->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
			Wall->SetActorScale3D(FVector(0.4, 6.0, 3.0));
			Run.Wall = Wall;
		}
	}

	bool TickFeel(float)
	{
		const TSharedPtr<FDriveFeel> Keep = FeelRun;
		if (!Keep.IsValid())
		{
			return false;
		}
		FDriveFeel& Run = *Keep;
		ABCVehicle* Car = Run.Car.Get();
		UBCVehicleUserComponent* User = Car && Car->IsLocallyDriven() ? UBCVehicleUserComponent::GetLocal(Car->GetWorld()) : nullptr;
		if (!User)
		{
			UE_LOG(LogBCVehicles, Warning, TEXT("DRIVE result: stopped, nobody at the wheel any more"));
			if (Run.Wall.IsValid())
			{
				Run.Wall->Destroy();
			}
			FeelRun.Reset();
			return false;
		}
		const double Now = Car->GetWorld()->GetTimeSeconds();
		const double T = Now - Run.Since;
		const float Speed = Car->GetForwardSpeed();
		const double Way = FVector::Dist2D(Car->GetActorLocation(), Run.From);
		FBCDriveInput Input;
		if (Run.bGoHome)
		{
			// Stops by its own brakes first: taking the speed away would count as a crash.
			Input.bHandbrake = true;
			if (FMath::Abs(Speed) < 20.f || T > 6.0)
			{
				Car->SetActorLocationAndRotation(Run.Home.GetLocation() + FVector(0.0, 0.0, 5.0), Run.Home.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
				Run.bGoHome = false;
				Run.Step = Run.After;
				Run.Since = Now + 0.7;
				Run.From = Run.Home.GetLocation();
				if (Run.Step == EFeelStep::Wall)
				{
					PutFeelWall(Run);
				}
			}
			User->Override(Input);
			return true;
		}
		if (T < 0.0)
		{
			Input.bHandbrake = true;
			User->Override(Input);
			return true;
		}
		switch (Run.Step)
		{
		case EFeelStep::Settle:
			if (Car->GetCondition().Has(BCVehicleFlag::Engine) || T > 8.0)
			{
				NextFeel(Run, EFeelStep::Away, false);
			}
			break;
		case EFeelStep::Away:
			Input.Throttle = 1.f;
			Run.Moved = Run.Moved < 0.0 && Speed > 30.f ? T : Run.Moved;
			Run.At30 = Run.At30 < 0.0 && Speed > 833.f ? T : Run.At30;
			if (Speed > 1389.f || T > 20.0)
			{
				SayFeel(Run, TEXT("key to first movement"), Run.Moved, TEXT("s"), Run.Moved >= 0.0 && Run.Moved < 0.4, TEXT("under 0.4"));
				SayFeel(Run, TEXT("0 to 30 km/h"), Run.At30, TEXT("s"), Run.At30 >= 0.0 && Run.At30 < 3.5, TEXT("under 3.5"));
				SayFeel(Run, TEXT("0 to 50 km/h"), T, TEXT("s"), T < 7.0, TEXT("under 7"));
				NextFeel(Run, EFeelStep::Brake, false);
			}
			break;
		case EFeelStep::Brake:
			Input.Throttle = -1.f;
			if (Speed < 60.f || T > 8.0)
			{
				SayFeel(Run, TEXT("full brake from 50 km/h"), Way / 100.0, TEXT("m"), Way < 1600.0, TEXT("under 16"));
				NextFeel(Run, EFeelStep::Gather, true);
			}
			break;
		case EFeelStep::Gather:
			Input.Throttle = 1.f;
			if (Speed > 833.f || T > 10.0)
			{
				NextFeel(Run, EFeelStep::Bend, false);
			}
			break;
		case EFeelStep::Bend:
		{
			Input.Steer = -1.f;
			Input.Throttle = Speed < 833.f ? 1.f : 0.f;
			Run.Lean = FMath::Min(Run.Lean, Car->GetActorUpVector().Z);
			const double Turned = FMath::Abs(FMath::FindDeltaAngleDegrees(Run.Home.Rotator().Yaw, Car->GetActorRotation().Yaw));
			if (Turned > 90.0 || T > 6.0)
			{
				SayFeel(Run, TEXT("a quarter turn with the full key at 30 km/h"), T, TEXT("s"), T < 2.8, TEXT("under 2.8"));
				SayFeel(Run, TEXT("room for it"), Way / 141.4, TEXT("m"), Way < 141.4 * 13.0, TEXT("under 13"));
				SayFeel(Run, TEXT("lean in it"), FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Run.Lean, -1.0, 1.0))), TEXT("degrees"), Run.Lean > 0.97, TEXT("under 14"));
				NextFeel(Run, EFeelStep::Straighten, false);
			}
			break;
		}
		case EFeelStep::Straighten:
			Input.Throttle = 0.5f;
			if (FMath::Abs(Car->GetHull()->GetPhysicsAngularVelocityInRadians().Z) < 0.06 || T > 3.0)
			{
				SayFeel(Run, TEXT("key let go until it runs straight"), T, TEXT("s"), T < 0.6, TEXT("under 0.6"));
				NextFeel(Run, EFeelStep::Back, true);
			}
			break;
		case EFeelStep::Back:
			Input.Throttle = -1.f;
			if (T > 2.0)
			{
				SayFeel(Run, TEXT("two seconds backwards"), Way / 100.0, TEXT("m"), Way > 350.0, TEXT("over 3.5"));
				NextFeel(Run, EFeelStep::Wall, true);
			}
			break;
		case EFeelStep::Wall:
			Input.Throttle = 1.f;
			if (T > 4.0)
			{
				SayFeel(Run, TEXT("bump into a wall at town speed, still upright"), Car->GetActorUpVector().Z, TEXT("of 1"), Car->GetActorUpVector().Z > 0.95 && Way < 1000.0, TEXT("over 0.95"));
				NextFeel(Run, EFeelStep::Free, false);
			}
			break;
		case EFeelStep::Free:
			Input.Throttle = -1.f;
			Input.Steer = 1.f;
			if (T > 2.5)
			{
				SayFeel(Run, TEXT("away from the wall after 2.5 s of S and D"), Way / 100.0, TEXT("m"), Way > 350.0, TEXT("over 3.5"));
				if (Run.Wall.IsValid())
				{
					Run.Wall->Destroy();
				}
				NextFeel(Run, EFeelStep::Done, true);
			}
			break;
		default:
			UE_LOG(LogBCVehicles, Display, TEXT("DRIVE result: %d of %d as wanted, %s"), Run.Yes, Run.All, *Car->GetSpec().Id.ToString());
			FeelRun.Reset();
			return false;
		}
		User->Override(Input);
		return true;
	}

	void StartFeel(const TArray<FString>& Args, UWorld* World)
	{
		UBCVehicleUserComponent* User = UBCVehicleUserComponent::GetLocal(World);
		const APlayerController* Player = User ? Cast<APlayerController>(User->GetOwner()) : nullptr;
		const APawn* Person = Player ? ToRawPtr(Player->GetPawn()) : nullptr;
		ABCVehicle* Car = UBCVehicleSubsystem::FindVehicleOf(Person);
		if (!Car || !Car->IsLocallyDriven() || !Car->HasAuthority())
		{
			UE_LOG(LogBCVehicles, Warning, TEXT("BC.Drive.Feel: sit at the wheel first, as the host. The car needs 60 m of free road ahead and 15 m to its left."));
			return;
		}
		if (FeelRun.IsValid())
		{
			UE_LOG(LogBCVehicles, Warning, TEXT("BC.Drive.Feel is still driving."));
			return;
		}
		FeelRun = MakeShared<FDriveFeel>();
		FeelRun->Car = Car;
		FeelRun->Home = Car->GetActorTransform();
		FeelRun->From = Car->GetActorLocation();
		FeelRun->Since = World->GetTimeSeconds();
		FeelRun->Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&TickFeel), 0.f);
	}

	FAutoConsoleCommandWithWorldAndArgs DriveFeelCommand(TEXT("BC.Drive.Feel"), TEXT("BC.Drive.Feel: drives the car you sit in for about 40 s (away, brake, bend, back, a wall) and writes DRIVE lines into the log. Needs 60 m of free road ahead and 15 m to the left."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&StartFeel));
}

#endif

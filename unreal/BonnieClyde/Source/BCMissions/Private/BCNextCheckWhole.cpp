// The step "whole" of Scripts/check_next.sh, and the watch that runs in all the others: nobody has the keys in a town that is not whole, no car moves by itself when it comes into the
// world, and a fast drive through the town meets no gap (docs/unreal/PLAYTEST.md, M23).

#include "BCNextCheck.h"

#if !UE_BUILD_SHIPPING

#include "BCGameUserSettings.h"
#include "BCMissionWorld.h"
#include "BCTestMap.h"
#include "BCWholeWorld.h"
#include "Algo/Reverse.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Interfaces/BCWorldGenInterface.h"

namespace BCWholeCheck
{
	/** From one end of the small game to the other, and back to the bank. */
	const TCHAR* const Jumps[] = { TEXT("grapevine_store"), TEXT("dallas_boxing"), TEXT("barrow_station"), TEXT("grapevine_bank") };
	constexpr int32 JumpCount = UE_ARRAY_COUNT(Jumps);
	/** Medium and back, three times. */
	constexpr int32 Changes = 6;
	/** cm of road there, and the same back. */
	constexpr double RoadWay = 70000.0;

	void Add(FString& Faults, const FString& What)
	{
		if (!Faults.Contains(What) && Faults.Len() < 700)
		{
			Faults += (Faults.IsEmpty() ? TEXT("") : TEXT("; ")) + What;
		}
	}

	bool HasSomebody(const IBCVehicleInterface& Car)
	{
		for (int32 Seat = 0; Seat < Car.GetNumSeats(); ++Seat)
		{
			if (Car.GetOccupant(Seat))
			{
				return true;
			}
		}
		return false;
	}
}

void FBCNextCheck::WatchWhole()
{
	UWorld* Here = World();
	APlayerController* Mine = Here ? Player() : nullptr;
	const APawn* Person = Mine ? Me() : nullptr;
	const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person);
	const UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Mine);
	const double Now = FPlatformTime::Seconds();
	static int32 HelpedBefore = 0;
	if (const int32 Times = FBCWholeWorld::CountHelp(); Times > HelpedBefore)
	{
		HelpedBefore = Times;
		BCWholeCheck::Add(WholeFaults, FString::Printf(TEXT("in part %d the town did not get whole by waiting, and the game had to load it anew or go back to the first page (the log says what was missing)"), Part));
	}
	if (!Body || !Screen || Screen->IsInTitle() || Screen->IsPreparing() || !BCTestMap::IsTownGame(Here))
	{
		WholeBadSince = WholeHeldSince = 0.0;
		return;
	}
	// How long somebody looks at the photograph.
	const bool bHeld = Body->IsHeldForGround() || FBCWholeWorld::IsCovered();
	WholeHeldSince = !bHeld ? 0.0 : WholeHeldSince > 0.0 ? WholeHeldSince : Now;
	if (bHeld && Now - WholeHeldSince > 25.0)
	{
		BCWholeCheck::Add(WholeFaults, FString::Printf(TEXT("in part %d, longer than 25 s behind the picture"), Part));
	}
	WholeLongest = bHeld ? FMath::Max(WholeLongest, Now - WholeHeldSince) : WholeLongest;

	const APlayerCameraManager* Lens = Mine->PlayerCameraManager;
	const bool bDark = Screen->GetDark() > 0.9f || (Lens && Lens->bEnableFading && Lens->FadeAmount > 0.9f);
	const AActor* Ride = Body->GetSeat().Vehicle;
	const AActor* Mover = Ride ? Ride : Person;
	const FString Lacks = bDark ? FString() : FBCWholeWorld::Ask(Here, Mover->GetActorLocation(), EBCWhole::Here, 0.0, Mover, true);
	WholeBadSince = Lacks.IsEmpty() ? 0.0 : WholeBadSince > 0.0 ? WholeBadSince : Now;
	// One or two pictures are allowed: the picture comes after 0.15 s (FBCWholeWorld::Watch).
	if (WholeBadSince > 0.0 && Now - WholeBadSince > 0.5)
	{
		BCWholeCheck::Add(WholeFaults, FString::Printf(TEXT("in part %d, seen for half a second without %s"), Part, *Lacks));
		WholeBadSince = Now + 5.0;
	}

	// Every empty car in the first second after it is seen here for the first time.
	const UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(Here);
	TArray<APawn*> Cars;
	if (Vehicles)
	{
		Vehicles->GetVehicles(Cars);
	}
	NewCars.RemoveAll([](const FNewCar& One) { return !One.Car.IsValid(); });
	for (APawn* One : Cars)
	{
		if (!One || NewCars.ContainsByPredicate([One](const FNewCar& Known) { return Known.Car.Get() == One; }))
		{
			continue;
		}
		FNewCar& Made = NewCars.AddDefaulted_GetRef();
		Made.Car = One;
		Made.At = One->GetActorLocation();
		Made.Since = Now;
	}
	for (FNewCar& One : NewCars)
	{
		const APawn* Pawn = One.Car.Get();
		const IBCVehicleInterface* Empty = One.Since > 0.0 ? Cast<IBCVehicleInterface>(Pawn) : nullptr;
		if (!Empty)
		{
			continue;
		}
		if (BCWholeCheck::HasSomebody(*Empty) || FVector::DistSquared2D(Pawn->GetActorLocation(), Mover->GetActorLocation()) < FMath::Square(600.0))
		{
			// Driven, or somebody is near enough to have pushed it.
			One.Since = 0.0;
		}
		else if (Now - One.Since < 0.15)
		{
			// It is put onto its wheels in the picture in which it is made; what comes after that is seen.
			One.At = Pawn->GetActorLocation();
		}
		else if (const double Moved = FVector::Dist(One.At, Pawn->GetActorLocation()); Moved > 3.0)
		{
			BCWholeCheck::Add(WholeFaults, FString::Printf(TEXT("the empty car %s moved %.0f cm by itself in its first second"), *Pawn->GetName(), Moved));
			One.Since = 0.0;
		}
		else if (Now - One.Since > 1.15)
		{
			One.Since = 0.0;
		}
	}
}

bool FBCNextCheck::DriveOn()
{
	UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(World());
	const FVector Here = Car->GetActorLocation();
	while (WholeRoute.IsValidIndex(WholeNext) && FVector::Dist2D(WholeRoute[WholeNext], Here) < FMath::Max(600.0, Car->GetVelocity().Size2D() * 0.45))
	{
		++WholeNext;
	}
	if (!Vehicles || !WholeRoute.IsValidIndex(WholeNext))
	{
		return false;
	}
	const auto TurnTo = [&](const FVector& Where) { return FMath::FindDeltaAngleDegrees(Car->GetActorRotation().Yaw, (Where - Here).Rotation().Yaw); };
	const double Turn = TurnTo(WholeRoute[WholeNext]);
	// What comes in two seconds decides how fast he may be now.
	const double Bend = FMath::Abs(TurnTo(WholeRoute[FMath::Min(WholeNext + 12, WholeRoute.Num() - 1)]));
	const double Speed = Car->GetVelocity().Size2D();
	const double Want = FMath::GetMappedRangeValueClamped(FVector2D(5.0, 60.0), FVector2D(3400.0, 500.0), FMath::Max(Bend, FMath::Abs(Turn)));
	Vehicles->SetLocalDriveInput(Speed < Want ? 1.f : 0.f, Speed > Want * 1.15 ? 1.f : 0.f, static_cast<float>(FMath::Clamp(Turn / 28.0, -1.0, 1.0)), false);
	WholeFastest = FMath::Max(WholeFastest, Speed);
	return true;
}

// Parts: 0 jumps, 1 is held there, 2 the graphics, 3 to 5 into a car, 6 there, 7 back.
FBCNextCheck::EResult FBCNextCheck::WholeTown()
{
	using BCWholeCheck::JumpCount;
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World());
	UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(World());
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World());
	IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Me());
	if (!Things || !Vehicles || !Map || !Map->IsReady() || !Body)
	{
		return EResult::Going;
	}
	if (Part == 0)
	{
		if (Count == 0)
		{
			WholeLongest = WholeFastest = WholeWay = 0.0;
			if (const TArray<FName>& Never = FBCWholeWorld::GetNeverBuilt(); !Never.IsEmpty())
			{
				BCWholeCheck::Add(WholeFaults, FString::Printf(TEXT("%d houses were never built, the first is %s (the log names all)"), Never.Num(), *Never[0].ToString()));
			}
		}
		if (Count >= JumpCount)
		{
			Count = 0;
			Part = 2;
			PartSince = FPlatformTime::Seconds();
			return EResult::Going;
		}
		const FBCPlace* Place = Things->FindPlace(FName(BCWholeCheck::Jumps[Count]));
		if (!Place)
		{
			BCWholeCheck::Add(WholeFaults, FString(TEXT("there is no house called ")) + BCWholeCheck::Jumps[Count]);
			++Count;
			return EResult::Going;
		}
		const FVector Door = Place->GetDoorLocation();
		FVector Feet = Door + (Door - Place->Transform.GetLocation()).GetSafeNormal2D() * 300.0;
		BCMissionWorld::HasFloor(World(), Feet);
		Body->TeleportCharacter(Feet + FVector(0.0, 0.0, 96.0), (Door - Feet).GetSafeNormal2D().Rotation());
		From = Feet;
		Next();
		return EResult::Going;
	}
	if (Part == 1)
	{
		if (Body->IsHeldForGround())
		{
			return EResult::Going;
		}
		if (T() < 1.5)
		{
			// The watch looks at the town meanwhile.
			return EResult::Going;
		}
		if (FVector::Dist2D(Me()->GetActorLocation(), From) > 400.0)
		{
			BCWholeCheck::Add(WholeFaults, FString(TEXT("did not arrive at ")) + BCWholeCheck::Jumps[Count]);
		}
		++Count;
		Part = 0;
		PartSince = FPlatformTime::Seconds();
		return EResult::Going;
	}
	if (Part == 2)
	{
		UBCGameUserSettings* Settings = UBCGameUserSettings::Get();
		if (!Settings || Count >= BCWholeCheck::Changes)
		{
			Count = 0;
			Next();
			return EResult::Going;
		}
		if (T() < 2.0)
		{
			return EResult::Going;
		}
		if (Count == 0)
		{
			Measured[0] = static_cast<double>(static_cast<int32>(Settings->GetPreset()));
		}
		const EBCGraphicsPreset Usual = static_cast<EBCGraphicsPreset>(static_cast<int32>(Measured[0]));
		const EBCGraphicsPreset Other = Usual == EBCGraphicsPreset::Medium ? EBCGraphicsPreset::High : EBCGraphicsPreset::Medium;
		Settings->SetPreset(Count % 2 == 0 ? Other : Usual);
		++Count;
		PartSince = FPlatformTime::Seconds();
		return EResult::Going;
	}
	if (Part == 3)
	{
		FBCRoadPoint Road;
		if (!Map->FindNearestRoad(Me()->GetActorLocation(), 6000.f, Road))
		{
			Note = TEXT("there is no road at the bank");
			return EResult::No;
		}
		const FBCPlace* Away = Things->FindPlace(TEXT("dallas_boxing"));
		WholeRoute.Reset();
		if (!Away || !Map->FindRoute(Road.Position, Away->GetDoorLocation(), WholeRoute) || WholeRoute.Num() < 20)
		{
			Note = TEXT("there is no way along the roads from the bank");
			return EResult::No;
		}
		double Way = 0.0;
		for (int32 Index = 1; Index < WholeRoute.Num(); ++Index)
		{
			Way += FVector::Dist2D(WholeRoute[Index - 1], WholeRoute[Index]);
			if (Way > BCWholeCheck::RoadWay)
			{
				WholeRoute.SetNum(Index + 1);
				break;
			}
		}
		FBCVehicleSpawn One;
		One.Model = TEXT("ford_v8_b400");
		One.Transform = FTransform(FRotator(0.0, (WholeRoute[4] - WholeRoute[0]).Rotation().Yaw, 0.0), WholeRoute[1] + FVector(0.0, 0.0, 20.0));
		Car = Vehicles->SpawnVehicle(One);
		Next();
		return EResult::Going;
	}
	IBCVehicleInterface* Motor = Cast<IBCVehicleInterface>(Car.Get());
	if (!Motor)
	{
		Note = TEXT("the car is gone");
		return EResult::No;
	}
	if (Part == 4)
	{
		if (T() > 1.5)
		{
			const FVector Door = Motor->GetDoorTransform(0).GetLocation();
			Put(Door + (Door - Car->GetActorLocation()).GetSafeNormal2D() * 60.0, Car->GetActorLocation());
			Next();
		}
		return EResult::Going;
	}
	if (Part == 5)
	{
		if (BCMissionWorld::VehicleOf(Me()) != Car.Get())
		{
			if (T() > 1.0 + 8.0 * Count && !Body->IsHeldForGround())
			{
				++Count;
				Motor->TryEnter(Me(), 0);
			}
			Note = TEXT("the driver does not get into the car");
			return T() > 30.0 ? EResult::No : EResult::Going;
		}
		if (Motor->GetSeatPhase(0) == EBCSeatPhase::Seated)
		{
			Motor->SetEngineOn(true);
			WholeNext = 2;
			From = Car->GetActorLocation();
			Measured[1] = 0.0;
			Count = 0;
			Next();
		}
		return EResult::Going;
	}
	if (Part == 6 || Part == 7)
	{
		Motor->Repair(1.f, true);
		const FVector Here = Car->GetActorLocation();
		WholeWay += FMath::Min(200.0, FVector::Dist2D(Here, From));
		From = Here;
		if (BCMissionWorld::VehicleOf(Me()) != Car.Get())
		{
			Note = TEXT("the driver has lost the car on the way");
			return EResult::No;
		}
		if (Car->GetVelocity().SizeSquared2D() > FMath::Square(150.0))
		{
			Measured[1] = T();
		}
		else if (T() - Measured[1] > 5.0)
		{
			// Against a post or another car: on a little further along the road, at most six times. The jump itself is no fault.
			if (++Count > 6)
			{
				Note = TEXT("the car gets stuck again and again");
				return EResult::No;
			}
			WholeNext = FMath::Min(WholeNext + 6, WholeRoute.Num() - 2);
			Car->SetActorLocationAndRotation(WholeRoute[WholeNext] + FVector(0.0, 0.0, 30.0), FRotator(0.0, (WholeRoute[WholeNext + 1] - WholeRoute[WholeNext]).Rotation().Yaw, 0.0), false, nullptr, ETeleportType::ResetPhysics);
			From = Car->GetActorLocation();
			Measured[1] = T();
		}
		if (DriveOn())
		{
			return EResult::Going;
		}
		if (Part == 6)
		{
			Picture(TEXT("far"), {});
			Algo::Reverse(WholeRoute);
			WholeNext = 2;
			Car->SetActorRotation(FRotator(0.0, (WholeRoute[4] - Car->GetActorLocation()).Rotation().Yaw, 0.0), ETeleportType::ResetPhysics);
			Measured[1] = 0.0;
			Next();
			return EResult::Going;
		}
		AllUp();
		Motor->TryExit(Me(), true);
		if (WholeFastest < 1600.0)
		{
			BCWholeCheck::Add(WholeFaults, FString::Printf(TEXT("the drive was too slow to prove anything: %.0f km/h"), WholeFastest * 0.036));
		}
		Note = FString::Printf(TEXT("four jumps, the graphics changed six times, %.0f m driven at up to %.0f km/h; the longest picture over the town %.1f s"), WholeWay / 100.0, WholeFastest * 0.036, WholeLongest);
		return WholeFaults.IsEmpty() ? EResult::Yes : EResult::No;
	}
	return EResult::Going;
}

#endif

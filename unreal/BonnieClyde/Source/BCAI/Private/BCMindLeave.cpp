#include "BCMindSubsystem.h"

#include "BCLaneGraph.h"
#include "BCNPCCharacter.h"
#include "BCPeopleSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCVehiclesInterface.h"

// Nobody disappears in anybody's view. Whoever has no more part to play walks away; whoever is arrested is led to the police car or the station, or sits down and waits.
// They are removed only when no player has seen them for a second.

namespace
{
	/** Steps of a quarter of a second. */
	constexpr int32 UnseenSteps = 4;
	constexpr double CarReach = 6000.0;
	constexpr double StationReach = 9000.0;
	constexpr double WalkSeconds = 60.0;
	constexpr float NeverNearer = 2500.f;

	bool HasPlayer(const APawn* Car)
	{
		const IBCVehicleInterface* Seats = Cast<IBCVehicleInterface>(Car);
		for (int32 Seat = 0; Seats && Seat < Seats->GetNumSeats(); ++Seat)
		{
			const APawn* Occupant = Seats->GetOccupant(Seat);
			if (Occupant && Occupant->IsPlayerControlled())
			{
				return true;
			}
		}
		return false;
	}
}

void UBCMindSubsystem::StartLeaving(ABCNPCCharacter* Person, APawn* Car)
{
	if (!Person || Leavers.ContainsByPredicate([Person](const FLeaver& Leaver) { return Leaver.Person.Get() == Person; }))
	{
		return;
	}
	FLeaver& New = Leavers.AddDefaulted_GetRef();
	New.Person = Person;
	New.Car = Person->GetRide() && Person->GetRide() == Car ? Car : nullptr;
	New.Since = -1.0e6;
}

void UBCMindSubsystem::LeadAway(ABCNPCCharacter* Person)
{
	// Two officers may reach the same man.
	if (!Person || Leavers.ContainsByPredicate([Person](const FLeaver& Leaver) { return Leaver.Person.Get() == Person && Leaver.Stage != FLeaver::EStage::Stroll; }))
	{
		return;
	}
	Leavers.RemoveAll([Person](const FLeaver& Leaver) { return Leaver.Person.Get() == Person; });
	FLeaver New;
	New.Person = Person;
	New.Since = Seconds();
	const FVector Here = Person->GetActorLocation();
	if (UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>())
	{
		TArray<ABCNPCCharacter*> Near;
		People->FindNear(Here, 800.f, Near);
		double Best = 1.0e18;
		for (ABCNPCCharacter* Other : Near)
		{
			const double Distance = FVector::DistSquared(Other->GetActorLocation(), Here);
			if (Other != Person && (Other->GetFaction() == EBCAIFaction::Police || Other->GetFaction() == EBCAIFaction::Ranger) && Other->IsAliveAndUp() && Distance < Best)
			{
				Best = Distance;
				New.Officer = Other;
			}
		}
	}
	if (!Person->IsAliveAndUp())
	{
		// Shot down: they stay where they lie until somebody has fetched them.
		New.Stage = FLeaver::EStage::Wait;
		Leavers.Add(New);
		return;
	}
	if (Person->GetRide())
	{
		Person->SetVehicle(nullptr, INDEX_NONE);
	}
	double Nearest = CarReach * CarReach;
	for (TActorIterator<APawn> It(GetWorld()); New.Officer.IsValid() && It; ++It)
	{
		const IBCVehicleInterface* Seats = Cast<IBCVehicleInterface>(*It);
		const double Distance = FVector::DistSquared2D(It->GetActorLocation(), Here);
		if (!Seats || Distance >= Nearest || It->GetVelocity().SizeSquared2D() > 2500.0 || Seats->GetOccupant(0))
		{
			continue;
		}
		FBCVehicleReadout Readout;
		Seats->GetReadout(Readout);
		if (Readout.Model != TEXT("ford_police") || Readout.bWrecked)
		{
			continue;
		}
		for (int32 Seat = Seats->GetNumSeats() - 1; Seat > 0; --Seat)
		{
			if (!Seats->GetOccupant(Seat))
			{
				Nearest = Distance;
				New.Car = *It;
				New.Seat = Seat;
				New.Goal = Seats->GetDoorTransform(Seat).GetLocation();
				New.Stage = FLeaver::EStage::ToCar;
				break;
			}
		}
	}
	if (!New.Car.IsValid())
	{
		New.Stage = FLeaver::EStage::Wait;
		Nearest = StationReach * StationReach;
		for (int32 Index = 0; New.Officer.IsValid() && Index < Core.GetPlaces().Num(); ++Index)
		{
			const FVector Station = PlacePosition(Index);
			const double Distance = FVector::DistSquared2D(Station, Here);
			if (Core.GetPlaces()[Index].Type == TEXT("police") && Distance < Nearest)
			{
				Nearest = Distance;
				New.Goal = Station;
				New.Stage = FLeaver::EStage::ToStation;
			}
		}
	}
	if (New.Stage == FLeaver::EStage::Wait)
	{
		SitDown(New);
	}
	else
	{
		WalkLeg(New);
	}
	Leavers.Add(New);
}

void UBCMindSubsystem::WalkLeg(FLeaver& Leaver)
{
	ABCNPCCharacter* Person = Leaver.Person.Get();
	if (!Person)
	{
		return;
	}
	const FVector Here = Person->GetActorLocation();
	const FVector Way(Leaver.Goal.X - Here.X, Leaver.Goal.Y - Here.Y, 0.0);
	const double Length = Way.Size();
	Leaver.Leg = Length > 2600.0 ? Here + Way * (2400.0 / Length) : Leaver.Goal;
	Leaver.Leg.Z = Here.Z;
	if (const UBCLaneGraphSubsystem* Graph = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>())
	{
		Graph->SnapToGround(Leaver.Leg);
	}
	Leaver.LegSince = Seconds();
	Person->CommandMove(Leaver.Leg, false, TFunction<void(bool)>());
	ABCNPCCharacter* Officer = Leaver.Officer.Get();
	if (Officer && Officer->IsAliveAndUp())
	{
		// Half a step behind.
		Officer->CommandMove(Leaver.Leg - Way.GetSafeNormal2D() * 130.0, false, TFunction<void(bool)>());
		// Shots are more urgent than a prisoner.
		Officer->SetCommandSoft();
	}
}

void UBCMindSubsystem::SitDown(FLeaver& Leaver)
{
	Leaver.Stage = FLeaver::EStage::Wait;
	Leaver.Since = Seconds();
	ABCNPCCharacter* Person = Leaver.Person.Get();
	if (Person && Person->IsAliveAndUp() && !Person->GetRide())
	{
		Person->CommandBehavior(EBCAIBehavior::Sit, nullptr);
	}
	ABCNPCCharacter* Officer = Leaver.Officer.Get();
	if (Officer && Officer->IsAliveAndUp() && !Officer->GetRide())
	{
		Officer->CommandBehavior(EBCAIBehavior::Watch, Person);
		Officer->SetCommandSoft();
		if (Person)
		{
			// With an officer beside them they sit in handcuffs.
			Person->ShowAct(TEXT("cuffed"));
		}
	}
}

void UBCMindSubsystem::StepPrisoner(FLeaver& Leaver)
{
	ABCNPCCharacter* Person = Leaver.Person.Get();
	ABCNPCCharacter* Officer = Leaver.Officer.Get();
	APawn* Car = Leaver.Car.Get();
	const double Waited = Seconds() - Leaver.Since;
	const bool bOfficer = Officer && Officer->IsAliveAndUp();
	if (Leaver.Stage == FLeaver::EStage::ToCar)
	{
		const IBCVehicleInterface* Seats = Cast<IBCVehicleInterface>(Car);
		if (!Seats || !bOfficer || Waited > WalkSeconds || Seats->GetOccupant(Leaver.Seat) || HasPlayer(Car) || FVector::DistSquared2D(Seats->GetDoorTransform(Leaver.Seat).GetLocation(), Leaver.Goal) > FMath::Square(300.0))
		{
			SitDown(Leaver);
		}
		else if (FVector::DistSquared2D(Person->GetActorLocation(), Leaver.Goal) < FMath::Square(200.0))
		{
			Person->SetVehicle(Car, Leaver.Seat);
			Leaver.Stage = FLeaver::EStage::Aboard;
			Leaver.Since = Seconds();
			Leaver.LegSince = Seconds();
			Officer->CommandMove(Seats->GetDoorTransform(0).GetLocation(), false, TFunction<void(bool)>());
			Officer->SetCommandSoft();
		}
	}
	else if (Leaver.Stage == FLeaver::EStage::ToStation)
	{
		if (!bOfficer || Waited > WalkSeconds * 2.5 || FVector::DistSquared2D(Person->GetActorLocation(), Leaver.Goal) < FMath::Square(400.0))
		{
			SitDown(Leaver);
		}
	}
	if (Leaver.Stage == FLeaver::EStage::ToCar || Leaver.Stage == FLeaver::EStage::ToStation)
	{
		if (Seconds() - Leaver.LegSince > 20.0 || (FVector::DistSquared2D(Person->GetActorLocation(), Leaver.Leg) < FMath::Square(150.0) && FVector::DistSquared2D(Leaver.Leg, Leaver.Goal) > 1.0))
		{
			WalkLeg(Leaver);
		}
	}
	else if (Leaver.Stage == FLeaver::EStage::Aboard)
	{
		const IBCVehicleInterface* Seats = Cast<IBCVehicleInterface>(Car);
		if (!Seats || Person->GetRide() != Car)
		{
			// The car is gone from under them.
			SitDown(Leaver);
		}
		else if (!Leaver.bDriven && bOfficer && !Seats->GetOccupant(0) && FVector::DistSquared2D(Officer->GetActorLocation(), Seats->GetDoorTransform(0).GetLocation()) < FMath::Square(220.0))
		{
			// To the nearest station, or out of the street if this is its door.
			FVector To = Car->GetActorLocation() + Car->GetActorForwardVector() * 60000.0;
			double Best = 1.0e18;
			for (int32 Index = 0; Index < Core.GetPlaces().Num(); ++Index)
			{
				const double Distance = FVector::DistSquared2D(PlacePosition(Index), Car->GetActorLocation());
				if (Core.GetPlaces()[Index].Type == TEXT("police") && Distance < Best && Distance > FMath::Square(8000.0))
				{
					Best = Distance;
					To = PlacePosition(Index);
				}
			}
			Officer->ReleaseCommand();
			Officer->SetVehicle(Car, 0);
			if (IBCAIService* Service = IBCAIService::Get(this))
			{
				Leaver.bDriven = Service->DriveTo(Car, To, nullptr, 1050.f, false);
			}
		}
		else if (!Leaver.bDriven && bOfficer && !Officer->GetRide() && !Officer->GetEnemyActor() && Seconds() - Leaver.LegSince > 20.0)
		{
			// Something came between: to the wheel again.
			Leaver.LegSince = Seconds();
			Officer->CommandMove(Seats->GetDoorTransform(0).GetLocation(), false, TFunction<void(bool)>());
			Officer->SetCommandSoft();
		}
	}
}

void UBCMindSubsystem::Remove(FLeaver& Leaver)
{
	ABCNPCCharacter* Person = Leaver.Person.Get();
	ABCNPCCharacter* Officer = Leaver.Officer.Get();
	APawn* Car = Leaver.Car.Get();
	const bool bCar = Car && Person && Person->GetRide() == Car && !HasPlayer(Car);
	const bool bOwn = bCar && Leaver.Stage == FLeaver::EStage::Stroll;
	const bool bDriver = bCar && Leaver.bDriven && Officer && Officer->GetRide() == Car;
	if (Person)
	{
		if (Person->GetRide())
		{
			Person->SetVehicle(nullptr, INDEX_NONE);
		}
		Person->Destroy();
	}
	if (bDriver)
	{
		Officer->SetVehicle(nullptr, INDEX_NONE);
		Officer->Destroy();
	}
	else if (Officer && Officer->IsAliveAndUp() && !Officer->GetRide())
	{
		// Back to the beat.
		Officer->ReleaseCommand();
	}
	if (bOwn || bDriver)
	{
		Car->Destroy();
	}
}

void UBCMindSubsystem::StepLeavers()
{
	for (int32 Index = Leavers.Num() - 1; Index >= 0; --Index)
	{
		FLeaver& Leaver = Leavers[Index];
		ABCNPCCharacter* Person = Leaver.Person.Get();
		if (!Person || Person->GetCondition() == EBCCondition::Dead)
		{
			// The dead are the business of UBCPeopleSubsystem.
			ABCNPCCharacter* Officer = Leaver.Officer.Get();
			if (Officer && Officer->IsAliveAndUp() && !Officer->GetRide())
			{
				Officer->ReleaseCommand();
			}
			Leavers.RemoveAt(Index);
			continue;
		}
		if (Person->GetHeldBy())
		{
			Leaver.Unseen = 0;
			continue;
		}
		APawn* Car = Person->GetRide();
		const ABCNPCCharacter* Driver = Leaver.bDriven ? Leaver.Officer.Get() : nullptr;
		const bool bSeen = IsWatched(Person->GetActorLocation() - FVector(0.0, 0.0, 60.0), NeverNearer, Person, Car) || (Driver && IsWatched(Driver->GetActorLocation() - FVector(0.0, 0.0, 60.0), NeverNearer, Driver, Car)) || HasPlayer(Car);
		Leaver.Unseen = bSeen ? 0 : Leaver.Unseen + 1;
		if (Leaver.Unseen >= UnseenSteps)
		{
			Remove(Leaver);
			Leavers.RemoveAt(Index);
			continue;
		}
		if (Leaver.Stage != FLeaver::EStage::Stroll)
		{
			StepPrisoner(Leaver);
		}
		else if (!Car && Person->IsAliveAndUp() && Seconds() - Leaver.Since > 25.0)
		{
			// Away from whoever is nearest, a little to one side each time, until a corner lies between them.
			Leaver.Since = Seconds();
			FVector From = Person->GetActorLocation() - Person->GetActorForwardVector() * 100.0;
			double Nearest = 1.0e18;
			for (const FBCMindPlayer& Player : Players)
			{
				const double Distance = FVector::DistSquared2D(Player.Position, Person->GetActorLocation());
				if (Distance < Nearest)
				{
					Nearest = Distance;
					From = Player.Position;
				}
			}
			const FVector Way = (Person->GetActorLocation() - From).GetSafeNormal2D().RotateAngleAxis(FMath::FRandRange(-40.f, 40.f), FVector::UpVector);
			Person->CommandMove(Person->GetActorLocation() + Way * 2500.0, false, TFunction<void(bool)>());
		}
	}
}

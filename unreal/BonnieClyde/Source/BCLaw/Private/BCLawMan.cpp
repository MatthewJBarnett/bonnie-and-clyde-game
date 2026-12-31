#include "BCLawMan.h"

#include "BCLawCustody.h"
#include "BCLawDirector.h"
#include "BCLawSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCombatInterface.h"

IBCAIPerson* FBCLawMan::GetPerson() const
{
	return Cast<IBCAIPerson>(Pawn.Get());
}

IBCCombatantInterface* FBCLawMan::GetCombatant() const
{
	return IBCCombatantInterface::Get(Pawn.Get());
}

bool FBCLawMan::IsUp() const
{
	if (!Pawn.IsValid())
	{
		return false;
	}
	// The combat component arrives within a frame of the body.
	const IBCCombatantInterface* Combatant = GetCombatant();
	return !Combatant || Combatant->GetCondition() == EBCCondition::Able || Combatant->GetCondition() == EBCCondition::Surrendered;
}

bool FBCLawMan::IsActive() const
{
	if (!Pawn.IsValid() || Task == EBCManTask::HandsUp)
	{
		return false;
	}
	const IBCCombatantInterface* Combatant = GetCombatant();
	return !Combatant || (Combatant->GetCondition() == EBCCondition::Able && !Combatant->IsBeingHeld());
}

float FBCLawMan::GetHealthShare() const
{
	const IBCCombatantInterface* Combatant = GetCombatant();
	return Combatant && Combatant->GetMaxHealth() > 0.f ? Combatant->GetHealth() / Combatant->GetMaxHealth() : 1.f;
}

FVector FBCLawMan::GetActorLocation() const
{
	return Pawn.IsValid() ? Pawn->GetActorLocation() : FVector::ZeroVector;
}

void FBCLawMan::EnterCar(AActor* InCar, int32 Seat)
{
	IBCAIPerson* Person = GetPerson();
	APawn* Vehicle = Cast<APawn>(InCar);
	const IBCLawVehicleInterface* Look = BCLaw::Find<IBCLawVehicleInterface>(InCar);
	if (!Person || !Vehicle || !Look || Seat < 0 || Seat >= Look->GetSeatCount())
	{
		return;
	}
	Person->SetVehicle(Vehicle, Seat);
	// Taken by somebody else in the same moment: stay outside.
	TArray<APawn*> Occupants;
	Look->GetVehicleOccupants(Occupants);
	if (Occupants.Contains(Pawn.Get()))
	{
		Car = InCar;
		SeatIndex = Seat;
		bBoarding = false;
		Task = EBCManTask::None;
	}
	else
	{
		Person->SetVehicle(nullptr, INDEX_NONE);
	}
}

void FBCLawMan::LeaveCar()
{
	if (!Car.IsValid())
	{
		Car = nullptr;
		return;
	}
	if (SeatIndex == 0)
	{
		if (IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(Car.Get()))
		{
			Vehicle->SetLawDriveInput(0.f, 0.f, 1.f, true);
		}
	}
	if (IBCAIPerson* Person = GetPerson())
	{
		Person->SetVehicle(nullptr, INDEX_NONE);
	}
	Car = nullptr;
	Task = EBCManTask::None;
}

void FBCLawMan::Say(const TCHAR* Line) const
{
	IBCAIPerson* Person = GetPerson();
	if (Person && IsUp())
	{
		Person->Say(FString(Line));
	}
}

void FBCLawMan::Order(EBCManTask NewTask, const FVector& Where, AActor* Focus)
{
	IBCAIPerson* Person = GetPerson();
	if (!Person)
	{
		return;
	}
	const double Time = Pawn->GetWorld()->GetTimeSeconds();
	const bool bMoves = NewTask == EBCManTask::Walk || NewTask == EBCManTask::Run;
	const bool bSame = NewTask == Task && TaskFocus.Get() == Focus && (!bMoves || FVector::DistSquared2D(Where, Goal) < FMath::Square(150.0));
	if (bSame && Time - TaskTime < (bMoves ? 6.0 : NewTask == EBCManTask::Fight ? 3.0 : 20.0))
	{
		return;
	}
	Task = NewTask;
	Goal = Where;
	TaskFocus = Focus;
	TaskTime = Time;
	switch (NewTask)
	{
	case EBCManTask::Hold:
		Person->CommandBehavior(EBCAIBehavior::Watch, Focus);
		break;
	case EBCManTask::Walk:
	case EBCManTask::Run:
		Person->CommandMove(Where, NewTask == EBCManTask::Run, TFunction<void(bool)>());
		break;
	case EBCManTask::Fight:
		if (Focus)
		{
			Person->ReleaseCommand();
			Person->SetEnemy(Focus);
		}
		break;
	case EBCManTask::HandsUp:
		Person->CommandBehavior(EBCAIBehavior::Surrender, Focus);
		break;
	case EBCManTask::Sit:
		Person->CommandBehavior(EBCAIBehavior::Idle, nullptr);
		break;
	default:
		break;
	}
}

bool FBCLawMan::Arrived(double Metres) const
{
	return (Task != EBCManTask::Walk && Task != EBCManTask::Run) || FVector::Dist2D(GetActorLocation(), Goal) < Metres * 100.0;
}

void FBCLawMan::Shout(std::initializer_list<const TCHAR*> Lines, double Time, double Gap)
{
	if (Time - LastShout > Gap && Lines.size() > 0)
	{
		LastShout = Time + FMath::FRandRange(0.0, 2.0);
		// All policemen share one memory: when everything was called lately, this one only runs.
		if (IBCAIPerson* Person = IsUp() ? GetPerson() : nullptr)
		{
			TArray<FString> Words;
			for (const TCHAR* Line : Lines)
			{
				Words.Add(Line);
			}
			Person->SayOneOf(Words, true);
		}
	}
}

void FBCLawMan::Think(UBCLawSubsystem& Law, FBCLawUnit& Unit, float DeltaTime)
{
	Stun = FMath::Max(0.f, Stun - DeltaTime);
	if (!IsActive())
	{
		return;
	}
	const double Time = Law.Now();
	const FBCAgencySpec& Spec = BCLawTables::GetAgency(Agency);
	FBCOutlaw* Target = Law.IsSuppressed() ? nullptr : Law.TargetFor(GetActorLocation(), Unit.Region, !Unit.IsLocal(), true);
	APawn* Quarry = Target ? Target->Pawn.Get() : nullptr;

	if (GetCar())
	{
		// The driver drives. The others lean out and fire, but only at people who may be shot.
		if (Target && Target->MayBeShot(Time) && Target->bSeen && SeatIndex != 0)
		{
			Order(EBCManTask::Fight, Quarry->GetActorLocation(), Quarry);
		}
		else
		{
			Order(EBCManTask::Sit, FVector::ZeroVector, nullptr);
		}
		return;
	}
	const FBCOutlaw* Prisoner = Law.Custody().HeldNear(GetActorLocation(), 60.f);
	if (Prisoner && Prisoner->Captor.Get() == Pawn.Get() && Stun <= 0.f)
	{
		Order(EBCManTask::Hold, FVector::ZeroVector, Prisoner->Pawn.Get());
		return;
	}
	const float Share = GetHealthShare();
	if (bEssential && Share < 0.3f)
	{
		bWithdrawn = true;
	}
	if (!bBroke && !bWithdrawn && !bEssential && Share < Spec.Nerve)
	{
		bBroke = true;
		if (FMath::FRand() < 0.55f && (!Target || Target->Shown < 4.f))
		{
			Shout({ TEXT("Don't shoot! I have a family!"), TEXT("I'm putting my hands up! Don't shoot!") }, Time, 0.0);
			Order(EBCManTask::HandsUp, FVector::ZeroVector, Quarry);
			return;
		}
		bWithdrawn = true;
	}
	if (Stun > 0.f)
	{
		Order(EBCManTask::Hold, FVector::ZeroVector, nullptr);
		return;
	}
	if (bWithdrawn)
	{
		if (Arrived(3.0))
		{
			const FVector From = Quarry ? Quarry->GetActorLocation() : GetActorLocation() - FVector(100.0, 0.0, 0.0);
			const FVector Away = (GetActorLocation() - From).GetSafeNormal2D().RotateAngleAxis(FMath::FRandRange(-30.0, 30.0), FVector::UpVector);
			Order(EBCManTask::Run, GetActorLocation() + Away * 3000.0, nullptr);
		}
		return;
	}
	if (bLurking)
	{
		Order(EBCManTask::Hold, FVector::ZeroVector, Quarry);
		if (ACharacter* Body = Cast<ACharacter>(Pawn.Get()))
		{
			Body->Crouch();
		}
		return;
	}
	if (bBoarding)
	{
		Board(Unit);
		return;
	}
	if (!Target && Prisoner && Unit.State != EBCUnitState::Leave)
	{
		// The others keep the curious away.
		Order(EBCManTask::Hold, FVector::ZeroVector, Prisoner->Pawn.Get());
		return;
	}
	if (!Target || Unit.State == EBCUnitState::Leave)
	{
		OffDuty(Unit, Time);
		return;
	}
	if (!Target->bSeen)
	{
		if (Unit.State == EBCUnitState::Hold || Unit.State == EBCUnitState::Stakeout)
		{
			OffDuty(Unit, Time);
		}
		else
		{
			Search(*Target, Time);
		}
		return;
	}
	bCheckedLast = false;
	const FBCLawBody Body = UBCLawSubsystem::BodyOf(*Target);
	if (Body.bDown || Target->bGaveUp || !Target->MayBeShot(Time) || Time < Target->SafeUntil)
	{
		Arrest(Law, *Target, DeltaTime);
	}
	else
	{
		Shout({ TEXT("Throw your guns down!"), TEXT("Give up! You're surrounded!"), TEXT("Come out with your hands up!"), TEXT("Somebody watch the left side!"), TEXT("Give yourselves up, and nobody gets shot!"), TEXT("Stay behind the cars, men!"), TEXT("We're not going away! Come out!"), TEXT("Don't let them reach their car!"), TEXT("This is your last chance to give up!"), TEXT("Has everybody got enough bullets?"), TEXT("Keep them where they are! More men are coming!"), TEXT("Put your guns down! It's over!"), TEXT("Watch the door!"), TEXT("Keep your heads down!"), TEXT("Careful! They'll shoot!"), TEXT("Stay back!"), TEXT("Give up now!"), TEXT("It's over! Come out!"), TEXT("Wait for the others!"), TEXT("Don't let them move!") }, Time, 9.0);
		Order(EBCManTask::Fight, Quarry->GetActorLocation(), Quarry);
	}
}

void FBCLawMan::OffDuty(FBCLawUnit& Unit, double Time)
{
	if (Unit.State == EBCUnitState::Leave)
	{
		// Left without a car: they walk off, each his own way.
		if (LeaveDirection.IsNearlyZero())
		{
			LeaveDirection = FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0).Vector();
		}
		if (Arrived(3.0))
		{
			Order(EBCManTask::Walk, GetActorLocation() + LeaveDirection * 2500.0, nullptr);
		}
		return;
	}
	if (Unit.State == EBCUnitState::Investigate)
	{
		if (Arrived(2.0) && Time > WanderAt)
		{
			WanderAt = Time + FMath::FRandRange(4.0, 9.0);
			const FVector Step = FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0).Vector() * FMath::FRandRange(300.0, 1800.0);
			Order(EBCManTask::Walk, Unit.Post + Step, nullptr);
			Shout({ TEXT("Did anybody here see which way they went?"), TEXT("Somebody look behind the building."), TEXT("Excuse me, what happened here?"), TEXT("Is anybody hurt?"), TEXT("How many of them were there?"), TEXT("What kind of car did they have?"), TEXT("Please stay back, everybody."), TEXT("What were they wearing? Try to remember."), TEXT("Did they take anything?"), TEXT("Who was the first person to see them?"), TEXT("Write down everybody's name."), TEXT("Don't touch anything, please."), TEXT("Step back, please."), TEXT("When was this?"), TEXT("Which way?"), TEXT("Did you see a car?"), TEXT("Stay calm, please."), TEXT("Who called us?") }, Time, 12.0);
		}
		return;
	}
	const FVector Side = FRotator(0.0, Unit.PostYaw + 90.0, 0.0).Vector();
	const FVector Stand = Unit.Post + Side * ((Place - 0.5) * 160.0);
	if (Unit.State == EBCUnitState::Hold && FVector::Dist2D(GetActorLocation(), Stand) > 180.0)
	{
		Order(EBCManTask::Walk, Stand, nullptr);
	}
	else if (Unit.State == EBCUnitState::Hold)
	{
		Order(EBCManTask::Hold, FVector::ZeroVector, nullptr);
	}
}

void FBCLawMan::Search(FBCOutlaw& Target, double Time)
{
	Shout({ TEXT("Where did they go?"), TEXT("Spread out. They can't be far away."), TEXT("Check that parked car."), TEXT("They may have changed their clothes, so look at every face."), TEXT("Knock on that door, and ask if they've seen anybody."), TEXT("Keep together. I don't want anybody to be alone."), TEXT("Somebody go back and watch the road."), TEXT("If you see them, don't go near. Call the rest of us."), TEXT("Look under that porch."), TEXT("Quiet! Listen!"), TEXT("Nothing here."), TEXT("Not here."), TEXT("Keep looking."), TEXT("Watch your step."), TEXT("Try the next street."), TEXT("Look over there."), TEXT("Go slowly."), TEXT("Anything?"), TEXT("Check again.") }, Time, 14.0);
	if (!Arrived(2.5) && Time - TaskTime < 14.0)
	{
		return;
	}
	if (Time < WanderAt)
	{
		return;
	}
	WanderAt = Time + FMath::FRandRange(0.6, 2.2);
	if (!bCheckedLast && FVector::Dist2D(Target.LastSeen, GetActorLocation()) < 14000.0)
	{
		bCheckedLast = true;
		Order(EBCManTask::Run, Target.LastSeen + FVector(FMath::FRandRange(-300.0, 300.0), FMath::FRandRange(-300.0, 300.0), 0.0), nullptr);
		return;
	}
	const bool bNearZone = FVector::Dist2D(Target.ZoneCentre, GetActorLocation()) < 7000.0;
	const FVector Middle = bNearZone ? Target.ZoneCentre : GetActorLocation();
	const double Radius = FMath::Min(Target.ZoneRadius, 45.f) * 100.0 * FMath::Sqrt(FMath::FRand());
	const FVector Step = FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0).Vector() * Radius;
	Order(FMath::FRand() < 0.35f ? EBCManTask::Run : EBCManTask::Walk, FVector(Middle.X + Step.X, Middle.Y + Step.Y, GetActorLocation().Z), nullptr);
}

void FBCLawMan::Board(FBCLawUnit& Unit)
{
	AActor* Mine = Unit.Car.Get();
	IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(Mine);
	if (!Vehicle)
	{
		bBoarding = false;
		return;
	}
	// The driver's seat first, whoever gets there.
	int32 Seat = Vehicle->GetVehicleDriver() ? FMath::Max(1, Place) : 0;
	const FVector Door = Mine->GetActorLocation() + Mine->GetActorRightVector() * (Seat % 2 == 0 ? -140.0 : 140.0);
	if (FVector::Dist2D(GetActorLocation(), Door) > 180.0 && FVector::Dist2D(GetActorLocation(), Mine->GetActorLocation()) > 260.0)
	{
		Order(EBCManTask::Run, Door, nullptr);
		return;
	}
	const int32 Seats = Vehicle->GetSeatCount();
	TArray<APawn*> Occupants;
	for (int32 Try = 0; Try < Seats && !GetCar(); ++Try)
	{
		Occupants.Reset();
		Vehicle->GetVehicleOccupants(Occupants);
		if (Occupants.Num() >= Seats)
		{
			break;
		}
		EnterCar(Mine, Seat);
		Seat = (Seat + 1) % FMath::Max(1, Seats);
	}
	if (GetCar() && SeatIndex == 0 && Unit.State != EBCUnitState::Leave)
	{
		Vehicle->SetSiren(!BCLawTables::GetAgency(Agency).bPlainCar);
	}
}

void FBCLawMan::Arrest(UBCLawSubsystem& Law, FBCOutlaw& Target, float DeltaTime)
{
	APawn* Quarry = Target.Pawn.Get();
	const double Time = Law.Now();
	const AActor* Ride = UBCLawSubsystem::CarOf(Target);
	const FVector Velocity = Ride ? Ride->GetVelocity() : Quarry->GetVelocity();
	const double Metres = FVector::Dist(GetActorLocation(), Quarry->GetActorLocation()) / 100.0;
	if (Target.bGaveUp)
	{
		Shout({ TEXT("Keep your hands up."), TEXT("Put the handcuffs on them."), TEXT("Stand still. We won't shoot if you don't move."), TEXT("Kneel down, slowly."), TEXT("Does anybody else have a gun? Tell me now."), TEXT("Don't move."), TEXT("Turn around."), TEXT("Look at me."), TEXT("That's better. Don't move.") }, Time, 7.0);
	}
	else
	{
		Shout({ TEXT("Stop! Stay right there!"), TEXT("Put your hands up!"), TEXT("Drop your gun, now!"), TEXT("Stop running!"), TEXT("You're under arrest!"), TEXT("Stand still, or I'll shoot!"), TEXT("Turn around, and let me see your hands!"), TEXT("Don't try to run!"), TEXT("Hands up!"), TEXT("Don't move!"), TEXT("Stop! Police!"), TEXT("Turn around!"), TEXT("On your knees!"), TEXT("Nobody move!"), TEXT("Stand where you are!"), TEXT("Put it down!"), TEXT("Get your hands up!"), TEXT("Don't be stupid! Stop!"), TEXT("Halt!"), TEXT("Stop, or we'll shoot!") }, Time, 10.0);
	}
	if (IBCCombatantInterface* Combatant = GetCombatant())
	{
		Combatant->SetHolstered(Target.bGaveUp && Metres < 4.0);
	}
	const double Reach = Ride ? 2.8 : 2.0;
	if (!Ride && Metres < 14.0 && Time - Target.ArrestTouched < 1.5 && Target.Captor.IsValid() && Target.Captor.Get() != Pawn.Get())
	{
		// One has hold of them, and two do not cuff faster: the others stand round at a few steps instead of all on one spot.
		const FVector Out = (GetActorLocation() - Quarry->GetActorLocation()).GetSafeNormal2D();
		if (Metres < 3.5 || Metres > 7.5)
		{
			Order(EBCManTask::Walk, Quarry->GetActorLocation() + Out * 550.0, Quarry);
		}
		else
		{
			Order(EBCManTask::Hold, FVector::ZeroVector, Quarry);
		}
		return;
	}
	if (Metres > Reach)
	{
		const double Lead = Ride ? 0.0 : FMath::Clamp(Metres / 6.0, 0.0, 1.2);
		Order(Metres > 5.0 ? EBCManTask::Run : EBCManTask::Walk, Quarry->GetActorLocation() + Velocity * Lead, nullptr);
	}
	else
	{
		Order(EBCManTask::Hold, FVector::ZeroVector, Quarry);
	}
	if (Metres < Reach + 0.5 && Velocity.Size2D() < 170.0)
	{
		Law.Custody().Touch(Target, *this, DeltaTime);
	}
}

#include "BCPeopleSubsystem.h"

#include "BCBrainComponent.h"
#include "BCCrowdSubsystem.h"
#include "BCGangSubsystem.h"
#include "BCNPCCharacter.h"
#include "BCNPCController.h"
#include "BCPopulationBubble.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "TimerManager.h"

bool UBCPeopleSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBCPeopleSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCPeopleSubsystem, STATGROUP_Tickables);
}

// ---- looks

UBCPopulationAsset* UBCPeopleSubsystem::GetPopulation() const
{
	if (!Population)
	{
		Population = UBCAISettings::Get().Population.LoadSynchronous();
	}
	if (!Population)
	{
		// The names are the contract; the bodies come with the asset.
		Population = NewObject<UBCPopulationAsset>(const_cast<UBCPeopleSubsystem*>(this));
		const auto Look = [this](const TCHAR* Id, bool bFemale, const FVector& Share)
		{
			FBCPersonLook& Entry = Population->Looks.AddDefaulted_GetRef();
			Entry.Id = Id;
			Entry.bFemale = bFemale;
			Entry.CrowdShare = Share;
		};
		Look(TEXT("man_town"), false, FVector(6, 4, 1));
		Look(TEXT("woman_town"), true, FVector(6, 4, 1));
		Look(TEXT("worker"), false, FVector(3, 2, 1));
		Look(TEXT("farmer"), false, FVector(0.5, 3, 5));
		Look(TEXT("woman_country"), true, FVector(0.5, 3, 4));
		Look(TEXT("hobo"), false, FVector(0.7, 0.6, 1));
		Look(TEXT("banker"), false, FVector(1, 0.3, 0));
		Look(TEXT("waitress"), true, FVector(0.4, 0.3, 0));
		Look(TEXT("preacher"), false, FVector(0.2, 0.2, 0.1));
		Look(TEXT("guard"), false, FVector::ZeroVector);
		Look(TEXT("deputy"), false, FVector::ZeroVector);
		Look(TEXT("police"), false, FVector::ZeroVector);
		Look(TEXT("ranger"), false, FVector::ZeroVector);
		Look(TEXT("gangster"), false, FVector::ZeroVector);
		Look(TEXT("moonshiner"), false, FVector::ZeroVector);
		Look(TEXT("doctor"), false, FVector::ZeroVector);

		const auto Car = [this](const TCHAR* Id, float Pace, float TopSpeed, const FVector& Half, const FVector& Share)
		{
			FBCTrafficModel& Entry = Population->Vehicles.AddDefaulted_GetRef();
			Entry.Id = Id;
			Entry.Pace = Pace;
			Entry.TopSpeed = TopSpeed;
			Entry.HalfSize = Half;
			Entry.Share = Share;
		};
		Car(TEXT("ford_model_t"), 0.72f, 1500.f, FVector(170, 82, 95), FVector(3, 6, 7));
		Car(TEXT("ford_model_a"), 0.95f, 2200.f, FVector(195, 85, 90), FVector(6, 5, 4));
		Car(TEXT("ford_v8_sedan"), 1.08f, 2600.f, FVector(215, 88, 86), FVector(2, 1, 0.6));
		Car(TEXT("packard"), 1.05f, 2600.f, FVector(260, 95, 90), FVector(1, 0.2, 0.1));
		Car(TEXT("buick_roadster"), 1.1f, 2700.f, FVector(225, 90, 80), FVector(1, 0.4, 0.3));
		Car(TEXT("truck_flatbed"), 0.82f, 1700.f, FVector(300, 105, 115), FVector(2, 2, 3));
		Car(TEXT("truck_mail"), 0.85f, 1600.f, FVector(230, 95, 115), FVector(0.6, 0.4, 0.3));
	}
	return Population;
}

const FBCPersonLook* UBCPeopleSubsystem::FindLook(FName Id) const
{
	const UBCPopulationAsset* Asset = GetPopulation();
	int32 Index = Asset->FindLook(Id);
	if (Index == INDEX_NONE)
	{
		Index = Asset->FindLook(TEXT("man_town"));
	}
	return Asset->Looks.IsValidIndex(Index) ? &Asset->Looks[Index] : nullptr;
}

// ---- the list

void UBCPeopleSubsystem::Register(ABCNPCCharacter* Person)
{
	People.AddUnique(Person);
	if (Person->GetCrowdPerson() != INDEX_NONE)
	{
		ByPerson.Add(Person->GetCrowdPerson(), Person);
	}
}

void UBCPeopleSubsystem::Unregister(ABCNPCCharacter* Person)
{
	People.RemoveSwap(Person);
	const TWeakObjectPtr<ABCNPCCharacter>* Found = ByPerson.Find(Person->GetCrowdPerson());
	if (Found && (Found->Get() == Person || !Found->IsValid()))
	{
		ByPerson.Remove(Person->GetCrowdPerson());
	}
}

ABCNPCCharacter* UBCPeopleSubsystem::FindByPerson(int32 CrowdPerson) const
{
	const TWeakObjectPtr<ABCNPCCharacter>* Found = ByPerson.Find(CrowdPerson);
	return Found ? Found->Get() : nullptr;
}

ABCNPCCharacter* UBCPeopleSubsystem::FindById(FName Id) const
{
	for (const TWeakObjectPtr<ABCNPCCharacter>& Person : People)
	{
		if (Person.IsValid() && Person->GetPersonId() == Id)
		{
			return Person.Get();
		}
	}
	return nullptr;
}

void UBCPeopleSubsystem::FindNear(const FVector& Position, float Radius, TArray<ABCNPCCharacter*>& Out) const
{
	Out.Reset();
	for (const TWeakObjectPtr<ABCNPCCharacter>& Person : People)
	{
		if (Person.IsValid() && FVector::DistSquared(Person->GetActorLocation(), Position) < FMath::Square(static_cast<double>(Radius)))
		{
			Out.Add(Person.Get());
		}
	}
}

int32 UBCPeopleSubsystem::CountFromCrowd() const
{
	return ByPerson.Num();
}

int32 UBCPeopleSubsystem::CountFromCrowdNear(const FVector& Position, float Radius) const
{
	int32 Count = 0;
	for (const TPair<int32, TWeakObjectPtr<ABCNPCCharacter>>& Pair : ByPerson)
	{
		Count += Pair.Value.IsValid() && FVector::DistSquared(Pair.Value->GetActorLocation(), Position) < FMath::Square(static_cast<double>(Radius)) ? 1 : 0;
	}
	return Count;
}

bool UBCPeopleSubsystem::HasRoom() const
{
	return People.Num() < UBCAISettings::Get().CharactersTotal;
}

// ---- making people

ABCNPCCharacter* UBCPeopleSubsystem::Spawn(const FBCAISpawn& Spawn)
{
	return SpawnFromCrowd(Spawn, INDEX_NONE, FVector::ZeroVector);
}

ABCNPCCharacter* UBCPeopleSubsystem::SpawnFromCrowd(const FBCAISpawn& Spawn, int32 CrowdPerson, const FVector& Velocity)
{
	if (GetWorld()->GetNetMode() == NM_Client)
	{
		return nullptr;
	}
	// The transform stands on the ground; the character's origin is in its middle.
	FTransform Transform(FRotator(0.0, Spawn.Transform.Rotator().Yaw, 0.0), Spawn.Transform.GetLocation() + FVector(0.0, 0.0, 92.0));
	ABCNPCCharacter* Person = GetWorld()->SpawnActorDeferred<ABCNPCCharacter>(ABCNPCCharacter::StaticClass(), Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Person)
	{
		return nullptr;
	}
	Person->Setup(Spawn, CrowdPerson);
	Person->FinishSpawning(Transform);
	Person->GetCharacterMovement()->Velocity = Velocity;
	if (UBCBrainComponent* Brain = Person->GetBrain())
	{
		Brain->Start(Spawn);
	}
	if (Spawn.Role == EBCAIRole::Companion)
	{
		if (UBCGangSubsystem* Gang = GetWorld()->GetSubsystem<UBCGangSubsystem>())
		{
			Gang->Join(Person, Cast<APawn>(Spawn.Leader));
		}
	}
	return Person;
}

// ---- players

bool UBCPeopleSubsystem::IsCrew(const AActor* Actor)
{
	if (const IBCAIPerson* Person = Cast<IBCAIPerson>(Actor))
	{
		return Person->GetFaction() == EBCAIFaction::Gang;
	}
	if (const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Actor))
	{
		return Character->IsPlayerSide();
	}
	const APawn* Pawn = Cast<APawn>(Actor);
	return Pawn && Pawn->IsPlayerControlled();
}

void UBCPeopleSubsystem::GatherPlayers()
{
	if (PlayersFrame == GFrameCounter)
	{
		return;
	}
	PlayersFrame = GFrameCounter;
	Players.Reset();
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Controller = It->Get();
		if (!Controller)
		{
			continue;
		}
		FBCAIPlayer Player;
		Player.Controller = Controller;
		Player.State = Controller->PlayerState;
		const IBCPlayerInterface* PlayerInterface = Cast<IBCPlayerInterface>(Controller);
		Player.Character = PlayerInterface ? PlayerInterface->GetPlayerCharacter() : Controller->GetPawn();
		if (!Player.Character)
		{
			continue;
		}
		if (const IBCAITarget* Target = Cast<IBCAITarget>(Player.Character))
		{
			Player.bGunOut = Target->IsGunOut();
			Player.bAiming = Target->IsAiming();
			Player.bMasked = Target->IsMasked();
			Player.bDisguised = Target->IsDisguised();
			Player.bDown = Target->IsDowned();
			Player.bCrouching = Target->IsCrouching();
			Player.Vehicle = Target->GetCurrentVehicle();
		}
		else if (const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Player.Character))
		{
			Player.bGunOut = !Combatant->IsHolstered() && BCAI::FindGun(Combatant->GetEquipped());
			Player.bAiming = Combatant->IsAimingWeapon();
			Player.bDown = Combatant->GetCondition() != EBCCondition::Able;
		}
		const AActor* Moving = Player.Vehicle ? Player.Vehicle : Player.Character;
		Player.Position = Moving->GetActorLocation();
		Player.Velocity = Moving->GetVelocity();
		if (const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Player.Character))
		{
			Character->GetAimRay(Player.Eye, Player.AimDirection);
		}
		else
		{
			Player.Eye = Player.Character->GetPawnViewLocation();
			Player.AimDirection = Player.Character->GetBaseAimRotation().Vector();
		}
		Players.Add(Player);
	}
}

void UBCPeopleSubsystem::GetPlayers(TArray<FBCAIPlayer>& Out)
{
	GatherPlayers();
	Out = Players;
}

bool UBCPeopleSubsystem::FindNearestPlayer(const FVector& Position, FBCAIPlayer& Out)
{
	GatherPlayers();
	double Best = TNumericLimits<double>::Max();
	for (const FBCAIPlayer& Player : Players)
	{
		const double Squared = FVector::DistSquared(Player.Position, Position);
		if (Squared < Best)
		{
			Best = Squared;
			Out = Player;
		}
	}
	return Best < TNumericLimits<double>::Max();
}

// ---- housekeeping

void UBCPeopleSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (GetWorld()->GetNetMode() == NM_Client || !GetWorld()->HasBegunPlay())
	{
		return;
	}
	KeepBubbles();
	TidyTimer -= DeltaTime;
	if (TidyTimer <= 0.f)
	{
		TidyTimer = 0.5f;
		Tidy();
	}
}

void UBCPeopleSubsystem::KeepBubbles()
{
	for (auto It = Bubbles.CreateIterator(); It; ++It)
	{
		if (!IsValid(It.Key()) || !IsValid(It.Value()))
		{
			if (IsValid(It.Value()))
			{
				It.Value()->Destroy();
			}
			It.RemoveCurrent();
		}
	}
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Controller = It->Get();
		if (Controller && !Bubbles.Contains(Controller))
		{
			FActorSpawnParameters Parameters;
			Parameters.Owner = Controller;
			Parameters.ObjectFlags |= RF_Transient;
			if (ABCPopulationBubble* Bubble = GetWorld()->SpawnActor<ABCPopulationBubble>(Parameters))
			{
				Bubbles.Add(Controller, Bubble);
			}
		}
	}
}

void UBCPeopleSubsystem::Tidy()
{
	GatherPlayers();
	const UBCAISettings& Settings = UBCAISettings::Get();
	UBCCrowdSubsystem* Crowd = GetWorld()->GetSubsystem<UBCCrowdSubsystem>();
	TArray<ABCNPCCharacter*> Leaving;
	for (int32 Index = People.Num() - 1; Index >= 0; --Index)
	{
		ABCNPCCharacter* Person = People[Index].Get();
		if (!Person)
		{
			People.RemoveAtSwap(Index);
			continue;
		}
		double Nearest = TNumericLimits<double>::Max();
		for (const FBCAIPlayer& Player : Players)
		{
			Nearest = FMath::Min(Nearest, FVector::Dist(Player.Position, Person->GetActorLocation()));
		}
		// Far from everybody, movement may be coarser.
		Person->GetCharacterMovement()->SetComponentTickInterval(Nearest > 9000.0 ? 0.1f : Nearest > 4500.0 ? 0.033f : 0.f);

		const EBCCondition Condition = Person->GetCondition();
		if (Condition == EBCCondition::Dead)
		{
			// The dead lie where they fell for a while: four minutes, or one once everybody has gone.
			const float Age = Person->GetBehaviorAge();
			if ((Age > 240.f && Nearest > 2500.0) || (Age > 60.f && Nearest > 6000.0))
			{
				Leaving.Add(Person);
			}
			continue;
		}
		if (Person->GetSpawn().bPersistent || Person->GetHeldBy() || Person->GetRide() || Condition != EBCCondition::Able)
		{
			continue;
		}
		const UBCBrainComponent* Brain = Person->GetBrain();
		const bool bCalm = !Brain || Brain->IsCalm();
		if (Person->GetCrowdPerson() != INDEX_NONE)
		{
			if ((bCalm && Nearest > Settings.DemoteRadius) || Nearest > 11000.0 || (Brain && Brain->HasGoneInside()))
			{
				Leaving.Add(Person);
			}
		}
		else if (Nearest > (bCalm ? 9000.0 : 16000.0))
		{
			Leaving.Add(Person);
		}
	}
	for (ABCNPCCharacter* Person : Leaving)
	{
		if (Person->GetCrowdPerson() != INDEX_NONE && Person->GetCondition() != EBCCondition::Dead)
		{
			Crowd->Demote(Person);
		}
		else
		{
			Person->Destroy();
		}
	}
}

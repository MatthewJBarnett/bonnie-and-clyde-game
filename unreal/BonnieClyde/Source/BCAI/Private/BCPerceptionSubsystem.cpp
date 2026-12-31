#include "BCPerceptionSubsystem.h"

#include "BCCsv.h"
#include "BCAISettings.h"
#include "BCBrainComponent.h"
#include "BCCollision.h"
#include "BCCrowdSubsystem.h"
#include "BCDataSubsystem.h"
#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCLaneGraph.h"
#include "BCNPCCharacter.h"
#include "BCPeopleSubsystem.h"
#include "BCTestMap.h"
#include "BCTrafficSubsystem.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCLegendInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCWordInterface.h"

bool UBCPerceptionSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBCPerceptionSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCPerceptionSubsystem, STATGROUP_Tickables);
}

bool UBCPerceptionSubsystem::IsServer() const
{
	return GetWorld()->GetNetMode() != NM_Client;
}

void UBCPerceptionSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(&InWorld);
	if (!IsServer() || !Events)
	{
		return;
	}
	const FGameplayTag Combat = FGameplayTag::RequestGameplayTag(TEXT("BC.Event.Combat"), false);
	const FGameplayTag Vehicle = FGameplayTag::RequestGameplayTag(TEXT("BC.Event.Vehicle"), false);
	if (Combat.IsValid())
	{
		CombatHandle = Events->Listen(Combat, FBCEventDelegate::FDelegate::CreateUObject(this, &UBCPerceptionSubsystem::OnGameEvent));
	}
	if (const FGameplayTag Custody = FGameplayTag::RequestGameplayTag(TEXT("BC.Event.Law.Custody"), false); Custody.IsValid())
	{
		CustodyHandle = Events->Listen(Custody, FBCEventDelegate::FDelegate::CreateUObject(this, &UBCPerceptionSubsystem::OnGameEvent));
	}
	if (Vehicle.IsValid())
	{
		VehicleHandle = Events->Listen(Vehicle, FBCEventDelegate::FDelegate::CreateUObject(this, &UBCPerceptionSubsystem::OnGameEvent));
	}
}

void UBCPerceptionSubsystem::Deinitialize()
{
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		if (CombatHandle.IsValid())
		{
			Events->StopListening(FGameplayTag::RequestGameplayTag(TEXT("BC.Event.Combat"), false), CombatHandle);
		}
		if (CustodyHandle.IsValid())
		{
			Events->StopListening(FGameplayTag::RequestGameplayTag(TEXT("BC.Event.Law.Custody"), false), CustodyHandle);
		}
		if (VehicleHandle.IsValid())
		{
			Events->StopListening(FGameplayTag::RequestGameplayTag(TEXT("BC.Event.Vehicle"), false), VehicleHandle);
		}
	}
	Super::Deinitialize();
}

void UBCPerceptionSubsystem::Tick(float DeltaTime)
{
	CSV_SCOPED_TIMING_STAT(BC, Perception);
	Super::Tick(DeltaTime);
	if (!IsServer() || !GetWorld()->HasBegunPlay())
	{
		return;
	}
	const UBCAISettings& Settings = UBCAISettings::Get();
	TracesLeft = Settings.SightTracesPerFrame;

	for (int32 Count = 0; Count < Settings.CoverSearchesPerFrame && CoverQueue.Num() > 0; ++Count)
	{
		const TWeakObjectPtr<UBCBrainComponent> Brain = CoverQueue[0];
		CoverQueue.RemoveAt(0);
		if (Brain.IsValid())
		{
			Brain->SearchCover();
		}
	}
	if ((ThreatTimer -= DeltaTime) <= 0.f)
	{
		ThreatTimer = 0.2f;
		UpdateThreats();
	}
	if ((RecogniseTimer -= DeltaTime) <= 0.f)
	{
		RecogniseTimer = 0.25f;
		UpdateRecognition();
	}
	if ((CarTimer -= DeltaTime) <= 0.f)
	{
		CarTimer = 0.1f;
		UpdateCars();
		UpdateWallets();
	}
	if ((TidyTimer -= DeltaTime) <= 0.f)
	{
		TidyTimer = 2.f;
		const float Now = static_cast<float>(GetWorld()->GetTimeSeconds());
		for (auto It = Sights.CreateIterator(); It; ++It)
		{
			if (Now - It.Value().Time > 3.f)
			{
				It.RemoveCurrent();
			}
		}
		for (auto It = LastNoise.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid())
			{
				It.RemoveCurrent();
			}
		}
		Attackers.RemoveAllSwap([Now](const FAttacker& Attacker) { return !Attacker.Person.IsValid() || !Attacker.Target.IsValid() || Now - Attacker.Seen > 4.f; });
		for (auto It = LastFuss.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid())
			{
				It.RemoveCurrent();
			}
		}
	}
}

// ---- sight

float UBCPerceptionSubsystem::GetHour() const
{
	const ABCGameState* State = GetWorld()->GetGameState<ABCGameState>();
	return State ? State->Hour : 12.f;
}

float UBCPerceptionSubsystem::GetVisibility(const FVector& Position) const
{
	if (const IBCEnvironmentInterface* Environment = IBCEnvironmentInterface::Get(this))
	{
		// Streets have lamps: nobody is as blind there as on the open road.
		const float Light = IBCEnvironmentInterface::GetSightInLight(Environment->GetOutdoorLux(Position));
		return FMath::Clamp(Environment->SampleWeather(Position).Visibility * FMath::Max(Light, 0.3f), 0.06f, 1.f);
	}
	const float Hour = GetHour();
	const float Daylight = FMath::Clamp(FMath::Min(Hour - 5.f, 21.f - Hour) / 1.5f, 0.f, 1.f);
	return WeatherVisibility * FMath::Lerp(0.42f, 1.f, Daylight);
}

float UBCPerceptionSubsystem::GetHearing(const FVector& Position) const
{
	const IBCEnvironmentInterface* Environment = IBCEnvironmentInterface::Get(this);
	return Environment ? FMath::Clamp(Environment->SampleWeather(Position).Hearing, 0.2f, 1.f) : 1.f;
}

static FVector EyesOf(const AActor* Actor)
{
	const APawn* Pawn = Cast<APawn>(Actor);
	return Pawn ? Pawn->GetPawnViewLocation() : Actor->GetActorLocation() + FVector(0.0, 0.0, 100.0);
}

bool UBCPerceptionSubsystem::CanSeePoint(const AActor* Viewer, const FVector& Point, float Range, float MinDot)
{
	if (!Viewer || !IsServer())
	{
		return false;
	}
	const FVector Eye = EyesOf(Viewer);
	const FVector Way = Point - Eye;
	const double Distance = Way.Size();
	if (Distance > Range || (Distance > 220.0 && FVector::DotProduct(Way / Distance, Viewer->GetActorForwardVector()) < MinDot))
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCSight), true, Viewer);
	return !GetWorld()->LineTraceTestByChannel(Eye, Point, BCCollision::Sight, Params);
}

bool UBCPerceptionSubsystem::CanSee(const AActor* Viewer, const AActor* Target, float Range, float MinDot)
{
	// Hidden: in a house or under a bed, or taken out of a scene by a mission.
	if (!Viewer || !Target || !IsServer() || Target->IsHidden())
	{
		return false;
	}
	const FVector Eye = EyesOf(Viewer);
	const FVector Point = EyesOf(Target) - FVector(0.0, 0.0, 25.0);
	const FVector Way = Point - Eye;
	const double Distance = Way.Size();
	if (Distance > Range || (Distance > 220.0 && FVector::DotProduct(Way / Distance, Viewer->GetActorForwardVector()) < MinDot))
	{
		return false;
	}
	// Two people see each other or they do not, so a pair shares one answer.
	const uint32 A = Viewer->GetUniqueID();
	const uint32 B = Target->GetUniqueID();
	const uint64 Key = (static_cast<uint64>(FMath::Min(A, B)) << 32) | FMath::Max(A, B);
	const float Now = static_cast<float>(GetWorld()->GetTimeSeconds());
	FSight& Sight = Sights.FindOrAdd(Key);
	const float Age = Now - Sight.Time;
	const float Fresh = Distance < 1500.0 ? 0.12f : Distance < 5000.0 ? 0.22f : 0.4f;
	if (Age < Fresh || (TracesLeft <= 0 && Age < 1.f))
	{
		return Sight.bVisible;
	}
	--TracesLeft;
	if (const IBCEnvironmentInterface* Air = Distance > 2500.0 ? IBCEnvironmentInterface::Get(this) : nullptr; Air && Distance > Air->SampleWeather(Point).SightDistance)
	{
		// In a dust storm or fog nobody makes out anything at this distance, whatever they look for.
		Sight.Time = Now;
		Sight.bVisible = false;
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCSight), true, Viewer);
	Params.AddIgnoredActor(Target);
	const auto IgnoreCompany = [&Params](const AActor* Actor)
	{
		if (const IBCAITarget* Someone = Cast<IBCAITarget>(Actor))
		{
			if (Someone->GetCurrentVehicle())
			{
				Params.AddIgnoredActor(Someone->GetCurrentVehicle());
			}
		}
		if (const AActor* Parent = Actor->GetAttachParentActor())
		{
			Params.AddIgnoredActor(Parent);
		}
	};
	IgnoreCompany(Viewer);
	IgnoreCompany(Target);
	Sight.Time = Now;
	Sight.bVisible = !GetWorld()->LineTraceTestByChannel(Eye, Point, BCCollision::Sight, Params);
	if (!Sight.bVisible && Distance < 6000.0)
	{
		// The head may be hidden and the chest not, or the other way round.
		Sight.bVisible = !GetWorld()->LineTraceTestByChannel(Eye, Point - FVector(0.0, 0.0, 45.0), BCCollision::Sight, Params);
	}
	return Sight.bVisible;
}

void UBCPerceptionSubsystem::GatherPeople(const FVector& Position, float Radius, int32 Max, TArray<AActor*>& Out)
{
	if (!IsServer())
	{
		return;
	}
	TArray<ABCNPCCharacter*> Near;
	GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->FindNear(Position, Radius, Near);
	for (ABCNPCCharacter* Person : Near)
	{
		Out.Add(Person);
	}
	if (Near.Num() < Max)
	{
		TArray<APawn*> Fresh;
		GetWorld()->GetSubsystem<UBCCrowdSubsystem>()->PromoteInRadius(Position, Radius, FMath::Min(Max - Near.Num(), 6), Fresh);
		for (APawn* Pawn : Fresh)
		{
			Out.Add(Pawn);
		}
	}
}

void UBCPerceptionSubsystem::GetWitnesses(const FVector& Position, float Radius, int32 Max, const AActor* Suspect, TArray<AActor*>& Out)
{
	if (!IsServer())
	{
		return;
	}
	TArray<ABCNPCCharacter*> Near;
	UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
	People->FindNear(Position, Radius, Near);
	if (Near.Num() < Max)
	{
		// Passers-by further off can see too. The nearest few become real people.
		TArray<APawn*> Fresh;
		GetWorld()->GetSubsystem<UBCCrowdSubsystem>()->PromoteInRadius(Position, Radius, FMath::Min(Max - Near.Num(), 6), Fresh);
		for (APawn* Pawn : Fresh)
		{
			Near.Add(CastChecked<ABCNPCCharacter>(Pawn));
		}
	}
	const FVector Chest = Position + FVector(0.0, 0.0, 60.0);
	for (ABCNPCCharacter* Person : Near)
	{
		if (Out.Num() >= Max)
		{
			return;
		}
		if (Person == Suspect || Person->IsGang() || !Person->CanWitness())
		{
			continue;
		}
		const float Range = Radius * FMath::Max(GetVisibility(Position), 0.4f);
		const bool bSees = Suspect ? CanSee(Person, Suspect, Range, -0.4f) : CanSeePoint(Person, Chest, Range, -0.4f);
		if (bSees || FVector::Dist(Person->GetActorLocation(), Position) < 700.0)
		{
			Out.AddUnique(Person);
		}
	}
}

// ---- what happened

void UBCPerceptionSubsystem::OnGameEvent(const FBCEvent& Event)
{
	const FName Tag = Event.Id.GetTagName();
	const auto Person = [](AActor* Actor) { return Cast<ABCNPCCharacter>(Actor); };
	const auto BrainOf = [](ABCNPCCharacter* Someone) { return Someone ? Someone->GetBrain() : nullptr; };
	FBCAIStimulus Stimulus;
	Stimulus.Position = Event.Position;
	Stimulus.Source = Event.Instigator;
	Stimulus.Victim = Event.Target;
	if (Stimulus.Position.IsNearlyZero())
	{
		const AActor* Where = Event.Target ? Event.Target.Get() : Event.Instigator.Get();
		Stimulus.Position = Where ? Where->GetActorLocation() : FVector::ZeroVector;
	}

	if (Tag == TEXT("BC.Event.Combat.Shot"))
	{
		Stimulus.Type = EBCAIStimulus::Gunshot;
		Stimulus.Radius = FMath::Clamp(Event.Amount * 100.f, 0.f, 12000.f);
		Stimulus.Crime = TEXT("gunfire");
		if (Stimulus.Radius > 1200.f)
		{
			ReportStimulus(Stimulus);
		}
	}
	else if (Tag == TEXT("BC.Event.Combat.Drawn"))
	{
		UpdateThreats(Event.Instigator);
	}
	else if (Tag == TEXT("BC.Event.Combat.Explosion"))
	{
		Stimulus.Type = EBCAIStimulus::Explosion;
		Stimulus.Radius = FMath::Max(9000.f, Event.Amount * 1200.f);
		Stimulus.Severity = 1.5f;
		Stimulus.Crime = TEXT("explosion");
		ReportStimulus(Stimulus);
	}
	else if (Tag == TEXT("BC.Event.Combat.Fire"))
	{
		Stimulus.Type = EBCAIStimulus::Fire;
		Stimulus.Radius = 2500.f;
		Stimulus.Severity = 0.7f;
		ReportStimulus(Stimulus);
	}
	else if (Tag == TEXT("BC.Event.Combat.Broken"))
	{
		Stimulus.Type = EBCAIStimulus::Noise;
		Stimulus.Radius = 2200.f;
		Stimulus.Severity = 0.4f;
		ReportStimulus(Stimulus);
	}
	else if (Tag == TEXT("BC.Event.Combat.Damage"))
	{
		if (UBCBrainComponent* Brain = BrainOf(Person(Event.Target)))
		{
			const AActor* Shooter = Event.Instigator;
			if (Shooter && BCAI::FindGun(Event.Name) && UBCPeopleSubsystem::IsCrew(Shooter))
			{
				LastHit.Add(Shooter, static_cast<float>(GetWorld()->GetTimeSeconds()));
			}
			Brain->OnHurt(Event.Instigator, Event.Amount, Event.Name);
			if (Shooter && !BCAI::FindGun(Event.Name) && UBCPeopleSubsystem::IsCrew(Shooter))
			{
				// A fight in the street. Shots tell of themselves.
				LookUp(Event.Instigator, Stimulus.Position, 1800.f);
			}
		}
	}
	else if (Tag == TEXT("BC.Event.Law.Custody"))
	{
		// Somebody is led away: heads turn.
		LookUp(Event.Instigator, Stimulus.Position, 2200.f);
	}
	else if (Tag == TEXT("BC.Event.Combat.Death") || Tag == TEXT("BC.Event.Combat.KnockedOut"))
	{
		Stimulus.Type = EBCAIStimulus::Body;
		Stimulus.Radius = 2200.f;
		Stimulus.Crime = TEXT("murder");
		ReportStimulus(Stimulus);
		// The death of a comrade shakes the others and is told.
		if (const ABCNPCCharacter* Fallen = Person(Event.Target))
		{
			TArray<ABCNPCCharacter*> Near;
			GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->FindNear(Stimulus.Position, 3000.f, Near);
			TMap<FString, FString> Words;
			Words.Add(TEXT("{victim}"), Fallen->GetPersonName());
			for (ABCNPCCharacter* Friend : Near)
			{
				if (Friend != Fallen && Friend->GetFaction() == Fallen->GetFaction() && Friend->GetFaction() != EBCAIFaction::Civilian && Friend->GetBrain())
				{
					Friend->GetBrain()->Say(TEXT("mandown"), 0.6f, Words);
				}
			}
		}
	}
	else if (Tag == TEXT("BC.Event.Combat.Threatened"))
	{
		if (UBCBrainComponent* Brain = BrainOf(Person(Event.Target)))
		{
			Brain->OnThreatened(Cast<APawn>(Event.Instigator));
		}
	}
	else if (Tag == TEXT("BC.Event.Vehicle.Crash") && Event.Amount > 5.f)
	{
		Stimulus.Type = EBCAIStimulus::Noise;
		Stimulus.Radius = FMath::Clamp(Event.Amount * 250.f, 1500.f, 5000.f);
		Stimulus.Severity = 0.4f;
		ReportStimulus(Stimulus);
	}
	else if (Tag == TEXT("BC.Event.Vehicle.HitPerson"))
	{
		if (UBCBrainComponent* Brain = BrainOf(Person(Event.Target)))
		{
			Brain->OnHurt(Event.Instigator, Event.Amount * 4.f, TEXT("vehicle"));
		}
		// Who sees or hears it gets a fright. The crime itself is told by the law.
		Stimulus.Type = EBCAIStimulus::Body;
		Stimulus.Radius = FMath::Clamp(Event.Amount * 220.f, 900.f, 2600.f);
		ReportStimulus(Stimulus);
	}
}

void UBCPerceptionSubsystem::ReportStimulus(const FBCAIStimulus& Original)
{
	if (!IsServer())
	{
		return;
	}
	FBCAIStimulus Stimulus = Original;
	const float Now = static_cast<float>(GetWorld()->GetTimeSeconds());
	const bool bGunfire = Stimulus.Type == EBCAIStimulus::Gunshot || Stimulus.Type == EBCAIStimulus::Explosion;
	if (bGunfire && Stimulus.Source)
	{
		float& Last = LastNoise.FindOrAdd(Stimulus.Source.Get(), -100.f);
		if (Now - Last < 0.5f && Stimulus.Type == EBCAIStimulus::Gunshot)
		{
			return;
		}
		Last = Now;
	}
	if (Stimulus.Radius <= 0.f)
	{
		static const float Usual[] = {7500.f, 9000.f, 1400.f, 2000.f, 1500.f, 1100.f, 1600.f, 2500.f};
		Stimulus.Radius = Usual[static_cast<int32>(Stimulus.Type)];
	}
	if (bGunfire || Stimulus.Type == EBCAIStimulus::Noise || Stimulus.Type == EBCAIStimulus::Horn)
	{
		Stimulus.Radius *= GetHearing(Stimulus.Position);
	}
	Stimulus.Severity = FMath::Clamp(Stimulus.Severity, 0.1f, 1.5f);

	// Some outlaws frighten a street more than others.
	if (const IBCAITarget* Source = Cast<IBCAITarget>(Stimulus.Source.Get()))
	{
		if (bGunfire)
		{
			Stimulus.Severity *= FMath::Clamp(Source->GetCastMod(TEXT("crowdPanic")), 0.5f, 2.f);
		}
	}

	TArray<ABCNPCCharacter*> Near;
	GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->FindNear(Stimulus.Position, Stimulus.Radius, Near);
	for (ABCNPCCharacter* Person : Near)
	{
		UBCBrainComponent* Brain = Person->GetBrain();
		if (!Brain || Person == Stimulus.Source || Person == Stimulus.Victim)
		{
			continue;
		}
		const float Distance = static_cast<float>(FVector::Dist(Person->GetActorLocation(), Stimulus.Position));
		const bool bSeen = Stimulus.Source ? CanSee(Person, Stimulus.Source, 7000.f, -0.6f) : Distance < 3000.f;
		Brain->OnStimulus(Stimulus, Distance, bSeen);
	}
	if (bGunfire)
	{
		GetWorld()->GetSubsystem<UBCCrowdSubsystem>()->Frighten(Stimulus.Position, FMath::Min(Stimulus.Radius, 9000.f), Stimulus.Severity);
		GetWorld()->GetSubsystem<UBCTrafficSubsystem>()->Frighten(Stimulus.Position, FMath::Min(Stimulus.Radius * 0.6f, 4500.f));
	}
	else if (Stimulus.Type == EBCAIStimulus::Fire || Stimulus.Type == EBCAIStimulus::Body)
	{
		GetWorld()->GetSubsystem<UBCCrowdSubsystem>()->Frighten(Stimulus.Position, 1300.f, 0.3f);
	}
}

void UBCPerceptionSubsystem::ReportCrime(FName Crime, AActor* Offender, AActor* Victim, const FVector& Position, float Severity)
{
	if (!IsServer())
	{
		return;
	}
	if (IBCLawInterface* Law = IBCLawInterface::Get(this))
	{
		FBCCrimeReport Report;
		Report.Crime = Crime;
		Report.Offender = Offender;
		Report.Victim = Victim;
		Report.Location = Position;
		Report.Severity = Severity;
		Law->ReportCrime(Report);
	}
	else if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		Events->Broadcast(BCAITags::Report, Offender, Victim, Position, Crime, Severity);
	}
	if (Crime == TEXT("recognised"))
	{
		if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
		{
			Events->Broadcast(BCAITags::Recognised, Offender, nullptr, Position, NAME_None, Severity);
		}
	}
}

void UBCPerceptionSubsystem::AlarmSquad(ABCNPCCharacter* Person, AActor* Attacker)
{
	TArray<ABCNPCCharacter*> Near;
	GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->FindNear(Person->GetActorLocation(), 3200.f, Near);
	for (ABCNPCCharacter* Friend : Near)
	{
		if (Friend != Person && Friend->GetFaction() == Person->GetFaction() && Friend->GetBrain())
		{
			Friend->GetBrain()->HearOf(Attacker, Attacker->GetActorLocation());
		}
	}
}

void UBCPerceptionSubsystem::ShareEnemy(ABCNPCCharacter* Person, AActor* Enemy)
{
	TArray<ABCNPCCharacter*> Near;
	GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->FindNear(Person->GetActorLocation(), 4500.f, Near);
	for (ABCNPCCharacter* Friend : Near)
	{
		if (Friend != Person && Friend->GetFaction() == Person->GetFaction() && Friend->GetFaction() != EBCAIFaction::Civilian && Friend->GetBrain() && Friend->GetBrain()->GetEnemy() == Enemy)
		{
			Friend->GetBrain()->HearOf(Enemy, Enemy->GetActorLocation());
		}
	}
}

void UBCPerceptionSubsystem::HoldCrowd(ABCNPCCharacter* Keeper, float Radius)
{
	TArray<ABCNPCCharacter*> Near;
	GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->FindNear(Keeper->GetActorLocation(), Radius, Near);
	for (ABCNPCCharacter* Person : Near)
	{
		UBCBrainComponent* Brain = Person->GetBrain();
		if (Brain && (Person->GetAIRole() == EBCAIRole::Civilian || Person->GetAIRole() == EBCAIRole::Clerk) && Person->GetBehavior() != EBCAIBehavior::Held && CanSee(Keeper, Person, Radius, -1.f))
		{
			if (Person->GetBehavior() == EBCAIBehavior::Surrender || Person->GetBehavior() == EBCAIBehavior::Cower)
			{
				Brain->OrderQuiet(Keeper);
			}
			else
			{
				Brain->OnThreatened(Keeper);
			}
		}
	}
}

// ---- guns and faces

void UBCPerceptionSubsystem::UpdateThreats(const AActor* Drawn)
{
	TArray<FBCAIPlayer> Players;
	UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
	People->GetPlayers(Players);
	for (const FBCAIPlayer& Player : Players)
	{
		// In the moment of drawing the stance of the body is not there yet, so the event counts and not the pose.
		if (Drawn ? Drawn != Player.Character : !Player.bGunOut || Player.bDown)
		{
			continue;
		}
		TArray<ABCNPCCharacter*> Near;
		People->FindNear(Player.Position, 1100.f, Near);
		for (ABCNPCCharacter* Person : Near)
		{
			UBCBrainComponent* Brain = Person->GetBrain();
			if (!Brain || Person->IsGang())
			{
				continue;
			}
			const FVector Way = (Person->GetActorLocation() - Player.Eye).GetSafeNormal();
			if (Player.bAiming && FVector::DotProduct(Way, Player.AimDirection) > 0.975)
			{
				if (FVector::Dist(Person->GetActorLocation(), Player.Position) < 900.0)
				{
					Brain->OnThreatened(Player.Character);
				}
			}
			else if (Person->GetFaction() == EBCAIFaction::Civilian && Brain->IsCalm() && (Drawn || FMath::FRand() < 0.6f) && CanSee(Person, Player.Character, 1100.f, 0.1f))
			{
				if (Person->GetAIRole() == EBCAIRole::Clerk && FVector::Dist(Person->GetActorLocation(), Player.Position) < 800.0)
				{
					// Behind a counter nobody runs: the hands go up.
					Brain->OnThreatened(Player.Character);
					continue;
				}
				// A gun in the hand empties the pavement even before it is raised.
				FBCAIStimulus Gun;
				Gun.Type = EBCAIStimulus::WeaponDrawn;
				Gun.Position = Player.Position;
				Gun.Radius = 1100.f;
				Gun.Severity = Brain->GetSympathy() > 0.62f && !Player.bAiming ? 0.2f : 0.9f;
				Gun.Source = Player.Character;
				Gun.Crime = TEXT("armed_man");
				Brain->Say(TEXT("scared_gun"), Drawn ? 1.f : 0.4f);
				Brain->OnStimulus(Gun, static_cast<float>(FVector::Dist(Person->GetActorLocation(), Player.Position)), true);
			}
		}
	}
}

void UBCPerceptionSubsystem::UpdateRecognition()
{
	if (const IBCMissionsInterface* Missions = BCTestMap::IsTownGame(GetWorld()) ? IBCMissionsInterface::Get(this) : nullptr)
	{
		// Nobody knows a face during the first scene, nor in the first minute after it. Older saved games have never had it.
		if (const AGameStateBase* State = GetWorld()->GetGameState())
		{
			for (const APlayerState* Member : State->PlayerArray)
			{
				FBCMissionView View;
				if (Member && Missions->GetMissionView(Member, View) && View.Id == TEXT("gv_opening"))
				{
					OpeningAt = GetWorld()->GetTimeSeconds();
				}
			}
		}
		if (GetWorld()->GetTimeSeconds() - OpeningAt < 60.0)
		{
			return;
		}
	}
	TArray<FBCAIPlayer> Players;
	UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
	People->GetPlayers(Players);
	for (const FBCAIPlayer& Player : Players)
	{
		if (Player.bDown || !Player.Character)
		{
			continue;
		}
		const float Heat = GetHeat(Player.Character);
		// A face means something only where word of it has arrived. Without the legend, as before: fame and heat.
		float Known = FMath::Clamp(FMath::Max(Fame, 0.1f) * 0.75f + Heat * 0.06f, 0.f, 1.f);
		const IBCWordInterface* Word = IBCWordInterface::Get(this);
		const IBCLegendInterface* Legend = IBCLegendInterface::Get(this);
		if (Word && Legend)
		{
			const IBCCharacterInterface* Face = Cast<IBCCharacterInterface>(Player.Character);
			const FName CastId = Face ? Face->GetCastId() : FName();
			Known = !CastId.IsNone() && Word->TownKnows(Word->TownAt(Player.Position), CastId) ? FMath::Clamp(0.05f + 0.8f * Legend->GetFaceKnown(CastId), 0.f, 1.f) : 0.f;
		}
		TArray<ABCNPCCharacter*> Near;
		People->FindNear(Player.Position, Player.Vehicle ? 700.f : 1200.f, Near);
		for (ABCNPCCharacter* Person : Near)
		{
			UBCBrainComponent* Brain = Person->GetBrain();
			if (!Brain || Person->GetFaction() != EBCAIFaction::Civilian || !Brain->IsCalm() || Brain->HasSeen(Player.Character))
			{
				continue;
			}
			const float Distance = static_cast<float>(FVector::Dist(Person->GetActorLocation(), Player.Position));
			const float Chance = Known * (1.f - Distance / 1500.f) * (Player.bMasked ? 0.05f : Player.bDisguised ? 0.2f : 1.f) * 0.16f;
			if (Player.bMasked && FMath::FRand() < 0.03f && CanSee(Person, Player.Character, 1200.f, 0.3f))
			{
				Brain->Say(TEXT("mask"));
			}
			else if (FMath::FRand() < Chance && CanSee(Person, Player.Character, 1200.f, 0.5f))
			{
				Brain->RecognisedOutlaw(Player.Character, Fame, GetPublicSympathy(Player.Position));
			}
		}
	}
}

void UBCPerceptionSubsystem::UpdateCars()
{
	TArray<FBCAIPlayer> Players;
	UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
	People->GetPlayers(Players);
	// A police car that hunts is as good a reason to jump aside as a player at the wheel.
	TArray<FBCAIPlayer> Hunters;
	for (const FBCAIPlayer& Player : Players)
	{
		TArray<ABCNPCCharacter*> Around;
		People->FindNear(Player.Position, 12000.f, Around);
		for (const ABCNPCCharacter* Officer : Around)
		{
			APawn* Patrol = Officer->GetFaction() == EBCAIFaction::Police || Officer->GetFaction() == EBCAIFaction::Ranger ? Officer->GetRide() : nullptr;
			if (Patrol && !Hunters.ContainsByPredicate([Patrol](const FBCAIPlayer& One) { return One.Vehicle == Patrol; }))
			{
				FBCAIPlayer& One = Hunters.AddDefaulted_GetRef();
				One.Vehicle = Patrol;
				One.Position = Patrol->GetActorLocation();
				One.Velocity = Patrol->GetVelocity();
			}
		}
	}
	Players.Append(Hunters);
	for (const FBCAIPlayer& Player : Players)
	{
		const double Speed = Player.Vehicle ? Player.Velocity.Size2D() : 0.0;
		// Slower than nine miles an hour nobody runs: the bumper pushes them, see ABCVehicle::MakeWay.
		if (Speed < 400.0)
		{
			continue;
		}
		const FVector Way = Player.Velocity.GetSafeNormal2D();
		const FVector Side(-Way.Y, Way.X, 0.0);
		TArray<ABCNPCCharacter*> Near;
		const UBCAISettings& Settings = UBCAISettings::Get();
		const double Reach = FMath::Min(Speed * Settings.CarNotice + Settings.CarNoticeExtra, static_cast<double>(Settings.CarNoticeMost));
		People->FindNear(Player.Position + Way * Reach * 0.5, static_cast<float>(Reach * 0.5 + 250.0), Near);
		for (ABCNPCCharacter* Person : Near)
		{
			const FVector To = Person->GetActorLocation() - Player.Position;
			const double Along = FVector::DotProduct(To, Way);
			const double Across = FVector::DotProduct(To, Side);
			if (Along > 0.0 && Along < Reach && FMath::Abs(Across) < 165.0 && !Person->IsGang() && Person->GetBrain())
			{
				const FVector Aside = Side * (Across >= 0.0 ? 1.0 : -1.0);
				const bool bSees = FVector::DotProduct(Person->GetActorForwardVector(), -To.GetSafeNormal2D()) > -0.15;
				Person->GetBrain()->SeeCar(Aside, static_cast<float>((Along - 200.0) / Speed), bSees);
				// The head goes round to it, on this machine.
				Person->NoticeBang(Player.Position, bSees ? 0.3f : 0.5f);
			}
		}
	}
}

bool UBCPerceptionSubsystem::IsAimedAt(const ABCNPCCharacter* Person)
{
	TArray<FBCAIPlayer> Players;
	GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->GetPlayers(Players);
	for (const FBCAIPlayer& Player : Players)
	{
		if (Player.bAiming && Player.bGunOut && FVector::Dist(Player.Eye, Person->GetActorLocation()) < 1800.0
			&& FVector::DotProduct((Person->GetActorLocation() - Player.Eye).GetSafeNormal(), Player.AimDirection) > 0.985)
		{
			return true;
		}
	}
	return false;
}

int32 UBCPerceptionSubsystem::CountGunsNear(const FVector& Position, float Radius)
{
	int32 Count = 0;
	TArray<FBCAIPlayer> Players;
	UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
	People->GetPlayers(Players);
	for (const FBCAIPlayer& Player : Players)
	{
		Count += Player.bGunOut && FVector::Dist(Player.Position, Position) < Radius ? 1 : 0;
	}
	TArray<ABCNPCCharacter*> Near;
	People->FindNear(Position, Radius, Near);
	for (const ABCNPCCharacter* Person : Near)
	{
		Count += Person->IsGang() && Person->IsGunOut() ? 1 : 0;
	}
	return Count;
}

// ---- the fight as a whole

bool UBCPerceptionSubsystem::IsLaw(const AActor* Actor)
{
	const IBCLawWitnessInterface* Witness = Cast<IBCLawWitnessInterface>(Actor);
	return Witness && Witness->IsLawman();
}

void UBCPerceptionSubsystem::GetFighters(const FVector& Position, float Radius, TArray<AActor*>& Out)
{
	const double Squared = FMath::Square(static_cast<double>(Radius));
	// Players, partners, officers of the law module and our own people are all characters.
	for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
	{
		ACharacter* Character = *It;
		if (FVector::DistSquared(Character->GetActorLocation(), Position) > Squared)
		{
			continue;
		}
		const ABCNPCCharacter* Person = Cast<ABCNPCCharacter>(Character);
		if (Person ? Person->GetFaction() != EBCAIFaction::Civilian || Person->GetBehavior() == EBCAIBehavior::Combat : UBCPeopleSubsystem::IsCrew(Character) || IsLaw(Character))
		{
			Out.Add(Character);
		}
	}
}

UBCPerceptionSubsystem::FAttacker* UBCPerceptionSubsystem::FindAttacker(const ABCNPCCharacter* Person)
{
	return Attackers.FindByPredicate([Person](const FAttacker& Attacker) { return Attacker.Person.Get() == Person; });
}

int32 UBCPerceptionSubsystem::CountAttackers(const AActor* Target) const
{
	int32 Count = 0;
	for (const FAttacker& Attacker : Attackers)
	{
		Count += Target && Attacker.Target.Get() == Target ? 1 : 0;
	}
	return Count;
}

bool UBCPerceptionSubsystem::MayShoot(ABCNPCCharacter* Person, AActor* Target)
{
	const float Now = static_cast<float>(GetWorld()->GetTimeSeconds());
	FAttacker* Mine = FindAttacker(Person);
	if (!Mine)
	{
		Mine = &Attackers.AddDefaulted_GetRef();
		Mine->Person = Person;
	}
	if (Mine->Target.Get() != Target)
	{
		Mine->Target = Target;
		Mine->TurnUntil = 0.f;
	}
	Mine->Seen = Now;
	if (!UBCPeopleSubsystem::IsCrew(Target) || Now < Mine->TurnUntil)
	{
		return true;
	}
	if (Now < Mine->WaitUntil)
	{
		return false;
	}
	int32 Shooting = 0;
	for (const FAttacker& Other : Attackers)
	{
		Shooting += Other.Target.Get() == Target && Now < Other.TurnUntil ? 1 : 0;
	}
	if (Shooting >= UBCAISettings::Get().ShootersPerTarget + CountAttackers(Target) / 5)
	{
		return false;
	}
	Mine->TurnUntil = Now + FMath::FRandRange(1.8f, 3.6f);
	Mine->WaitUntil = Mine->TurnUntil + FMath::FRandRange(0.3f, 1.2f);
	return true;
}

void UBCPerceptionSubsystem::StopAttacking(ABCNPCCharacter* Person)
{
	Attackers.RemoveAllSwap([Person](const FAttacker& Attacker) { return Attacker.Person.Get() == Person; });
}

bool UBCPerceptionSubsystem::ClaimFlank(ABCNPCCharacter* Person, AActor* Target)
{
	int32 Flanking = 0;
	for (const FAttacker& Attacker : Attackers)
	{
		Flanking += Attacker.Target.Get() == Target && Attacker.bFlanks ? 1 : 0;
	}
	FAttacker* Mine = FindAttacker(Person);
	if (!Mine || Flanking >= CountAttackers(Target) / 3)
	{
		return false;
	}
	Mine->bFlanks = true;
	return true;
}

void UBCPerceptionSubsystem::ReleaseFlank(ABCNPCCharacter* Person)
{
	if (FAttacker* Mine = FindAttacker(Person))
	{
		Mine->bFlanks = false;
	}
}

void UBCPerceptionSubsystem::QueueCoverSearch(UBCBrainComponent* Brain)
{
	CoverQueue.AddUnique(Brain);
}

bool UBCPerceptionSubsystem::IsCoverTaken(const ABCNPCCharacter* Person, const FVector& Place) const
{
	for (const FAttacker& Attacker : Attackers)
	{
		const ABCNPCCharacter* Other = Attacker.Person.Get();
		if (Other && Other != Person && FVector::DistSquared2D(Other->GetActorLocation(), Place) < FMath::Square(150.0))
		{
			return true;
		}
	}
	return false;
}

bool UBCPerceptionSubsystem::IsHostageInTheWay(const ABCNPCCharacter* Shooter, const AActor* Target) const
{
	if (Shooter->GetFaction() == EBCAIFaction::Criminal || Shooter->IsGang())
	{
		return false;
	}
	for (const TWeakObjectPtr<ABCNPCCharacter>& Person : GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->GetPeople())
	{
		if (Person.IsValid() && Person->GetHeldBy() == Target)
		{
			// The body covers the front of the outlaw; from the side or the back there is a shot.
			const FVector ToShooter = (Shooter->GetActorLocation() - Target->GetActorLocation()).GetSafeNormal2D();
			return FVector::DotProduct(ToShooter, Target->GetActorForwardVector()) > 0.15;
		}
	}
	return false;
}

// ---- the public

void UBCPerceptionSubsystem::SetPublicMood(float InFame, float InSympathy, int32 InHeat)
{
	Fame = FMath::Clamp(InFame, 0.f, 1.f);
	Sympathy = FMath::Clamp(InSympathy, 0.f, 1.f);
	MoodHeat = FMath::Clamp(InHeat, 0, 5);
}

float UBCPerceptionSubsystem::GetHeat(const AActor* Outlaw) const
{
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	if (!Law)
	{
		return static_cast<float>(MoodHeat);
	}
	// A player's own body has no player state while its controller drives a car, so look it up from the player's side.
	TArray<FBCAIPlayer> Players;
	GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->GetPlayers(Players);
	float Highest = 0.f;
	for (const FBCAIPlayer& Player : Players)
	{
		const float Heat = Player.State ? Law->GetHeat(Player.State) : 0.f;
		if (Outlaw && Player.Character == Outlaw)
		{
			return Heat;
		}
		Highest = FMath::Max(Highest, Heat);
	}
	return !Outlaw ? Highest : Law->IsWanted(Outlaw) ? FMath::Max(Highest, 1.f) : 0.f;
}

bool UBCPerceptionSubsystem::MayPoliceFireAt(const AActor* Outlaw) const
{
	if (!IBCLawInterface::Get(this))
	{
		return true;
	}
	TArray<FBCAIPlayer> Players;
	GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->GetPlayers(Players);
	for (const FBCAIPlayer& Player : Players)
	{
		if (Outlaw && Player.Character == Outlaw)
		{
			const IBCLawPlayerInterface* File = Player.State ? IBCLawPlayerInterface::Get(Player.State) : nullptr;
			return File && File->IsShootOnSight();
		}
	}
	return GetHeat(Outlaw) >= 2.f;
}

void UBCPerceptionSubsystem::WatchWallet(AActor* Wallet)
{
	if (Wallet)
	{
		Wallets.Emplace(Wallet, static_cast<float>(GetWorld()->GetTimeSeconds()));
	}
}

void UBCPerceptionSubsystem::UpdateWallets()
{
	if (Wallets.IsEmpty())
	{
		return;
	}
	const float Now = static_cast<float>(GetWorld()->GetTimeSeconds());
	TArray<FBCAIPlayer> Players;
	GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->GetPlayers(Players);
	for (int32 Index = Wallets.Num() - 1; Index >= 0; --Index)
	{
		AActor* Wallet = Wallets[Index].Key.Get();
		IBCInteractableInterface* Thing = Cast<IBCInteractableInterface>(Wallet);
		bool bGone = !Thing;
		// Half a second on the ground, so that one sees it fall.
		for (int32 Who = 0; Who < Players.Num() && !bGone && Now - Wallets[Index].Value > 0.5f; ++Who)
		{
			const FBCAIPlayer& Player = Players[Who];
			if (Player.Character && !Player.Vehicle && !Player.bDown && FVector::Dist2D(Player.Character->GetActorLocation(), Wallet->GetActorLocation()) < 90.0 && FMath::Abs(Player.Character->GetActorLocation().Z - Wallet->GetActorLocation().Z) < 200.0)
			{
				// The same as pressing the key at it: it pays once and goes away.
				FText Unused;
				bGone = Thing->OnInteract(Player.Character, TEXT("take"), 0, Unused);
			}
		}
		if (bGone)
		{
			Wallets.RemoveAtSwap(Index);
		}
	}
}

bool UBCPerceptionSubsystem::HasShotSomebody(const AActor* Shooter, float Seconds) const
{
	const float* When = LastHit.Find(TWeakObjectPtr<const AActor>(Shooter));
	return When && static_cast<float>(GetWorld()->GetTimeSeconds()) - *When < Seconds;
}

bool UBCPerceptionSubsystem::OfficeKnows(const FVector& Where, const AActor* Outlaw) const
{
	const IBCWordInterface* Word = IBCWordInterface::Get(this);
	if (!Word)
	{
		return true;
	}
	FName CastId;
	if (const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Outlaw))
	{
		CastId = Character->GetCastId();
	}
	else if (const IBCLawSuspectInterface* Suspect = Cast<IBCLawSuspectInterface>(Outlaw))
	{
		CastId = Suspect->GetOutlawId();
	}
	return !CastId.IsNone() && Word->OfficeStars(Word->OfficeAt(Where), CastId) > 0.f;
}

float UBCPerceptionSubsystem::GetPublicSympathy(const FVector& Position) const
{
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	const UBCLaneGraphSubsystem* Graph = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>();
	FBCAIPlayer Player;
	if (Law && Graph && Graph->GetTowns().Num() && GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->FindNearestPlayer(Position, Player))
	{
		const ABCPlayerState* State = Cast<ABCPlayerState>(Player.State);
		if (State)
		{
			return FMath::Clamp(Sympathy + 0.45f * Law->GetOpinion(State->CastId, Graph->GetTowns()[Graph->FindTown(Position)].Id), 0.f, 1.f);
		}
	}
	return Sympathy;
}

FString UBCPerceptionSubsystem::GetOutlawName(const AActor* Outlaw) const
{
	if (const IBCAIPerson* Person = Cast<IBCAIPerson>(Outlaw))
	{
		return Person->GetPersonName();
	}
	FName CastId;
	if (const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Outlaw))
	{
		CastId = Character->GetCastId();
	}
	const IBCWordInterface* Word = Outlaw ? IBCWordInterface::Get(this) : nullptr;
	if (Word && !CastId.IsNone() && !Word->TownKnows(Word->TownAt(Outlaw->GetActorLocation()), CastId))
	{
		// Nobody here can put a name to them.
		return TEXT("that stranger");
	}
	const UGameInstance* GameInstance = GetWorld()->GetGameInstance();
	UBCDataSubsystem* Data = GameInstance ? GameInstance->GetSubsystem<UBCDataSubsystem>() : nullptr;
	if (Data && !CastId.IsNone())
	{
		for (const TSharedPtr<FJsonValue>& Value : Data->GetBucket(TEXT("cast")))
		{
			const TSharedPtr<FJsonObject> Object = Value.IsValid() ? Value->AsObject() : nullptr;
			FString Id;
			FString Name;
			if (Object.IsValid() && Object->TryGetStringField(TEXT("id"), Id) && FName(*Id) == CastId && Object->TryGetStringField(TEXT("name"), Name))
			{
				return Name;
			}
		}
	}
	return TEXT("that outlaw");
}

FString UBCPerceptionSubsystem::GetTownName(const FVector& Position) const
{
	const UBCLaneGraphSubsystem* Graph = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>();
	const UGameInstance* GameInstance = GetWorld()->GetGameInstance();
	const UBCDataSubsystem* Data = GameInstance ? GameInstance->GetSubsystem<UBCDataSubsystem>() : nullptr;
	const FBCLocation* Town = Data && Graph && Graph->GetTowns().Num() ? Data->FindLocation(Graph->GetTowns()[Graph->FindTown(Position)].Id) : nullptr;
	return Town ? Town->Name : FString(TEXT("these parts"));
}

int32 UBCPerceptionSubsystem::CountLaw(const FVector& Position, float Radius, FVector& OutNearest) const
{
	int32 Count = 0;
	double Best = FMath::Square(static_cast<double>(Radius));
	for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
	{
		const double Squared = FVector::DistSquared(It->GetActorLocation(), Position);
		if (Squared < FMath::Square(static_cast<double>(Radius)) && IsLaw(*It))
		{
			++Count;
			if (Squared < Best)
			{
				Best = Squared;
				OutNearest = It->GetActorLocation();
			}
		}
	}
	return Count;
}

FString UBCPerceptionSubsystem::GetCompass(const FVector& From, const FVector& To)
{
	// X is north, Y is east.
	static const TCHAR* Names[] = {TEXT("north"), TEXT("northeast"), TEXT("east"), TEXT("southeast"), TEXT("south"), TEXT("southwest"), TEXT("west"), TEXT("northwest")};
	const double Degrees = FMath::RadiansToDegrees(FMath::Atan2(To.Y - From.Y, To.X - From.X));
	return Names[((FMath::RoundToInt32(Degrees / 45.0) % 8) + 8) % 8];
}

namespace BCVoiceBudget
{
	/** How far each rank counts and is worth a place, cm. */
	constexpr double Reach[] = { 2500.0, 3500.0, 5000.0, 5000.0, 5000.0 };
	constexpr int32 Most[] = { 1, 2, 5, 3, 1000 };
	/** Seconds that one player hears no small talk after a line of it: about twenty lines in ten minutes at most. tools/words.py reads this number. */
	constexpr double Pause = 28.0;
	/** Two who chat with each other say so many lines without that pause. It is as much longer afterwards. */
	constexpr int32 LongestChat = 4;
	constexpr double SameWords = 60.0;
}

bool UBCPerceptionSubsystem::MayAsk(const APawn* Speaker, EBCVoiceRank Rank) const
{
	if (!Speaker)
	{
		return false;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const FVector Where = Speaker->GetActorLocation();
	const int32 Mine = static_cast<int32>(Rank);
	const double Reach = BCVoiceBudget::Reach[Mine];
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
	TArray<FBCAIPlayer> Players;
	GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->GetPlayers(Players);
	bool bHeard = false;
	for (const FBCAIPlayer& Player : Players)
	{
		FBCMissionView Watching;
		if (Missions && Player.State && Missions->GetMissionView(Player.State, Watching) && Watching.bInCutscene)
		{
			// A scene has its own sound. The street would talk into the picture.
			return false;
		}
		bHeard |= FVector::DistSquared(Player.Position, Where) < FMath::Square(Reach);
	}
	if (Rank == EBCVoiceRank::Answer)
	{
		return true;
	}
	for (const FVoice& Voice : Voices)
	{
		// In the middle of a sentence only something that matters more comes over their lips. A new order replaces the last one.
		if (Voice.Speaker.Get() == Speaker && Voice.Until > Now && (Voice.Rank > Rank || (Voice.Rank == Rank && Rank != EBCVoiceRank::Direct)))
		{
			return false;
		}
	}
	if (!bHeard)
	{
		// Orders are given in any case; the rest is for somebody who hears it.
		return Rank == EBCVoiceRank::Direct;
	}
	if (Rank == EBCVoiceRank::Talk && Speaker->IsPlayerControlled() && Missions)
	{
		for (const FBCAIPlayer& Player : Players)
		{
			if (Player.State && Missions->IsListening(Player.State))
			{
				// One of the crew is part of the talk about the job and does not chat in it.
				return false;
			}
		}
	}
	for (const FBCAIPlayer& Player : Players)
	{
		if (FVector::DistSquared(Player.Position, Where) > FMath::Square(Reach))
		{
			continue;
		}
		if (Rank == EBCVoiceRank::Talk)
		{
			const FTalkHeard* Last = TalksHeard.FindByPredicate([&Player](const FTalkHeard& One) { return One.Player.Get() == Player.Character; });
			const APawn* Other = Last ? Last->Speaker.Get() : nullptr;
			// The other one of two who chat may begin a breath before the first has ended.
			const bool bReply = Other && Other != Speaker && Last->Run < BCVoiceBudget::LongestChat && Last->Until + 3.0 > Now && FVector::DistSquared(Other->GetActorLocation(), Where) < FMath::Square(400.0);
			if (Last && Last->Until + (bReply ? -0.3 : BCVoiceBudget::Pause * Last->Run) > Now)
			{
				return false;
			}
			continue;
		}
		int32 Count = 0;
		for (const FVoice& Voice : Voices)
		{
			const APawn* Other = Voice.Speaker.Get();
			if (Voice.Rank != Rank || !Other || Other == Speaker || FVector::DistSquared(Player.Position, Other->GetActorLocation()) > FMath::Square(Reach))
			{
				continue;
			}
			Count += Voice.Until > Now ? 1 : 0;
		}
		if (Count >= BCVoiceBudget::Most[Mine])
		{
			return false;
		}
	}
	return true;
}

float UBCPerceptionSubsystem::AskVoice(const APawn* Speaker, EBCVoiceRank Rank, const FString& Line, float Seconds)
{
	const double Now = GetWorld()->GetTimeSeconds();
	Voices.RemoveAllSwap([Now](const FVoice& Voice) { return !Voice.Speaker.IsValid() || Voice.Until < Now; });
	Said.RemoveAllSwap([Now](const FSaid& One) { return One.Time + BCVoiceBudget::SameWords < Now; });
	if (!MayAsk(Speaker, Rank))
	{
		return -1.f;
	}
	const FVector Where = Speaker->GetActorLocation();
	const uint32 Words = GetTypeHash(Line);
	if (Rank != EBCVoiceRank::Answer)
	{
		if (Said.ContainsByPredicate([Words, &Where](const FSaid& One) { return One.Line == Words && FVector::DistSquared(One.Where, Where) < FMath::Square(6000.0); }))
		{
			return -1.f;
		}
	}
	double Begins = Now;
	if (Rank != EBCVoiceRank::Answer && Rank != EBCVoiceRank::Direct)
	{
		Begins = FMath::Max(Now, LastVoiceAt + FMath::FRandRange(0.15, 0.4));
		if (Begins > Now + 1.5)
		{
			return -1.f;
		}
	}
	LastVoiceAt = FMath::Max(LastVoiceAt, Begins);
	Voices.RemoveAllSwap([Speaker](const FVoice& Voice) { return Voice.Speaker.Get() == Speaker; });
	Voices.Add({ Speaker, Begins + Seconds, Rank });
	if (Rank == EBCVoiceRank::Talk)
	{
		TArray<FBCAIPlayer> Players;
		GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->GetPlayers(Players);
		TalksHeard.RemoveAllSwap([](const FTalkHeard& One) { return !One.Player.IsValid(); });
		for (const FBCAIPlayer& Player : Players)
		{
			if (!Player.Character || FVector::DistSquared(Player.Position, Where) > FMath::Square(BCVoiceBudget::Reach[0]))
			{
				continue;
			}
			FTalkHeard* Last = TalksHeard.FindByPredicate([&Player](const FTalkHeard& One) { return One.Player.Get() == Player.Character; });
			const bool bFirst = Last == nullptr;
			FTalkHeard& One = bFirst ? TalksHeard.AddDefaulted_GetRef() : *Last;
			// Within the pause it can only have been a reply.
			One.Run = !bFirst && One.Until + BCVoiceBudget::Pause * One.Run > Now ? One.Run + 1 : 1;
			One.Player = Player.Character;
			One.Speaker = Speaker;
			One.Until = Begins + Seconds;
		}
	}
	if (!Line.StartsWith(TEXT("Aaah")))
	{
		Said.Add({ Words, Begins, Where });
	}
	return static_cast<float>(Begins - Now);
}

void UBCPerceptionSubsystem::LookUp(AActor* Source, const FVector& Where, float Radius)
{
	const float Now = static_cast<float>(GetWorld()->GetTimeSeconds());
	float& Last = LastFuss.FindOrAdd(Source, -100.f);
	if (Now - Last < 5.f)
	{
		return;
	}
	Last = Now;
	FBCAIStimulus Fuss;
	Fuss.Type = EBCAIStimulus::Noise;
	Fuss.Position = Where;
	Fuss.Radius = Radius;
	Fuss.Severity = 0.4f;
	Fuss.Source = Source;
	ReportStimulus(Fuss);
}

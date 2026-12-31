#include "BCLawWitnesses.h"

#include "BCCollision.h"
#include "BCDataSubsystem.h"
#include "BCTestMap.h"
#include "BCLawCourts.h"
#include "BCLawDirector.h"
#include "BCLawProps.h"
#include "BCLawRoadNet.h"
#include "BCLawStateComponent.h"
#include "BCLawSubsystem.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/HitResult.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Interfaces/BCHearingInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCWordInterface.h"

namespace BCLawPhones
{
	static bool HasPhone(FName Type)
	{
		static const TSet<FName> Types = { "bank", "train_station", "police", "hotel", "cafe", "newspaper", "theatre", "gunsmith", "clothing", "garage", "fence", "armory", "hospital",
			"courthouse", "store", "jewelry", "motel", "doctor", "airfield", "grain", "dancehall", "bathhouse", "racetrack", "prison", "mine", "oilfield", "docks" };
		return Types.Contains(Type);
	}

	/** Has a terminal box on the outside wall. */
	static bool HasBox(FName Type)
	{
		static const TSet<FName> Types = { "bank", "police", "jewelry", "store", "armory", "train_station", "hotel", "prison", "motel", "garage" };
		return Types.Contains(Type);
	}

	static FName TrunkKey(FName Town)
	{
		return FName(*(FString(TEXT("trunk_")) + Town.ToString()));
	}
}

void FBCLawWitnesses::StartUp(UBCDataSubsystem& Data)
{
	for (const TPair<FName, FBCLocation>& Pair : Data.GetLocations())
	{
		if (Pair.Value.Radius > 0.f)
		{
			FTown& Town = Towns.AddDefaulted_GetRef();
			Town.Id = Pair.Key;
			Town.Location = Pair.Value.Position;
			Town.Radius = Pair.Value.Radius;
		}
	}
	for (const TPair<FName, FBCLocation>& Pair : Data.GetLocations())
	{
		if (Pair.Value.Radius <= 0.f && BCLawPhones::HasPhone(Pair.Value.Type) && BCTestMap::IsPlaceHere(Law.GetWorld(), Pair.Key))
		{
			FBCLawPhone& Phone = Phones.AddDefaulted_GetRef();
			Phone.Id = Pair.Key;
			Phone.Name = Pair.Value.Name;
			Phone.Type = Pair.Value.Type;
			Phone.Location = Pair.Value.Position;
			Phone.Town = TownOf(Pair.Value.Position, 1.0e6f);
		}
	}
	// Leaves the buildings a moment to stand up before looking for their walls.
	SlowIn = 3.f;
}

FName FBCLawWitnesses::TownOf(const FVector& Where, float SlackMetres) const
{
	FName Best;
	double BestEdge = SlackMetres * 100.0;
	for (const FTown& Town : Towns)
	{
		const double Edge = FVector::Dist2D(Town.Location, Where) - Town.Radius;
		if (Edge < BestEdge)
		{
			BestEdge = Edge;
			Best = Town.Id;
		}
	}
	return Best;
}

const FBCLawPhone* FBCLawWitnesses::FindPhone(FName Id) const
{
	return Phones.FindByPredicate([Id](const FBCLawPhone& Phone) { return Phone.Id == Id; });
}

const FBCLawPhone* FBCLawWitnesses::NearestPhone(const FVector& Where, float Metres, const TSet<FName>* Skip) const
{
	const FBCLawPhone* Best = nullptr;
	double BestDistance = Metres * 100.0;
	for (const FBCLawPhone& Phone : Phones)
	{
		const double Distance = FVector::Dist2D(Phone.Location, Where);
		if (Distance < BestDistance && (!Skip || !Skip->Contains(Phone.Id)))
		{
			BestDistance = Distance;
			Best = &Phone;
		}
	}
	return Best;
}

bool FBCLawWitnesses::IsTrunkUp(FName Town) const
{
	const double* Mended = Cuts.Find(BCLawPhones::TrunkKey(Town));
	return !Mended || *Mended <= Law.Day();
}

bool FBCLawWitnesses::IsWorking(FName LocationId) const
{
	const double* Mended = Cuts.Find(LocationId);
	if (Mended && *Mended > Law.Day())
	{
		return false;
	}
	const FBCLawPhone* Phone = FindPhone(LocationId);
	return Phone && IsTrunkUp(Phone->Town);
}

// ---- Boxes and lines

void FBCLawWitnesses::SpawnBoxes()
{
	UWorld* World = Law.GetWorld();
	const UBCInteractionServiceBase* Houses = UBCInteractionServiceBase::Get(World);
	const auto Place = [this, World](FName Key, FName Town, bool bPole, const FTransform& Where)
	{
		ABCLawPhoneBox* Box = World->SpawnActorDeferred<ABCLawPhoneBox>(ABCLawPhoneBox::StaticClass(), Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Box)
		{
			Box->Setup(Key, Town, bPole);
			Box->FinishSpawning(Where);
			Boxes.Add(Key, Box);
		}
	};
	for (FBCLawPhone& Phone : Phones)
	{
		if (const FBCPlace* House = Houses ? Houses->FindPlace(Phone.Id) : nullptr)
		{
			// The instrument itself, or at least the front door.
			const FBCMark* Instrument = House->Marks.FindByPredicate([](const FBCMark& Mark) { return Mark.Kind == TEXT("phone"); });
			Phone.Location = Instrument ? Instrument->Location : House->GetDoorLocation();
		}
		if (!BCLawPhones::HasBox(Phone.Type))
		{
			continue;
		}
		// On the back wall, where the wire comes in: out of sight of the street, for those who go round to look.
		FVector Best = Phone.Location + FVector(0.0, 700.0, 0.0);
		Law.FindGround(Best);
		Best.Z += 130.0;
		FRotator Facing(0.0, 90.0, 0.0);
		if (const FBCPlace* House = Houses ? Houses->FindPlace(Phone.Id) : nullptr)
		{
			Best = House->Transform.TransformPosition(FVector(-House->HalfSize.X - 8.0, House->HalfSize.Y * 0.55, 130.0));
			Facing = FRotator(0.0, House->Transform.Rotator().Yaw + 180.0, 0.0);
		}
		Place(Phone.Id, Phone.Town, false, FTransform(Facing, Best));
	}
	for (const FTown& Town : Towns)
	{
		const FVector Out = (-Town.Location).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
		const FBCRoadHit Road = Law.Roads().Nearest(Town.Location + Out * (Town.Radius + 4000.0));
		FVector Foot = Road.IsValid() ? Road.Point + FVector(-Road.Direction.Y, Road.Direction.X, 0.0) * (Road.Width * 0.5 + 180.0) : Town.Location + Out * (Town.Radius + 4000.0);
		Law.FindGround(Foot);
		Place(BCLawPhones::TrunkKey(Town.Id), Town.Id, true, FTransform(Road.IsValid() ? Road.Direction.Rotation() : FRotator::ZeroRotator, Foot));
	}
	RefreshCuts();
}

void FBCLawWitnesses::RefreshCuts()
{
	const double Today = Law.Day();
	for (auto It = Cuts.CreateIterator(); It; ++It)
	{
		if (It.Value() <= Today)
		{
			It.RemoveCurrent();
		}
	}
	for (const TPair<FName, TWeakObjectPtr<ABCLawPhoneBox>>& Pair : Boxes)
	{
		if (ABCLawPhoneBox* Box = Pair.Value.Get())
		{
			Box->SetCut(Cuts.Contains(Pair.Key));
		}
	}
	TArray<FBCLawCutLine> Lines;
	for (const TPair<FName, double>& Pair : Cuts)
	{
		FBCLawCutLine& Line = Lines.AddDefaulted_GetRef();
		Line.Key = Pair.Key;
		Line.RepairDay = static_cast<float>(Pair.Value);
	}
	UBCLawStateComponent* State = Law.State();
	if (State && (Lines.Num() != State->CutLines.Num() || Lines.Num() > 0))
	{
		bool bSame = Lines.Num() == State->CutLines.Num();
		for (int32 Index = 0; bSame && Index < Lines.Num(); ++Index)
		{
			bSame = Lines[Index].Key == State->CutLines[Index].Key;
		}
		if (!bSame)
		{
			State->SetCutLines(Lines);
		}
	}
}

void FBCLawWitnesses::RestoreCuts(const TMap<FName, double>& Saved)
{
	Cuts = Saved;
	RefreshCuts();
}

bool FBCLawWitnesses::Cut(FBCOutlaw* By, FName Key)
{
	const FBCLawPhone* Phone = FindPhone(Key);
	const FTown* Town = Towns.FindByPredicate([Key](const FTown& Entry) { return BCLawPhones::TrunkKey(Entry.Id) == Key; });
	if ((!Phone && !Town) || Cuts.Contains(Key))
	{
		return false;
	}
	Cuts.Add(Key, Law.Day() + (Town ? 1.5 : 1.0));
	RefreshCuts();
	++Law.Stats.LinesCut;
	const TWeakObjectPtr<ABCLawPhoneBox>* Box = Boxes.Find(Key);
	const FVector Where = Box && Box->IsValid() ? (*Box)->GetActorLocation() : Phone ? Phone->Location : Town->Location;
	Law.Say(FString(), Phone ? FString::Printf(TEXT("The line to %s is dead."), *Phone->Name) : FString::Printf(TEXT("%s has no telephone now"), *Law.PlaceName(Town->Location)));
	Law.Raise(TEXT("BC.Event.Law.LineCut"), By ? By->GetPawn() : nullptr, Box ? Box->Get() : nullptr, Where, Key);
	if (By)
	{
		Record(BCLawTables::GetCrime(TEXT("sabotage")), *By, nullptr, Where, 1.f, NAME_None);
	}
	return true;
}

// ---- Who saw it

void FBCLawWitnesses::GatherPeople(const FVector& Where, float Metres, TArray<AActor*>& Out) const
{
	TArray<AActor*> Found;
	TArray<FOverlapResult> Overlaps;
	FCollisionObjectQueryParams Objects(ECC_Pawn);
	FCollisionQueryParams Query(SCENE_QUERY_STAT(BCLawPeople), false);
	Law.GetWorld()->OverlapMultiByObjectType(Overlaps, Where, FQuat::Identity, Objects, FCollisionShape::MakeSphere(Metres * 100.f), Query);
	for (const FOverlapResult& Overlap : Overlaps)
	{
		if (AActor* Actor = Overlap.GetActor())
		{
			Found.AddUnique(Actor);
		}
	}
	if (IBCLawCrowdInterface* Crowd = BCLaw::Find<IBCLawCrowdInterface>(Law.GetWorld()->GetGameState()))
	{
		TArray<AActor*> More;
		Crowd->GatherWitnesses(Where, Metres * 100.f, 12, More);
		for (AActor* Actor : More)
		{
			if (IsValid(Actor))
			{
				Found.AddUnique(Actor);
			}
		}
	}
	for (AActor* Actor : Found)
	{
		const APawn* Pawn = Cast<APawn>(Actor);
		if (!Pawn || Pawn->GetPlayerState() || Silenced.Contains(Actor) || BCLaw::Find<IBCLawVehicleInterface>(Actor))
		{
			continue;
		}
		const IBCLawSuspectInterface* Suspect = BCLaw::Find<IBCLawSuspectInterface>(Actor);
		if (Suspect && !Suspect->GetOutlawId().IsNone())
		{
			continue;
		}
		const IBCLawWitnessInterface* Witness = BCLaw::Find<IBCLawWitnessInterface>(Actor);
		if (!Witness || Witness->CanWitness())
		{
			Out.Add(Actor);
		}
	}
	Out.Sort([&Where](const AActor& Left, const AActor& Right) { return FVector::DistSquared(Left.GetActorLocation(), Where) < FVector::DistSquared(Right.GetActorLocation(), Where); });
}

bool FBCLawWitnesses::Sees(const AActor* Witness, const AActor* Offender, float Metres) const
{
	if (!Witness || !Offender || Offender->IsHidden())
	{
		return false;
	}
	const FVector From = Witness->GetActorLocation() + FVector(0.0, 0.0, 65.0);
	const FVector To = Offender->GetActorLocation() + FVector(0.0, 0.0, 30.0);
	const double Distance = FVector::Dist(From, To);
	if (Distance > Metres * 100.0)
	{
		return false;
	}
	if (Distance < 400.0)
	{
		return true;
	}
	FCollisionQueryParams Query(SCENE_QUERY_STAT(BCLawWitness), false);
	Query.AddIgnoredActor(Witness);
	Query.AddIgnoredActor(Offender);
	FHitResult Hit;
	if (!Law.GetWorld()->LineTraceSingleByChannel(Hit, From, To, BCCollision::Sight, Query))
	{
		return true;
	}
	const AActor* Blocker = Hit.GetActor();
	return Blocker && (Blocker->IsA<APawn>() || FVector::DistSquared(Hit.ImpactPoint, To) < FMath::Square(250.0));
}

FBCLawIncident& FBCLawWitnesses::IncidentAt(const FVector& Where)
{
	const double Time = Law.Now();
	for (const TSharedPtr<FBCLawIncident>& Incident : Incidents)
	{
		if (!Incident->bSighting && FVector::Dist2D(Incident->Location, Where) < 7000.0 && Time - Incident->Time < 40.0)
		{
			return *Incident;
		}
	}
	const TSharedPtr<FBCLawIncident> New = MakeShared<FBCLawIncident>();
	New->Id = NextId++;
	New->Location = Where;
	New->Time = Time;
	Incidents.Add(New);
	return *New;
}

void FBCLawWitnesses::Record(const FBCCrimeSpec& Crime, FBCOutlaw& Offender, AActor* Victim, const FVector& Where, float Severity, FName LocationId)
{
	if (Offender.bPlayer && Crime.Add < 0.75f && Crime.Floor <= 0.f && !Crime.bViolent && !Crime.bLoud && !Victim && Offender.Shown < 0.5f && Law.Now() - Offender.WarnedAt > 900.0)
	{
		// A small thing, and the first time: an officer who sees it says so, and that is all. The second time counts.
		TArray<AActor*> Bystanders;
		GatherPeople(Where, Crime.Radius, Bystanders);
		for (AActor* Person : Bystanders)
		{
			if (UBCLawSubsystem::IsLaw(Person) && Sees(Person, Offender.Pawn.Get(), Crime.Radius))
			{
				Offender.WarnedAt = Law.Now();
				UBCLawSubsystem::LetSpeak(Person, TEXT("Stop that! If you do it again, I'll arrest you."));
				Law.Say(FString(), TEXT("Next time he will arrest you"), Offender.Id);
				return;
			}
		}
	}
	FBCLawIncident& Incident = IncidentAt(Where);
	FBCOffence& Offence = Incident.Offenders.FindOrAdd(Offender.Id);
	int32& Again = Offence.Counts.FindOrAdd(Crime.Id);
	int32& Tally = Offender.Tally.FindOrAdd(Crime.Id);
	Offence.Heat += Crime.Add * Severity / (1.f + Again * 1.4f) / (1.f + Tally * 0.55f);
	Offence.Bounty += Crime.Bounty / (1.f + Again * 0.5f);
	Offence.Federal += Crime.Federal / (1.f + Again);
	++Again;
	++Tally;
	Offence.Cap = FMath::Max(Offence.Cap, Crime.Cap);
	Offence.Floor = FMath::Max(Offence.Floor, Crime.Floor);
	Offence.bViolent |= Crime.bViolent;
	if (Crime.Add >= Offence.WorstAdd)
	{
		Offence.WorstAdd = Crime.Add;
		Offence.Worst = Crime.Id;
	}
	Incident.Location = Where;
	Incident.Time = Law.Now();
	Incident.bJoint |= Crime.Id == TEXT("robbery") || Crime.Id == TEXT("bank_robbery") || Crime.Id == TEXT("train_robbery") || Crime.Id == TEXT("armory") || Crime.Id == TEXT("jailbreak");

	const APawn* Pawn = Offender.Pawn.Get();
	TMap<FName, FBCLawLook> Seen;
	Seen.Add(Offender.Id, UBCLawSubsystem::LookOf(Offender));
	const TMap<FName, FBCLawLook> Unseen;

	// Fog, rain and soil in the air shorten how far it is seen, wind and rain how far it is heard.
	const IBCEnvironmentInterface* Sky = IBCEnvironmentInterface::Get(Law.GetWorld());
	const FBCWeatherSample Air = Sky ? Sky->SampleWeather(Where) : FBCWeatherSample();
	const float SeenFrom = Crime.Radius * FMath::Clamp(Air.Visibility, 0.12f, 1.f);
	TArray<AActor*> People;
	GatherPeople(Where, Crime.Radius, People);
	AActor* Officer = nullptr;
	bool bLawSaw = Offender.Shown >= 1.f && Offender.bSeen;
	for (AActor* Person : People)
	{
		const bool bVictim = Person == Victim;
		if (bVictim && Crime.Id == TEXT("mugging") && BCTestMap::IsTownGame(Law.GetWorld()))
		{
			// Robbed in an empty street: no star. It takes somebody who saw it.
			continue;
		}
		const bool bSees = bVictim || Sees(Person, Pawn, SeenFrom);
		const IBCHearingInterface* Hearing = Crime.bLoud ? IBCHearingInterface::Get(Law.GetWorld()) : nullptr;
		const bool bHears = Crime.bLoud && FVector::Dist(Person->GetActorLocation(), Where) < Crime.Radius * 60.0 * Air.Hearing && (!Hearing || Hearing->CanHear(Person));
		if (UBCLawSubsystem::IsLaw(Person))
		{
			if (bSees)
			{
				bLawSaw = true;
				Officer = Officer ? Officer : Person;
			}
			continue;
		}
		if (bSees || bHears)
		{
			Incident.bAnyWitness |= bSees;
			// Loyalty and fear: friends of the outlaw look away, unless it was something terrible.
			float Reluctance = 0.18f + Law.Courts().LocalOpinion(Offender.Id, Where) * 0.35f;
			Reluctance = Crime.Floor >= 3.f || Crime.Id == TEXT("murder") ? 0.f : 1.f - (1.f - FMath::Clamp(Reluctance, 0.f, 0.8f)) * FMath::Min(1.f, Law.Mod(Offender, TEXT("witnessReports")));
			Recruit(Incident, Person, bSees ? Seen : Unseen, bVictim ? Reluctance * 0.5f : Reluctance);
		}
	}
	if (bLawSaw)
	{
		if (Officer)
		{
			UBCLawSubsystem::LetSpeak(Officer, TEXT("I saw that! Stop right there!"));
		}
		Law.ApplyReport(Incident, Seen, Officer, TEXT("seen by an officer"));
		return;
	}
	if (Crime.Alarm > 0.f && Incident.AlarmIn < 0.f)
	{
		const FBCLawPhone* Phone = !LocationId.IsNone() ? FindPhone(LocationId) : NearestPhone(Where, 70.f, nullptr);
		if (Phone)
		{
			Incident.AlarmIn = Crime.Alarm;
			Incident.AlarmPhone = Phone->Id;
		}
	}
}

void FBCLawWitnesses::RecordHelp(FBCOutlaw& Helper, FBCOutlaw& Helped, float Involvement, const FVector& Where)
{
	const APawn* Pawn = Helper.Pawn.Get();
	TMap<FName, FBCLawLook> Seen;
	Seen.Add(Helper.Id, UBCLawSubsystem::LookOf(Helper));
	TArray<AActor*> People;
	GatherPeople(Where, 60.f, People);
	FBCLawIncident* Incident = nullptr;
	for (AActor* Person : People)
	{
		if (!Sees(Person, Pawn, 60.f))
		{
			continue;
		}
		if (!Incident)
		{
			Incident = &IncidentAt(Where);
			FBCOffence& Offence = Incident->Offenders.FindOrAdd(Helper.Id);
			Offence.Helped = Helped.Id;
			Offence.Involvement = FMath::Max(Offence.Counts.IsEmpty() ? 0.f : Offence.Involvement, Involvement);
		}
		if (UBCLawSubsystem::IsLaw(Person))
		{
			Law.ApplyReport(*Incident, Seen, Person, TEXT("seen by an officer"));
			return;
		}
		Recruit(*Incident, Person, Seen, 0.35f + Law.Courts().LocalOpinion(Helped.Id, Where) * 0.35f);
	}
}

void FBCLawWitnesses::Recruit(FBCLawIncident& Incident, AActor* Person, const TMap<FName, FBCLawLook>& Seen, float Reluctance)
{
	for (FBCTeller& Teller : Incident.Tellers)
	{
		if (Teller.Actor.Get() == Person)
		{
			// Already going: they simply know more now.
			Teller.Seen.Append(Seen);
			return;
		}
	}
	for (const TSharedPtr<FBCLawIncident>& Other : Incidents)
	{
		for (const FBCTeller& Teller : Other->Tellers)
		{
			if (Teller.Actor.Get() == Person)
			{
				return;
			}
		}
	}
	int32 Named = 0;
	for (const FBCTeller& Teller : Incident.Tellers)
	{
		Named += Teller.Seen.IsEmpty() ? 0 : 1;
	}
	if (Incident.Tellers.Num() >= 6 || (!Seen.IsEmpty() && Named >= 4))
	{
		return;
	}
	const IBCLawWitnessInterface* Witness = BCLaw::Find<IBCLawWitnessInterface>(Person);
	const float Nerve = Witness ? FMath::Clamp(Witness->GetWitnessNerve(), 0.f, 1.f) : 0.5f;
	if (Reluctance > 0.f && FMath::FRand() < Reluctance + (0.5f - Nerve) * 0.5f)
	{
		Silenced.Add(Person, Law.Now() + 300.0);
		return;
	}
	FBCTeller& Teller = Incident.Tellers.AddDefaulted_GetRef();
	Teller.Id = NextId++;
	Teller.Actor = Person;
	Teller.Location = Person->GetActorLocation();
	Teller.Timer = FMath::FRandRange(1.2f, 2.6f);
	if (const IBCHearingInterface* Hearing = IBCHearingInterface::Get(Law.GetWorld()))
	{
		// Whoever cannot hear the operator waits until they can.
		Teller.Timer += 14.f * Hearing->GetDeafness(Person);
	}
	Teller.Seen = Seen;
	Notify(Teller, EBCWitnessEvent::Shocked);
}

void FBCLawWitnesses::Notify(const FBCTeller& Teller, EBCWitnessEvent Event) const
{
	if (IBCLawWitnessInterface* Witness = BCLaw::Find<IBCLawWitnessInterface>(Teller.Actor.Get()))
	{
		Witness->OnWitnessEvent(Event);
	}
}

void FBCLawWitnesses::SetOut(FBCTeller& Teller)
{
	const FBCLawPhone* Phone = NearestPhone(Teller.Location, 430.f, &Teller.Tried);
	Teller.bMoves = false;
	if (!Phone)
	{
		Teller.Phone = NAME_None;
		Teller.Stage = EBCWitnessEvent::RidingForHelp;
		Teller.Timer = FMath::FRandRange(48.f, 75.f);
		Notify(Teller, Teller.Stage);
		return;
	}
	Teller.Phone = Phone->Id;
	Teller.Stage = EBCWitnessEvent::RunningToPhone;
	const float Metres = static_cast<float>(FVector::Dist2D(Phone->Location, Teller.Location)) / 100.f;
	Teller.Timer = Metres / 4.1f + 2.5f;
	Teller.Slack = 8.f + Metres * 0.12f;
	if (IBCLawWitnessInterface* Witness = BCLaw::Find<IBCLawWitnessInterface>(Teller.Actor.Get()))
	{
		Teller.bMoves = Witness->RunToPhone(Phone->Location);
	}
	Notify(Teller, Teller.Stage);
	Law.Raise(TEXT("BC.Event.Law.Witness"), nullptr, Teller.Actor.Get(), Teller.Location, Phone->Id);
}

bool FBCLawWitnesses::TickTeller(FBCLawIncident& Incident, FBCTeller& Teller, float DeltaTime)
{
	AActor* Person = Teller.Actor.Get();
	if (Person)
	{
		Teller.Location = Person->GetActorLocation();
		const IBCLawWitnessInterface* Witness = BCLaw::Find<IBCLawWitnessInterface>(Person);
		if (Witness && !Witness->CanWitness())
		{
			Teller.Scared += DeltaTime;
			if (Teller.Scared > 1.6f)
			{
				Silenced.Add(Person, Law.Now() + 600.0);
				++Law.Stats.Silenced;
				Notify(Teller, EBCWitnessEvent::Silenced);
				Law.Raise(TEXT("BC.Event.Law.Silenced"), nullptr, Person, Teller.Location);
				return false;
			}
			return true;
		}
		Teller.Scared = 0.f;
	}
	else if (Teller.Stage == EBCWitnessEvent::RunningToPhone)
	{
		// Out of sight of everyone: assume they get there.
		Teller.bMoves = false;
		Teller.Timer = FMath::Min(Teller.Timer, 14.f);
	}

	Teller.Timer -= DeltaTime;
	bool bTells = false;
	FString Via = TEXT("by telephone");
	switch (Teller.Stage)
	{
	case EBCWitnessEvent::Shocked:
		if (Teller.Timer <= 0.f)
		{
			SetOut(Teller);
		}
		return true;
	case EBCWitnessEvent::RunningToPhone:
	{
		const FBCLawPhone* Phone = FindPhone(Teller.Phone);
		const bool bThere = Phone && Teller.bMoves && FVector::Dist2D(Teller.Location, Phone->Location) < 500.0;
		if (bThere || Teller.Timer <= (Teller.bMoves ? -Teller.Slack : 0.f))
		{
			Teller.Stage = EBCWitnessEvent::Dialling;
			Teller.Timer = 5.f;
			Notify(Teller, Teller.Stage);
		}
		return true;
	}
	case EBCWitnessEvent::Dialling:
		if (Teller.Timer > 0.f)
		{
			return true;
		}
		if (!IsWorking(Teller.Phone))
		{
			const FBCLawPhone* Phone = FindPhone(Teller.Phone);
			Teller.Tried.Add(Teller.Phone);
			Notify(Teller, EBCWitnessEvent::LineDead);
			if (!Phone || !IsTrunkUp(Phone->Town) || Teller.Tried.Num() > 1)
			{
				Teller.Phone = NAME_None;
				Teller.Stage = EBCWitnessEvent::RidingForHelp;
				Teller.Timer = FMath::FRandRange(50.f, 80.f);
				Notify(Teller, Teller.Stage);
			}
			else
			{
				SetOut(Teller);
			}
			return true;
		}
		bTells = true;
		break;
	case EBCWitnessEvent::RidingForHelp:
		if (Teller.Timer > 0.f)
		{
			return true;
		}
		Via = TEXT("by a rider");
		bTells = true;
		break;
	default:
		return false;
	}
	if (bTells)
	{
		Notify(Teller, EBCWitnessEvent::Reported);
		const TMap<FName, FBCLawLook> Seen = Teller.Seen;
		const IBCAIPerson* Somebody = Cast<IBCAIPerson>(Person);
		Incident.Caller = Somebody && !Somebody->GetPersonName().IsEmpty() ? Somebody->GetPersonName() : FString(TEXT("a caller"));
		if (Incident.bSighting)
		{
			for (const TPair<FName, FBCLawLook>& Pair : Seen)
			{
				FBCOutlaw* Outlaw = Law.FindOutlaw(Pair.Key);
				if (Outlaw && Outlaw->Shown >= 1.f && !Outlaw->bSeen)
				{
					Law.Say(TEXT("Dispatcher"), FString::Printf(TEXT("Somebody called to say that they're near %s."), *Law.PlaceName(Incident.Location)), Outlaw->Id);
					Law.MoveSearch(*Outlaw, Incident.Location, 60.f);
				}
			}
		}
		else if (!Seen.IsEmpty())
		{
			Law.ApplyReport(Incident, Seen, nullptr, Via);
		}
		else if (!Incident.bToldUnknown)
		{
			Incident.bToldUnknown = true;
			Law.Say(TEXT("Operator"), FString::Printf(TEXT("There's been a crime near %s. Nobody saw who did it."), *Law.PlaceName(Incident.Location)));
			Law.Director().Investigate(Incident.Location, 5.f);
		}
	}
	return false;
}

void FBCLawWitnesses::Tick(float DeltaTime)
{
	// Reports may open new incidents; walk a copy.
	const TArray<TSharedPtr<FBCLawIncident>> Current = Incidents;
	const bool bPaused = Law.IsSuppressed();
	for (const TSharedPtr<FBCLawIncident>& Pointer : Current)
	{
		if (bPaused)
		{
			break;
		}
		FBCLawIncident& Incident = *Pointer;
		if (Incident.AlarmIn > 0.f)
		{
			Incident.AlarmIn -= DeltaTime;
			if (Incident.AlarmIn <= 0.f)
			{
				Incident.AlarmIn = 0.f;
				if (IsWorking(Incident.AlarmPhone))
				{
					Law.Raise(TEXT("BC.Event.Law.Alarm"), nullptr, nullptr, Incident.Location, Incident.AlarmPhone);
					if (UBCLawStateComponent* State = Law.State())
					{
						State->RingAlarm(Incident.AlarmPhone, Incident.Location, 45.f);
					}
					{
						// A wire tells where, not who.
						Incident.bToldUnknown = true;
						Law.Say(TEXT("Dispatcher"), FString::Printf(TEXT("The alarm is ringing near %s."), *Law.PlaceName(Incident.Location)));
						Law.Director().Investigate(Incident.Location, 3.f);
					}
				}
				else
				{
					Law.Say(FString(), TEXT("The alarm is dead. Nobody is coming"));
				}
			}
		}
		for (int32 Index = Incident.Tellers.Num() - 1; Index >= 0; --Index)
		{
			if (!TickTeller(Incident, Incident.Tellers[Index], DeltaTime))
			{
				Incident.Tellers.RemoveAt(Index);
			}
		}
		if (!Incident.bSighting)
		{
			// Nobody repeats what the law has heard already.
			Incident.Tellers.RemoveAll([&Incident](const FBCTeller& Teller)
			{
				if (Teller.Seen.IsEmpty())
				{
					return Incident.bToldUnknown;
				}
				for (const TPair<FName, FBCLawLook>& Pair : Teller.Seen)
				{
					const FBCOffence* Offence = Incident.Offenders.Find(Pair.Key);
					if (Offence && (Offence->Heat > 0.f || !Offence->Helped.IsNone()))
					{
						return false;
					}
				}
				return true;
			});
		}
	}
	Incidents.RemoveAll([this](const TSharedPtr<FBCLawIncident>& Incident)
	{
		const double Age = Law.Now() - Incident->Time;
		if (!Incident->Tellers.IsEmpty() || Incident->AlarmIn > 0.f || Age < 6.0 || (!Incident->bSighting && Age < 40.0))
		{
			return false;
		}
		for (const TPair<FName, FBCOffence>& Pair : Incident->Offenders)
		{
			if (Pair.Value.Heat > 0.f)
			{
				++Law.Stats.CleanJobs;
				break;
			}
		}
		return true;
	});

	if ((SlowIn -= DeltaTime) <= 0.f)
	{
		SlowIn = 0.4f;
		if (Boxes.IsEmpty())
		{
			SpawnBoxes();
		}
		RefreshCuts();
		const double Time = Law.Now();
		for (auto It = Silenced.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid() || It.Value() < Time)
			{
				It.RemoveCurrent();
			}
		}
		Publish();
	}
}

void FBCLawWitnesses::Publish()
{
	TArray<FBCLawCall> Calls;
	for (const TSharedPtr<FBCLawIncident>& Incident : Incidents)
	{
		for (const FBCTeller& Teller : Incident->Tellers)
		{
			if (Teller.Stage != EBCWitnessEvent::Shocked && Calls.Num() < 10)
			{
				FBCLawCall& Call = Calls.AddDefaulted_GetRef();
				Call.Id = Teller.Id;
				Call.Witness = Teller.Actor.Get();
				Call.Location = Teller.Location;
				Call.Phone = Teller.Phone;
				Call.Stage = Teller.Stage;
				for (const TPair<FName, FBCOffence>& Pair : Incident->Offenders)
				{
					const FBCOutlaw* Outlaw = Law.FindOutlaw(Pair.Key);
					Call.bPlayers |= Outlaw && Outlaw->bPlayer;
				}
			}
		}
	}
	if (UBCLawStateComponent* State = Law.State())
	{
		State->SetCalls(Calls);
	}
}

void FBCLawWitnesses::HurryAlarm(const FVector& Where)
{
	FBCLawIncident& Incident = IncidentAt(Where);
	if (Incident.AlarmIn > 1.f)
	{
		Incident.AlarmIn = 1.f;
	}
}

void FBCLawWitnesses::Forget(FName OutlawId)
{
	for (const TSharedPtr<FBCLawIncident>& Incident : Incidents)
	{
		if (Incident->bSighting)
		{
			Incident->Tellers.RemoveAll([OutlawId](const FBCTeller& Teller) { return Teller.Seen.Contains(OutlawId); });
		}
	}
}

void FBCLawWitnesses::Settle(FName OutlawId)
{
	for (const TSharedPtr<FBCLawIncident>& Incident : Incidents)
	{
		Incident->Offenders.Remove(OutlawId);
		for (int32 Index = Incident->Tellers.Num() - 1; Index >= 0; --Index)
		{
			FBCTeller& Teller = Incident->Tellers[Index];
			if (Teller.Seen.Remove(OutlawId) > 0 && Teller.Seen.IsEmpty())
			{
				Notify(Teller, EBCWitnessEvent::Reported);
				Incident->Tellers.RemoveAt(Index);
			}
		}
	}
}

void FBCLawWitnesses::Sighting(FBCOutlaw& Outlaw)
{
	const APawn* Pawn = Outlaw.Pawn.Get();
	if (!Pawn || Law.Match(Outlaw) < 0.5f || (BCTestMap::IsTownGame(Law.GetWorld()) && Law.Now() - FMath::Max(Outlaw.SeenTime, Outlaw.PursuitStart) > 40.0))
	{
		// In a small town somebody always sees them: after a while the calls stop, or nobody would ever get away.
		return;
	}
	const FVector Where = Pawn->GetActorLocation();
	const IBCWordInterface* Word = IBCWordInterface::Get(Law.GetWorld());
	if (Word && !Word->TownKnows(Word->TownAt(Where), Outlaw.Id) && Law.Now() - FMath::Max(Outlaw.SeenTime, Outlaw.PursuitStart) > 20.0)
	{
		// Nobody here has heard of them, and the chase went by some other street.
		return;
	}
	const float Friendly = Law.Courts().LocalOpinion(Outlaw.Id, Where) * 0.5f + 0.5f;
	if (FMath::FRand() < 0.35f + Friendly * 0.5f)
	{
		return;
	}
	TArray<AActor*> People;
	GatherPeople(Where, 34.f, People);
	for (AActor* Person : People)
	{
		if (UBCLawSubsystem::IsLaw(Person) || !Sees(Person, Pawn, 34.f))
		{
			continue;
		}
		const TSharedPtr<FBCLawIncident> Incident = MakeShared<FBCLawIncident>();
		Incident->Id = NextId++;
		Incident->Location = Where;
		Incident->Time = Law.Now();
		Incident->bSighting = true;
		Incidents.Add(Incident);
		TMap<FName, FBCLawLook> Seen;
		Seen.Add(Outlaw.Id, UBCLawSubsystem::LookOf(Outlaw));
		Recruit(*Incident, Person, Seen, 0.f);
		return;
	}
}

bool FBCLawWitnesses::Silence(AActor* Witness)
{
	if (!IsValid(Witness))
	{
		return false;
	}
	Silenced.Add(Witness, Law.Now() + 900.0);
	bool bStopped = false;
	for (const TSharedPtr<FBCLawIncident>& Incident : Incidents)
	{
		for (int32 Index = Incident->Tellers.Num() - 1; Index >= 0; --Index)
		{
			if (Incident->Tellers[Index].Actor.Get() == Witness)
			{
				Notify(Incident->Tellers[Index], EBCWitnessEvent::Silenced);
				Incident->Tellers.RemoveAt(Index);
				bStopped = true;
			}
		}
	}
	if (bStopped)
	{
		++Law.Stats.Silenced;
		Law.Raise(TEXT("BC.Event.Law.Silenced"), nullptr, Witness, Witness->GetActorLocation());
	}
	return bStopped;
}

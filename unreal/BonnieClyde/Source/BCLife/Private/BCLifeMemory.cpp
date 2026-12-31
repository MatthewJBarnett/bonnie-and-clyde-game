// What happens, who saw it, what they feel about it, whom they tell, and what they do about it.

#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCLegend.h"
#include "BCLegendStateComponent.h"
#include "BCLifeData.h"
#include "BCLifeSettings.h"
#include "BCLifeStateComponent.h"
#include "BCLifeSubsystem.h"
#include "BCRecordComponent.h"
#include "BCWord.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCMindInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCRippleInterface.h"

namespace
{
	/** The last word of a tag: BC.Event.Combat.Shot gives Shot. */
	FString LeafOf(const FGameplayTag& Tag)
	{
		FString Before, Leaf;
		return Tag.ToString().Split(TEXT("."), &Before, &Leaf, ESearchCase::CaseSensitive, ESearchDir::FromEnd) ? Leaf : FString();
	}

	/** How much ordinary people think of it: -1 to 1. */
	float SympathyOf(EBCDeed Deed)
	{
		switch (Deed)
		{
		case EBCDeed::Robbery: return -0.35f;
		case EBCDeed::BankRobbery: return 0.05f;
		case EBCDeed::Mugging: return -0.4f;
		case EBCDeed::Assault: return -0.35f;
		case EBCDeed::Murder: return -1.f;
		case EBCDeed::OfficerKilled: return -0.8f;
		case EBCDeed::Arson: return -0.6f;
		case EBCDeed::Explosion: return -0.25f;
		case EBCDeed::RunOver: return -0.6f;
		case EBCDeed::HostageTaken: return -0.4f;
		case EBCDeed::HostageFreed: return 0.3f;
		case EBCDeed::Kindness: return 0.5f;
		case EBCDeed::Favour: return 0.4f;
		case EBCDeed::Threat: return -0.3f;
		case EBCDeed::Escape: return 0.12f;
		default: return 0.f;
		}
	}

	int32 NewsValue(EBCDeed Deed)
	{
		switch (Deed)
		{
		case EBCDeed::OfficerKilled: return 85;
		case EBCDeed::BankRobbery: return 75;
		case EBCDeed::Murder: return 65;
		case EBCDeed::Betrayal: return 45;
		case EBCDeed::Arrest: return 60;
		case EBCDeed::Arson: return 50;
		case EBCDeed::Robbery: return 40;
		case EBCDeed::HostageTaken: return 45;
		case EBCDeed::Escape: return 40;
		case EBCDeed::Explosion: return 35;
		case EBCDeed::RunOver: return 30;
		case EBCDeed::Mission: return 70;
		case EBCDeed::Kindness: return 25;
		case EBCDeed::HostageFreed: return 25;
		case EBCDeed::Mugging: return 15;
		case EBCDeed::Assault: return 15;
		default: return 5;
		}
	}
}

// ---------------------------------------------------------------- feelings

float UBCLifeSubsystem::OpinionOf(const FBCResidentState& Resident, FName CastId) const
{
	const FBCResidentData& Person = *Resident.Data;
	const bool bSuccessor = Resident.Generation > 0;
	float Sum = (bSuccessor ? 0.f : Person.BaseOpinion) + Resident.Opinion.FindRef(CastId);
	if (!bSuccessor && Person.Family.Contains(CastId))
	{
		Sum += 40.f;
	}
	if (Person.IsLawman())
	{
		Sum -= 12.f;
	}
	// The poor have less against people who rob banks than those who own them.
	Sum += (Person.Traits.Need - 0.35f) * 8.f - (Person.Traits.Lawful - 0.4f) * 12.f - (Person.bRich ? 8.f : 0.f);
	// What they say about somebody counts until one has met them, and half as much afterwards.
	Sum += Legend().Prejudice(Word().TownAt(Resident.Position), CastId) * (Resident.Met.Contains(CastId) ? 0.5f : 1.f);
	return FMath::Clamp(Sum, -100.f, 100.f);
}

bool UBCLifeSubsystem::HasHeard(const FBCResidentState& Resident, FName CastId) const
{
	return Word().TownKnows(Word().TownAt(Resident.Position), CastId) || Resident.Known.ContainsByPredicate([&](const FBCKnownFact& Known)
	{
		const FBCLifeFact* Fact = Known.bNames ? Facts.Find(Known.Fact) : nullptr;
		return Fact && Fact->Doers.Contains(CastId);
	});
}

float UBCLifeSubsystem::HideNeeds(FName CastId) const
{
	return UBCLifeSettings::Get().HideAt - Legend().HideBonus(CastId);
}

void UBCLifeSubsystem::Shift(FBCResidentState& Resident, FName CastId, float Delta)
{
	if (CastId.IsNone() || !Resident.IsAlive() || FMath::IsNearlyZero(Delta))
	{
		return;
	}
	float& Value = Resident.Opinion.FindOrAdd(CastId);
	const float Before = OpinionOf(Resident, CastId);
	// The last steps to devotion or hatred are the longest.
	const float Room = Delta > 0.f ? FMath::Clamp((110.f - Before) / 80.f, 0.15f, 1.f) : FMath::Clamp((110.f + Before) / 80.f, 0.15f, 1.f);
	// Family forgives.
	const float Family = Delta < 0.f && Resident.Data->Family.Contains(CastId) ? 0.35f : 1.f;
	Value = FMath::Clamp(Value + Delta * Room * Family, -150.f, 150.f);
}

float UBCLifeSubsystem::FeelAbout(const FBCResidentState& Resident, const FBCLifeFact& Fact) const
{
	const FBCResidentData& Person = *Resident.Data;
	const FBCTraits& Traits = Person.Traits;
	const FBCResidentLife& Life = LifeOf(Resident);
	const EBCDeed Deed = Fact.Public.Deed;
	const bool bToMe = Fact.Public.Victim == Person.Id;
	const bool bMyPlace = !Fact.Public.Place.IsNone() && (Fact.Public.Place == Life.Work.GetId() || Fact.Public.Place == Life.Home.GetId());
	const float ForVictim = bToMe ? 100.f : Fact.Public.Victim.IsNone() ? 0.f : Person.Feels(Fact.Public.Victim);

	float Feel = SympathyOf(Deed) * 20.f;
	if (Feel < 0.f)
	{
		Feel *= 0.6f + 0.8f * Traits.Lawful + 0.3f * Traits.Kind;
	}
	else
	{
		Feel *= 0.5f + Traits.Kind;
	}
	switch (Deed)
	{
	case EBCDeed::BankRobbery:
		// Whose bank was it? The banker's, or the farmers' whose savings lay in it.
		Feel += (Traits.Need - 0.35f) * 14.f + Traits.Bitter * 6.f - Traits.Lawful * 12.f - (Person.bRich ? 15.f : 0.f);
		break;
	case EBCDeed::OfficerKilled:
		Feel -= Person.IsLawman() ? 45.f : 0.f;
		break;
	case EBCDeed::Escape:
		Feel += Person.IsLawman() ? -8.f : 0.f;
		break;
	default:
		break;
	}
	if (bMyPlace && (Deed == EBCDeed::Robbery || Deed == EBCDeed::BankRobbery || Deed == EBCDeed::Arson || Deed == EBCDeed::Explosion))
	{
		Feel -= Deed == EBCDeed::Arson ? 60.f : 24.f;
	}
	// What is done to a friend is done to me; what is done to an enemy is at least interesting.
	const float Harm = SympathyOf(Deed);
	Feel += ForVictim / 100.f * Harm * (bToMe ? 45.f : 55.f);
	return FMath::Clamp(Feel * FMath::Clamp(Fact.Weight, 0.2f, 2.f), -95.f, 45.f);
}

// ---------------------------------------------------------------- facts

FName UBCLifeSubsystem::NearestPlace(const FVector& Position, float Radius) const
{
	if (const UBCInteractionServiceBase* Buildings = UBCInteractionServiceBase::Get(this))
	{
		const FBCPlace* Building = Buildings->FindPlaceAt(Position, 300.f);
		if (Building && !Building->LocationId.IsNone())
		{
			return Building->LocationId;
		}
	}
	const UBCDataSubsystem* Files = UBCDataSubsystem::Get(this);
	FName Best;
	double BestDistance = FMath::Square(static_cast<double>(Radius));
	FName Town;
	if (Files)
	{
		for (const TPair<FName, FBCLocation>& Pair : Files->GetLocations())
		{
			const double Distance = FVector::DistSquared2D(Pair.Value.Position, Position);
			if (Pair.Value.Radius > 0.f)
			{
				Town = Distance < FMath::Square(static_cast<double>(Pair.Value.Radius) * 1.15) ? Pair.Key : Town;
			}
			else if (Distance < BestDistance)
			{
				BestDistance = Distance;
				Best = Pair.Key;
			}
		}
	}
	return Best.IsNone() ? Town : Best;
}

int32 UBCLifeSubsystem::AddFact(EBCDeed Deed, const TArray<FName>& Doers, bool bRecognised, FName Place, FName Victim, const FVector& Position, int32 Amount, float Weight, bool bPublic)
{
	const float Time = Now();
	for (TPair<int32, FBCLifeFact>& Pair : Facts)
	{
		FBCLifeFact& Old = Pair.Value;
		// One robbery is one story, however many drawers were emptied.
		if (Old.Public.Deed == Deed && Old.Public.Place == Place && Old.Public.Victim == Victim && Time - Old.Public.Hours < 1.5f && Deed != EBCDeed::Mission && Deed != EBCDeed::Story && Deed != EBCDeed::Informer
			&& FVector::DistSquared(Old.Position, Position) < FMath::Square(9000.0))
		{
			Old.Public.Amount += Amount;
			Old.Weight = FMath::Min(3.f, FMath::Max(Old.Weight, Weight) + 0.1f);
			Old.bPublic |= bPublic;
			for (const FName Doer : Doers)
			{
				Old.Doers.AddUnique(Doer);
			}
			Old.Public.Doers = static_cast<uint8>(FMath::Clamp(Old.Doers.Num(), 1, 6));
			Old.Public.Importance = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(NewsValue(Deed) * (0.6f + 0.4f * Old.Weight)), 1, 100));
			WriteDown(Old);
			Witness(Old, bRecognised);
			return Old.Public.Id;
		}
	}
	FBCLifeFact Fact;
	// One number for the fact and for the deed in the record, whoever wrote there last.
	NextFact = FMath::Max(NextFact, Record()->GetNextId());
	Fact.Public.Id = NextFact++;
	Fact.Public.Deed = Deed;
	Fact.Public.Doers = static_cast<uint8>(FMath::Clamp(Doers.Num(), 1, 6));
	Fact.Public.Place = Place;
	Fact.Public.Town = BCLife::PaperTownAt(this, Position);
	Fact.Public.Victim = Victim;
	Fact.Public.Hours = Time;
	// Somebody has to telephone the station first.
	Fact.Public.AirHours = Time + 0.75f;
	Fact.Public.Amount = Amount;
	Fact.Public.Importance = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(NewsValue(Deed) * (0.6f + 0.4f * Weight)), 1, 100));
	Fact.Doers = Doers;
	Fact.Position = Position;
	Fact.Weight = Weight;
	Fact.bPublic = bPublic;
	// Long enough for the weeklies.
	Fact.NewsUntil = Time + 192.f;
	Fact.Public.bDust = WeatherAt(Position).Dust > 0.5f;
	const int32 Id = Fact.Public.Id;
	FBCLifeFact& Added = Facts.Add(Id, Fact);
	WriteDown(Added);
	Witness(Added, bRecognised);
	return Id;
}

void UBCLifeSubsystem::WriteDown(FBCLifeFact& Fact)
{
	const EBCDeed Deed = Fact.Public.Deed;
	if (Deed == EBCDeed::Story || Deed == EBCDeed::Informer || Deed == EBCDeed::Betrayal)
	{
		return;
	}
	const bool bKilled = Deed == EBCDeed::Murder || Deed == EBCDeed::OfficerKilled;
	FBCDeedRecord Made;
	Made.Id = Fact.Public.Id;
	Made.Deed = Deed;
	Made.Detail = Fact.Public.Detail;
	Made.Doers = Fact.Doers;
	Made.Victim = Fact.Public.Victim;
	Made.Cents = bKilled || Deed == EBCDeed::RunOver ? 0 : Fact.Public.Amount;
	Made.Place = Fact.Public.Place;
	Made.Position = Fact.Position;
	Made.Hours = Fact.Public.Hours;
	Made.Mission = Fact.Public.Mission;
	const FName Town = Word().TownAt(Fact.Position);
	const UBCDataSubsystem* Files = UBCDataSubsystem::Get(this);
	const FBCLocation* Middle = Files ? Files->FindLocation(Town) : nullptr;
	Made.Town = Middle && FVector::DistSquared2D(Middle->Position, Fact.Position) < FMath::Square(static_cast<double>(Middle->Radius) * 1.15) ? Town : NAME_None;
	if (bKilled)
	{
		// Nobody dies without a name.
		const FBCDeedRecord* Old = Record()->FindDeed(Made.Id);
		Made.Dead = Old ? Old->Dead : TArray<FString>();
		const FBCResidentData* Somebody = Data().Find(Fact.Public.Victim);
		const TArray<FBCLegendBook::FDead>& Names = LegendState()->GetBook().GetDead();
		const auto IsTaken = [this, &Made](const FString& Candidate)
		{
			return Made.Dead.Contains(Candidate) || Record()->GetDeeds().ContainsByPredicate([&Candidate](const FBCDeedRecord& Other) { return Other.Dead.Contains(Candidate); });
		};
		IBCRippleInterface* Ripples = IBCRippleInterface::Get(this);
		while (Made.Dead.Num() < FMath::Max(1, Fact.Public.Amount))
		{
			const FBCResidentState* Who = Somebody ? Find(Fact.Public.Victim) : nullptr;
			FString Name = Made.Dead.IsEmpty() && Who ? NameOf(*Who) : FString();
			if (Name.IsEmpty() && !FallenName.IsEmpty())
			{
				// People knew them already.
				Name = FallenName;
				FallenName.Reset();
			}
			// A stranger may have a family here, who then grieve, and come: one name in the record, in the papers and at the graveside. Officers are somebody else's.
			FString Family;
			FString Work;
			if (Name.IsEmpty() && Deed == EBCDeed::Murder && Ripples && Ripples->NameVictim(Fact.Position, Family, Work) && !IsTaken(Family))
			{
				Name = Family;
			}
			for (int32 Try = 0; Name.IsEmpty() && Try < Names.Num(); ++Try)
			{
				const FBCLegendBook::FDead& One = Names[(BCLife::Hash(static_cast<uint32>(Made.Id), 1934) + static_cast<uint32>(Made.Dead.Num() + Try)) % static_cast<uint32>(Names.Num())];
				Name = (One.bFamily || IsTaken(One.Name)) && Try < Names.Num() - 1 ? FString() : One.Name;
			}
			Made.Dead.Add(Name.IsEmpty() ? FString(TEXT("a man whose papers were gone")) : Name);
		}
		Fact.Public.DeadName = Made.Dead[0];
	}
	Record()->Put(Made);
	if (!Fact.bPublic || Fact.Doers.IsEmpty())
	{
		return;
	}
	// Somebody comes by, sooner or later. A till that was emptied at night is found when the shop opens.
	const float Hour = FMath::Fmod(Made.Hours, 24.f);
	const float Morning = Made.Hours + (Hour < 8.f ? 8.f - Hour : 32.f - Hour);
	const bool bNight = Hour < 6.f || Hour >= 19.f;
	const float At = bNight ? Morning : Made.Hours + (bKilled ? 3.f : 2.f);
	const TCHAR* Crime = nullptr;
	float Stars = 1.f;
	switch (Deed)
	{
	case EBCDeed::BankRobbery: Crime = TEXT("bank_robbery"); Stars = 2.5f; break;
	case EBCDeed::Robbery: Crime = TEXT("robbery"); Stars = 1.5f; break;
	case EBCDeed::Murder: Crime = TEXT("murder"); Stars = 3.f; break;
	case EBCDeed::OfficerKilled: Crime = TEXT("murder_cop"); Stars = 4.f; break;
	case EBCDeed::Arson: Crime = TEXT("arson"); Stars = 2.f; break;
	case EBCDeed::Explosion: Crime = TEXT("explosion"); Stars = 1.5f; break;
	default: return;
	}
	Word().Discover(Made.Id, Crime, Made.Place, Made.Position, At, Stars, SympathyOf(Deed), FMath::Clamp(Fact.Public.Importance / 50.f, 0.2f, 2.f));
}

void UBCLifeSubsystem::TellStory(FName Kind, FName About, const FVector& Position, int32 Cents, int32 Importance)
{
	// The papers write about the same thing once in two days.
	const FName Key(*FString::Printf(TEXT("%s_%s"), *Kind.ToString(), *About.ToString()));
	const float* Last = LastStory.Find(Key);
	if (Last && Now() - *Last < 48.f && Now() >= *Last)
	{
		return;
	}
	LastStory.Add(Key, Now());
	TArray<FName> Names;
	if (!About.IsNone())
	{
		Names.Add(About);
	}
	const int32 Id = AddFact(EBCDeed::Story, Names, true, NearestPlace(Position, 6000.f), NAME_None, Position, Cents, 1.f, true);
	FBCPublicFact& Fact = Facts[Id].Public;
	// The kind of story in news.json.
	Fact.Detail = Kind;
	Fact.Names = Names;
	Fact.Importance = static_cast<uint8>(FMath::Clamp(Importance, 1, 100));
}

void UBCLifeSubsystem::Witness(FBCLifeFact& Fact, bool bRecognised)
{
	if (Fact.Public.Deed == EBCDeed::Story || Fact.Public.Deed == EBCDeed::Mission || Fact.Public.Deed == EBCDeed::Informer)
	{
		return;
	}
	IBCAIService* Minds = AI();
	const FBCLifePlayer* Doer = Fact.Doers.Num() > 0 ? FindPlayerByCast(Fact.Doers[0]) : nullptr;
	const FBCResidentState* Caller = nullptr;
	bool bCallerKnows = false;
	for (const TSharedPtr<FBCResidentState>& Entry : People)
	{
		FBCResidentState& Resident = *Entry;
		if (!Resident.IsAlive())
		{
			continue;
		}
		const double Distance = FVector::Dist(Resident.Position, Fact.Position);
		const bool bVictim = Fact.Public.Victim == Resident.Data->Id;
		bool bSaw = bVictim;
		if (!bSaw && Resident.Body.IsValid())
		{
			bSaw = Distance < 4500.0 && Minds && Doer && Minds->CanSee(Resident.Body.Get(), Doer->Pawn, 4500.f);
		}
		else if (!bSaw)
		{
			// Without a body: awake, and in the same place.
			bSaw = Resident.Motion == EBCMotion::There && Resident.Do != TEXT("sleep") && (Distance < 1500.0 || (!Fact.Public.Place.IsNone() && Resident.At == Fact.Public.Place && Distance < 6000.0));
		}
		if (bSaw)
		{
			// A mask hides a stranger; a friend knows the walk.
			const bool bKnows = bRecognised || (Fact.Doers.Num() > 0 && Distance < 1200.0 && OpinionOf(Resident, Fact.Doers[0]) > 45.f);
			Learn(Resident, Fact.Public.Id, NAME_None, 0, bKnows);
			// People who are really there run to a telephone themselves: that is the law's business. This is for those who are only numbers.
			if (!Caller && !Resident.Body.IsValid() && !Fact.Doers.IsEmpty() && Resident.Data->Traits.Lawful > 0.35f && OpinionOf(Resident, Fact.Doers[0]) < 25.f)
			{
				Caller = &Resident;
				bCallerKnows = bKnows && HasHeard(Resident, Fact.Doers[0]);
			}
		}
	}
	const bool bKind = Fact.Public.Deed == EBCDeed::Kindness || Fact.Public.Deed == EBCDeed::Favour || Fact.Public.Deed == EBCDeed::HostageFreed;
	const bool bGrave = Fact.bPublic && Fact.Public.Importance >= 25 && SympathyOf(Fact.Public.Deed) < 0.1f && Fact.Public.Deed != EBCDeed::Escape && Fact.Public.Deed != EBCDeed::Arrest;
	const IBCLawInterface* TheLaw = Law();
	if (Caller && !bKind && bGrave && !Word().HasDeed(Word().OfficeAt(Fact.Position), Fact.Public.Id) && (!TheLaw || TheLaw->IsPhoneWorking(Caller->At)))
	{
		FBCWordNote Note;
		Note.Deed = Fact.Public.Id;
		Note.Crime = Fact.Public.Deed == EBCDeed::BankRobbery ? FName(TEXT("bank_robbery")) : Fact.Public.Deed == EBCDeed::Murder ? FName(TEXT("murder")) : Fact.Public.Deed == EBCDeed::OfficerKilled ? FName(TEXT("murder_cop")) : Fact.Public.Deed == EBCDeed::Arson ? FName(TEXT("arson")) : FName(TEXT("robbery"));
		Note.Truth = Fact.Doers;
		Note.Names = bCallerKnows ? Fact.Doers : TArray<FName>();
		Note.bFace = bRecognised;
		Note.Place = Fact.Public.Place;
		Note.Position = Fact.Position;
		Note.Hours = Fact.Public.Hours;
		Note.Who = NameOf(*Caller);
		Note.Stars = Fact.Public.Deed == EBCDeed::OfficerKilled ? 4.f : Fact.Public.Deed == EBCDeed::Murder ? 3.f : Fact.Public.Deed == EBCDeed::BankRobbery ? 2.5f : 1.5f;
		Note.Sympathy = SympathyOf(Fact.Public.Deed);
		Note.Weight = FMath::Clamp(Fact.Public.Importance / 50.f, 0.2f, 2.f);
		Word().Learn(Note, Word().OfficeAt(Fact.Position), EBCWordChannel::Call);
	}
}

void UBCLifeSubsystem::Learn(FBCResidentState& Resident, int32 FactId, FName From, uint8 Hops, bool bNames)
{
	const FBCLifeFact* Fact = Facts.Find(FactId);
	if (!Fact || !Resident.IsAlive())
	{
		return;
	}
	FBCKnownFact* Known = Resident.Known.FindByPredicate([FactId](const FBCKnownFact& Item) { return Item.Fact == FactId; });
	const bool bNewNames = bNames && (!Known || !Known->bNames);
	if (!Known)
	{
		if (Resident.Known.Num() >= 20)
		{
			// The smallest and oldest thing goes.
			int32 Least = 0;
			float LeastValue = MAX_flt;
			for (int32 Index = 0; Index < Resident.Known.Num(); ++Index)
			{
				const FBCLifeFact* Old = Facts.Find(Resident.Known[Index].Fact);
				const float Value = Old ? Old->Public.Importance - 0.2f * (Now() - Old->Public.Hours) : -1000.f;
				if (Value < LeastValue)
				{
					LeastValue = Value;
					Least = Index;
				}
			}
			Resident.Known.RemoveAt(Least);
		}
		Known = &Resident.Known.AddDefaulted_GetRef();
		Known->Fact = FactId;
		Known->From = From;
		Known->Hours = Now();
		Known->Hops = Hops;
	}
	Known->bNames |= bNames;
	if (bNewNames)
	{
		const float Feel = FeelAbout(Resident, *Fact) / (1.f + 0.35f * Hops);
		for (const FName Doer : Fact->Doers)
		{
			Shift(Resident, Doer, Feel);
		}
	}
}

void UBCLifeSubsystem::Report(const FBCDeedReport& In)
{
	FName Doer = In.Doer ? CastOf(In.Doer) : In.CastId;
	FVector Position = In.Position;
	if (Position.IsZero())
	{
		Position = In.Person ? In.Person->GetActorLocation() : In.Doer ? In.Doer->GetActorLocation() : DoorOf(In.Place);
	}
	FName Victim = In.Resident;
	if (Victim.IsNone())
	{
		const FBCResidentState* Resident = FindByBody(In.Person);
		Victim = Resident ? Resident->Data->Id : NAME_None;
	}
	const FBCLifePlayer* Player = FindPlayerByCast(Doer);
	const FName Place = In.Place.IsNone() ? NearestPlace(Position, 6000.f) : In.Place;
	const bool bKind = In.Deed == EBCDeed::Kindness || In.Deed == EBCDeed::Favour || In.Deed == EBCDeed::HostageFreed;
	TArray<FName> Doers;
	if (!Doer.IsNone())
	{
		Doers.Add(Doer);
		// Friends who stand beside them at a robbery are in it.
		if (Player && (In.Deed == EBCDeed::Robbery || In.Deed == EBCDeed::BankRobbery))
		{
			for (const FBCLifePlayer& Other : Players)
			{
				if (Other.CastId != Doer && FVector::DistSquared(Other.Position, Player->Position) < FMath::Square(2500.0))
				{
					Doers.AddUnique(Other.CastId);
				}
			}
		}
	}
	// Goodness gets about only by word of mouth, unless it is a lot of goodness.
	const bool bPublic = !bKind || In.Weight >= 1.5f || In.Cents >= 2500;
	AddFact(In.Deed, Doers, !(Player && Player->bMasked), Place, Victim, Position, In.Cents, FMath::Clamp(In.Weight, 0.1f, 3.f), bPublic);
	if (In.Deed == EBCDeed::Robbery || In.Deed == EBCDeed::BankRobbery)
	{
		Robbed(Place, In.Weight >= 1.5f);
	}
	if (bKind && !Doer.IsNone())
	{
		if (!Doers.IsEmpty() && (!Victim.IsNone() || In.Weight >= 0.5f))
		{
			// Whoever was helped tells the neighbours, and leaves out nothing.
			FBCWordNote Note;
			Note.Deed = Record()->FindRecent(NAME_None, Doer, 0.2f);
			Note.Crime = In.Deed == EBCDeed::Favour ? FName(TEXT("favour")) : In.Deed == EBCDeed::HostageFreed ? FName(TEXT("hostage_freed")) : FName(TEXT("kindness"));
			Note.Truth = Doers;
			Note.Names = Player && Player->bMasked ? TArray<FName>() : Doers;
			Note.Place = Place;
			Note.Position = Position;
			const FBCResidentState* Helped = Find(Victim);
			Note.Who = Helped ? NameOf(*Helped) : FString(TEXT("a family"));
			Note.Sympathy = 0.4f;
			Note.Weight = FMath::Min(1.f, In.Weight * 0.5f);
			Word().Learn(Note, FName(*(TEXT("town_") + Word().TownAt(Position).ToString())), EBCWordChannel::Seen);
		}
		if (!Victim.IsNone())
		{
			if (const FBCResidentState* Helped = Find(Victim))
			{
				Places.FindOrAdd(LifeOf(*Helped).Home.GetId()).GratefulUntil = Now() + 120.f;
				PublishPlaces();
			}
		}
	}
}

void UBCLifeSubsystem::NotifyMission(FName Mission, const TArray<FName>& Doers)
{
	if (MissionsDone.Contains(Mission))
	{
		return;
	}
	MissionsDone.Add(Mission);
	TArray<FName> Moved;
	for (const TSharedPtr<FBCResidentState>& Entry : People)
	{
		if (Entry->Data->After.Contains(Mission) && Entry->IsAlive())
		{
			Entry->Stage = Mission;
			Entry->PlanKey = -1;
		}
		if (!Entry->Stage.IsNone())
		{
			Moved.Add(FName(*(Entry->Data->Id.ToString() + TEXT(">") + Entry->Stage.ToString())));
		}
	}
	StateComponent->SetMoved(Moved);

	// The story itself is in missions.json on every machine; the fact only says that it is out.
	UBCDataSubsystem* Files = UBCDataSubsystem::Get(this);
	const TSharedPtr<FJsonObject> Entry = Files ? Files->FindEntry(TEXT("missions"), Mission) : nullptr;
	const FBCLifePlayer* Lead = Doers.Num() > 0 ? FindPlayerByCast(Doers[0]) : nullptr;
	Lead = Lead ? Lead : Players.Num() > 0 ? &Players[0] : nullptr;
	const FVector Position = Lead ? Lead->Position : FVector::ZeroVector;
	if (Entry.IsValid() && UBCLifeStateComponent::HasNews(*Entry))
	{
		const int32 Id = AddFact(EBCDeed::Mission, Doers, false, NearestPlace(Position, 6000.f), NAME_None, Position, 0, 1.f, true);
		Facts[Id].Public.Mission = Mission;
	}
}

void UBCLifeSubsystem::Publish(const FString& Headline, const FString& Body, FName Town, int32 Importance)
{
	if (Headline.IsEmpty())
	{
		return;
	}
	const int32 Id = AddFact(EBCDeed::Story, TArray<FName>(), false, Town, NAME_None, DoorOf(Town.IsNone() ? FName(TEXT("dallas")) : Town), 0, 1.f, true);
	FBCLifeFact& Fact = Facts[Id];
	Fact.Public.Headline = Headline.Left(160);
	Fact.Public.Body = Body.Left(700);
	Fact.Public.Town = Town;
	Fact.Public.Importance = static_cast<uint8>(FMath::Clamp(Importance, 1, 100));
}

void UBCLifeSubsystem::Press(bool bNewDay)
{
	const float Time = Now();
	const int32 Today = FMath::FloorToInt32(Time / 24.f);
	TArray<FBCPublicFact> Out;
	for (TPair<int32, FBCLifeFact>& Pair : Facts)
	{
		FBCLifeFact& Fact = Pair.Value;
		const bool bWired = BCLife::IsNews(Fact.Public.Deed);
		bool bAired = Fact.Public.AirHours <= Time;
		if (bWired)
		{
			// An editor prints what has reached him, with the names that came with it.
			static const TCHAR* const Desks[] = { TEXT("paper_dallas"), TEXT("paper_joplin"), TEXT("paper_gibsland"), TEXT("paper_boise") };
			for (int32 Index = 0; Index < 4; ++Index)
			{
				Fact.Public.Papers |= Word().HasDeed(FName(Desks[Index]), Fact.Public.Id, &Fact.Public.Names) ? static_cast<uint8>(1 << Index) : 0;
			}
			bAired = Word().HasDeed(TEXT("radio"), Fact.Public.Id, &Fact.Public.Names);
			Fact.bPublic |= bAired || Fact.Public.Papers != 0;
			if (Fact.Public.DeadName.IsEmpty())
			{
				const FBCDeedRecord* Deed = Record()->FindDeed(Fact.Public.Id);
				Fact.Public.DeadName = Deed && Deed->Dead.Num() > 0 ? Deed->Dead[0] : FString();
			}
		}
		if (!Fact.bPublic)
		{
			continue;
		}
		// Whatever happened after four in the morning missed the edition.
		if (bNewDay && Fact.Public.PrintDay < 0 && Fact.Public.Hours < Time - 2.f && (!bWired || Fact.Public.Papers != 0))
		{
			Fact.Public.PrintDay = Today;
		}
		if ((bAired || Fact.Public.PrintDay >= 0) && Fact.NewsUntil > Time)
		{
			Out.Add(Fact.Public);
		}
	}
	Out.Sort([](const FBCPublicFact& A, const FBCPublicFact& B) { return A.Id < B.Id; });
	if (Out.Num() > 24)
	{
		// Small stories make room for new ones.
		TArray<FBCPublicFact> Ranked = Out;
		Ranked.Sort([](const FBCPublicFact& A, const FBCPublicFact& B) { return A.Importance + A.Hours * 0.8f > B.Importance + B.Hours * 0.8f; });
		const float Least = Ranked[23].Importance + Ranked[23].Hours * 0.8f;
		Out.RemoveAll([Least](const FBCPublicFact& Fact) { return Fact.Importance + Fact.Hours * 0.8f < Least; });
	}
	StateComponent->SetFacts(Out);

	if (!bNewDay)
	{
		return;
	}
	// Everybody within reach of a paper reads the front page; the names in it are news to them.
	for (const TSharedPtr<FBCResidentState>& Entry : People)
	{
		FBCResidentState& Resident = *Entry;
		if (!Resident.IsAlive())
		{
			continue;
		}
		const uint8 Local = BCLife::PaperBit(BCLife::PaperTownAt(this, Resident.Position));
		for (const FBCPublicFact& Fact : Out)
		{
			if (Fact.PrintDay == Today && (!BCLife::IsNews(Fact.Deed) || (Fact.Papers & Local) != 0) && Fact.Importance >= 25 && BCLife::Hash01(Resident.Data->Seed, static_cast<uint32>(Fact.Id)) < 0.35f + 0.4f * Resident.Data->Traits.Nosy)
			{
				Learn(Resident, Fact.Id, TEXT("paper"), 2, Fact.Names.Num() > 0);
			}
		}
	}
}

// ---------------------------------------------------------------- word of mouth

void UBCLifeSubsystem::Gossip()
{
	TMap<FName, TArray<FBCResidentState*>> Together;
	for (const TSharedPtr<FBCResidentState>& Entry : People)
	{
		if (Entry->IsAlive() && Entry->Motion == EBCMotion::There && Entry->Do != TEXT("sleep") && !Entry->At.IsNone() && Entry->BorrowedBy.IsNone() && Entry->Mode != EBCBodyMode::Talking && Entry->Mode != EBCBodyMode::Scared)
		{
			Together.FindOrAdd(Entry->At).Add(Entry.Get());
		}
	}
	for (TPair<FName, TArray<FBCResidentState*>>& Group : Together)
	{
		if (Group.Value.Num() < 2)
		{
			continue;
		}
		for (FBCResidentState* Speaker : Group.Value)
		{
			FBCResidentState* Other = Group.Value[FMath::RandHelper(Group.Value.Num())];
			if (Other == Speaker)
			{
				continue;
			}
			const float Feel = Speaker->Data->Feels(Other->Data->Id);
			const float Chance = UBCLifeSettings::Get().GossipChance * (0.4f + 1.4f * Speaker->Data->Traits.Gossip) * (Feel < -20.f ? 0.25f : Feel > 40.f ? 1.6f : 1.f);
			if (FMath::FRand() < Chance)
			{
				Tell(*Speaker, *Other, Group.Key);
			}
		}
	}
}

void UBCLifeSubsystem::Tell(FBCResidentState& From, FBCResidentState& To, FName Place)
{
	const float Time = Now();
	const FBCKnownFact* Best = nullptr;
	float BestValue = 0.f;
	for (const FBCKnownFact& Known : From.Known)
	{
		const FBCLifeFact* Fact = Facts.Find(Known.Fact);
		const FBCKnownFact* Theirs = To.Knows(Known.Fact);
		if (!Fact || (Theirs && (Theirs->bNames || !Known.bNames)))
		{
			continue;
		}
		const float Trust = From.Data->Feels(To.Data->Id);
		if (Fact->Public.Deed == EBCDeed::Informer && (Trust < 35.f || To.Data->Traits.Lawful > 0.6f))
		{
			// Said behind a hand, to friends.
			continue;
		}
		if (Known.bNames && Fact->Doers.Num() > 0 && OpinionOf(From, Fact->Doers[0]) > 35.f && From.Data->Traits.Loyal > 0.5f && (To.Data->IsLawman() || Trust < 20.f))
		{
			// Loyal people do not hand names about.
			continue;
		}
		const float Value = (Fact->Public.Importance + (Fact->Public.Victim == From.Data->Id ? 30.f : 0.f)) / (1.f + (Time - Fact->Public.Hours) / 48.f);
		if (Value > BestValue)
		{
			BestValue = Value;
			Best = &Known;
		}
	}

	const FBCKnownFact Said = Best ? *Best : FBCKnownFact();
	if (Best)
	{
		Learn(To, Said.Fact, From.Data->Id, static_cast<uint8>(FMath::Min(200, Said.Hops + 1)), Said.bNames);
	}

	// Within earshot of a player it is said aloud.
	if (!From.Body.IsValid() || !To.Body.IsValid() || FVector::DistSquared(From.Position, To.Position) > FMath::Square(1400.0))
	{
		return;
	}
	const FBCLifePlayer* Ear = Players.FindByPredicate([&From](const FBCLifePlayer& Player) { return FVector::DistSquared(Player.Position, From.Position) < FMath::Square(1300.0); });
	if (!Ear)
	{
		return;
	}
	FString Text;
	FName About;
	const FString Tale = LegendState()->GetRumour(Word().TownAt(From.Position), FMath::Rand());
	if (!Tale.IsEmpty() && FMath::FRand() < 0.35f)
	{
		Text = Tale;
	}
	else if (Best && FMath::FRand() < 0.6f)
	{
		const FBCLifeFact& Fact = Facts[Said.Fact];
		Text = Gossipy(Fact, Said);
		About = Fact.Public.Victim;
	}
	else if (From.Data->Rumours.Num() > 0 && From.Generation == 0)
	{
		const FBCResidentRumour& Rumour = From.Data->Rumours[FMath::RandHelper(From.Data->Rumours.Num())];
		if (Rumour.About != To.Data->Id && IsOpen(Rumour.Gate))
		{
			Text = Rumour.Text;
			About = Rumour.About;
		}
	}
	if (!Text.IsEmpty())
	{
		SayAloud(From, Text);
		Raise(TEXT("BC.Event.Life.Overheard"), Ear->Pawn, From.Body.Get(), From.Position, About);
	}
}

void UBCLifeSubsystem::Listeners(float DeltaTime)
{
	const UBCInteractionServiceBase* Buildings = UBCInteractionServiceBase::Get(this);
	for (const FBCLifePlayer& Player : Players)
	{
		FBCLifeDealings& Mine = Dealings.FindOrAdd(Player.CastId);
		const FBCPlace* Building = Buildings ? Buildings->FindPlaceAt(Player.Position, 500.f) : nullptr;
		const FName Place = Building ? Building->Id : NAME_None;
		const FBCResidentSecret* Secret = nullptr;
		if (!Place.IsNone() && Mine.Talk.Resident.IsNone() && Player.Heat < 1.f)
		{
			for (const FBCResidentSecret* Candidate : Data().GetSecrets())
			{
				if (IsOpen(Candidate->Gate) && Candidate->Find == EBCSecretFind::Overhear && Candidate->FindAt == Place && !Mine.Secrets.ContainsByPredicate([Candidate](const FBCLifeSecret& Known) { return Known.Id == Candidate->Id; }))
				{
					Secret = Candidate;
					break;
				}
			}
		}
		if (!Secret)
		{
			Mine.Listening = 0.f;
			continue;
		}
		FBCResidentState* Voice = nullptr;
		int32 Company = 0;
		for (const TSharedPtr<FBCResidentState>& Entry : People)
		{
			if (Entry->Body.IsValid() && Entry->Mode == EBCBodyMode::Busy && FVector::DistSquared(Entry->Position, Player.Position) < FMath::Square(1300.0))
			{
				++Company;
				// Nobody tells their own secret across a room.
				Voice = Entry->Data->Id != Secret->Owner && Entry->Data->Id != Secret->About ? Entry.Get() : Voice;
			}
		}
		// Sit still for a while. With two people who know each other in the room it goes faster.
		Mine.Listening += DeltaTime * (Company >= 2 && Voice ? 2.f : 1.f);
		if (Mine.Listening > 50.f)
		{
			Mine.Listening = 0.f;
			if (Voice)
			{
				SayAloud(*Voice, Secret->Text);
			}
			LearnSecret(Player, Secret->Id);
		}
	}
}

void UBCLifeSubsystem::Look()
{
	IBCAIService* Minds = AI();
	const UBCInteractionServiceBase* Buildings = UBCInteractionServiceBase::Get(this);
	if (!Minds || People.Num() == 0)
	{
		return;
	}
	// One look per player and second, round and round.
	for (const FBCLifePlayer& Player : Players)
	{
		for (int32 Step = 0; Step < People.Num(); ++Step)
		{
			LookCursor = (LookCursor + 1) % People.Num();
			FBCResidentState& Resident = *People[LookCursor];
			if (!Resident.IsAlive() || !Resident.Body.IsValid() || FVector::DistSquared(Resident.Position, Player.Position) > FMath::Square(3500.0))
			{
				continue;
			}
			if (!Player.bMasked && Minds->CanSee(Resident.Body.Get(), Player.Pawn, 3500.f))
			{
				FBCSighting& Seen = Resident.Seen.FindOrAdd(Player.CastId);
				const FBCPlace* Building = Buildings ? Buildings->FindPlaceAt(Player.Position, 800.f) : nullptr;
				Seen.Place = Building ? Building->Id : NearestPlace(Player.Position, 5000.f);
				Seen.Position = Player.Position;
				Seen.Hours = Now();
			}
			break;
		}
	}
}

void UBCLifeSubsystem::NotifyLodging(const APlayerState* Who, FName Place)
{
	const FBCLifePlayer* Player = FindPlayer(Who);
	if (!Player)
	{
		return;
	}
	const FVector Where = DoorOf(Place);
	for (const TSharedPtr<FBCResidentState>& Entry : People)
	{
		FBCResidentState& Resident = *Entry;
		const bool bNear = Resident.At == Place || FVector::DistSquared2D(Resident.Position, Where) < FMath::Square(9000.0);
		if (Resident.IsAlive() && bNear && FMath::FRand() < 0.4f + 0.6f * Resident.Data->Traits.Nosy)
		{
			Resident.Seen.Add(Player->CastId, FBCSighting{ Place, Where, Now() });
			// Lamps at odd hours. Most people let it be.
			if (Resident.Data->Traits.Lawful > 0.55f && HasHeard(Resident, Player->CastId) && FMath::FRand() < 0.15f)
			{
				FBCWordNote Note;
				Note.Kind = EBCWordKind::Question;
				Note.Crime = TEXT("suspicion");
				Note.Truth = { Player->CastId };
				Note.Place = Place;
				Note.Position = Where;
				Note.Who = NameOf(Resident);
				Word().Learn(Note, Word().OfficeAt(Where), EBCWordChannel::Tip);
			}
		}
	}
}

void UBCLifeSubsystem::Forget()
{
	const UBCLifeSettings& Settings = UBCLifeSettings::Get();
	const float Time = Now();
	const float Keep = FMath::Pow(0.5f, 1.f / FMath::Max(1.f, Settings.OpinionHalfLife));
	TSet<int32> Alive;
	for (const TSharedPtr<FBCResidentState>& Entry : People)
	{
		FBCResidentState& Resident = *Entry;
		if (Resident.SaidAbout.Num() > 60)
		{
			for (auto It = Resident.SaidAbout.CreateIterator(); It; ++It)
			{
				if (It->ToString().StartsWith(TEXT("news_")))
				{
					It.RemoveCurrent();
				}
			}
		}
		for (auto It = Resident.Opinion.CreateIterator(); It; ++It)
		{
			// Hatred for a death, and love for a life saved, wear off more slowly.
			It.Value() *= FMath::Abs(It.Value()) > 55.f ? FMath::Sqrt(Keep) : Keep;
			if (FMath::Abs(It.Value()) < 0.5f)
			{
				It.RemoveCurrent();
			}
		}
		Resident.Known.RemoveAll([&](const FBCKnownFact& Known)
		{
			const FBCLifeFact* Fact = Facts.Find(Known.Fact);
			return !Fact || Time - Fact->Public.Hours > Settings.ForgetHours * (0.4f + Fact->Public.Importance / 60.f);
		});
		for (const FBCKnownFact& Known : Resident.Known)
		{
			Alive.Add(Known.Fact);
		}
		for (auto It = Resident.Seen.CreateIterator(); It; ++It)
		{
			if (Time - It.Value().Hours > 24.f)
			{
				It.RemoveCurrent();
			}
		}
	}
	for (auto It = Facts.CreateIterator(); It; ++It)
	{
		if (It.Value().NewsUntil < Time && !Alive.Contains(It.Key()))
		{
			It.RemoveCurrent();
		}
	}
	// Six people who make trouble for hours: each hour every paper looks at every fact, so there is an end to it.
	constexpr int32 MostFacts = 400;
	if (Facts.Num() > MostFacts)
	{
		TArray<TPair<float, int32>> Worth;
		for (const TPair<int32, FBCLifeFact>& Pair : Facts)
		{
			Worth.Emplace(Pair.Value.Public.Importance - 0.2f * (Time - Pair.Value.Public.Hours), Pair.Key);
		}
		Worth.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; });
		TSet<int32> Gone;
		for (int32 Index = 0; Index < Facts.Num() - MostFacts; ++Index)
		{
			Gone.Add(Worth[Index].Value);
		}
		for (const TSharedPtr<FBCResidentState>& Entry : People)
		{
			Entry->Known.RemoveAll([&Gone](const FBCKnownFact& Known) { return Gone.Contains(Known.Fact); });
		}
		for (const int32 Id : Gone)
		{
			Facts.Remove(Id);
		}
	}
}

// ---------------------------------------------------------------- betrayal

void UBCLifeSubsystem::ThinkOfBetrayal()
{
	for (const FBCLifePlayer& Player : Players)
	{
		for (const TSharedPtr<FBCResidentState>& Entry : People)
		{
			if (TryBetray(*Entry, Player, false))
			{
				break;
			}
		}
	}
}

bool UBCLifeSubsystem::TryBetray(FBCResidentState& Resident, const FBCLifePlayer& Player, bool bForced)
{
	const UBCLifeSettings& Settings = UBCLifeSettings::Get();
	const float Time = Now();
	FBCLifeDealings& Theirs = Dealings.FindOrAdd(Player.CastId);
	const FBCSighting* Seen = Resident.Seen.Find(Player.CastId);
	if (!Resident.IsAlive() || !Resident.BorrowedBy.IsNone() || !Seen || Tips.ContainsByPredicate([&](const FBCTip& Tip) { return Tip.CastId == Player.CastId; }))
	{
		return false;
	}
	if (!bForced)
	{
		const FBCTraits& Traits = Resident.Data->Traits;
		const float Opinion = OpinionOf(Resident, Player.CastId);
		// Somebody must want them, or this person must know what they did.
		const bool bWanted = (Player.Heat >= 1.f && HasHeard(Resident, Player.CastId)) || Resident.Known.ContainsByPredicate([&](const FBCKnownFact& Known)
		{
			const FBCLifeFact* Fact = Known.bNames ? Facts.Find(Known.Fact) : nullptr;
			return Fact && Fact->Doers.Contains(Player.CastId) && Fact->Public.Importance >= 40 && SympathyOf(Fact->Public.Deed) < 0.1f;
		});
		const float Will = 0.55f * Traits.Lawful + 0.45f * Traits.Greedy + 0.25f * Traits.Need - 0.3f * Traits.Loyal - Opinion / 45.f + Legend().Greed(Player.CastId);
		if (!bWanted || Resident.Do == TEXT("sleep") || Resident.SilentUntil > Time || Time - Seen->Hours > 6.f || Time - Theirs.LastBetrayal < Settings.BetrayPause || Opinion > 22.f || Will < 0.35f
			|| FMath::FRand() > Settings.BetrayChance * FMath::Clamp(Will, 0.f, 1.5f))
		{
			return false;
		}
	}
	const IBCLawInterface* TheLaw = Law();
	const bool bCanSpeak = Resident.Data->IsLawman() || !TheLaw || TheLaw->IsPhoneWorking(Resident.At);
	if (!bCanSpeak)
	{
		return false;
	}

	FBCTip Tip;
	Tip.Resident = Resident.Data->Id;
	Tip.CastId = Player.CastId;
	Tip.Position = Seen->Position;
	Tip.Place = Seen->Place;
	// Long enough for a friend to get there first.
	Tip.Due = Time + FMath::FRandRange(0.9f, 2.f);
	Tip.Fact = AddFact(EBCDeed::Informer, { Player.CastId }, false, Seen->Place, Resident.Data->Id, Seen->Position, 0, 1.f, false);
	Tips.Add(Tip);
	Theirs.LastBetrayal = Time;
	for (const TSharedPtr<FBCResidentState>& Entry : People)
	{
		// Walls are thin where they live and work.
		FBCResidentState& Neighbour = *Entry;
		if (Neighbour.IsAlive() && &Neighbour != &Resident && (Neighbour.At == Resident.At || LifeOf(Neighbour).Home.GetId() == LifeOf(Resident).Home.GetId() || Neighbour.Data->Feels(Resident.Data->Id) >= 45.f))
		{
			Learn(Neighbour, Tip.Fact, NAME_None, 0, true);
		}
	}
	UE_LOG(LogBCLife, Log, TEXT("%s has talked to the law about %s."), *Tip.Resident.ToString(), *Tip.CastId.ToString());
	return true;
}

void UBCLifeSubsystem::StepTips()
{
	const float Time = Now();
	for (int32 Index = Tips.Num() - 1; Index >= 0; --Index)
	{
		if (Tips[Index].Due > Time)
		{
			continue;
		}
		const FBCTip Tip = Tips[Index];
		Tips.RemoveAt(Index);
		const FBCLifePlayer* Player = FindPlayerByCast(Tip.CastId);
		const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
		FBCMissionView View;
		if (!Player || (Missions && Missions->GetMissionView(Player->State, View) && !View.bEncounter))
		{
			// Not while a mission tells its own story.
			continue;
		}
		const FBCResidentState* Teller = Find(Tip.Resident);
		FBCWordNote Note;
		Note.Kind = EBCWordKind::Tip;
		Note.Crime = TEXT("suspicion");
		Note.Names = { Tip.CastId };
		Note.Truth = Note.Names;
		Note.Place = Tip.Place;
		Note.Position = Tip.Position;
		Note.Who = Teller ? NameOf(*Teller) : FString(TEXT("a neighbor"));
		Note.Stars = 1.5f;
		Note.CheckAt = -1.f;
		Word().Learn(Note, Word().OfficeAt(Tip.Position), EBCWordChannel::Tip);
		if (IBCLawInterface* TheLaw = Law())
		{
			TheLaw->SpawnPolice(TEXT("deputy"), Tip.Position, 2);
			if (Player->Heat < 1.f && FVector::DistSquared(Player->Position, Tip.Position) < FMath::Square(25000.0))
			{
				TheLaw->SetHeat(Player->State, 1.5f);
			}
		}
		AddFact(EBCDeed::Betrayal, { Tip.CastId }, true, Tip.Place, NAME_None, Tip.Position, 0, 1.f, true);
		Raise(TEXT("BC.Event.Life.Betrayed"), Player->Pawn, nullptr, Tip.Position, Tip.Resident);
	}
}

// ---------------------------------------------------------------- what the other modules tell

void UBCLifeSubsystem::OnCombat(const FBCEvent& Event)
{
	const FString Leaf = LeafOf(Event.Id);
	if (Leaf == TEXT("Shot") || Leaf == TEXT("Explosion"))
	{
		if (Seconds() - LastAlarm > 0.5)
		{
			LastAlarm = Seconds();
			Alarm(Event.Position, Leaf == TEXT("Shot") ? 6000.f : 12000.f);
		}
	}
	const FName Doer = CastOf(Event.Instigator);
	if (Leaf == TEXT("Explosion") && !Doer.IsNone())
	{
		const FName Place = NearestPlace(Event.Position, 3000.f);
		if (!Place.IsNone())
		{
			const FBCLifePlayer* Player = FindPlayerByCast(Doer);
			AddFact(EBCDeed::Explosion, { Doer }, !(Player && Player->bMasked), Place, NAME_None, Event.Position, 0, 1.f, true);
			ChangePlace(Place, EBCPlaceChange::Board, UBCLifeSettings::Get().BoardedHours);
		}
	}
	else if (Leaf == TEXT("Fire"))
	{
		const FName Place = NearestPlace(Event.Position, 1500.f);
		if (!Place.IsNone())
		{
			FBCPlaceRecord& Record = Places.FindOrAdd(Place);
			Record.FireBy = Doer;
			Record.FireAt = Seconds();
		}
	}
	else if (Leaf == TEXT("Broken") && Event.Name.ToString().Contains(TEXT("window")))
	{
		const UBCInteractionServiceBase* Buildings = UBCInteractionServiceBase::Get(this);
		const FBCPlace* Building = Buildings ? Buildings->FindPlaceAt(Event.Position, 150.f) : nullptr;
		if (Building)
		{
			ChangePlace(Building->Id, EBCPlaceChange::Board, 10.f);
		}
	}
	if (Doer.IsNone())
	{
		return;
	}
	FBCResidentState* Resident = FindByBody(Event.Target);
	if (!Resident)
	{
		return;
	}
	if (Leaf == TEXT("Damage"))
	{
		IBCCombatantInterface* Body = Resident->Data->bEssential ? IBCCombatantInterface::Get(Resident->Body.Get()) : nullptr;
		if (Body && (Body->GetCondition() == EBCCondition::Able || Body->GetCondition() == EBCCondition::Surrendered) && Body->GetHealth() < Body->GetMaxHealth() - 70.f)
		{
			// Down, bleeding, and alive when the doctor comes. Nobody finishes them while they lie there.
			Body->KnockOut(120.f, Event.Instigator);
			Body->SetDamageTakenScale(TEXT("life_wounded"), 0.f);
		}
		if (Event.Amount >= 4.f)
		{
			AddFact(EBCDeed::Assault, { Doer }, !IsMasked(Doer), Resident->At, Resident->Data->Id, Resident->Position, 0, 1.f, true);
		}
	}
	else if (Leaf == TEXT("KnockedOut"))
	{
		// Comes round, goes home, and stays there for a day.
		Resident->Fate = EBCFate::Hurt;
		Resident->FateUntil = Now() + 24.f;
		Resident->PlanKey = -1;
	}
	else if (Leaf == TEXT("Threatened"))
	{
		if (Resident->Mode == EBCBodyMode::Moving || Resident->Mode == EBCBodyMode::Talking)
		{
			Alarm(Resident->Position, 200.f);
		}
		AddFact(EBCDeed::Threat, { Doer }, !IsMasked(Doer), Resident->At, Resident->Data->Id, Resident->Position, 0, 0.6f, false);
	}
}

void UBCLifeSubsystem::OnDeath(const FBCEvent& Event)
{
	AActor* Dead = Event.Target;
	if (!Dead || !CastOf(Dead).IsNone())
	{
		// The cast has its own chroniclers.
		return;
	}
	const IBCAIPerson* Somebody = Cast<IBCAIPerson>(Dead);
	if (Somebody && Somebody->GetFaction() == EBCAIFaction::Gang)
	{
		// One of the crew's companions: the papers mourn in their own way, and nobody is wanted for it.
		TellStory(TEXT("gang_member_lost"), NAME_None, Dead->GetActorLocation(), 0, 45);
		return;
	}
	const FName Doer = CastOf(Event.Instigator);
	FBCResidentState* Resident = FindByBody(Dead);
	const IBCLawWitnessInterface* Badge = BCLaw::Find<IBCLawWitnessInterface>(Dead);
	const FVector Position = Dead->GetActorLocation();
	Legend().Snap(Position, true);
	if (Resident && Resident->Data->bEssential)
	{
		// Shot down, and not dead: the story needs them. The papers say so too.
		if (!Doer.IsNone())
		{
			AddFact(EBCDeed::Assault, { Doer }, !IsMasked(Doer), Resident->At, Resident->Data->Id, Position, 0, 2.5f, true);
		}
		Die(*Resident, Event.Instigator);
		return;
	}
	if (!Doer.IsNone() || Resident)
	{
		const FBCLifePlayer* Player = FindPlayerByCast(Doer);
		TArray<FName> Doers;
		if (!Doer.IsNone())
		{
			Doers.Add(Doer);
		}
		FBCMindView Mind;
		const IBCMindInterface* Minds = Resident || !Somebody || Somebody->GetPersonId().IsNone() ? nullptr : IBCMindInterface::Get(this);
		FallenName = Minds && Minds->GetMind(Somebody->GetPersonId(), Mind) ? Mind.Name : FString();
		AddFact(Badge && Badge->IsLawman() ? EBCDeed::OfficerKilled : EBCDeed::Murder, Doers, !(Player && Player->bMasked), NearestPlace(Position, 6000.f), Resident ? Resident->Data->Id : NAME_None, Position, 1, Resident ? 1.6f : 1.f, true);
		FallenName.Reset();
	}
	if (Resident)
	{
		Die(*Resident, Event.Instigator);
	}
}

void UBCLifeSubsystem::OnAI(const FBCEvent& Event)
{
	const FString Leaf = LeafOf(Event.Id);
	if (Leaf == TEXT("Killed"))
	{
		if (FBCResidentState* Resident = FindByBody(Event.Target))
		{
			Die(*Resident, Event.Instigator);
		}
		return;
	}
	FBCDeedReport Deed;
	Deed.Doer = Event.Instigator;
	Deed.Person = Event.Target;
	Deed.Position = Event.Position;
	if (Leaf == TEXT("Robbed"))
	{
		Deed.Deed = EBCDeed::Mugging;
		Deed.Cents = FMath::RoundToInt32(Event.Amount);
	}
	else if (Leaf == TEXT("Hostage"))
	{
		Deed.Deed = EBCDeed::HostageTaken;
	}
	else if (Leaf == TEXT("HostageReleased"))
	{
		Deed.Deed = EBCDeed::HostageFreed;
	}
	else if (Leaf == TEXT("Gift"))
	{
		Deed.Deed = EBCDeed::Kindness;
		Deed.Cents = FMath::RoundToInt32(Event.Amount);
		Deed.Weight = 0.5f;
	}
	else
	{
		return;
	}
	if (!CastOf(Event.Instigator).IsNone())
	{
		Report(Deed);
	}
}

void UBCLifeSubsystem::OnVehicle(const FBCEvent& Event)
{
	const FString Leaf = LeafOf(Event.Id);
	const FName Doer = CastOf(Event.Instigator);
	if (Leaf == TEXT("HitPerson") && !Doer.IsNone() && CastOf(Event.Target).IsNone() && Event.Amount > 3.f)
	{
		const FBCResidentState* Resident = FindByBody(Event.Target);
		const FVector Position = Event.Target ? Event.Target->GetActorLocation() : Event.Position;
		// They saw a car. Who sat in it is another question.
		AddFact(EBCDeed::RunOver, { Doer }, false, NearestPlace(Position, 6000.f), Resident ? Resident->Data->Id : NAME_None, Position, 1, 0.8f, true);
	}
	else if ((Leaf == TEXT("Stolen") || Leaf == TEXT("Carjacked")) && !Doer.IsNone())
	{
		for (const TSharedPtr<FBCResidentState>& Entry : People)
		{
			if (Entry->Car.IsValid() && Entry->Car.Get() == Event.Target)
			{
				Entry->Car.Reset();
				const int32 Id = AddFact(EBCDeed::Mugging, { Doer }, Leaf == TEXT("Carjacked") && !IsMasked(Doer), Entry->At, Entry->Data->Id, Entry->Position, 0, 1.3f, true);
				Facts[Id].Public.Detail = TEXT("car_theft");
				FBCDeedThing Car;
				FBCLawLook Look;
				if (const IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(Event.Target))
				{
					Vehicle->GetVehicleLook(Look);
				}
				Car.Id = Look.CarModel;
				Car.Mark = Look.Plate.IsNone() ? FString() : Look.Plate.ToString();
				Car.From = Entry->Data->Id;
				Car.To = Doer;
				Record()->WriteThing(Id, Car);
				break;
			}
		}
	}
}

void UBCLifeSubsystem::OnLaw(const FBCEvent& Event)
{
	const FString Leaf = LeafOf(Event.Id);
	if (Leaf == TEXT("Cleared") && Event.Amount >= 2.f)
	{
		const int32 Id = AddFact(EBCDeed::Escape, { Event.Name }, true, NearestPlace(Event.Position, 6000.f), NAME_None, Event.Position, 0, FMath::Clamp(Event.Amount / 2.5f, 0.6f, 2.f), true);
		TellOffice(Id, TEXT("escape"), Event.Name, Event.Position, 0.5f, 0.12f, FMath::Clamp(0.2f + Event.Amount * 0.2f, 0.3f, 1.5f));
	}
	else if (Leaf == TEXT("Spotted"))
	{
		TellStory(TEXT("sighting"), Word().OfficeNames(Word().OfficeAt(Event.Position), Event.Name) ? Event.Name : NAME_None, Event.Position, 0, 20);
		Legend().OnSpotted(Event.Name);
	}
	else if (Leaf == TEXT("Bounty") && Event.Amount >= 250.f)
	{
		TellStory(TEXT("reward"), Event.Name, Event.Position, FMath::RoundToInt32(Event.Amount) * 100, 35);
	}
	// Cuffs alone are no story: half of them get loose again.
	else if (Leaf == TEXT("Jailed"))
	{
		const FName Who = CastOf(Event.Target).IsNone() ? (CastOf(Event.Instigator).IsNone() ? Event.Name : CastOf(Event.Instigator)) : CastOf(Event.Target);
		const int32 Id = AddFact(EBCDeed::Arrest, { Who }, true, NearestPlace(Event.Position, 6000.f), NAME_None, Event.Position, 0, 1.f, true);
		TellOffice(Id, TEXT("arrest"), Who, Event.Position, 1.f, 0.05f, 1.f);
		Legend().OnJailed(Who);
	}
	else if (Leaf == TEXT("Report"))
	{
		// A witness got through to the police with a description: the papers have it from them.
		const FName Named = CastOf(Event.Instigator);
		for (TPair<int32, FBCLifeFact>& Pair : Facts)
		{
			FBCLifeFact& Fact = Pair.Value;
			if (!Named.IsNone() && Fact.Doers.Contains(Named) && Now() - Fact.Public.Hours < 3.f && FVector::DistSquared(Fact.Position, Event.Position) < FMath::Square(15000.0))
			{
				// Who it was, the papers learn from the police: see Press.
				Fact.bPublic = Fact.bPublic || SympathyOf(Fact.Public.Deed) < 0.f;
			}
		}
	}
}

void UBCLifeSubsystem::OnRobbery(const FBCEvent& Event)
{
	const FString Leaf = LeafOf(Event.Id);
	if (Leaf == TEXT("Begin"))
	{
		JobHow.Add(Event.Name, Event.Amount >= 1.5f ? TEXT("con") : Event.Amount >= 0.5f ? TEXT("dark") : TEXT("door"));
		Legend().BeginScene(Event.Name, Cast<APawn>(Event.Instigator.Get()));
	}
	else if (Leaf == TEXT("Safe") || Leaf == TEXT("Alarm"))
	{
		Legend().Snap(Event.Position, false);
	}
	else if (Leaf == TEXT("Done") || Leaf == TEXT("Failed"))
	{
		Legend().EndScene(Event.Name);
	}
	if (Leaf == TEXT("Begin") || Leaf == TEXT("Start") || Leaf == TEXT("Alarm"))
	{
		Alarm(Event.Position, 2500.f);
		return;
	}
	const FName Doer = CastOf(Event.Instigator);
	if (Leaf == TEXT("Books") && !Doer.IsNone())
	{
		// Every farmer on that ledger sleeps in his own house tonight.
		const int32 Id = AddFact(EBCDeed::Kindness, { Doer }, true, Event.Name, NAME_None, Event.Position, 0, 2.f, true);
		Facts[Id].Public.Detail = TEXT("mortgages_burned");
		Record()->WriteHow(Id, TEXT("notes"));
		JobHow.Add(Event.Name, TEXT("notes"));
		FBCWordNote Ashes;
		Ashes.Deed = Id;
		Ashes.Crime = TEXT("mortgages_burned");
		Ashes.Truth = { Doer };
		Ashes.Names = IsMasked(Doer) ? TArray<FName>() : Ashes.Truth;
		Ashes.Place = Event.Name;
		Ashes.Position = Event.Position;
		Ashes.Who = TEXT("half the county");
		Ashes.Sympathy = 0.9f;
		Ashes.Weight = 1.5f;
		Word().Learn(Ashes, FName(*(TEXT("town_") + Word().TownAt(Event.Position).ToString())), EBCWordChannel::Seen);
		return;
	}
	if (Leaf == TEXT("Safe") && Event.Amount >= 2.f)
	{
		VaultsBlown.Add(Event.Name);
		return;
	}
	if (Leaf == TEXT("Failed"))
	{
		VaultsBlown.Remove(Event.Name);
		return;
	}
	if (Leaf != TEXT("Done") || Doer.IsNone())
	{
		return;
	}
	const UBCDataSubsystem* Files = UBCDataSubsystem::Get(this);
	const FBCLocation* Location = Files ? Files->FindLocation(Event.Name) : nullptr;
	FBCDeedReport Deed;
	Deed.Deed = Location && Location->Type == TEXT("bank") ? EBCDeed::BankRobbery : EBCDeed::Robbery;
	Deed.Doer = Event.Instigator;
	Deed.Place = Location ? Event.Name : NAME_None;
	Deed.Position = !Event.Position.IsZero() ? Event.Position : Location ? DoorOf(Event.Name) : FVector::ZeroVector;
	Deed.Cents = FMath::RoundToInt32(Event.Amount);
	Deed.Weight = Deed.Deed == EBCDeed::BankRobbery ? 1.4f : 1.f;
	Report(Deed);
	if (const int32 Id = Record()->FindRecent(Deed.Place, Doer, 1.5f))
	{
		Record()->WriteHow(Id, JobHow.FindRef(Event.Name));
		FBCDeedThing Money;
		Money.Id = TEXT("cash");
		Money.Cents = Deed.Cents;
		Money.From = Event.Name;
		Money.To = Doer;
		Record()->WriteThing(Id, Money);
	}
	JobHow.Remove(Event.Name);
	if (VaultsBlown.Remove(Event.Name) > 0)
	{
		for (TPair<int32, FBCLifeFact>& Pair : Facts)
		{
			if (Pair.Value.Public.Deed == Deed.Deed && Pair.Value.Public.Place == Event.Name && Now() - Pair.Value.Public.Hours < 1.5f)
			{
				Pair.Value.Public.Detail = TEXT("vault_blown");
			}
		}
	}
}

void UBCLifeSubsystem::OnMission(const FBCEvent& Event)
{
	if (LeafOf(Event.Id) != TEXT("Passed"))
	{
		return;
	}
	TArray<FName> Doers;
	const FName Who = CastOf(Event.Instigator);
	if (!Who.IsNone())
	{
		Doers.Add(Who);
	}
	NotifyMission(Event.Name, Doers);
	Legend().OnMission(Event.Name, Doers);
}

void UBCLifeSubsystem::OnPoem(const FBCEvent& Event)
{
	Legend().OnPoem(CastOf(Event.Instigator), Event.Amount);
}

void UBCLifeSubsystem::OnTold(const FBCEvent& Event)
{
	const FName Who = CastOf(Event.Instigator);
	const FBCDeedRecord* Worst = nullptr;
	for (const FBCDeedRecord& Deed : Record()->GetDeeds())
	{
		Worst = Deed.Doers.Num() > 0 && Deed.Doers[0] == Who && Deed.Dead.Num() > 0 ? &Deed : Worst;
	}
	if (Who.IsNone() || !Worst)
	{
		return;
	}
	FBCWordNote Note;
	Note.Deed = Worst->Id;
	Note.Crime = Worst->Deed == EBCDeed::OfficerKilled ? FName(TEXT("murder_cop")) : FName(TEXT("murder"));
	Note.Names = { Who };
	Note.Truth = Note.Names;
	Note.bFace = true;
	Note.Place = Worst->Place;
	Note.Position = Event.Position;
	Note.Who = TEXT("somebody who heard it from them");
	Note.Sympathy = -0.5f;
	Note.Weight = 0.8f;
	Word().Learn(Note, FName(*(TEXT("town_") + Word().TownAt(Event.Position).ToString())), EBCWordChannel::Seen);
}

void UBCLifeSubsystem::TellOffice(int32 Id, FName Crime, FName CastId, const FVector& Position, float Stars, float Sympathy, float Weight)
{
	const FName Office = Word().OfficeAt(Position);
	FBCWordNote Note;
	Note.Deed = Id;
	Note.Crime = Crime;
	Note.Truth = { CastId };
	Note.Names = Crime == TEXT("arrest") || Word().OfficeNames(Office, CastId) ? Note.Truth : TArray<FName>();
	Note.Place = NearestPlace(Position, 6000.f);
	Note.Position = Position;
	Note.Who = TEXT("an officer");
	Note.Stars = Stars;
	Note.Sympathy = Sympathy;
	Note.Weight = Weight;
	Word().Learn(Note, Office, EBCWordChannel::Seen);
}

// The same sums as src/content/ripples/_web.js, in the same order.

#include "BCRippleWeb.h"

namespace
{
	constexpr uint32 BitOf(EBCRippleStage Stage)
	{
		return 1u << static_cast<uint32>(Stage);
	}

	int32 Whole(double Value)
	{
		return static_cast<int32>(Value);
	}
}

double* FBCRippleTuning::Find(const FString& Name)
{
	struct FEntry
	{
		const TCHAR* Word;
		double* Number;
	};
	const FEntry All[] = {
		{ TEXT("heal"), &Heal }, { TEXT("healInsured"), &HealInsured }, { TEXT("hit"), &Hit }, { TEXT("hitInsured"), &HitInsured }, { TEXT("low"), &Low }, { TEXT("lowDays"), &LowDays },
		{ TEXT("fresh"), &Fresh }, { TEXT("ownerMin"), &OwnerMin }, { TEXT("ownerMax"), &OwnerMax }, { TEXT("bread"), &Bread }, { TEXT("wage"), &Wage }, { TEXT("friday"), &Friday },
		{ TEXT("thin"), &Thin }, { TEXT("savings"), &Savings }, { TEXT("creditGives"), &CreditGives }, { TEXT("creditCosts"), &CreditCosts }, { TEXT("creditFrom"), &CreditFrom },
		{ TEXT("relief"), &Relief }, { TEXT("reliefBelow"), &ReliefBelow }, { TEXT("mend"), &Mend }, { TEXT("joy"), &Joy }, { TEXT("short"), &Short }, { TEXT("owing"), &Owing },
		{ TEXT("gone"), &Gone }, { TEXT("well"), &Well }, { TEXT("lifted"), &Lifted }, { TEXT("liftedEnds"), &LiftedEnds }, { TEXT("goneAfter"), &GoneAfter }, { TEXT("goneMax"), &GoneMax },
		{ TEXT("deadMax"), &DeadMax }, { TEXT("settleMin"), &SettleMin }, { TEXT("settleMax"), &SettleMax }, { TEXT("kinMin"), &KinMin }, { TEXT("kinMax"), &KinMax }, { TEXT("quiet"), &Quiet },
		{ TEXT("insuredFrom"), &InsuredFrom }, { TEXT("fearRob"), &FearRob }, { TEXT("fearKill"), &FearKill }, { TEXT("fearKeep"), &FearKeep }, { TEXT("fearHigh"), &FearHigh },
		{ TEXT("fearLow"), &FearLow }, { TEXT("needHigh"), &NeedHigh }, { TEXT("firstMinutes"), &FirstMinutes }, { TEXT("pauseMin"), &PauseMin }, { TEXT("pauseMax"), &PauseMax },
		{ TEXT("waitHours"), &WaitHours }, { TEXT("linkHours"), &LinkHours }, { TEXT("floorHours"), &FloorHours }, { TEXT("people"), &People }, { TEXT("standMin"), &StandMin },
		{ TEXT("standMax"), &StandMax }, { TEXT("standFast"), &StandFast }, { TEXT("robEvery"), &RobEvery }, { TEXT("robAfter"), &RobAfter }, { TEXT("darkMost"), &DarkMost },
		{ TEXT("bloodKill"), &BloodKill }, { TEXT("bloodKeep"), &BloodKeep }, { TEXT("careRob"), &CareRob }, { TEXT("careKeep"), &CareKeep }, { TEXT("careTown"), &CareTown }, { TEXT("careTownKeep"), &CareTownKeep },
		{ TEXT("moodHigh"), &MoodHigh }, { TEXT("careHigh"), &CareHigh }, { TEXT("moodLow"), &MoodLow }, { TEXT("moodPull"), &MoodPull }, { TEXT("housePull"), &HousePull }, { TEXT("takePlace"), &TakePlace }, { TEXT("takeTown"), &TakeTown }, { TEXT("takeLeast"), &TakeLeast },
		{ TEXT("darkHours"), &DarkHours }, { TEXT("priceCap"), &PriceCap } };
	for (const FEntry& Entry : All)
	{
		if (Name == Entry.Word)
		{
			return Entry.Number;
		}
	}
	return nullptr;
}

uint32 FBCRippleWeb::Hash(uint32 A, uint32 B)
{
	uint32 Mixed = A ^ ((B + 0x9E3779B9u) * 0x85EBCA6Bu);
	Mixed = (Mixed ^ (Mixed >> 16)) * 0x7FEB352Du;
	Mixed = (Mixed ^ (Mixed >> 15)) * 0x297A2D39u;
	return Mixed ^ (Mixed >> 15);
}

void FBCRippleWeb::Start(const FBCRippleBook* InBook, uint32 InSeed)
{
	*this = FBCRippleWeb();
	Book = InBook;
	Seed = InSeed;
	Places.SetNum(Book->Places.Num());
	Houses.SetNum(Book->Houses.Num());
	Traces.SetNum(Book->Traces.Num());
	Areas.SetNum(Book->Areas.Num());
	Printed.Init(-10000, Book->Situations.Num());
	Used.Init(INDEX_NONE, Book->Returns.Num());
	NextAt = Book->Tuning.FirstMinutes;
}

void FBCRippleWeb::Say(FBCRippleOrder::EWhat What, int32 Index, int32 Value)
{
	FBCRippleOrder& Order = Orders.AddDefaulted_GetRef();
	Order.What = What;
	Order.Index = Index;
	Order.Value = Value;
}

// ---------------------------------------------------------------- what was done

void FBCRippleWeb::PlanOwner(FPlaceState& Place, int32 Id, int32 Now) const
{
	const FBCRippleTuning& T = Book->Tuning;
	if (Place.Due == 0)
	{
		Place.Due = Now + Whole(T.OwnerMin) + static_cast<int32>(Hash(Seed, static_cast<uint32>(Id)) % static_cast<uint32>(T.OwnerMax - T.OwnerMin));
	}
}

int32 FBCRippleWeb::Act(const FBCRippleAct& Deed)
{
	const FBCRippleTuning& T = Book->Tuning;
	if (Deed.bOthers)
	{
		// Somebody else's crime: the money is gone all the same, but nothing of it comes back to the crew.
		if ((Deed.Kind == EBCRippleKind::Rob || Deed.Kind == EBCRippleKind::Bank) && Places.IsValidIndex(Deed.Place))
		{
			const FBCRipplePlace& Robbed = Book->Places[Deed.Place];
			FPlaceState& Till = Places[Deed.Place];
			Till.Cash = FMath::Max(0.0, Till.Cash - 0.5 * FMath::Clamp(Deed.Cents / 100.0 / FMath::Max(50.0, Robbed.Value), 0.2, 1.0) * (Robbed.bInsured ? T.HitInsured : T.Hit));
			Till.Care = FMath::Min(1.0, Till.Care + 0.5 * T.CareRob);
		}
		else if (Deed.Kind == EBCRippleKind::Kill && Areas.IsValidIndex(Deed.Area))
		{
			Areas[Deed.Area].Blood = FMath::Min(1.0, Areas[Deed.Area].Blood + 0.5 * T.BloodKill);
		}
		return 0;
	}
	const int32 Id = Deed.Id > 0 ? Deed.Id : NextId;
	NextId = FMath::Max(NextId, Id + 1);
	const int32 Now = Deed.Hour;
	FPlaceState* Place = Places.IsValidIndex(Deed.Place) ? &Places[Deed.Place] : nullptr;
	const FBCRipplePlace* Data = Place ? &Book->Places[Deed.Place] : nullptr;
	FAreaState* Area = Areas.IsValidIndex(Deed.Area) ? &Areas[Deed.Area] : nullptr;
	FBCRippleCause& Cause = Causes.FindOrAdd(Id);
	Cause.Hour = Now;
	Cause.Kind = Deed.Kind;
	Cause.Place = Deed.Place;
	Cause.Area = Deed.Area;

	if (Deed.Kind == EBCRippleKind::Rob || Deed.Kind == EBCRippleKind::Bank || Deed.Kind == EBCRippleKind::Fire)
	{
		const bool bFire = Deed.Kind == EBCRippleKind::Fire;
		if (Area)
		{
			Area->Fear = FMath::Min(1.0, Area->Fear + T.FearRob);
			++Area->Robberies;
			if (!bFire)
			{
				Area->Care = FMath::Min(1.0, Area->Care + T.CareTown);
			}
		}
		if (Place && !bFire)
		{
			Place->Care = FMath::Min(1.0, Place->Care + T.CareRob);
		}
		if (Place)
		{
			const double Full = bFire ? 1.0 : FMath::Clamp(Deed.Cents / 100.0 / FMath::Max(50.0, Data->Value), 0.35, 1.0);
			Place->Cash = FMath::Max(0.0, Place->Cash - Full * (Data->bInsured ? T.HitInsured : T.Hit));
			Place->Cause = Id;
			Place->Hit = Now;
			if (bFire)
			{
				PlanOwner(*Place, Id, Now);
			}
			for (int32 Index = 0; Index < Houses.Num(); ++Index)
			{
				const FBCRippleHouse& Family = Book->Houses[Index];
				const double Thin = Family.bThin ? T.Thin : 1.0;
				if (Houses[Index].Stage == EBCRippleStage::Bereaved)
				{
					continue;
				}
				if (Family.Work == Deed.Place && Data->bPayroll)
				{
					Pinch(Index, T.Friday * Full * Thin, Id);
				}
				else if (Family.Bank == Deed.Place && Data->bBank && Now < T.InsuredFrom)
				{
					Pinch(Index, T.Savings * Full * Thin, Id);
				}
			}
		}
	}
	else if (Deed.Kind == EBCRippleKind::Kill)
	{
		if (Area)
		{
			Area->Fear = FMath::Min(1.0, Area->Fear + T.FearKill);
			Area->Blood = FMath::Min(1.0, Area->Blood + T.BloodKill);
		}
		if (Place && Deed.bKeeper)
		{
			Place->Cash = FMath::Max(0.0, Place->Cash - 0.4);
			Place->Cause = Id;
			Place->Hit = Now;
			PlanOwner(*Place, Id, Now);
		}
		if (!Deed.bNamed)
		{
			const int32 Index = Houses.IsValidIndex(Deed.House) && !Houses[Deed.House].bDied ? Deed.House : FindVictim(Deed.Area, Id);
			if (Index != INDEX_NONE)
			{
				Houses[Index].bDied = true;
				Turn(Index, EBCRippleStage::Bereaved, Now, Id);
				Houses[Index].Due = Now + Whole(T.KinMin) + static_cast<int32>(Hash(Seed, static_cast<uint32>(Id * 7 + 2)) % static_cast<uint32>(T.KinMax - T.KinMin));
			}
		}
	}
	else if (Deed.Kind == EBCRippleKind::Gift || Deed.Kind == EBCRippleKind::Books)
	{
		if (Deed.Kind == EBCRippleKind::Books)
		{
			for (int32 Index = 0; Index < Houses.Num(); ++Index)
			{
				if (Deed.Place != INDEX_NONE && Book->Houses[Index].Bank == Deed.Place)
				{
					Help(Index, 0.5, Id, Now);
				}
			}
		}
		else
		{
			int32 House = Deed.House;
			if (House < 0 && Deed.Area >= 0)
			{
				// Whoever needed it most.
				double Least = 9.0;
				for (int32 Index = 0; Index < Houses.Num(); ++Index)
				{
					if (Book->Houses[Index].Area == Deed.Area && Houses[Index].Stage != EBCRippleStage::Bereaved && Houses[Index].Purse < Least)
					{
						Least = Houses[Index].Purse;
						House = Index;
					}
				}
			}
			if (House >= 0)
			{
				Help(House, FMath::Clamp(Deed.Cents / 1500.0, 0.12, 0.8), Id, Now);
			}
		}
		if (Place)
		{
			Place->Cash = FMath::Min(1.0, Place->Cash + 0.3);
		}
	}

	// Things that travel: one of each at a time.
	for (int32 Index = 0; Index < Traces.Num(); ++Index)
	{
		const FBCRippleTrace& Thing = Book->Traces[Index];
		const bool bFits = Thing.On.ContainsByPredicate([&](const FBCRippleTrigger& On)
		{
			return On.Kind == Deed.Kind && (On.Of.IsNone() || (Data && On.Of == Data->Id) || On.Of == Deed.Item);
		});
		FTraceState& State = Traces[Index];
		if (bFits && (State.Cause == 0 || Now - State.Since > Thing.Steps.Last() + T.Quiet))
		{
			State.Cause = Id;
			State.Since = Now;
		}
	}
	return Id;
}

int32 FBCRippleWeb::FindVictim(int32 Area, int32 Id) const
{
	if (Area < 0 || CountIn(Area, BitOf(EBCRippleStage::Bereaved)) >= Book->Tuning.DeadMax)
	{
		return INDEX_NONE;
	}
	// Only somebody whose people are known, and whose name is on the list of the dead (src/content/legend/names.js); and nobody dies twice.
	TArray<int32> Free;
	for (int32 Index = 0; Index < Houses.Num(); ++Index)
	{
		if (Book->Houses[Index].Area != Area || Houses[Index].bDied || Houses[Index].Stage == EBCRippleStage::Gone)
		{
			continue;
		}
		const bool bMourned = Book->Returns.ContainsByPredicate([Index](const FBCRippleReturn& Item) { return Item.When.Type == FBCRippleWhen::EType::House && Item.When.Index == Index && (Item.When.Stages & (BitOf(EBCRippleStage::Bereaved) | BitOf(EBCRippleStage::Kin))) != 0; });
		if (bMourned)
		{
			Free.Add(Index);
		}
	}
	return Free.Num() > 0 ? Free[static_cast<int32>(Hash(Seed, static_cast<uint32>(Id * 7 + 1)) % static_cast<uint32>(Free.Num()))] : INDEX_NONE;
}

double FBCRippleWeb::TakeOf(int32 Place) const
{
	const FBCRippleTuning& T = Book->Tuning;
	return FMath::Max(T.TakeLeast, 1.0 - T.TakePlace * Places[Place].Care - T.TakeTown * Areas[Book->Places[Place].Area].Care);
}

EBCRippleMood FBCRippleWeb::MoodOf(int32 Area, int32 Now) const
{
	const FAreaState& State = Areas[Area];
	if (State.bBloody && State.bCareful)
	{
		return Hash(Seed, static_cast<uint32>(Now)) % 2u != 0 ? EBCRippleMood::Blood : EBCRippleMood::Care;
	}
	return State.bBloody ? EBCRippleMood::Blood : State.bCareful ? EBCRippleMood::Care : State.bNeed ? EBCRippleMood::Need : CountIn(Area, BitOf(EBCRippleStage::Lifted)) >= 2 ? EBCRippleMood::Glad : EBCRippleMood::None;
}

void FBCRippleWeb::Pinch(int32 House, double Amount, int32 Cause)
{
	FHouseState& State = Houses[House];
	State.Purse = FMath::Max(0.0, State.Purse - Amount);
	if (State.Stage != EBCRippleStage::Gone)
	{
		State.Cause = Cause;
	}
}

void FBCRippleWeb::Help(int32 House, double Amount, int32 Cause, int32 Now)
{
	FHouseState& State = Houses[House];
	if (State.Stage == EBCRippleStage::Bereaved)
	{
		return;
	}
	State.Purse = FMath::Min(1.6, State.Purse + Amount);
	State.Cause = Cause;
	if (State.Stage == EBCRippleStage::Gone)
	{
		State.Purse = FMath::Max(State.Purse, 0.8);
	}
	if (State.Purse >= Book->Tuning.Lifted && State.Stage != EBCRippleStage::Lifted)
	{
		Turn(House, EBCRippleStage::Lifted, Now, Cause);
	}
}

void FBCRippleWeb::Turn(int32 House, EBCRippleStage Stage, int32 Now, int32 Cause)
{
	FHouseState& State = Houses[House];
	State.Stage = Stage;
	State.Since = Now;
	State.Due = 0;
	if (Cause != 0)
	{
		State.Cause = Cause;
	}
	if (Stage == EBCRippleStage::Fine)
	{
		State.Cause = 0;
	}
	Say(FBCRippleOrder::EWhat::House, House, static_cast<int32>(Stage));
}

int32 FBCRippleWeb::CountIn(int32 Area, uint32 Stages) const
{
	int32 Count = 0;
	for (int32 Index = 0; Index < Houses.Num(); ++Index)
	{
		Count += Book->Houses[Index].Area == Area && (BitOf(Houses[Index].Stage) & Stages) != 0 ? 1 : 0;
	}
	return Count;
}

int32 FBCRippleWeb::LatestIn(int32 Area) const
{
	int32 Best = 0;
	for (const TPair<int32, FBCRippleCause>& Pair : Causes)
	{
		if (Pair.Value.Area == Area && Pair.Value.Kind != EBCRippleKind::Guard)
		{
			Best = FMath::Max(Best, Pair.Key);
		}
	}
	return Best;
}

// ---------------------------------------------------------------- one day

void FBCRippleWeb::Day(int32 Now)
{
	const FBCRippleTuning& T = Book->Tuning;
	for (int32 Index = 0; Index < Places.Num(); ++Index)
	{
		FPlaceState& Place = Places[Index];
		Place.Care *= T.CareKeep;
		Place.Cash += (1.0 - Place.Cash) * (Book->Places[Index].bInsured ? T.HealInsured : T.Heal);
		Place.Low = Place.Cash < T.Low ? Place.Low + 1 : 0;
		if ((Place.Due != 0 && Now >= Place.Due) || Place.Low >= T.LowDays)
		{
			// Sold, inherited, or somebody from elsewhere who has read that there is work.
			++Place.Owner;
			Place.Due = 0;
			Place.Low = 0;
			Place.Cash = FMath::Max(Place.Cash, T.Fresh);
			Say(FBCRippleOrder::EWhat::Owner, Index, Place.Owner);
		}
		if (Place.Cash > 0.98 && Place.Due == 0 && Place.Owner == 0)
		{
			Place.Cause = 0;
		}
	}

	for (int32 Index = 0; Index < Houses.Num(); ++Index)
	{
		const FBCRippleHouse& Family = Book->Houses[Index];
		FHouseState& State = Houses[Index];
		if (State.Stage == EBCRippleStage::Bereaved)
		{
			if (Now >= State.Due)
			{
				State.Purse = FMath::Max(State.Purse, 0.78);
				Turn(Index, EBCRippleStage::Kin, Now, 0);
			}
			continue;
		}
		const double Wages = Family.Work >= 0 ? FMath::Min(1.0, Places[Family.Work].Cash * T.Wage) : 0.9;
		State.Purse += T.Bread * Wages - T.Bread;
		if (Wages < 0.95 && State.Cause == 0 && Family.Work >= 0)
		{
			State.Cause = Places[Family.Work].Cause;
		}
		if (State.Purse < 0.5 && Family.Credit >= 0 && Places[Family.Credit].Cash > T.CreditFrom)
		{
			FPlaceState& Store = Places[Family.Credit];
			State.Purse += T.CreditGives;
			Store.Cash -= T.CreditCosts;
			if (Store.Cause == 0)
			{
				Store.Cause = State.Cause;
			}
		}
		if (State.Purse < T.ReliefBelow)
		{
			State.Purse += T.Relief;
		}
		if (State.Purse < 1.0 && Wages >= 0.95)
		{
			State.Purse += T.Mend;
		}
		if (State.Purse > 1.0)
		{
			State.Purse = FMath::Max(1.0, State.Purse - T.Joy);
		}
		State.Purse = FMath::Clamp(State.Purse, 0.0, 1.6);

		const int32 Age = Now - State.Since;
		if (State.Stage == EBCRippleStage::Gone)
		{
			if (State.Due == 0)
			{
				State.Due = State.Since + Whole(T.SettleMin) + static_cast<int32>(Hash(Seed, static_cast<uint32>(State.Cause * 7 + 3 + Index)) % static_cast<uint32>(T.SettleMax - T.SettleMin));
			}
			if (Now >= State.Due)
			{
				State.Purse = FMath::Max(State.Purse, 0.8);
				Turn(Index, EBCRippleStage::Settled, Now, 0);
			}
		}
		else if (State.Stage == EBCRippleStage::Settled || State.Stage == EBCRippleStage::Kin)
		{
			if (Age >= T.Quiet)
			{
				Turn(Index, EBCRippleStage::Fine, Now, 0);
			}
		}
		else if (State.Stage == EBCRippleStage::Lifted)
		{
			if (State.Purse < T.LiftedEnds)
			{
				Turn(Index, EBCRippleStage::Fine, Now, 0);
			}
		}
		else if (State.Stage == EBCRippleStage::Owing && State.Purse < T.Gone && Age >= T.GoneAfter && State.Cause != 0 && CountIn(Family.Area, BitOf(EBCRippleStage::Gone)) < T.GoneMax)
		{
			Turn(Index, EBCRippleStage::Gone, Now, 0);
		}
		else if (State.Stage != EBCRippleStage::Owing && State.Purse < T.Owing)
		{
			Turn(Index, EBCRippleStage::Owing, Now, 0);
		}
		else if (State.Stage == EBCRippleStage::Fine && State.Purse < T.Short && State.Cause != 0)
		{
			Turn(Index, EBCRippleStage::Short, Now, 0);
		}
		else if (State.Stage != EBCRippleStage::Fine && State.Purse >= T.Well)
		{
			Turn(Index, EBCRippleStage::Fine, Now, 0);
		}
	}

	for (int32 Index = 0; Index < Areas.Num(); ++Index)
	{
		FAreaState& Area = Areas[Index];
		Area.Blood *= T.BloodKeep;
		Area.Care *= T.CareTownKeep;
		Area.bBloody = Area.Blood >= (Area.bBloody ? T.MoodLow : T.MoodHigh);
		Area.bCareful = Area.Care >= (Area.bCareful ? T.MoodLow : T.CareHigh);
		Area.Fear *= T.FearKeep;
		if (Area.Fear >= T.FearHigh && !Area.bPeak)
		{
			Area.bPeak = true;
			Say(FBCRippleOrder::EWhat::Guards, Index, 1);
		}
		else if (Area.Fear < T.FearLow && Area.bPeak)
		{
			Area.bPeak = false;
			Say(FBCRippleOrder::EWhat::Guards, Index, 0);
			FBCRippleAct Quiet;
			Quiet.Kind = EBCRippleKind::Guard;
			Quiet.Area = Index;
			Quiet.Hour = Now;
			Act(Quiet);
		}
		const int32 Need = CountIn(Index, BitOf(EBCRippleStage::Owing) | BitOf(EBCRippleStage::Gone) | BitOf(EBCRippleStage::Bereaved));
		if (Need >= T.NeedHigh && !Area.bNeed)
		{
			Area.bNeed = true;
			Say(FBCRippleOrder::EWhat::Relief, Index, 1);
		}
		else if (Need == 0 && Area.bNeed)
		{
			Area.bNeed = false;
			Say(FBCRippleOrder::EWhat::Relief, Index, 0);
		}
	}

	TSet<int32> Held;
	Held.Add(PendingCause);
	for (int32 Index = 0; Index < Areas.Num(); ++Index)
	{
		FAreaState& Area = Areas[Index];
		const bool bOn[4] = { Area.bPeak, Area.bNeed, Area.bBloody, Area.bCareful };
		for (int32 Mood = 0; Mood < 4; ++Mood)
		{
			// The deed that tipped it, for as long as it lasts.
			Area.By[Mood] = bOn[Mood] ? (Area.By[Mood] != 0 ? Area.By[Mood] : LatestIn(Index)) : 0;
			Held.Add(Area.By[Mood]);
		}
	}
	for (const FHouseState& State : Houses)
	{
		Held.Add(State.Cause);
	}
	for (const FTraceState& State : Traces)
	{
		Held.Add(State.Cause);
	}
	for (const FPlaceState& State : Places)
	{
		Held.Add(State.Cause);
	}
	for (int32 Index = 0; Index < Areas.Num(); ++Index)
	{
		Held.Add(LatestIn(Index));
	}
	// Only deeds that somebody still suffers from, or is glad of, are remembered here.
	for (auto It = Causes.CreateIterator(); It; ++It)
	{
		if (!Held.Contains(It.Key()))
		{
			It.RemoveCurrent();
		}
	}

	for (int32 Index = 0; Index < Printed.Num(); ++Index)
	{
		const FBCRippleSituation& Situation = Book->Situations[Index];
		if (Now - Printed[Index] >= Situation.Hours)
		{
			const FTest Found = Test(Situation.When);
			if (Found.bOk && Now >= Found.Since)
			{
				Printed[Index] = Now;
				Say(FBCRippleOrder::EWhat::News, Index);
			}
		}
	}
}

FBCRippleWeb::FTest FBCRippleWeb::Test(const FBCRippleWhen& When) const
{
	FTest Out;
	switch (When.Type)
	{
	case FBCRippleWhen::EType::House:
		if (Houses.IsValidIndex(When.Index) && (BitOf(Houses[When.Index].Stage) & When.Stages) != 0 && Houses[When.Index].Cause != 0)
		{
			Out.bOk = true;
			Out.Cause = Houses[When.Index].Cause;
			Out.Since = Houses[When.Index].Since;
		}
		break;
	case FBCRippleWhen::EType::Trace:
		if (Traces.IsValidIndex(When.Index) && Traces[When.Index].Cause != 0 && Book->Traces[When.Index].Steps.IsValidIndex(When.Step))
		{
			Out.bOk = true;
			Out.Cause = Traces[When.Index].Cause;
			Out.Since = Traces[When.Index].Since + Book->Traces[When.Index].Steps[When.Step];
		}
		break;
	case FBCRippleWhen::EType::Owner:
		for (int32 Index = 0; Index < Places.Num(); ++Index)
		{
			const FPlaceState& Place = Places[Index];
			if (Place.Owner > 0 && Place.Cause != 0 && (When.Index == INDEX_NONE || Book->Places[Index].Area == When.Index) && (!Out.bOk || Place.Hit > Out.Since))
			{
				Out.bOk = true;
				Out.Cause = Place.Cause;
				Out.Since = Place.Hit;
			}
		}
		break;
	case FBCRippleWhen::EType::Fear:
	case FBCRippleWhen::EType::Need:
	case FBCRippleWhen::EType::Blood:
	case FBCRippleWhen::EType::Care:
	{
		const int32 Mood = static_cast<int32>(When.Type) - static_cast<int32>(FBCRippleWhen::EType::Fear);
		for (int32 Index = 0; Index < Areas.Num() && !Out.bOk; ++Index)
		{
			if ((When.Index == INDEX_NONE || When.Index == Index) && Areas[Index].By[Mood] != 0)
			{
				Out.bOk = true;
				Out.Cause = Areas[Index].By[Mood];
			}
		}
		break;
	}
	default:
		break;
	}
	return Out;
}

// ---------------------------------------------------------------- face to face

void FBCRippleWeb::Choose(int32 Now, TFunctionRef<double(int32)> Near)
{
	const FBCRippleTuning& T = Book->Tuning;
	if (Pending != INDEX_NONE)
	{
		if (Now - PendingSince > T.WaitHours || !Test(Book->Returns[Pending].When).bOk)
		{
			Say(FBCRippleOrder::EWhat::Drop, Pending);
			Pending = INDEX_NONE;
			NextAt = Play + 4.0;
		}
		return;
	}
	if (Play < NextAt)
	{
		return;
	}
	// What the county thinks it is living through: killings, or robberies.
	double Blood = 0.0;
	double Care = 0.0;
	for (const FAreaState& Area : Areas)
	{
		Blood += Area.Blood;
		Care += Area.Care;
	}
	int32 Best = INDEX_NONE;
	int32 Why = 0;
	double Top = 0.0;
	for (int32 Index = 0; Index < Book->Returns.Num(); ++Index)
	{
		const FBCRippleReturn& Return = Book->Returns[Index];
		if (Used[Index] != INDEX_NONE || Return.Kind == LastKind)
		{
			continue;
		}
		const FTest Found = Test(Return.When);
		const FBCRippleCause* Cause = Found.bOk && Now >= Found.Since ? Causes.Find(Found.Cause) : nullptr;
		if (!Cause || Now - Cause->Hour < Return.After || Now - Cause->Hour > T.LinkHours)
		{
			continue;
		}
		const double Metres = Near(Index);
		if (Metres > 1500.0)
		{
			continue;
		}
		int32 Alike = 0;
		for (int32 Other = 0; Other < Used.Num(); ++Other)
		{
			Alike += Used[Other] != INDEX_NONE && Book->Returns[Other].Kind == Return.Kind ? 1 : 0;
		}
		const double Value = 1.0 + Return.Link - 0.9 * Alike + (Return.When.Type == FBCRippleWhen::EType::House ? T.HousePull : 0.0)
			+ (Return.When.Type == FBCRippleWhen::EType::Blood ? (Blood >= Care ? T.MoodPull : -T.MoodPull) : Return.When.Type == FBCRippleWhen::EType::Care ? (Care > Blood ? T.MoodPull : -T.MoodPull) : 0.0)
			+ (Found.Cause == LastCause ? -1.5 : 0.0) + (Return.Tone == LastTone ? -0.7 : 0.0)
			+ (Metres < 500.0 ? 1.0 : 0.0) - (Now - Cause->Hour) / T.LinkHours + 0.6 * Unit(Seed, static_cast<uint32>(Index * 31 + Now));
		if (Best == INDEX_NONE || Value > Top)
		{
			Top = Value;
			Best = Index;
			Why = Found.Cause;
		}
	}
	if (Best == INDEX_NONE)
	{
		NextAt = Play + 3.0;
		return;
	}
	Pending = Best;
	PendingCause = Why;
	PendingSince = Now;
	Say(FBCRippleOrder::EWhat::Raise, Best);
}

void FBCRippleWeb::Returned(int32 Return, int32 Now, bool bMet, bool bMended, bool bWorse)
{
	const FBCRippleTuning& T = Book->Tuning;
	const FBCRippleReturn& Data = Book->Returns[Return];
	const int32 Cause = Pending == Return ? PendingCause : Test(Data.When).Cause;
	Say(FBCRippleOrder::EWhat::Drop, Return);
	if (Pending == Return)
	{
		Pending = INDEX_NONE;
	}
	if (!bMet)
	{
		NextAt = Play + 20.0;
		return;
	}
	Used[Return] = Now;
	LastKind = Data.Kind;
	LastTone = Data.Tone;
	LastCause = Cause;
	NextAt = Play + T.PauseMin + static_cast<double>(Hash(Seed, static_cast<uint32>(Return * 13 + Now)) % static_cast<uint32>(T.PauseMax - T.PauseMin));
	if (Data.When.Type == FBCRippleWhen::EType::House && Houses.IsValidIndex(Data.When.Index))
	{
		if (bMended)
		{
			Help(Data.When.Index, 0.5, Cause, Now);
		}
		if (bWorse)
		{
			Pinch(Data.When.Index, 0.3, Cause);
		}
	}
}

// ---------------------------------------------------------------- the dead, and the floors

void FBCRippleWeb::Died(FName Who, int32 Now, int32 Area, int32 Left)
{
	const FBCRippleTuning& T = Book->Tuning;
	const int32 Due = Now + (Left < T.People ? Whole(T.StandFast) : Whole(T.StandMin) + static_cast<int32>(Hash(Seed, static_cast<uint32>(Now * 3 + Stands.Num())) % static_cast<uint32>(T.StandMax - T.StandMin)));
	if (FBCRippleStand* Old = Stands.FindByPredicate([Who](const FBCRippleStand& Item) { return Item.Who == Who; }))
	{
		++Old->Generation;
		Old->Due = Due;
		return;
	}
	FBCRippleStand& Added = Stands.AddDefaulted_GetRef();
	Added.Who = Who;
	Added.Area = Area;
	Added.Due = Due;
}

void FBCRippleWeb::Floors(int32 Now, TArray<FBCRippleView>& View)
{
	const FBCRippleTuning& T = Book->Tuning;
	for (const FBCRippleArea& Area : Book->Areas)
	{
		for (int32 Need = 0; Need < static_cast<int32>(EBCRippleNeed::Count); ++Need)
		{
			const TArray<int32>& Givers = Area.Needs[Need];
			bool bAllShut = true;
			bool bAllDear = Need == static_cast<int32>(EBCRippleNeed::Food);
			for (const int32 Index : Givers)
			{
				bAllShut &= View[Index].bShut;
				bAllDear &= View[Index].bShut || View[Index].Price > T.PriceCap;
			}
			if (!bAllShut && !bAllDear)
			{
				continue;
			}
			int32 Best = INDEX_NONE;
			int32 Oldest = -1;
			for (const int32 Index : Givers)
			{
				// A door that is shut for reasons of its own, such as a mission, comes last.
				const int32 Age = Places[Index].Hit < 0 ? Whole(T.FloorHours) : Now - Places[Index].Hit;
				if (Age >= T.FloorHours && Age > Oldest)
				{
					Oldest = Age;
					Best = Index;
				}
			}
			if (Best != INDEX_NONE)
			{
				Say(FBCRippleOrder::EWhat::Restore, Best);
				View[Best].bShut = false;
				View[Best].Price = 100;
				Places[Best].Cash = FMath::Max(Places[Best].Cash, T.Fresh);
			}
		}

		double Value = 0.0;
		int32 LastRefill = MIN_int32;
		for (const int32 Index : Area.Places)
		{
			LastRefill = FMath::Max(LastRefill, Places[Index].Refill);
		}
		// Something modest: enough to be worth the trouble, never the big safe again.
		int32 Pick = INDEX_NONE;
		double Most = 0.0;
		int32 Dark = 0;
		int32 Longest = INDEX_NONE;
		int32 LongestAge = -1;
		for (const int32 Index : Area.Places)
		{
			const int32 Age = Now - Places[Index].Hit;
			const double Worth = Book->Places[Index].Value;
			if (View[Index].bShut)
			{
				++Dark;
				if (Places[Index].Hit >= 0 && Age > LongestAge)
				{
					LongestAge = Age;
					Longest = Index;
				}
			}
			if (Worth <= 0.0)
			{
				continue;
			}
			if (!View[Index].bShut && View[Index].Full <= Now)
			{
				Value += Worth;
			}
			else if (Worth >= Area.MinRob && Age >= T.RobAfter)
			{
				const double Score = Unit(Seed, static_cast<uint32>(Index + Now)) - Worth / Area.MinRob / 2.0;
				if (Pick == INDEX_NONE || Score > Most)
				{
					Most = Score;
					Pick = Index;
				}
			}
		}
		if (Dark > Area.Places.Num() * T.DarkMost && LongestAge >= T.DarkHours)
		{
			Say(FBCRippleOrder::EWhat::Restore, Longest);
			View[Longest].bShut = false;
		}
		if (Value < Area.MinRob && Pick != INDEX_NONE && Now - LastRefill >= T.RobEvery)
		{
			Places[Pick].Refill = Now;
			Say(FBCRippleOrder::EWhat::Refill, Pick);
			View[Pick].Full = Now;
			View[Pick].bShut = false;
		}
	}
}

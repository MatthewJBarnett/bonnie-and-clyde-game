#include "BCMindCore.h"
#include "BCMindUtil.h"

// The same as src/content/minds/_engine.mjs. Every roll is taken in a statement of its own, so that both take them in the same order.
// Numbers: only + - * / and square root on double, so that a check against the other version can compare letter by letter.

namespace BCMind
{
	namespace
	{

		const TCHAR* const ThingNames[] = {TEXT("gun"), TEXT("car"), TEXT("motor"), TEXT("truck"), TEXT("still"), TEXT("tools"), TEXT("ring"), TEXT("stall"), TEXT("store"), TEXT("land")};
		const TCHAR* const SkillNames[] = {TEXT("hands"), TEXT("guns"), TEXT("wheels"), TEXT("charm")};

		struct FTill { const TCHAR* Type; int32 Cap; int32 Fill; double Guard; };
		const FTill TillTable[] = {{TEXT("store"), 5200, 900, .2}, {TEXT("cafe"), 4200, 800, .3}, {TEXT("garage"), 4800, 800, .2}, {TEXT("gunsmith"), 5200, 500, .8}, {TEXT("clothing"), 4600, 500, .2},
			{TEXT("speakeasy"), 9000, 1800, .9}, {TEXT("jewelry"), 52000, 2500, .8}, {TEXT("hotel"), 24000, 2200, .6}, {TEXT("mill"), 21000, 1500, .5}, {TEXT("bank"), 330000, 16000, 1.4}};


		bool OkCase(FName K, FName Type)
		{
			if (K == Word::Bank)
			{
				return Type == Word::Bank;
			}
			if (K == TEXT("safe"))
			{
				return Type == TEXT("jewelry") || Type == TEXT("hotel") || Type == TEXT("mill") || Type == TEXT("speakeasy");
			}
			return Type == TEXT("store") || Type == TEXT("cafe") || Type == TEXT("garage") || Type == TEXT("gunsmith") || Type == TEXT("clothing");
		}
	}

	// ---- words

	uint32 HashOf(uint32 A, uint32 B)
	{
		uint32 H = A * 0x85EBCA6Bu ^ (B + 0x9E3779B9u + (A << 6) + (A >> 2));
		H ^= H >> 15;
		H *= 0x2C1B3C6Du;
		H ^= H >> 12;
		H *= 0x297A2D39u;
		H ^= H >> 15;
		return H;
	}

	double Hash01(uint32 A, uint32 B)
	{
		return static_cast<double>(HashOf(A, B) & 0xFFFFFFu) / 16777216.0;
	}

	uint32 HashWord(const FString& Word)
	{
		const FString Lower = Word.ToLower();
		uint32 H = 0x811C9DC5u;
		for (int32 Index = 0; Index < Lower.Len(); ++Index)
		{
			H = (H ^ static_cast<uint32>(Lower[Index])) * 0x01000193u;
		}
		return H;
	}

	FWant ParseWant(const FString& Text)
	{
		static const TCHAR* const Names[] = {TEXT("cash"), TEXT("have"), TEXT("tally"), TEXT("case"), TEXT("crew"), TEXT("cool"), TEXT("even"), TEXT("took"), TEXT("sold"), TEXT("warned"), TEXT("paid"), TEXT("gone")};
		FWant Out;
		TArray<FString> Parts;
		Text.ParseIntoArray(Parts, TEXT(":"));
		if (Parts.Num() == 0)
		{
			return Out;
		}
		for (int32 Index = 0; Index < 12; ++Index)
		{
			if (Parts[0] == Names[Index])
			{
				Out.T = static_cast<EWant>(Index);
			}
		}
		if (Parts.Num() > 1)
		{
			if (Parts[1].IsNumeric())
			{
				Out.N = FCString::Atoi(*Parts[1]);
			}
			else
			{
				Out.K = FName(*Parts[1]);
			}
		}
		if (Parts.Num() > 2)
		{
			Out.N = FCString::Atoi(*Parts[2]);
		}
		return Out;
	}

	int32 ThingBit(FName Thing)
	{
		for (int32 Index = 0; Index < 10; ++Index)
		{
			if (Thing == ThingNames[Index])
			{
				return 1 << Index;
			}
		}
		return 0;
	}

	bool ParseDo(const FString& Text, EDo& Out)
	{
		static const TCHAR* const Names[] = {TEXT("gain"), TEXT("straight"), TEXT("contest"), TEXT("lift"), TEXT("con"), TEXT("strip"), TEXT("dice"), TEXT("borrow"), TEXT("route"), TEXT("book"), TEXT("envelope"), TEXT("trade"),
			TEXT("buy"), TEXT("steal"), TEXT("scout"), TEXT("recruit"), TEXT("hide"), TEXT("court"), TEXT("person"), TEXT("votes"), TEXT("ink"), TEXT("clue"), TEXT("patrol"), TEXT("column"), TEXT("feed"), TEXT("peace"),
			TEXT("beat"), TEXT("shoot"), TEXT("inform"), TEXT("warn"), TEXT("repay"), TEXT("ambush"), TEXT("leave"), TEXT("rob"), TEXT("hijack"), TEXT("shift")};
		for (int32 Index = 0; Index < 36; ++Index)
		{
			if (Text == Names[Index])
			{
				Out = static_cast<EDo>(Index);
				return true;
			}
		}
		return false;
	}

	EWho ParseWho(const FString& Text)
	{
		static const TCHAR* const Names[] = {TEXT("all"), TEXT("job"), TEXT("crook"), TEXT("law"), TEXT("fence"), TEXT("gambler"), TEXT("killer"), TEXT("corn"), TEXT("numbers"), TEXT("forger")};
		for (int32 Index = 0; Index < 10; ++Index)
		{
			if (Text == Names[Index])
			{
				return static_cast<EWho>(Index);
			}
		}
		return EWho::All;
	}

	int32 SkillIndex(const FString& Text)
	{
		for (int32 Index = 0; Index < SkillCount; ++Index)
		{
			if (Text == SkillNames[Index])
			{
				return Index;
			}
		}
		return -1;
	}

	const TCHAR* WhyName(EWhy Why)
	{
		static const TCHAR* const Names[] = {TEXT("it is what they want"), TEXT("they are broke"), TEXT("the law is after them"), TEXT("a score to settle"), TEXT("somebody who can be robbed"), TEXT("somebody worth a reward"),
			TEXT("a friend in danger"), TEXT("a debt"), TEXT("it is too hot")};
		return Names[static_cast<int32>(Why)];
	}

	const TCHAR* MoodName(EMood Mood)
	{
		static const TCHAR* const Names[] = {TEXT(""), TEXT("poor"), TEXT("rich"), TEXT("age"), TEXT("jail"), TEXT("wed"), TEXT("fright"), TEXT("grief")};
		return Names[static_cast<int32>(Mood)];
	}

	EMood ParseMood(const FString& Text)
	{
		for (int32 Index = 1; Index < 8; ++Index)
		{
			if (Text == MoodName(static_cast<EMood>(Index)))
			{
				return static_cast<EMood>(Index);
			}
		}
		return EMood::None;
	}

	ESort ParseSort(const FString& Text)
	{
		return Text == TEXT("money") ? ESort::Money : Text == TEXT("give") ? ESort::Give : Text == TEXT("stage") ? ESort::Stage : Text == TEXT("crook") ? ESort::Crook : ESort::Own;
	}

	FString Money(int32 Cents)
	{
		if (Cents < 2000 && Cents % 100 != 0)
		{
			const int32 Size = FMath::Abs(Cents);
			return FString::Printf(TEXT("$%s%d.%02d"), Cents < 0 ? TEXT("-") : TEXT(""), Size / 100, Size % 100);
		}
		const int32 Whole = Fl(Cents / 100.0 + 0.5);
		return Whole >= 1000 ? FString::Printf(TEXT("$%d,%03d"), Whole / 1000, Whole % 1000) : FString::Printf(TEXT("$%d"), Whole);
	}

	// ---- the start

	void FCore::Init(uint32 InSeed, const FContent* InContent, double Hours)
	{
		Content = InContent;
		Seed = InSeed;
		Now = Hours;
		Methods = InContent->Methods;
		Places.Reset();
		PlaceBy.Reset();
		Minds.Reset();
		MindBy.Reset();
		News.Reset();
		TownRob.Reset();
		Watch.Reset();
		Fame.Reset();
		NextNews = 1;
		LastBank = LastBlood = LastTurn = LastNew = LastLeft = LastTruck = -1.0e9;
		DayDone = Fl(Hours / 24.0) - 1;
		MadeUp = 0;
		Tills = 0;
		Strays = 0;
		Election = Fl(Hours / 24.0) + 75;
		for (int32 Index = 0; Index < Methods.Num(); ++Index)
		{
			FMethod& D = Methods[Index];
			D.Hash = HashWord(D.Id.ToString());
			if (D.Id == TEXT("work"))
			{
				WorkMethod = Index;
			}
			if (D.Id == TEXT("odd_jobs"))
			{
				OddMethod = Index;
			}
		}
	}

	void FCore::AddPlace(FName Id, const FString& Name, FName Type, double X, double Z, const FString& Said)
	{
		FPlace& P = Places.AddDefaulted_GetRef();
		P.Id = Id;
		P.Name = Name;
		P.Said = Said.IsEmpty() ? Name : Said;
		P.Type = Type;
		P.X = X;
		P.Z = Z;
		for (const FTill& Till : TillTable)
		{
			if (Type == Till.Type)
			{
				P.Cash = P.Cap = Till.Cap;
				P.Fill = Till.Fill;
				P.Guard = Till.Guard;
			}
		}
		PlaceBy.Add(Id, Places.Num() - 1);
	}

	void FCore::PlacesDone()
	{
		for (FPlace& P : Places)
		{
			double Best = 1.0e18;
			for (const FPlace& Town : Places)
			{
				if (Town.Type == TEXT("town"))
				{
					const double D = (P.X - Town.X) * (P.X - Town.X) + (P.Z - Town.Z) * (P.Z - Town.Z);
					if (D < Best)
					{
						Best = D;
						P.Town = Town.Id;
					}
				}
			}
		}
		for (FMethod& D : Methods)
		{
			D.Places.Reset();
			for (int32 Index = 0; Index < Places.Num(); ++Index)
			{
				const FName Type = Places[Index].Type;
				const bool bFits = D.At == EAt::Away ? Type == TEXT("hotel") || Type == TEXT("motel") || Type == TEXT("camp") : D.At == EAt::Types && D.Types.Contains(Type);
				if (bFits)
				{
					D.Places.Add(Index);
				}
			}
		}
	}

	int32 FCore::PlaceIndex(FName Id) const
	{
		const int32* Found = PlaceBy.Find(Id);
		return Found ? *Found : -1;
	}

	int32 FCore::AmbitionIndex(FName Id) const
	{
		for (int32 Index = 0; Index < Content->Ambitions.Num(); ++Index)
		{
			if (Content->Ambitions[Index].Id == Id)
			{
				return Index;
			}
		}
		return Id == TEXT("content") ? 0 : AmbitionIndex(TEXT("content"));
	}

	FMind& FCore::Add(const FSeed& From)
	{
		const uint32 H = Seed ^ HashWord(From.Id.ToString());
		const int32 Home = FMath::Max(0, PlaceIndex(From.HomePlace));
		FMind& M = *Minds.Add_GetRef(MakeUnique<FMind>());
		M.Index = Minds.Num() - 1;
		MindBy.Add(From.Id, M.Index);
		M.Id = From.Id;
		M.Name = From.Name;
		M.Look = From.Look;
		M.bFemale = From.bFemale;
		M.Age = From.Age;
		M.Seed = H;
		M.Side = From.Side;
		M.X = From.HomeX;
		M.Z = From.HomeZ;
		M.Home = Home;
		M.Town = Places[Home].Town;
		M.Haunt = PlaceIndex(From.Haunt);
		M.Job = From.Job.IsNone() ? -1 : PlaceIndex(From.Job);
		for (int32 K = 0; K < TraitCount; ++K)
		{
			M.T[K] = Clamp(From.Traits[K] + (Hash01(H, 20 + K) - .5) * .16, .03, .97);
		}
		for (int32 K = 0; K < SkillCount; ++K)
		{
			M.S[K] = Clamp(From.Skills[K] + (Hash01(H, 30 + K) - .5) * .1, .02, .98);
		}
		for (int32 K = 0; K < int32(TraitCount) + int32(SkillCount); ++K)
		{
			M.First[K] = K < TraitCount ? M.T[K] : M.S[K - TraitCount];
		}
		M.Cash = Fl(From.Cash * (.6 + .8 * Hash01(H, 40)));
		M.Has = From.Has;
		M.Tally = From.Tally;
		M.Feel = From.Feel;
		M.FeltFirst = From.Feel;
		M.Crew = From.Crew;
		M.Ambition = AmbitionIndex(From.Ambition);
		M.Love = From.Love;
		M.Lost = From.Lost;
		M.Mouths = From.Mouths;
		M.bWing = From.bWing;
		M.bBound = From.bBound;
		M.bNeeded = From.bNeeded;
		M.bResident = From.bResident;
		M.Made = From.Made;
		M.Bio = From.Bio;
		M.State = From.Day > 0 ? EState::Waiting : EState::Free;
		M.FromDay = From.Day;
		M.PX = M.FromX = M.X;
		M.PZ = M.FromZ = M.Z;
		M.Start = M.Arrive = M.Since = Now;
		M.Day = Fl(Now / 24.0);
		// Not everybody starts the story at page one.
		const FWant& First = AmbitionOf(M).Steps[0];
		if (First.T == EWant::Tally && First.N > 2 && Hash01(H, 41) < .5)
		{
			Count(M, First.K, Fl(Hash01(H, 42) * First.N * .5));
		}
		M.Until = Now + Hash01(H, 43) * 6.0;
		M.bBornCrook = From.Side == ESide::Crook;
		M.Born = static_cast<int32>(HashOf(H, 44) % 365u);
		for (int32 Index = 0; Index < Places.Num(); ++Index)
		{
			const FPlace& P = Places[Index];
			if (P.Cap && P.Town == M.Town && Hash01(H, Index + 50) < .5)
			{
				Know(M, EKnow::Till, P.Id, NAME_None, Fl(P.Cap * (.4 + .9 * Hash01(H, Index + 90))), .25, NAME_None);
			}
		}
		if (M.State == EState::Free)
		{
			Tell(M, TEXT("start"), FString(), NAME_None, 0, AmbitionOf(M).Id);
		}
		return M;
	}

	void FCore::FinishSetup()
	{
		// Who shot whose brother is different in every game.
		for (int32 Index = 0; Index < Minds.Num(); ++Index)
		{
			FMind& M = *Minds[Index];
			if (M.Lost.IsEmpty())
			{
				continue;
			}
			TArray<int32> Wings;
			for (const TUniquePtr<FMind>& Other : Minds)
			{
				if (Other->bWing && Other->State != EState::Waiting)
				{
					Wings.Add(Other->Index);
				}
			}
			if (Wings.Num() == 0)
			{
				continue;
			}
			const int32 At = Fl(Hash01(Seed, 77) * Wings.Num());
			const FMind& Killer = *Minds[Wings[At]];
			const FMind& Other = *Minds[Wings[(At + 1) % Wings.Num()]];
			const FName Lost(*M.Lost);
			int32 Knowing = 0;
			for (int32 J = 0; J < Minds.Num() && Knowing < 7; ++J)
			{
				FMind& W = *Minds[(J * 17 + Fl(Hash01(Seed, 78) * Minds.Num())) % Minds.Num()];
				if (&W == &M || &W == &Killer || &W == &Other || W.State != EState::Free || W.Town != M.Town)
				{
					continue;
				}
				++Knowing;
				Know(W, EKnow::Killer, Lost, Knowing % 4 == 3 ? Other.Id : Killer.Id, 0, .6, NAME_None);
			}
			M.Killer = Killer.Id;
		}
	}

	// ---- small things

	FMind* FCore::Find(FName Id) const
	{
		const int32* Found = Id.IsNone() ? nullptr : MindBy.Find(Id);
		return Found ? Minds[*Found].Get() : nullptr;
	}

	const FPlace* FCore::FindPlace(FName Id) const
	{
		const int32 Index = PlaceIndex(Id);
		return Index >= 0 ? &Places[Index] : nullptr;
	}

	double FCore::GetTill(FName Place) const
	{
		const FPlace* P = FindPlace(Place);
		return P && P->Cap ? static_cast<double>(P->Cash) / P->Cap : 1.0;
	}

	int32 FCore::Get(const FMind& M, FName K) const
	{
		for (const FTally& Item : M.Tally)
		{
			if (Item.K == K)
			{
				return Item.N;
			}
		}
		return 0;
	}

	void FCore::Count(FMind& M, FName K, int32 N)
	{
		for (FTally& Item : M.Tally)
		{
			if (Item.K == K)
			{
				Item.N += N;
				return;
			}
		}
		FTally& New = M.Tally.AddDefaulted_GetRef();
		New.K = K;
		New.N = N;
	}

	void FCore::ClearTally(FMind& M, FName K)
	{
		M.Tally.RemoveAll([K](const FTally& Item) { return Item.K == K; });
	}

	bool FCore::Owns(const FMind& M, FName Thing) const
	{
		return (M.Has & ThingBit(Thing)) != 0 || (Thing == TEXT("car") && (M.Has & (Motor | Truck)) != 0);
	}

	double FCore::Feels(const FMind& M, FName Id) const
	{
		for (const FFeeling& Item : M.Feel)
		{
			if (Item.Id == Id)
			{
				return Item.V;
			}
		}
		return 0.0;
	}

	void FCore::Like(FMind& M, FName Id, double D)
	{
		if (Id.IsNone() || Id == M.Id || D == 0.0)
		{
			return;
		}
		for (FFeeling& Item : M.Feel)
		{
			if (Item.Id == Id)
			{
				Item.V = Clamp(Item.V + D, -100.0, 100.0);
				return;
			}
		}
		if (M.Feel.Num() >= 24)
		{
			int32 Weakest = 0;
			for (int32 Index = 1; Index < M.Feel.Num(); ++Index)
			{
				if (FMath::Abs(M.Feel[Index].V) < FMath::Abs(M.Feel[Weakest].V))
				{
					Weakest = Index;
				}
			}
			M.Feel.RemoveAt(Weakest);
		}
		FFeeling& New = M.Feel.AddDefaulted_GetRef();
		New.Id = Id;
		New.V = Clamp(D, -100.0, 100.0);
	}

	void FCore::Drift(FMind& M, ETrait K, double D)
	{
		M.T[K] = Clamp(M.T[K] + D, .03, .97);
	}

	void FCore::Tell(FMind& M, FName Id, const FString& Other, FName Place, int32 InMoney, FName Ambition, int32 Extra)
	{
		const FTale* Tale = Content->Tales.Find(Id);
		const int32 Weight = Tale ? Tale->Weight : 10;
		if (Weight <= 20)
		{
			// Small things are told once a fortnight.
			for (const FEntry& Entry : M.Log)
			{
				if (Entry.Id == Id && Now - Entry.Hours < 360.0)
				{
					return;
				}
			}
		}
		FEntry& New = M.Log.AddDefaulted_GetRef();
		New.Hours = Now;
		New.Id = Id;
		New.Other = Other;
		New.Place = Place;
		New.M = InMoney;
		New.Weight = Weight;
		New.Ambition = Ambition;
		New.Extra = Extra;
		const FEntry Copy = New;
		if (M.Log.Num() > 24)
		{
			int32 Least = -1;
			for (int32 Index = 1; Index < M.Log.Num() - 2; ++Index)
			{
				if (Least < 0 || M.Log[Index].Weight < M.Log[Least].Weight)
				{
					Least = Index;
				}
			}
			M.Log.RemoveAt(Least);
		}
		if (OnTale)
		{
			OnTale(M, Copy);
		}
	}

	const FBelief* FCore::Belief(const FMind& M, EKnow K, FName About) const
	{
		for (const FBelief& B : M.Known)
		{
			if (B.K == K && B.About == About)
			{
				return &B;
			}
		}
		return nullptr;
	}

	FBelief* FCore::Know(FMind& M, EKnow K, FName About, FName Who, int32 Val, double Sure, FName From, double At)
	{
		const double When = At < 0.0 ? Now : At;
		for (FBelief& B : M.Known)
		{
			if (B.K != K || B.About != About || (K == EKnow::Killer && B.Who != Who))
			{
				continue;
			}
			if (K == EKnow::Killer)
			{
				B.Sure = FMath::Min(1.0, B.Sure + Sure * .5);
				B.At = When;
				return &B;
			}
			if (When < B.At || (K == EKnow::Job && B.Who == Word::Me && When - B.At < 48.0) || (Sure < B.Sure * .6 && When - B.At < 72.0))
			{
				return nullptr;
			}
			B.Who = Who;
			B.Val = Val;
			B.Sure = Sure;
			B.From = From;
			B.At = When;
			return &B;
		}
		if (M.Known.Num() >= 14)
		{
			const auto Worth = [](const FBelief& B) { return B.At + B.Sure * 200.0 + (B.K == EKnow::Killer ? 1.0e6 : 0.0); };
			int32 Least = 0;
			for (int32 Index = 1; Index < M.Known.Num(); ++Index)
			{
				if (Worth(M.Known[Index]) < Worth(M.Known[Least]))
				{
					Least = Index;
				}
			}
			M.Known.RemoveAt(Least);
		}
		FBelief& New = M.Known.AddDefaulted_GetRef();
		New.K = K;
		New.About = About;
		New.Who = Who;
		New.Val = Val;
		New.Sure = Sure;
		New.From = From;
		New.At = When;
		return &New;
	}

	void FCore::Urge(FMind& M, EWant K, FName Who, double Worth, double Days)
	{
		for (FUrge& U : M.Urges)
		{
			if (U.K == K && U.Who == Who)
			{
				U.Worth = FMath::Max(U.Worth, Worth);
				return;
			}
		}
		if (M.Urges.Num() >= 3)
		{
			return;
		}
		FUrge& New = M.Urges.AddDefaulted_GetRef();
		New.K = K;
		New.Who = Who;
		New.Worth = Worth;
		New.Until = Now + Days * 24.0;
		if (!M.Go)
		{
			M.Plan.Reset();
		}
	}

	double FCore::Desperate(const FMind& M) const
	{
		return Clamp((400.0 - M.Cash) / 2200.0, 0.0, 1.0) + (M.Cash < 100 ? .12 * M.Mouths : 0.0);
	}

	double FCore::Far(const FMind& M, double X, double Z) const
	{
		// Hours at 60 game seconds a second: 1.35 m/s on foot, 11 in a car, 7 on somebody's truck or the train.
		const double DX = X - M.PX;
		const double DZ = Z - M.PZ;
		const double D = FMath::Sqrt(DX * DX + DZ * DZ) * 1.25;
		return D < 400.0 ? D / 81.0 : (M.Has & (Car | Motor | Truck)) ? D / 660.0 + .1 : D / 420.0 + 1.0;
	}

	void FCore::Where(const FMind& M, double Hours, double& OutX, double& OutZ) const
	{
		const double Part = M.Arrive > M.Start ? Clamp((Hours - M.Start) / (M.Arrive - M.Start), 0.0, 1.0) : 1.0;
		OutX = M.FromX + (M.PX - M.FromX) * Part;
		OutZ = M.FromZ + (M.PZ - M.FromZ) * Part;
	}

	// ---- choosing

	bool FCore::Fits(const FMind& M, const FMethod& D) const
	{
		if (D.Risk > 0.0 && D.Wrong > .5 && (M.bBound || M.bNeeded))
		{
			return false;
		}
		switch (D.Who)
		{
		case EWho::All: return true;
		case EWho::Job: return M.Job >= 0;
		case EWho::Crook: return M.Side == ESide::Crook || (M.Side == ESide::Fence && D.Wrong < 1.2) || (!M.bBound && M.Side == ESide::Citizen && !M.bNeeded && MayTurn() && (!M.bResident || Strays < 4));
		case EWho::Law: return M.Side == ESide::Law;
		case EWho::Fence: return M.Side == ESide::Fence;
		case EWho::Gambler: return M.T[Patience] < .42 && M.T[Greed] > .5 && !M.bBound;
		case EWho::Killer: return M.bBlood && M.T[Nerve] > .5 && !M.bBound && !M.bNeeded;
		case EWho::Corn: return Is(M, TEXT("county")) || (M.Has & Still);
		case EWho::Forger: return Is(M, TEXT("presses"));
		case EWho::Numbers: return Is(M, TEXT("numbers")) || Get(M, TEXT("runners")) > 0;
		}
		return false;
	}

	double FCore::RiskOf(const FMind& M, int32 Method, const FPlace* P) const
	{
		// What the trade says, what happened to them before, and what they think they know about the place.
		const FMethod& D = Methods[Method];
		if (D.Risk <= 0.0)
		{
			return 0.0;
		}
		double N = 0.0;
		double Bad = 0.0;
		for (const FTry& Try : M.Tries)
		{
			if (Try.Method == Method)
			{
				N = Try.N;
				Bad = Try.Bad;
			}
		}
		double R = (D.Risk * 4.0 + Bad) / (4.0 + N);
		if (D.Skill >= 0)
		{
			R *= 1.3 - .7 * M.S[D.Skill];
		}
		if (P && D.Aim == 1)
		{
			const FBelief* K = Belief(M, EKnow::Job, P->Id);
			R *= 1.0 + .35 * P->Guard + (K && Now - K->At < 240.0 ? .8 : 0.0);
		}
		return FMath::Min(.9, R * (1.0 + .12 * M.Heat));
	}

	double FCore::Limit(const FMind& M) const
	{
		return FMath::Max(0.0, (1.0 - M.T[Conscience]) * 2.9 + Desperate(M) * (1.25 - M.T[Conscience]) + (M.Side == ESide::Citizen ? -.55 : 0.0));
	}

	int32 FCore::Pick(FMind& M, int32 Method, bool bSure)
	{
		if (bSure || !bMemo)
		{
			return Search(M, Methods[Method], bSure);
		}
		if (Memo[Method] == -3)
		{
			Memo[Method] = Search(M, Methods[Method], bSure);
		}
		return Memo[Method];
	}

	/** The best place for it that this person knows of. -1 is home, -2 there is none. */
	int32 FCore::Search(const FMind& M, const FMethod& D, bool bSure) const
	{
		switch (D.At)
		{
		case EAt::Work: return M.Job;
		case EAt::Home: return -1;
		case EAt::Haunt:
		case EAt::Town:
		case EAt::Who:
		case EAt::Love: return M.Haunt;
		default: break;
		}
		int32 Best = -2;
		double Score = -1.0e18;
		for (const int32 Index : D.Places)
		{
			const FPlace& P = Places[Index];
			if ((D.At == EAt::Away && P.Town == M.Town) || (Index == M.Job && D.Aim && D.Wrong > 1.0))
			{
				continue;
			}
			double S = -Far(M, P.X, P.Z) * 3.0 + Hash01(M.Seed, static_cast<uint32>(Index * 7) + D.Hash % 1000u + static_cast<uint32>(M.Plans)) * 4.0;
			if (D.Aim)
			{
				const FBelief* Job = Belief(M, EKnow::Job, P.Id);
				const FBelief* Till = Belief(M, EKnow::Till, P.Id);
				if (Job && Now - Job->At < (P.Type == Word::Bank ? 720.0 : 336.0))
				{
					continue;
				}
				const bool bFresh = Till && Till->Sure >= .6 && Now - Till->At <= 480.0;
				if (D.Aim == 1 && bSure && !bFresh)
				{
					continue;
				}
				if (D.Aim == 1 && bFresh)
				{
					S += 6.0;
				}
				const FBelief* Shut = Belief(M, EKnow::Shut, P.Id);
				if (Shut && Now - Shut->At < 48.0)
				{
					continue;
				}
				S += (Till ? Till->Val * FMath::Max(.4, Till->Sure) : P.Cap * .3) / (P.Type == Word::Bank ? 9000.0 : 500.0);
			}
			if (S > Score)
			{
				Score = S;
				Best = Index;
			}
		}
		return Best;
	}

	bool FCore::Met(const FMind& M, const FWant& W) const
	{
		switch (W.T)
		{
		case EWant::Cash: return M.Cash >= W.N;
		case EWant::Have: return Owns(M, W.K);
		case EWant::Tally: return Get(M, W.K) >= W.N;
		case EWant::Crew:
		{
			TArray<FMind*> With;
			Mates(M, With);
			return 1 + With.Num() + (!M.Ally.IsNone() && Now < M.AllyUntil ? 1 : 0) >= W.N;
		}
		case EWant::Cool: return M.Heat < W.N;
		case EWant::Case:
			for (const FBelief& B : M.Known)
			{
				if (B.K == EKnow::Till && B.Sure >= .6 && Now - B.At <= 480.0)
				{
					const FPlace* P = FindPlace(B.About);
					const FBelief* Job = Belief(M, EKnow::Job, B.About);
					if (P && OkCase(W.K, P->Type) && !(Job && Now - Job->At < 336.0))
					{
						return true;
					}
				}
			}
			return false;
		case EWant::Gone: return M.State == EState::Gone;
		default: break;
		}
		for (const FUrge& U : M.Urges)
		{
			if (U.K == W.T && U.Who == W.Who)
			{
				return false;
			}
		}
		return !(W.T == EWant::Even && !W.Who.IsNone() && M.Foe == W.Who);
	}

	FMind* FCore::Lender(const FMind& M) const
	{
		for (const FFeeling& F : M.Feel)
		{
			if (F.V > 25.0)
			{
				FMind* O = Find(F.Id);
				if (IsFree(O) && O->Cash > 3000 && O->T[Warmth] > .4)
				{
					return O;
				}
			}
		}
		return nullptr;
	}

	/** Backwards from what is wanted: every way to get it, and for every way what it needs first. Cost is a bad feeling: hours, fear, shame. */
	bool FCore::Solve(FMind& M, FWant W, int32 Deep, bool bCash, FWay& Out)
	{
		Out.Cost = 0.0;
		Out.Steps.Reset();
		if (Met(M, W))
		{
			return true;
		}
		if (Deep > 5)
		{
			return false;
		}
		if (W.T == EWant::Tally && W.K == TEXT("seat"))
		{
			W.K = TEXT("votes");
			W.N = Get(M, W.K) + 15;
		}
		bool bFound = false;
		const double Most = Limit(M);
		const double Fear = .2 + 1.6 * (1.0 - M.T[Nerve]);
		for (int32 Index = 0; Index < Methods.Num(); ++Index)
		{
			const FMethod& D = Methods[Index];
			const bool bGives = D.Gives.T == W.T && (D.Gives.K == W.K || W.T == EWant::Cash || W.T == EWant::Cool || (W.T == EWant::Have && W.K == TEXT("car") && D.Gives.K == TEXT("motor")));
			if (!bGives || !Fits(M, D) || (D.Min > 0.0 && M.S[D.Skill] < D.Min) || (bCash && W.T == EWant::Cash && D.Needs.Num()))
			{
				continue;
			}
			if ((D.Do == EDo::Leave && (Now - LastLeft < 600.0 || M.bNeeded || (M.bResident && Away() >= 4) || (Find(M.Spouse) && (Find(M.Spouse)->bBound || Find(M.Spouse)->bNeeded)))) || (M.bBound && (D.Do == EDo::Leave || D.Cost > 9500 || D.Gives.K == TEXT("ring"))) || (D.Do == EDo::Shoot && Now - LastBlood < 240.0)
				|| (M.bBlood && W.T == EWant::Even && W.Who == M.Foe && (D.Do == EDo::Peace || D.Do == EDo::Beat)))
			{
				continue;
			}
			const int32 Spot = Pick(M, Index, false);
			if (Spot == -2)
			{
				continue;
			}
			const FPlace* P = Spot >= 0 ? &Places[Spot] : nullptr;
			if (D.Wrong > Most)
			{
				if (!M.bBound && D.Wrong < Most + .7 && M.Side == ESide::Citizen)
				{
					Lure = Index;
				}
				continue;
			}
			double Y = (D.Lo + D.Hi) * .5;
			if (D.Do == EDo::Rob && W.T == EWant::Cash)
			{
				const FBelief* B = P ? Belief(M, EKnow::Till, P->Id) : nullptr;
				Y = (B ? static_cast<double>(B->Val) : P ? P->Cap * .4 : 1000.0) * Y * .01 / (D.bCrew ? 2.0 : 1.0);
			}
			else if (D.Do == EDo::Route)
			{
				Y *= FMath::Max(1, Get(M, TEXT("route")));
			}
			else if (D.Do == EDo::Book && W.T == EWant::Cash)
			{
				Y *= FMath::Max(1, Get(M, TEXT("runners")));
			}
			else if (D.Do == EDo::Dice)
			{
				Y *= .5 + M.T[Greed] * .5;
			}
			else if (D.bCrew)
			{
				Y *= .5;
			}
			if (D.Skill >= 0 && W.T == EWant::Cash && D.Do != EDo::Rob)
			{
				Y *= .6 + .8 * M.S[D.Skill];
			}
			const double Miss = W.T == EWant::Cash ? W.N - M.Cash : W.T == EWant::Tally ? W.N - Get(M, W.K) : W.T == EWant::Cool ? M.Heat - W.N : 1.0;
			double N = Clamp(FMath::CeilToDouble(Miss / (W.T == EWant::Cool ? .7 : FMath::Max(1.0, Y))), 1.0, 40.0);
			if (D.bOnce)
			{
				N = 1.0;
			}
			const double R = RiskOf(M, Index, P);
			const double Each = D.Hours * (.35 + .7 * (1.0 - M.T[Patience])) + R * D.Bad * Fear + D.Wrong * M.T[Conscience] * 9.0 + D.Low * M.T[Pride] * 5.0 + (P ? Far(M, P->X, P->Z) * .6 : 0.0);
			if ((D.Do == EDo::Borrow && (M.Why != EWhy::Need || M.Owes.Num() || !Lender(M))) || (D.Do == EDo::Shoot && M.Foe.IsNone()))
			{
				continue;
			}
			FWay Way;
			Way.Cost = Each * (N > 10.0 ? 10.0 + (N - 10.0) * .6 : N) * (.85 + .3 * Hash01(M.Seed, D.Hash ^ static_cast<uint32>(M.Plans >> 1)));
			bool bOk = true;
			for (const FWant& Need : D.Needs)
			{
				FWay First;
				if (!Solve(M, Need, Deep + 1, bCash || W.T == EWant::Cash, First))
				{
					bOk = false;
					break;
				}
				Way.Cost += First.Cost;
				Way.Steps.Append(First.Steps);
			}
			if (!bOk)
			{
				continue;
			}
			if (!bFound || Way.Cost < Out.Cost)
			{
				if (bFound)
				{
					SecondBest = Out.Steps.Last().Method;
				}
				FStep& Step = Way.Steps.AddDefaulted_GetRef();
				Step.Method = Index;
				Step.Place = Spot;
				Step.N = static_cast<int32>(N);
				Step.Who = W.Who;
				Step.W = W;
				Out = MoveTemp(Way);
				bFound = true;
			}
			else
			{
				SecondBest = Index;
			}
		}
		return bFound;
	}

	/** What matters most now? */
	double FCore::Choose(FMind& M)
	{
		const FAmbition& A = AmbitionOf(M);
		FWant W = A.Steps[M.Step];
		double Pressing = A.Drive;
		if (W.T == EWant::Even)
		{
			W.Who = M.Foe;
		}
		M.Why = EWhy::Ambition;
		const auto Set = [&W](EWant T, int32 N, FName Who) { W = FWant(); W.T = T; W.N = N; W.Who = Who; };
		if (M.Cash < 150)
		{
			const double Q = M.Cash < 0 ? 1.4 : .95;
			if (Q > Pressing)
			{
				Pressing = Q;
				Set(EWant::Cash, 900 + 500 * M.Mouths, NAME_None);
				M.Why = EWhy::Need;
			}
		}
		if (M.Heat > 1.1)
		{
			const double Q = M.Heat * .34 * (.5 + M.T[Patience]);
			if (Q > Pressing)
			{
				Pressing = Q;
				Set(EWant::Cool, 1, NAME_None);
				M.Why = EWhy::Heat;
			}
		}
		for (const FUrge& U : M.Urges)
		{
			if (U.Worth > Pressing)
			{
				Pressing = U.Worth;
				Set(U.K, 1, U.Who);
				M.Why = U.K == EWant::Even ? EWhy::Even : U.K == EWant::Took ? EWhy::Took : U.K == EWant::Sold ? EWhy::Sold : U.K == EWant::Warned ? EWhy::Warned : U.K == EWant::Paid ? EWhy::Paid : EWhy::Cool;
			}
		}
		M.Want = W;
		return Pressing;
	}

	void FCore::Think(FMind& M)
	{
		++M.Plans;
		const double Pressing = Choose(M);
		Lure = -1;
		SecondBest = -1;
		Memo.Init(-3, Methods.Num());
		bMemo = true;
		FWay Way;
		const bool bFound = Solve(M, M.Want, 0, false, Way);
		bMemo = false;
		M.Cost = bFound ? Way.Cost : -1.0;
		M.Second = SecondBest;
		const double Most = (400.0 + 900.0 * Pressing) * (.7 + .6 * M.T[Patience]);
		if (bFound && Way.Steps.Num() && Way.Cost < Most)
		{
			M.Plan = MoveTemp(Way.Steps);
			M.Stall = 0;
			if (Lure >= 0 && Roll(M) < (M.Why == EWhy::Ambition ? .04 : .35))
			{
				const int32 P = Pick(M, Lure, true);
				if (P >= 0)
				{
					Tell(M, TEXT("tempted"), FString(), Places[P].Id);
				}
				Drift(M, Conscience, .01);
			}
			return;
		}
		if (M.Why != EWhy::Ambition)
		{
			const FWant W = M.Want;
			M.Urges.RemoveAll([&W](const FUrge& U) { return U.K == W.T && U.Who == W.Who; });
			Plain(M, M.Why == EWhy::Need ? 3 : 1);
			return;
		}
		// No way that they can see, or dare. Work, and look again in some days; after a while let it go.
		Plain(M, 4);
		if (!M.bBound && !Is(M, TEXT("content")) && ++M.Stall >= 5)
		{
			TArray<FMind*> With;
			Mates(M, With);
			if (!With.ContainsByPredicate([&M](const FMind* O) { return O->Ambition == M.Ambition && O->Stall < 5; }))
			{
				GiveUp(M);
			}
		}
	}

	void FCore::Plain(FMind& M, int32 N)
	{
		FStep Step;
		Step.Method = Idle(M);
		Step.Place = Pick(M, Step.Method, true);
		Step.N = N;
		Step.W.T = EWant::Cash;
		Step.W.N = 1000000000;
		M.Plan.Reset();
		M.Plan.Add(Step);
	}

	bool FCore::Suits(const FMind& M, FName Id) const
	{
		const bool bCrook = M.Side == ESide::Crook || M.Side == ESide::Fence;
		if (Id == TEXT("straight")) { return bCrook && (M.T[Conscience] > .3 || M.JailUntil > 0.0); }
		if (Id == TEXT("big_job")) { return bCrook && M.T[Nerve] > .52; }
		if (Id == TEXT("west")) { return !M.bBound && !M.bNeeded && M.T[Warmth] > .2; }
		if (Id == TEXT("content")) { return M.T[Greed] < .75 || M.bBound; }
		if (Id == TEXT("watch")) { return M.T[Nerve] > .45 && !bCrook; }
		if (Id == TEXT("office") || Id == TEXT("choir")) { return M.S[Charm] > .5 && !bCrook; }
		if (Id == TEXT("sweetheart")) { return M.Spouse.IsNone() && !Sweet(M).IsNone(); }
		if (Id == TEXT("column_man")) { return M.T[Talk] > .5; }
		if (Id == TEXT("wheels")) { return !(M.Has & Motor); }
		if (Id == TEXT("shopkeeper") || Id == TEXT("respectable")) { return !(M.Has & Store); }
		if (Id == TEXT("flash")) { return M.T[Pride] > .45; }
		if (Id == TEXT("dallas_box")) { return bCrook && M.S[Hands] >= .6; }
		if (Id == TEXT("cell_debt")) { return bCrook && M.JailUntil > 0.0; }
		if (Id == TEXT("old_song") || Id == TEXT("headlines2")) { return bCrook && (M.Age >= 33 || M.JailUntil > 0.0); }
		if (Id == TEXT("boss") || Id == TEXT("river_run") || Id == TEXT("presses")) { return bCrook; }
		if (Id == TEXT("house")) { return !M.Spouse.IsNone(); }
		if (Id == TEXT("cradle")) { return !M.Spouse.IsNone() && M.Age < 44; }
		if (Id == TEXT("headstone")) { return M.Mood == EMood::Grief; }
		if (Id == TEXT("far_town")) { return !M.bBound && !M.bNeeded; }
		if (Id == TEXT("hand_over") || Id == TEXT("memoir")) { return M.Age >= 38; }
		if (Id == TEXT("homestead")) { return !(M.Has & Land); }
		if (Id == TEXT("radio_voice") || Id == TEXT("band")) { return M.S[Charm] > .4; }
		return true;
	}

	FName FCore::Sweet(const FMind& M) const
	{
		if (!M.Love.IsNone() && IsFree(Find(M.Love)) && Feels(M, M.Love) > -20.0)
		{
			return M.Love;
		}
		FName Best;
		double Most = 0.0;
		for (const TUniquePtr<FMind>& Entry : Minds)
		{
			const FMind& O = *Entry;
			if (&O == &M || O.State != EState::Free || O.bBound || !O.Spouse.IsNone() || O.bFemale == M.bFemale || O.Town != M.Town || FMath::Abs(O.Age - M.Age) > 13)
			{
				continue;
			}
			const double V = Hash01(M.Seed, O.Seed % 9973u) + Feels(M, O.Id) * .01;
			if (V > Most)
			{
				Most = V;
				Best = O.Id;
			}
		}
		return Best;
	}

	void FCore::Chapter(FMind& M, EMood Kind)
	{
		if (M.State != EState::Free || (M.bBound && Kind != EMood::Grief && Kind != EMood::Wed) || (M.Mood != EMood::None && Kind < M.Mood))
		{
			return;
		}
		M.Mood = Kind;
		if (M.bBound)
		{
			return;
		}
		if (Is(M, TEXT("content")))
		{
			M.RestUntil = FMath::Min(M.RestUntil, Now + 72.0);
		}
		else if ((Kind == EMood::Grief || Kind == EMood::Fright) && Roll(M) < .55 - .35 * M.T[Patience])
		{
			Tell(M, TEXT("changed"));
			Drift(M, Nerve, -.02);
			Next(M, M.Ambition, true);
		}
	}

	/** Which kind of wish is like them. A crook goes on wanting what crooks want until something stops it. */
	double FCore::Leaning(const FMind& M, ESort Sort) const
	{
		const bool bCrook = M.Side == ESide::Crook || M.Side == ESide::Fence;
		switch (Sort)
		{
		case ESort::Money: return .9 * (M.T[Greed] - .5) + (bCrook ? .3 : 0.0);
		case ESort::Give: return .9 * ((M.T[Warmth] + M.T[Conscience]) * .5 - .5) - (bCrook ? .7 : 0.0);
		case ESort::Stage: return .9 * ((M.T[Pride] + M.T[Talk]) * .5 - .5) - (bCrook ? .3 : 0.0);
		case ESort::Crook: return bCrook ? 1.1 : -9.0;
		default: return .9 * (M.T[Patience] - .5) - (bCrook ? .4 : 0.0);
		}
	}

	void FCore::Next(FMind& M, int32 From, bool bNow)
	{
		const FAmbition& Old = Content->Ambitions[From];
		FChapter& Over = M.Did.AddDefaulted_GetRef();
		Over.Ambition = From;
		Over.Hours = Now;
		if (M.Did.Num() > 14)
		{
			M.Did.RemoveAt(0);
		}
		const uint32 Goals = static_cast<uint32>(M.Did.Num());
		const bool bCrook = M.Side == ESide::Crook;
		const bool bLost = M.Step < Old.Steps.Num();
		if (Old.Id != TEXT("content") && !bNow && Hash01(M.Seed, 3000u + Goals) < (bLost ? .75 : bCrook ? .4 : .62))
		{
			// Between two goals most people have a quiet season.
			Turn(M, TEXT("content"));
			M.RestUntil = Now + 24.0 * (12.0 + 80.0 * Hash01(M.Seed, 3100u + Goals) * (.5 + M.T[Patience]));
			return;
		}
		FName Id;
		double Best = -1.0;
		const auto Look = [this, &M, &Old, &Id, &Best, Goals](FName Then, double Weight)
		{
			if (Then == Old.Id || Then == TEXT("content") || !Suits(M, Then))
			{
				return;
			}
			const int32 Index = AmbitionIndex(Then);
			if (M.Did.ContainsByPredicate([this, Index](const FChapter& X) { return X.Ambition == Index && Now - X.Hours < 24.0 * 540.0; }))
			{
				return;
			}
			const double V = Weight + Hash01(M.Seed, HashWord(Then.ToString()) + Goals * 7u) + Leaning(M, Content->Ambitions[Index].Sort);
			if (V > Best)
			{
				Best = V;
				Id = Then;
			}
		};
		const TArray<FName>& After = Content->Chapters[static_cast<int32>(M.Mood)];
		for (const FName Then : After)
		{
			Look(Then, 1.0);
		}
		if (Id.IsNone())
		{
			for (const FName Then : Old.Then)
			{
				Look(Then, .3);
			}
			for (const FName Then : Content->Ambitions[AmbitionIndex(TEXT("content"))].Then)
			{
				Look(Then, 0.0);
			}
			for (const FAmbition& A : Content->Ambitions)
			{
				if (!A.bLate)
				{
					Look(A.Id, -.4);
				}
			}
		}
		if (Id.IsNone())
		{
			Turn(M, TEXT("content"));
			M.RestUntil = Now + 24.0 * 60.0;
			return;
		}
		const EMood Why = After.Contains(Id) ? M.Mood : EMood::None;
		Turn(M, Id);
		if (Why != EMood::None)
		{
			M.Mood = EMood::None;
		}
		Tell(M, Why != EMood::None ? FName(*(FString(TEXT("next_")) + MoodName(Why))) : FName(TEXT("next")), FString(), NAME_None, 0, Id);
	}

	void FCore::Turn(FMind& M, FName Id)
	{
		M.Ambition = AmbitionIndex(Id);
		M.Step = 0;
		M.Stall = 0;
		M.Since = Now;
		if (Id == TEXT("straight") || Id == TEXT("content"))
		{
			Quit(M);
		}
		M.Plan.Reset();
		for (const FWant& Step : AmbitionOf(M).Steps)
		{
			if (Step.T == EWant::Tally)
			{
				ClearTally(M, Step.K);
			}
		}
		if (Id == TEXT("sweetheart"))
		{
			M.Love = Sweet(M);
			if (Feels(M, M.Love) < 20.0)
			{
				Like(M, M.Love, 25.0);
			}
		}
	}

	void FCore::GiveUp(FMind& M)
	{
		const int32 From = M.Ambition;
		Tell(M, TEXT("gave_up"), FString(), NAME_None, 0, Content->Ambitions[From].Id);
		Drift(M, Pride, -.05);
		Next(M, From);
	}

	void FCore::Advance(FMind& M)
	{
		const FAmbition& A = AmbitionOf(M);
		if (A.Id == TEXT("content") && !M.bBound)
		{
			if (Now >= M.RestUntil)
			{
				Next(M, M.Ambition);
			}
			return;
		}
		while (M.Step < A.Steps.Num() && (A.Steps[M.Step].T == EWant::Even ? M.Foe == TEXT("done") : Met(M, A.Steps[M.Step])))
		{
			++M.Step;
			M.Plan.Reset();
			M.Stall = 0;
			M.Since = Now;
		}
		if (M.Step < A.Steps.Num())
		{
			return;
		}
		if (M.bBound)
		{
			// Missions need them as they are: they go on trying, and never quite get there.
			M.Step = A.Steps.Num() - 1;
			const FWant& Last = A.Steps[M.Step];
			if (Last.T == EWant::Tally)
			{
				Count(M, Last.K, -Get(M, Last.K));
			}
			return;
		}
		if (A.Id != TEXT("content") && A.Id != TEXT("sweetheart"))
		{
			Tell(M, TEXT("won"), FString(), NAME_None, M.Cash, A.Id);
			if (M.Cash > 30000 && M.Mood == EMood::None && !M.Log.ContainsByPredicate([](const FEntry& E) { return E.Id == TEXT("next_rich"); }))
			{
				M.Mood = EMood::Rich;
			}
		}
		Next(M, M.Ambition);
	}

	// ---- doing

	void FCore::Begin(FMind& M)
	{
		const int32 ToDay = Fl(Now / 24.0);
		const double Hour = Now - ToDay * 24.0;
		if (!M.Plan.Num())
		{
			Think(M);
		}
		if (!M.Plan.Num())
		{
			Rest(M, Now + 8.0);
			return;
		}
		const int32 Index = M.Plan[0].Method;
		const FMethod& D = Methods[Index];
		const FTry* Try = M.Tries.FindByPredicate([Index](const FTry& Item) { return Item.Method == Index; });
		if (D.Gap > 0.0 && Try && Now - Try->Last < D.Gap)
		{
			// Not every day. In between they work, or rest when they can afford it.
			if (M.Job < 0 && ((M.Has & Stall) || M.Cash > 6000))
			{
				Rest(M, FMath::Min(Now + 10.0, Try->Last + D.Gap));
				return;
			}
			FStep Work;
			Work.Method = Idle(M);
			Work.Place = Pick(M, Work.Method, true);
			Work.W.T = EWant::Cash;
			Work.W.N = 1000000000;
			M.Plan.Insert(Work, 0);
			Begin(M);
			return;
		}
		if (D.Aim == 1)
		{
			M.Plan[0].Place = Pick(M, Index, true);
			if (M.Plan[0].Place == -2)
			{
				M.Plan.Reset();
				Rest(M, Now + 4.0);
				return;
			}
		}
		const double A = D.When == EWhen::Day ? 8.0 : D.When == EWhen::Evening ? 18.0 : D.When == EWhen::Night ? 22.0 : 0.0;
		const double B = D.When == EWhen::Day ? 17.0 : D.When == EWhen::Evening ? 22.0 : D.When == EWhen::Night ? 28.0 : 24.0;
		const double T = D.When == EWhen::Night && Hour < 4.0 ? Hour + 24.0 : Hour;
		if (T < A || T >= B)
		{
			const double At = ToDay * 24.0 + A + (T >= B ? 24.0 : 0.0) + Hash01(M.Seed, static_cast<uint32>(ToDay * 13 + Index)) * 1.2;
			// Until then: an evening among people, or bed.
			if (Hour >= 16.0 && Hour < 21.0 && M.Haunt >= 0 && At - Now > 2.0)
			{
				M.Go = 2;
				Walk(M, M.Haunt);
				M.Until = FMath::Min(At, FMath::Max(M.Arrive + 1.5, Now + 3.0));
			}
			else
			{
				Rest(M, FMath::Min(At, Now + (Hour < 7.0 || Hour >= 21.0 ? 10.0 : 5.0)));
			}
			return;
		}
		if (D.Do == EDo::Rob || D.bCrew)
		{
			for (const FName Id : M.Crew)
			{
				FMind* O = Find(Id);
				if (IsFree(O) && !(O->Go && !O->Lead.IsNone()))
				{
					O->Lead = M.Id;
				}
			}
		}
		M.Go = 1;
		if (D.At == EAt::Home)
		{
			M.At = -1;
			WalkTo(M, M.X, M.Z);
		}
		else if (D.At == EAt::Who || D.At == EAt::Love)
		{
			const FMind* O = Find(D.At == EAt::Love ? M.Love : M.Plan[0].Who);
			Walk(M, O && O->At >= 0 ? O->At : M.Haunt);
		}
		else
		{
			Walk(M, M.Plan[0].Place);
		}
		M.Until = M.Arrive + D.Hours;
	}

	void FCore::Walk(FMind& M, int32 Place)
	{
		WalkTo(M, Places[Place].X, Places[Place].Z);
		M.At = Place;
	}

	void FCore::WalkTo(FMind& M, double X, double Z)
	{
		M.Start = Now;
		M.Arrive = Now + Far(M, X, Z);
		M.FromX = M.PX;
		M.FromZ = M.PZ;
		M.PX = X;
		M.PZ = Z;
	}

	void FCore::Rest(FMind& M, double Until)
	{
		M.Go = 0;
		M.At = -1;
		WalkTo(M, M.X, M.Z);
		M.Until = FMath::Max(Until, Now + 1.0);
	}

	void FCore::Finish(FMind& M)
	{
		M.Go = 0;
		if (!M.Plan.Num())
		{
			return;
		}
		FStep S = M.Plan[0];
		const FMethod& D = Methods[S.Method];
		FPlace* P = M.At >= 0 ? &Places[M.At] : nullptr;
		if (P)
		{
			Crowd(M, *P);
		}
		const int32 R = Act(M, S, D, P);
		if (D.Risk > 0.0 || D.Gap > 0.0)
		{
			FTry* Try = M.Tries.FindByPredicate([&S](const FTry& Item) { return Item.Method == S.Method; });
			if (!Try)
			{
				Try = &M.Tries.AddDefaulted_GetRef();
				Try->Method = S.Method;
			}
			Try->Last = Now;
			Try->N += 1.0;
			if (R == 2)
			{
				Try->Bad += 1.0;
			}
			if (Try->N > 30.0)
			{
				Try->N = 15.0;
				Try->Bad *= .5;
			}
		}
		if (M.State != EState::Free)
		{
			return;
		}
		if (R == 0)
		{
			--S.N;
		}
		if (R != 0 || S.N <= 0 || ((S.W.T != EWant::Cash || S.W.N < 100000000) && Met(M, S.W)))
		{
			if (R == 0)
			{
				if (M.Plan.Num())
				{
					M.Plan.RemoveAt(0);
				}
			}
			else
			{
				M.Plan.Reset();
			}
		}
		else if (M.Plan.Num())
		{
			M.Plan[0].N = S.N;
		}
		if (M.Why == EWhy::Need && M.Cash >= 900)
		{
			M.Plan.Reset();
		}
		Advance(M);
	}
}

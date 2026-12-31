#include "BCAITypes.h"
#include "BCDataSubsystem.h"
#include "BCMindSubsystem.h"
#include "BCMindUtil.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"

// Content/Data/minds.json, residents.json and locations.json as BCMind::FCore wants them. The sums for residents are those of fromResident in _engine.mjs.

namespace BCMindJson
{
	using FJson = TSharedPtr<FJsonObject>;

	inline FString Str(const FJson& From, const TCHAR* Field)
	{
		FString Out;
		From->TryGetStringField(Field, Out);
		return Out;
	}

	inline FName Id(const FJson& From, const TCHAR* Field)
	{
		const FString Text = Str(From, Field);
		return Text.IsEmpty() ? FName() : FName(*Text);
	}

	inline double Num(const FJson& From, const TCHAR* Field, double Default = 0.0)
	{
		double Out = Default;
		From->TryGetNumberField(Field, Out);
		return Out;
	}

	inline int32 Whole(const FJson& From, const TCHAR* Field)
	{
		return FMath::RoundToInt32(Num(From, Field));
	}

	inline bool Flag(const FJson& From, const TCHAR* Field)
	{
		bool bOut = false;
		From->TryGetBoolField(Field, bOut);
		return bOut;
	}

	inline TArray<FString> Strings(const FJson& From, const TCHAR* Field)
	{
		TArray<FString> Out;
		From->TryGetStringArrayField(Field, Out);
		return Out;
	}

	inline FJson Sub(const FJson& From, const TCHAR* Field)
	{
		const FJson* Found = nullptr;
		return From->TryGetObjectField(Field, Found) ? *Found : FJson();
	}

	inline BCMind::FWant Want(const FJson& From)
	{
		BCMind::FWant Out;
		if (From.IsValid())
		{
			Out = BCMind::ParseWant(Str(From, TEXT("t")));
			Out.K = Id(From, TEXT("k"));
			Out.N = Whole(From, TEXT("n"));
		}
		return Out;
	}

	inline void Wants(const FJson& From, const TCHAR* Field, const TCHAR* Inner, TArray<BCMind::FWant>& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (From->TryGetArrayField(Field, Values))
		{
			for (const TSharedPtr<FJsonValue>& Value : *Values)
			{
				const FJson Object = Value->AsObject();
				if (Object.IsValid())
				{
					Out.Add(Want(Inner ? Sub(Object, Inner) : Object));
				}
			}
		}
	}

	/** {key: number} in the order of the file. */
	inline void Pairs(const FJson& From, const TCHAR* Field, TArray<TPair<FName, double>>& Out)
	{
		const FJson Object = Sub(From, Field);
		if (Object.IsValid())
		{
			for (const auto& Pair : Object->Values)
			{
				double Value = 0.0;
				if (Pair.Value.IsValid() && Pair.Value->TryGetNumber(Value))
				{
					Out.Emplace(FName(*FString(Pair.Key)), Value);
				}
			}
		}
	}

	inline int32 Things(const TArray<FString>& Names)
	{
		int32 Out = 0;
		for (const FString& Name : Names)
		{
			Out |= BCMind::ThingBit(FName(*Name));
		}
		return Out;
	}
}

bool UBCMindSubsystem::LoadContent()
{
	using namespace BCMindJson;
	UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	if (!Data)
	{
		return false;
	}
	Content = BCMind::FContent();
	Lines.Reset();
	for (const TSharedPtr<FJsonValue>& Value : Data->GetBucket(TEXT("minds")))
	{
		const FJson Entry = Value.IsValid() ? Value->AsObject() : nullptr;
		if (!Entry.IsValid())
		{
			continue;
		}
		const FString Kind = Str(Entry, TEXT("kind"));
		if (Kind == TEXT("method"))
		{
			BCMind::FMethod D;
			D.Id = Id(Entry, TEXT("key"));
			D.Gives = Want(Sub(Entry, TEXT("gives")));
			D.Who = BCMind::ParseWho(Str(Entry, TEXT("who")));
			FString At = Str(Entry, TEXT("at"));
			static const TCHAR* const Special[] = {TEXT("work"), TEXT("haunt"), TEXT("home"), TEXT("town"), TEXT("who"), TEXT("love"), TEXT("away")};
			for (int32 Index = 0; Index < UE_ARRAY_COUNT(Special); ++Index)
			{
				if (At == Special[Index])
				{
					D.At = static_cast<BCMind::EAt>(Index);
				}
			}
			D.Aim = At.RemoveFromStart(TEXT("target:")) ? 1 : At.RemoveFromStart(TEXT("scout:")) ? 2 : 0;
			if (D.At == BCMind::EAt::Types)
			{
				TArray<FString> Types;
				At.ParseIntoArray(Types, TEXT(","));
				for (const FString& Type : Types)
				{
					D.Types.Add(FName(*Type));
				}
			}
			D.Hours = Num(Entry, TEXT("hours"), 1.0);
			const FString When = Str(Entry, TEXT("when"));
			D.When = When == TEXT("day") ? BCMind::EWhen::Day : When == TEXT("evening") ? BCMind::EWhen::Evening : When == TEXT("night") ? BCMind::EWhen::Night : BCMind::EWhen::Any;
			const TArray<TSharedPtr<FJsonValue>>* Yield = nullptr;
			if (Entry->TryGetArrayField(TEXT("yield"), Yield) && Yield->Num() == 2)
			{
				D.Lo = FMath::RoundToInt32((*Yield)[0]->AsNumber());
				D.Hi = FMath::RoundToInt32((*Yield)[1]->AsNumber());
			}
			D.Cost = Whole(Entry, TEXT("cost"));
			D.Risk = Num(Entry, TEXT("risk"));
			D.Bad = Num(Entry, TEXT("bad"));
			D.Wrong = Num(Entry, TEXT("wrong"));
			D.Low = Num(Entry, TEXT("low"));
			D.Skill = BCMind::SkillIndex(Str(Entry, TEXT("skill")));
			D.Min = Num(Entry, TEXT("min"));
			Wants(Entry, TEXT("needs"), nullptr, D.Needs);
			D.Look = Id(Entry, TEXT("look"));
			D.bCrew = Flag(Entry, TEXT("crew"));
			D.bOnce = Whole(Entry, TEXT("times")) == 1;
			D.Gap = Num(Entry, TEXT("gap"));
			D.Tale = Id(Entry, TEXT("tale"));
			if (BCMind::ParseDo(Str(Entry, TEXT("do")), D.Do))
			{
				Content.Methods.Add(MoveTemp(D));
			}
		}
		else if (Kind == TEXT("ambition"))
		{
			BCMind::FAmbition A;
			A.Id = Id(Entry, TEXT("key"));
			A.Drive = Num(Entry, TEXT("drive"), .5);
			for (const FString& Then : Strings(Entry, TEXT("then")))
			{
				A.Then.Add(FName(*Then));
			}
			Wants(Entry, TEXT("steps"), TEXT("want"), A.Steps);
			A.Sort = BCMind::ParseSort(Str(Entry, TEXT("sort")));
			A.bLate = Flag(Entry, TEXT("late"));
			A.Say = Str(Entry, TEXT("say"));
			A.Tell = Str(Entry, TEXT("tell"));
			A.Win = Str(Entry, TEXT("win"));
			A.Lose = Str(Entry, TEXT("lose"));
			if (A.Steps.Num())
			{
				Content.Ambitions.Add(MoveTemp(A));
			}
		}
		else if (Kind == TEXT("tale"))
		{
			BCMind::FTale T;
			T.Weight = Whole(Entry, TEXT("weight"));
			Str(Entry, TEXT("text")).ParseIntoArray(T.Texts, TEXT(" / "));
			Content.Tales.Add(Id(Entry, TEXT("key")), T);
		}
		else if (Kind == TEXT("chapter"))
		{
			for (const FString& Wish : Strings(Entry, TEXT("pool")))
			{
				Content.Chapters[static_cast<int32>(BCMind::ParseMood(Str(Entry, TEXT("key"))))].Add(FName(*Wish));
			}
		}
		else if (Kind == TEXT("talk"))
		{
			Lines.Add(Id(Entry, TEXT("id")), Strings(Entry, TEXT("lines")));
		}
	}
	return Content.Methods.Num() && Content.Ambitions.ContainsByPredicate([](const BCMind::FAmbition& A) { return A.Id == TEXT("content"); });
}

namespace
{
	/** Every resident whose id stands anywhere in this record. */
	void Mentions(const TSharedPtr<FJsonValue>& Value, const TSet<FName>& Of, TSet<FName>& Out)
	{
		if (!Value.IsValid())
		{
			return;
		}
		if (Value->Type == EJson::String)
		{
			const FName Word(*Value->AsString().Left(64));
			if (Of.Contains(Word))
			{
				Out.Add(Word);
			}
		}
		else if (Value->Type == EJson::Array)
		{
			for (const TSharedPtr<FJsonValue>& Item : Value->AsArray())
			{
				Mentions(Item, Of, Out);
			}
		}
		else if (Value->Type == EJson::Object)
		{
			for (const auto& Pair : Value->AsObject()->Values)
			{
				const FName Word(*FString(Pair.Key).Left(64));
				if (Of.Contains(Word))
				{
					Out.Add(Word);
				}
				Mentions(Pair.Value, Of, Out);
			}
		}
	}
}

void UBCMindSubsystem::FindNeeds()
{
	using namespace BCMindJson;
	Needs.Reset();
	UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	if (!Data)
	{
		return;
	}
	TSet<FName> People;
	for (const TSharedPtr<FJsonValue>& Value : Data->GetBucket(TEXT("residents")))
	{
		if (const FJson Entry = Value.IsValid() ? Value->AsObject() : nullptr)
		{
			People.Add(Id(Entry, TEXT("id")));
		}
	}
	for (const TSharedPtr<FJsonValue>& Value : Data->GetBucket(TEXT("missions")))
	{
		const FJson Entry = Value.IsValid() ? Value->AsObject() : nullptr;
		if (!Entry.IsValid())
		{
			continue;
		}
		TSet<FName> Who;
		Mentions(Value, People, Who);
		for (const FName Person : Who)
		{
			Needs.FindOrAdd(Person).AddUnique(Id(Entry, TEXT("id")));
		}
	}
}

void UBCMindSubsystem::AddPeople()
{
	FindNeeds();
	using namespace BCMindJson;
	UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	if (!Data)
	{
		return;
	}
	// In the order of the file: the numbers of places take part in the rolls.
	for (const TSharedPtr<FJsonValue>& Value : Data->GetBucket(TEXT("locations")))
	{
		const FJson Entry = Value.IsValid() ? Value->AsObject() : nullptr;
		if (Entry.IsValid())
		{
			Core.AddPlace(Id(Entry, TEXT("id")), Str(Entry, TEXT("name")), Id(Entry, TEXT("type")), Num(Entry, TEXT("x")), Num(Entry, TEXT("z")), Data->GetPlaceText(Id(Entry, TEXT("id"))));
		}
	}
	Core.PlacesDone();
	const auto Home = [this](const FJson& Entry, BCMind::FSeed& Out)
	{
		const FJson At = Sub(Entry, TEXT("homeAt"));
		if (At.IsValid())
		{
			Out.HomePlace = Id(At, TEXT("loc"));
			if (const BCMind::FPlace* Place = Core.FindPlace(Out.HomePlace))
			{
				Out.HomeX = Place->X + Num(At, TEXT("dx"));
				Out.HomeZ = Place->Z + Num(At, TEXT("dz"));
			}
		}
	};
	static const TCHAR* const Traits[] = {TEXT("nerve"), TEXT("greed"), TEXT("conscience"), TEXT("warmth"), TEXT("pride"), TEXT("patience"), TEXT("talk")};
	static const TCHAR* const Skills[] = {TEXT("hands"), TEXT("guns"), TEXT("wheels"), TEXT("charm")};
	TMap<FName, FJson> Lives;
	for (const TSharedPtr<FJsonValue>& Value : Data->GetBucket(TEXT("minds")))
	{
		const FJson Entry = Value.IsValid() ? Value->AsObject() : nullptr;
		if (!Entry.IsValid())
		{
			continue;
		}
		const FString Kind = Str(Entry, TEXT("kind"));
		if (Kind == TEXT("life"))
		{
			Lives.Add(Id(Entry, TEXT("resident")), Entry);
			continue;
		}
		if (Kind != TEXT("person"))
		{
			continue;
		}
		BCMind::FSeed P;
		P.Id = Id(Entry, TEXT("id"));
		P.Name = Str(Entry, TEXT("name"));
		P.Look = Id(Entry, TEXT("preset"));
		P.Age = Whole(Entry, TEXT("age"));
		P.bFemale = Str(Entry, TEXT("gender")) == TEXT("f");
		Home(Entry, P);
		P.Haunt = Id(Entry, TEXT("haunt"));
		P.Job = Id(Entry, TEXT("job"));
		const FString Side = Str(Entry, TEXT("side"));
		P.Side = Side == TEXT("crook") ? BCMind::ESide::Crook : Side == TEXT("fence") ? BCMind::ESide::Fence : Side == TEXT("law") ? BCMind::ESide::Law : BCMind::ESide::Citizen;
		const FJson T = Sub(Entry, TEXT("traits"));
		const FJson S = Sub(Entry, TEXT("skills"));
		for (int32 K = 0; T.IsValid() && K < BCMind::TraitCount; ++K)
		{
			P.Traits[K] = Num(T, Traits[K], .5);
		}
		for (int32 K = 0; S.IsValid() && K < BCMind::SkillCount; ++K)
		{
			P.Skills[K] = Num(S, Skills[K], .3);
		}
		P.Cash = Whole(Entry, TEXT("cash"));
		P.Ambition = Id(Entry, TEXT("ambition"));
		for (const FString& Mate : Strings(Entry, TEXT("crew")))
		{
			P.Crew.Add(FName(*Mate));
		}
		TArray<TPair<FName, double>> Found;
		Pairs(Entry, TEXT("feel"), Found);
		for (const TPair<FName, double>& Pair : Found)
		{
			BCMind::FFeeling& F = P.Feel.AddDefaulted_GetRef();
			F.Id = Pair.Key;
			F.V = Pair.Value;
		}
		Found.Reset();
		Pairs(Entry, TEXT("tally"), Found);
		for (const TPair<FName, double>& Pair : Found)
		{
			BCMind::FTally& X = P.Tally.AddDefaulted_GetRef();
			X.K = Pair.Key;
			X.N = FMath::RoundToInt32(Pair.Value);
		}
		P.Has = Things(Strings(Entry, TEXT("has")));
		P.Love = Id(Entry, TEXT("love"));
		P.Lost = Str(Entry, TEXT("lost")).Replace(TEXT("_"), TEXT(" "));
		P.Mouths = Whole(Entry, TEXT("mouths"));
		P.Day = Whole(Entry, TEXT("day"));
		P.bWing = Flag(Entry, TEXT("wing"));
		P.Bio = Str(Entry, TEXT("bio"));
		Core.Add(P);
	}
	for (const TSharedPtr<FJsonValue>& Value : Data->GetBucket(TEXT("residents")))
	{
		const FJson Entry = Value.IsValid() ? Value->AsObject() : nullptr;
		if (!Entry.IsValid())
		{
			continue;
		}
		BCMind::FSeed P;
		P.Id = Id(Entry, TEXT("id"));
		const FJson* Found = Lives.Find(P.Id);
		const FJson Life = Found ? *Found : FJson();
		P.Name = Str(Entry, TEXT("name"));
		P.Look = Id(Entry, TEXT("preset"));
		P.Age = Whole(Entry, TEXT("age"));
		P.bFemale = Str(Entry, TEXT("gender")) == TEXT("f");
		Home(Entry, P);
		const TArray<FString> Words = Strings(Entry, TEXT("traits"));
		const auto Has = [&Words](const TCHAR* Word) { return Words.Contains(FString(Word)); };
		double T[] = {.45, .4, .6, .5, .45, .5, .45};
		const auto Up = [&T](BCMind::ETrait K, double By) { T[K] = BCMind::Clamp(T[K] + By, .05, .95); };
		if (Has(TEXT("brave"))) { Up(BCMind::Nerve, .25); }
		if (Has(TEXT("timid")) || Has(TEXT("coward"))) { Up(BCMind::Nerve, -.25); }
		if (Has(TEXT("greedy"))) { Up(BCMind::Greed, .3); }
		if (Has(TEXT("honest"))) { Up(BCMind::Conscience, .25); }
		if (Has(TEXT("lawful"))) { Up(BCMind::Conscience, .2); }
		if (Has(TEXT("crooked"))) { Up(BCMind::Conscience, -.3); }
		if (Has(TEXT("kind"))) { Up(BCMind::Warmth, .25); }
		if (Has(TEXT("bitter"))) { Up(BCMind::Warmth, -.25); }
		if (Has(TEXT("proud"))) { Up(BCMind::Pride, .3); }
		if (Has(TEXT("cautious")) || Has(TEXT("stubborn"))) { Up(BCMind::Patience, .2); }
		if (Has(TEXT("drunk"))) { Up(BCMind::Patience, -.25); }
		if (Has(TEXT("gossip")) || Has(TEXT("talkative"))) { Up(BCMind::Talk, .3); }
		if (Has(TEXT("secretive"))) { Up(BCMind::Talk, -.3); }
		if (Has(TEXT("pious"))) { Up(BCMind::Conscience, .1); }
		for (int32 K = 0; K < BCMind::TraitCount; ++K)
		{
			P.Traits[K] = T[K];
		}
		const uint32 H = BCMind::HashWord(P.Id.ToString());
		P.Skills[BCMind::Hands] = .1 + .3 * BCMind::Hash01(H, 1);
		P.Skills[BCMind::Guns] = .1 + .3 * BCMind::Hash01(H, 2);
		P.Skills[BCMind::Wheels] = .2 + .4 * BCMind::Hash01(H, 3);
		P.Skills[BCMind::Charm] = .3 + .3 * BCMind::Hash01(H, 4) + (Has(TEXT("kind")) ? .15 : 0.0);
		// Somebody with a town for a job walks it.
		const auto Place = [this](FName Where) { const BCMind::FPlace* Spot = Core.FindPlace(Where); return Spot && Spot->Type != TEXT("town") ? Where : FName(); };
		P.Job = Place(Id(Entry, TEXT("work")));
		const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
		if (Entry->TryGetArrayField(TEXT("routine"), Rows))
		{
			for (const TSharedPtr<FJsonValue>& RowValue : *Rows)
			{
				const FJson Row = RowValue->AsObject();
				const double From = Row.IsValid() ? Num(Row, TEXT("from")) : 0.0;
				if (P.Haunt.IsNone() && From >= 17.0 && From < 22.0)
				{
					P.Haunt = Place(Id(Row, TEXT("at")));
				}
			}
		}
		P.Haunt = !P.Haunt.IsNone() ? P.Haunt : !P.Job.IsNone() ? P.Job : Place(Id(Entry, TEXT("home")));
		P.Haunt = !P.Haunt.IsNone() ? P.Haunt : FName(TEXT("dallas_cafe"));
		P.Side = P.Look == TEXT("deputy") || P.Look == TEXT("ranger") || P.Look == TEXT("hamer") ? BCMind::ESide::Law : BCMind::ESide::Citizen;
		P.Cash = Life.IsValid() ? Whole(Life, TEXT("cash")) : Has(TEXT("poor")) ? 400 : 2000;
		P.Ambition = Life.IsValid() ? Id(Life, TEXT("ambition")) : Has(TEXT("greedy")) ? FName(TEXT("keep_house")) : Has(TEXT("pious")) || Has(TEXT("kind")) ? FName(TEXT("feed_street")) : FName(TEXT("content"));
		const FJson Relations = Sub(Entry, TEXT("relations"));
		if (Relations.IsValid())
		{
			for (const auto& Pair : Relations->Values)
			{
				const FJson Relation = Pair.Value.IsValid() ? Pair.Value->AsObject() : nullptr;
				if (Relation.IsValid())
				{
					BCMind::FFeeling& F = P.Feel.AddDefaulted_GetRef();
					F.Id = FName(*FString(Pair.Key));
					F.V = Num(Relation, TEXT("feel"));
				}
			}
		}
		if (Life.IsValid())
		{
			P.Love = Id(Life, TEXT("love"));
			P.Mouths = Whole(Life, TEXT("mouths"));
			P.Has = Things(Strings(Life, TEXT("has")));
			TArray<TPair<FName, double>> Tally;
			Pairs(Life, TEXT("tally"), Tally);
			for (const TPair<FName, double>& Pair : Tally)
			{
				BCMind::FTally& X = P.Tally.AddDefaulted_GetRef();
				X.K = Pair.Key;
				X.N = FMath::RoundToInt32(Pair.Value);
			}
		}
		P.bBound = !Life.IsValid() || Flag(Life, TEXT("bound")) || Flag(Entry, TEXT("essential"));
		P.bResident = true;
		if (Flag(Entry, TEXT("essential")))
		{
			// For good, whatever has been played.
			Needs.Remove(P.Id);
		}
		P.bNeeded = Needs.Contains(P.Id);
		P.Bio = Str(Entry, TEXT("bio"));
		Core.Add(P);
	}
	Core.FinishSetup();
}

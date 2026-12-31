#include "BCLifeData.h"

#include "BCCoordinates.h"
#include "BCDataSubsystem.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "Misc/DateTime.h"

namespace
{
	FName ReadName(const FJsonObject& Json, const TCHAR* Field)
	{
		FString Text;
		return Json.TryGetStringField(Field, Text) && !Text.IsEmpty() ? FName(*Text) : NAME_None;
	}

	double ReadNumber(const FJsonObject& Json, const TCHAR* Field, double Default)
	{
		double Number = Default;
		return Json.TryGetNumberField(Field, Number) ? Number : Default;
	}

	bool ReadBool(const FJsonObject& Json, const TCHAR* Field)
	{
		bool bValue = false;
		return Json.TryGetBoolField(Field, bValue) && bValue;
	}

	void ReadLines(const TSharedPtr<FJsonValue>& Value, TArray<FString>& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* Array = nullptr;
		if (Value.IsValid() && Value->TryGetArray(Array))
		{
			for (const TSharedPtr<FJsonValue>& Item : *Array)
			{
				FString Text;
				if (Item.IsValid() && Item->TryGetString(Text) && !Text.IsEmpty())
				{
					Out.Add(Text);
				}
			}
		}
	}

	/** "1933-04" or "1933-04-13" as days since 1 March 1932. */
	int32 ReadDay(const FJsonObject& Json, const TCHAR* Field, int32 Default)
	{
		FString Text;
		if (!Json.TryGetStringField(Field, Text) || Text.Len() < 7)
		{
			return Default;
		}
		const int32 Year = FCString::Atoi(*Text.Left(4));
		const int32 Month = FCString::Atoi(*Text.Mid(5, 2));
		const int32 Day = Text.Len() >= 10 ? FCString::Atoi(*Text.Mid(8, 2)) : 1;
		if (!FDateTime::Validate(Year, Month, Day, 0, 0, 0, 0))
		{
			return Default;
		}
		// Before the calendar, in the chapters of 1930, a day is negative.
		return FMath::FloorToInt32((FDateTime(Year, Month, Day) - FDateTime(1932, 3, 1)).GetTotalDays());
	}

	FBCGate ReadGate(const FJsonObject& Json)
	{
		FBCGate Gate;
		Gate.FromDay = ReadDay(Json, TEXT("from"), 0);
		// On a resident "after" is a table of lives, and this finds no text there.
		Gate.After = ReadName(Json, TEXT("after"));
		return Gate;
	}

	void RaiseTo(float& Value, float Least) { Value = FMath::Max(Value, Least); }
	void Lower(float& Value, float By) { Value = FMath::Max(0.f, Value - By); }

	/** The words writers use, in numbers that decisions use. From the prototype. */
	void ApplyTrait(FBCTraits& Traits, const FString& Word)
	{
		if (Word == TEXT("loyal")) { RaiseTo(Traits.Loyal, 0.8f); }
		else if (Word == TEXT("gossip")) { RaiseTo(Traits.Gossip, 0.8f); }
		else if (Word == TEXT("talkative")) { RaiseTo(Traits.Gossip, 0.6f); }
		else if (Word == TEXT("nosy")) { RaiseTo(Traits.Gossip, 0.4f); RaiseTo(Traits.Nosy, 0.8f); }
		else if (Word == TEXT("greedy")) { RaiseTo(Traits.Greedy, 0.8f); }
		else if (Word == TEXT("lawful")) { RaiseTo(Traits.Lawful, 0.8f); }
		else if (Word == TEXT("honest")) { RaiseTo(Traits.Lawful, 0.45f); }
		else if (Word == TEXT("brave")) { RaiseTo(Traits.Brave, 0.75f); }
		else if (Word == TEXT("timid")) { Lower(Traits.Brave, 0.3f); }
		else if (Word == TEXT("coward")) { Lower(Traits.Brave, 0.35f); }
		else if (Word == TEXT("cautious")) { Lower(Traits.Brave, 0.15f); Lower(Traits.Gossip, 0.2f); }
		else if (Word == TEXT("poor")) { RaiseTo(Traits.Need, 0.75f); }
		else if (Word == TEXT("desperate")) { RaiseTo(Traits.Need, 0.95f); }
		else if (Word == TEXT("rich")) { Traits.Need = 0.f; }
		else if (Word == TEXT("kind")) { RaiseTo(Traits.Kind, 0.7f); }
		else if (Word == TEXT("generous")) { RaiseTo(Traits.Kind, 0.6f); Lower(Traits.Greedy, 0.2f); }
		else if (Word == TEXT("proud")) { RaiseTo(Traits.Proud, 0.6f); }
		else if (Word == TEXT("stubborn")) { RaiseTo(Traits.Proud, 0.4f); RaiseTo(Traits.Brave, 0.5f); }
		else if (Word == TEXT("bitter")) { RaiseTo(Traits.Bitter, 0.7f); Lower(Traits.Lawful, 0.2f); }
		else if (Word == TEXT("secretive")) { Lower(Traits.Gossip, 0.3f); RaiseTo(Traits.Loyal, 0.4f); }
		else if (Word == TEXT("crooked")) { Lower(Traits.Lawful, 0.4f); RaiseTo(Traits.Greedy, 0.55f); }
		else if (Word == TEXT("drunk")) { RaiseTo(Traits.Gossip, 0.55f); RaiseTo(Traits.Need, 0.5f); }
		else if (Word == TEXT("pious")) { RaiseTo(Traits.Kind, 0.5f); RaiseTo(Traits.Lawful, 0.45f); }
	}

	void ReadSpot(const FJsonObject& Json, const TCHAR* TextField, const TCHAR* SpotField, FBCResidentSpot& Out)
	{
		FString Text;
		Json.TryGetStringField(TextField, Text);
		Out.bHouse = Text.StartsWith(TEXT("home:"));
		const TSharedPtr<FJsonObject>* Spot = nullptr;
		if (Json.TryGetObjectField(SpotField, Spot))
		{
			Out.Place = ReadName(**Spot, TEXT("loc"));
			Out.Offset = BCCoordinates::FromData(ReadNumber(**Spot, TEXT("dx"), 0.0), ReadNumber(**Spot, TEXT("dz"), 0.0));
		}
		else if (Out.bHouse)
		{
			TArray<FString> Parts;
			Text.ParseIntoArray(Parts, TEXT(":"));
			Out.Place = Parts.Num() > 1 ? FName(*Parts[1]) : NAME_None;
		}
		else if (!Text.IsEmpty())
		{
			Out.Place = FName(*Text);
		}
	}
}

bool FBCResidentData::IsLawman() const
{
	static const FName Deputy(TEXT("deputy"));
	static const FName Hamer(TEXT("hamer"));
	static const FName Ranger(TEXT("ranger"));
	return Preset == Deputy || Preset == Hamer || Preset == Ranger;
}

void FBCLifeData::Load(UBCDataSubsystem& Data)
{
	Residents.Reset();
	ById.Reset();
	Secrets.Reset();
	bHousesGiven = false;
	for (const TSharedPtr<FJsonValue>& Value : Data.GetBucket(TEXT("residents")))
	{
		const TSharedPtr<FJsonObject>* Json = nullptr;
		if (!Value.IsValid() || !Value->TryGetObject(Json))
		{
			continue;
		}
		const TSharedPtr<FBCResidentData> Resident = MakeShared<FBCResidentData>();
		if (!ReadResident(**Json, *Resident) || ById.Contains(Resident->Id))
		{
			UE_LOG(LogBCLife, Error, TEXT("residents.json: bad or repeated entry %s"), *Resident->Id.ToString());
			continue;
		}
		Residents.Add(Resident);
		ById.Add(Resident->Id, Resident.Get());
	}
	ReadNews(Data);
	for (const TSharedPtr<FBCResidentData>& Resident : Residents)
	{
		for (const FName Alias : Resident->Aliases)
		{
			if (!ById.Contains(Alias))
			{
				ById.Add(Alias, Resident.Get());
			}
		}
		for (const FBCResidentSecret& Secret : Resident->Secrets)
		{
			Secrets.Add(&Secret);
		}
		for (const FBCRoutineRow& Row : Resident->Life.Routine)
		{
			if (Row.At != TEXT("home") && Row.At != TEXT("work") && !Data.FindLocation(Row.At))
			{
				UE_LOG(LogBCLife, Warning, TEXT("%s goes to an unknown place %s"), *Resident->Id.ToString(), *Row.At.ToString());
			}
		}
	}
	UE_LOG(LogBCLife, Log, TEXT("%d residents, %d secrets."), Residents.Num(), Secrets.Num());
}

const FBCResidentData* FBCLifeData::Find(FName Id) const
{
	const FBCResidentData* const* Found = ById.Find(Id);
	return Found ? *Found : nullptr;
}

const FBCResidentSecret* FBCLifeData::FindSecret(FName Id) const
{
	const FBCResidentSecret* const* Found = Secrets.FindByPredicate([Id](const FBCResidentSecret* Secret) { return Secret->Id == Id; });
	return Found ? *Found : nullptr;
}

void FBCLifeData::ReadLife(const FJsonObject& Json, FBCResidentLife& Out) const
{
	ReadSpot(Json, TEXT("home"), TEXT("homeAt"), Out.Home);
	ReadSpot(Json, TEXT("work"), TEXT("workAt"), Out.Work);
	Out.bOffstage = ReadBool(Json, TEXT("offstage"));
	const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
	if (Json.TryGetArrayField(TEXT("routine"), Rows))
	{
		for (const TSharedPtr<FJsonValue>& Value : *Rows)
		{
			const TSharedPtr<FJsonObject>* RowJson = nullptr;
			if (!Value.IsValid() || !Value->TryGetObject(RowJson))
			{
				continue;
			}
			FBCRoutineRow Row;
			Row.From = static_cast<float>(ReadNumber(**RowJson, TEXT("from"), 0.0));
			Row.To = static_cast<float>(ReadNumber(**RowJson, TEXT("to"), 24.0));
			Row.At = ReadName(**RowJson, TEXT("at"));
			Row.Do = ReadName(**RowJson, TEXT("do"));
			const TArray<TSharedPtr<FJsonValue>>* Days = nullptr;
			if ((*RowJson)->TryGetArrayField(TEXT("days"), Days))
			{
				Row.Days = 0;
				for (const TSharedPtr<FJsonValue>& Day : *Days)
				{
					Row.Days |= static_cast<uint8>(1 << FMath::Clamp(static_cast<int32>(Day->AsNumber()), 0, 6));
				}
			}
			if (!Row.At.IsNone())
			{
				Out.Routine.Add(Row);
			}
		}
	}
}

bool FBCLifeData::ReadResident(const FJsonObject& Json, FBCResidentData& Out) const
{
	Out.Id = ReadName(Json, TEXT("id"));
	if (Out.Id.IsNone())
	{
		return false;
	}
	Out.Seed = BCLife::HashName(Out.Id) & 0x7FFFFFFF;
	Out.Seed = Out.Seed == 0 ? 1 : Out.Seed;
	Json.TryGetStringField(TEXT("name"), Out.Name);
	Out.Preset = ReadName(Json, TEXT("preset"));
	FString Gender;
	Json.TryGetStringField(TEXT("gender"), Gender);
	Out.bFemale = Gender == TEXT("f");
	Out.Age = static_cast<int32>(ReadNumber(Json, TEXT("age"), 40.0));
	Out.bEssential = ReadBool(Json, TEXT("essential"));
	Out.bHeals = ReadBool(Json, TEXT("heals")) || Out.Preset == TEXT("doctor");
	Out.bRich = ReadNumber(Json, TEXT("wealth"), 0.0) > 0.0;
	Out.PriceCents = static_cast<int32>(ReadNumber(Json, TEXT("price"), 0.0) * 100.0);
	Out.BaseOpinion = static_cast<float>(ReadNumber(Json, TEXT("base"), 0.0));

	const TArray<TSharedPtr<FJsonValue>>* Array = nullptr;
	if (Json.TryGetArrayField(TEXT("traits"), Array))
	{
		for (const TSharedPtr<FJsonValue>& Trait : *Array)
		{
			ApplyTrait(Out.Traits, Trait->AsString());
		}
	}
	if (Out.bRich)
	{
		Out.Traits.Need = 0.f;
	}
	if (Json.TryGetArrayField(TEXT("family"), Array))
	{
		for (const TSharedPtr<FJsonValue>& Member : *Array)
		{
			Out.Family.Add(FName(*Member->AsString()));
		}
	}
	ReadLife(Json, Out.Life);

	const TSharedPtr<FJsonObject>* Object = nullptr;
	if (Json.TryGetObjectField(TEXT("after"), Object))
	{
		for (const auto& Pair : (*Object)->Values)
		{
			const TSharedPtr<FJsonObject>* LifeJson = nullptr;
			if (Pair.Value.IsValid() && Pair.Value->TryGetObject(LifeJson))
			{
				ReadLife(**LifeJson, Out.After.Add(FName(*FString(Pair.Key))));
			}
		}
	}
	if (Json.TryGetObjectField(TEXT("relations"), Object))
	{
		for (const auto& Pair : (*Object)->Values)
		{
			const TSharedPtr<FJsonObject>* RelationJson = nullptr;
			if (Pair.Value.IsValid() && Pair.Value->TryGetObject(RelationJson))
			{
				FBCResidentRelation& Relation = Out.Relations.Add(FName(*FString(Pair.Key)));
				(*RelationJson)->TryGetStringField(TEXT("kind"), Relation.Kind);
				Relation.Feel = static_cast<float>(ReadNumber(**RelationJson, TEXT("feel"), 0.0));
			}
		}
	}
	if (Json.TryGetObjectField(TEXT("barks"), Object))
	{
		for (const auto& Pair : (*Object)->Values)
		{
			ReadLines(Pair.Value, Out.Lines.Add(FName(*FString(Pair.Key))));
		}
	}
	// Without a date somebody has always lived here, also in 1930.
	Out.Arrives.FromDay = ReadDay(Json, TEXT("from"), -100000);
	if (Json.TryGetArrayField(TEXT("aliases"), Array))
	{
		for (const TSharedPtr<FJsonValue>& Alias : *Array)
		{
			Out.Aliases.Add(FName(*Alias->AsString()));
		}
	}
	if (Json.TryGetArrayField(TEXT("later"), Array))
	{
		for (const TSharedPtr<FJsonValue>& Value : *Array)
		{
			const TSharedPtr<FJsonObject>* LaterJson = nullptr;
			if (Value.IsValid() && Value->TryGetObject(LaterJson))
			{
				FBCLaterLine& Later = Out.Later.AddDefaulted_GetRef();
				Later.Event = ReadName(**LaterJson, TEXT("event"));
				(*LaterJson)->TryGetStringField(TEXT("text"), Later.Text);
				Later.Gate = ReadGate(**LaterJson);
			}
		}
	}
	if (Json.TryGetArrayField(TEXT("rumours"), Array))
	{
		for (const TSharedPtr<FJsonValue>& Value : *Array)
		{
			const TSharedPtr<FJsonObject>* RumourJson = nullptr;
			if (Value.IsValid() && Value->TryGetObject(RumourJson))
			{
				FBCResidentRumour& Rumour = Out.Rumours.AddDefaulted_GetRef();
				Rumour.About = ReadName(**RumourJson, TEXT("about"));
				(*RumourJson)->TryGetStringField(TEXT("text"), Rumour.Text);
				Rumour.Gate = ReadGate(**RumourJson);
			}
		}
	}
	if (Json.TryGetArrayField(TEXT("secrets"), Array))
	{
		for (const TSharedPtr<FJsonValue>& Value : *Array)
		{
			const TSharedPtr<FJsonObject>* SecretJson = nullptr;
			if (!Value.IsValid() || !Value->TryGetObject(SecretJson))
			{
				continue;
			}
			FBCResidentSecret Secret;
			Secret.Id = ReadName(**SecretJson, TEXT("id"));
			Secret.Owner = Out.Id;
			Secret.Kind = ReadName(**SecretJson, TEXT("kind"));
			(*SecretJson)->TryGetStringField(TEXT("text"), Secret.Text);
			Secret.Place = ReadName(**SecretJson, TEXT("loc"));
			Secret.Offset = BCCoordinates::FromData(ReadNumber(**SecretJson, TEXT("dx"), 0.0), ReadNumber(**SecretJson, TEXT("dz"), 0.0));
			Secret.Cents = static_cast<int32>(ReadNumber(**SecretJson, TEXT("money"), 0.0) * 100.0);
			Secret.About = ReadName(**SecretJson, TEXT("about"));
			Secret.Gate = ReadGate(**SecretJson);
			const TSharedPtr<FJsonObject>* Finding = nullptr;
			if ((*SecretJson)->TryGetObjectField(TEXT("find"), Finding))
			{
				FString By;
				(*Finding)->TryGetStringField(TEXT("by"), By);
				Secret.Find = By == TEXT("overhear") ? EBCSecretFind::Overhear : By == TEXT("search") ? EBCSecretFind::Search : EBCSecretFind::Trust;
				Secret.MinTrust = static_cast<float>(ReadNumber(**Finding, TEXT("min"), 40.0));
				Secret.FindAt = ReadName(**Finding, TEXT("at"));
			}
			if (!Secret.Id.IsNone() && !Secret.Text.IsEmpty())
			{
				Out.Secrets.Add(Secret);
			}
		}
	}
	if (Json.TryGetObjectField(TEXT("favour"), Object))
	{
		Out.Favour.Kind = ReadName(**Object, TEXT("kind"));
		Out.Favour.Item = ReadName(**Object, TEXT("item"));
		Out.Favour.Count = FMath::Max(1, static_cast<int32>(ReadNumber(**Object, TEXT("count"), 1.0)));
		Out.Favour.To = ReadName(**Object, TEXT("to"));
		Out.Favour.Cents = static_cast<int32>(ReadNumber(**Object, TEXT("amount"), 0.0) * 100.0);
		(*Object)->TryGetStringField(TEXT("text"), Out.Favour.Text);
		(*Object)->TryGetStringField(TEXT("thanks"), Out.Favour.Thanks);
		Out.Favour.Gate = ReadGate(**Object);
	}
	return true;
}

void FBCLifeData::ReadNews(UBCDataSubsystem& Data)
{
	Papers.Reset();
	Stories.Reset();
	for (const TSharedPtr<FJsonValue>& Value : Data.GetBucket(TEXT("news")))
	{
		const TSharedPtr<FJsonObject>* Json = nullptr;
		if (!Value.IsValid() || !Value->TryGetObject(Json))
		{
			continue;
		}
		const FName Kind = ReadName(**Json, TEXT("kind"));
		if (Kind == TEXT("paper"))
		{
			FBCPaper& Paper = Papers.AddDefaulted_GetRef();
			Paper.Id = ReadName(**Json, TEXT("id"));
			(*Json)->TryGetStringField(TEXT("name"), Paper.Name);
			Paper.Town = ReadName(**Json, TEXT("town"));
			Paper.bWeekly = ReadName(**Json, TEXT("issued")) == TEXT("weekly");
		}
		else if (Kind == TEXT("story"))
		{
			FBCStoryForm Story;
			Story.Event = ReadName(**Json, TEXT("event"));
			Story.Paper = ReadName(**Json, TEXT("paper"));
			(*Json)->TryGetStringField(TEXT("headline"), Story.Headline);
			(*Json)->TryGetStringField(TEXT("body"), Story.Body);
			Story.Weight = static_cast<float>(FMath::Max(0.01, ReadNumber(**Json, TEXT("weight"), 1.0)));
			const FString Both = Story.Headline + Story.Body;
			Story.bNeedsNames = Both.Contains(TEXT("{o}"));
			Story.bNeedsPlace = Both.Contains(TEXT("{place}"));
			Story.bNeedsAmount = Both.Contains(TEXT("{amount}"));
			Story.bNeedsVictim = Both.Contains(TEXT("{victim}"));
			const TSharedPtr<FJsonObject>* When = nullptr;
			if ((*Json)->TryGetObjectField(TEXT("when"), When))
			{
				bool bKnown = false;
				if ((*When)->TryGetBoolField(TEXT("known"), bKnown))
				{
					Story.Known = bKnown ? 1 : 0;
				}
				Story.LeastDoers = static_cast<int32>(ReadNumber(**When, TEXT("min"), 0.0));
				Story.Town = ReadName(**When, TEXT("town"));
				Story.PlaceType = ReadName(**When, TEXT("place_type"));
				Story.bDust = ReadName(**When, TEXT("weather")) == TEXT("duststorm");
				Story.FromDay = ReadDay(**When, TEXT("from"), MIN_int32);
				Story.BeforeDay = ReadDay(**When, TEXT("before"), MAX_int32);
				Story.After = ReadName(**When, TEXT("after"));
			}
			if (!Story.Headline.IsEmpty())
			{
				Stories.Add(Story);
			}
		}
	}
}

void FBCLifeData::GiveHouses(const UObject* WorldContext)
{
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(WorldContext);
	if (bHousesGiven || !Data)
	{
		return;
	}
	struct FHouse
	{
		FName Id;
		FName Town;
		FVector Position;
	};
	TArray<FHouse> Houses;
	if (const UBCInteractionServiceBase* Buildings = UBCInteractionServiceBase::Get(WorldContext))
	{
		for (const FBCPlace& Building : Buildings->GetPlaces())
		{
			if (Building.LocationId.IsNone() && (Building.Use == TEXT("home") || Building.Use == TEXT("house") || Building.Use == TEXT("shack")))
			{
				Houses.Add({ Building.Id, Building.Town, Building.Transform.GetLocation() });
			}
		}
	}
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(WorldContext);
	if (Houses.Num() == 0 && Map && Map->IsReady())
	{
		for (const FBCLot& Lot : Map->GetLots())
		{
			if (Lot.Location.IsNone() && (Lot.Zone == TEXT("residential") || Lot.Zone == TEXT("shack")))
			{
				Houses.Add({ Lot.Id, Lot.Town, Lot.Position });
			}
		}
	}
	if (Houses.Num() == 0)
	{
		return;
	}
	bHousesGiven = true;
	// The same order and the same files on every machine give the same houses.
	TSet<FName> Taken;
	const auto Give = [&](FBCResidentSpot& Spot)
	{
		const FBCLocation* Town = Spot.bHouse ? Data->FindLocation(Spot.Place) : nullptr;
		if (!Town)
		{
			return;
		}
		const FVector Wanted = Town->Position + Spot.Offset;
		double Best = FMath::Square(40000.0);
		for (const FHouse& House : Houses)
		{
			const double Distance = FVector::DistSquared2D(House.Position, Wanted);
			if (House.Town == Spot.Place && Distance < Best && !Taken.Contains(House.Id))
			{
				Best = Distance;
				Spot.House = House.Id;
			}
		}
		if (!Spot.House.IsNone())
		{
			Taken.Add(Spot.House);
		}
	};
	for (const TSharedPtr<FBCResidentData>& Resident : Residents)
	{
		Give(Resident->Life.Home);
		for (TPair<FName, FBCResidentLife>& Later : Resident->After)
		{
			Give(Later.Value.Home);
		}
	}
	// Husbands and wives share a roof.
	for (const TSharedPtr<FBCResidentData>& Resident : Residents)
	{
		for (const TPair<FName, FBCResidentRelation>& Relation : Resident->Relations)
		{
			if (Relation.Value.Kind.Contains(TEXT("husband")) || Relation.Value.Kind.Contains(TEXT("wife")))
			{
				const FBCResidentData* Partner = Find(Relation.Key);
				if (Partner && Partner->Life.Home.bHouse && Resident->Life.Home.bHouse && Partner->Life.Home.Place == Resident->Life.Home.Place && Partner->Relations.Contains(Resident->Id))
				{
					Resident->Life.Home.House = Resident->Id.LexicalLess(Partner->Id) ? Resident->Life.Home.House : Partner->Life.Home.House;
				}
			}
		}
	}
}

void FBCLifeData::FindLivingAt(FName Building, TArray<const FBCResidentData*>& Out) const
{
	for (const TSharedPtr<FBCResidentData>& Resident : Residents)
	{
		if (!Building.IsNone() && Resident->Life.Home.GetId() == Building)
		{
			Out.Add(Resident.Get());
		}
	}
}

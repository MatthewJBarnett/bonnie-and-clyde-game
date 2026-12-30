#include "BCLifeData.h"

#include "BCCoordinates.h"
#include "BCDataSubsystem.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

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

	FVector ReadVector(const FJsonObject& Json, const TCHAR* Field)
	{
		const TArray<TSharedPtr<FJsonValue>>* Array = nullptr;
		if (Json.TryGetArrayField(Field, Array) && Array->Num() >= 3)
		{
			return FVector((*Array)[0]->AsNumber(), (*Array)[1]->AsNumber(), (*Array)[2]->AsNumber());
		}
		return FVector::ZeroVector;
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
	ReadLots();

	TSet<int32> TakenHouses;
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
		GiveHouse(Resident->Life.Home, Data, TakenHouses);
		for (TPair<FName, FBCResidentLife>& Later : Resident->After)
		{
			GiveHouse(Later.Value.Home, Data, TakenHouses);
		}
		Residents.Add(Resident);
		ById.Add(Resident->Id, Resident.Get());
	}
	for (const TSharedPtr<FBCResidentData>& Resident : Residents)
	{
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
	UE_LOG(LogBCLife, Log, TEXT("%d residents, %d secrets, %d lots."), Residents.Num(), Secrets.Num(), Lots.Num());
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

const FBCLifeLot* FBCLifeData::LotOf(FName Place) const
{
	const int32* Found = LotByPlace.Find(Place);
	return Found ? &Lots[*Found] : nullptr;
}

const FBCLifeLot* FBCLifeData::StreetLot(FName Town, uint32 Seed) const
{
	const TArray<int32>* Found = StreetLots.Find(Town);
	return Found && Found->Num() > 0 ? &Lots[(*Found)[Seed % static_cast<uint32>(Found->Num())]] : nullptr;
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
			const TSharedPtr<FJsonObject>* Find = nullptr;
			if ((*SecretJson)->TryGetObjectField(TEXT("find"), Find))
			{
				FString By;
				(*Find)->TryGetStringField(TEXT("by"), By);
				Secret.Find = By == TEXT("overhear") ? EBCSecretFind::Overhear : By == TEXT("search") ? EBCSecretFind::Search : EBCSecretFind::Trust;
				Secret.MinTrust = static_cast<float>(ReadNumber(**Find, TEXT("min"), 40.0));
				Secret.FindAt = ReadName(**Find, TEXT("at"));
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
	}
	return true;
}

void FBCLifeData::ReadLots()
{
	Lots.Reset();
	LotByPlace.Reset();
	StreetLots.Reset();
	// Written by tools/worldgen. Not a list, so the data subsystem cannot read it.
	const FString Path = FPaths::ProjectContentDir() / TEXT("Data/World/lots.json");
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *Path))
	{
		UE_LOG(LogBCLife, Warning, TEXT("No %s: doors and houses are guessed."), *Path);
		return;
	}
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
	const TArray<TSharedPtr<FJsonValue>>* Array = nullptr;
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid() || !Root->TryGetArrayField(TEXT("lots"), Array))
	{
		UE_LOG(LogBCLife, Error, TEXT("Bad JSON in %s"), *Path);
		return;
	}
	Lots.Reserve(Array->Num());
	for (const TSharedPtr<FJsonValue>& Value : *Array)
	{
		const TSharedPtr<FJsonObject>* Json = nullptr;
		if (!Value.IsValid() || !Value->TryGetObject(Json))
		{
			continue;
		}
		FBCLifeLot Lot;
		Lot.Id = ReadName(**Json, TEXT("id"));
		Lot.Location = ReadName(**Json, TEXT("location"));
		Lot.Town = ReadName(**Json, TEXT("town"));
		Lot.Zone = ReadName(**Json, TEXT("zone"));
		Lot.Position = ReadVector(**Json, TEXT("pos"));
		Lot.Yaw = static_cast<float>(ReadNumber(**Json, TEXT("yaw"), 0.0));
		Lot.Width = static_cast<float>(FMath::Max(300.0, ReadNumber(**Json, TEXT("w"), 1000.0)));
		Lot.Depth = static_cast<float>(FMath::Max(300.0, ReadNumber(**Json, TEXT("d"), 1000.0)));
		Lot.Walk = static_cast<float>(ReadNumber(**Json, TEXT("walk"), 0.0));
		Lot.Front = (*Json)->HasTypedField<EJson::Array>(TEXT("front")) ? ReadVector(**Json, TEXT("front")) : Lot.Position + FRotator(0.0, Lot.Yaw, 0.0).Vector() * Lot.Depth * 0.5;
		const int32 Index = Lots.Add(Lot);
		if (!Lot.Location.IsNone() && !LotByPlace.Contains(Lot.Location))
		{
			LotByPlace.Add(Lot.Location, Index);
		}
		if (Lot.Walk > 0.f && !Lot.Town.IsNone())
		{
			StreetLots.FindOrAdd(Lot.Town).Add(Index);
		}
	}
}

void FBCLifeData::GiveHouse(FBCResidentSpot& Spot, const UBCDataSubsystem& Data, TSet<int32>& Taken) const
{
	const FBCLocation* Town = Spot.bHouse ? Data.FindLocation(Spot.Place) : nullptr;
	if (!Town)
	{
		return;
	}
	const FVector Wanted = Town->Position + Spot.Offset;
	double Best = FMath::Square(30000.0);
	for (int32 Index = 0; Index < Lots.Num(); ++Index)
	{
		const FBCLifeLot& Lot = Lots[Index];
		if (Lot.Town != Spot.Place || !Lot.Location.IsNone() || Taken.Contains(Index) || (Lot.Zone != TEXT("residential") && Lot.Zone != TEXT("shack")))
		{
			continue;
		}
		const double Distance = FVector::DistSquared2D(Lot.Position, Wanted);
		if (Distance < Best)
		{
			Best = Distance;
			Spot.Lot = Index;
		}
	}
	if (Spot.Lot != INDEX_NONE)
	{
		Taken.Add(Spot.Lot);
	}
}

#include "BCRecordComponent.h"

#include "BCEventSubsystem.h"
#include "BCLifeTypes.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
	/** Small deeds beyond this many are dropped, the oldest first. */
	constexpr int32 KeepDeeds = 140;

	bool IsSmall(const FBCDeedRecord& Deed)
	{
		return Deed.Dead.IsEmpty() && FMath::Abs(Deed.Cents) < 2000 && Deed.Mission.IsNone() && Deed.Things.IsEmpty();
	}

	void WriteNames(FJsonObject& Json, const TCHAR* Field, const TArray<FName>& Names)
	{
		TArray<TSharedPtr<FJsonValue>> Values;
		for (const FName Name : Names)
		{
			Values.Add(MakeShared<FJsonValueString>(Name.ToString()));
		}
		if (Values.Num() > 0)
		{
			Json.SetArrayField(Field, Values);
		}
	}

	void ReadNames(const FJsonObject& Json, const TCHAR* Field, TArray<FName>& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (Json.TryGetArrayField(Field, Values))
		{
			for (const TSharedPtr<FJsonValue>& Value : *Values)
			{
				Out.Add(FName(*Value->AsString()));
			}
		}
	}

	void WriteWord(FJsonObject& Json, const TCHAR* Field, FName Name)
	{
		if (!Name.IsNone())
		{
			Json.SetStringField(Field, Name.ToString());
		}
	}

	FName ReadWord(const FJsonObject& Json, const TCHAR* Field)
	{
		FString Text;
		return Json.TryGetStringField(Field, Text) && !Text.IsEmpty() ? FName(*Text) : NAME_None;
	}

	double ReadFigure(const FJsonObject& Json, const TCHAR* Field)
	{
		double Number = 0.0;
		return Json.TryGetNumberField(Field, Number) ? Number : 0.0;
	}
}

UBCRecordComponent::UBCRecordComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

FBCDeedRecord* UBCRecordComponent::Edit(int32 Id)
{
	return Id > 0 ? Deeds.FindByPredicate([Id](const FBCDeedRecord& Deed) { return Deed.Id == Id; }) : nullptr;
}

const FBCDeedRecord* UBCRecordComponent::FindDeed(int32 Id) const
{
	return Id > 0 ? Deeds.FindByPredicate([Id](const FBCDeedRecord& Deed) { return Deed.Id == Id; }) : nullptr;
}

int32 UBCRecordComponent::FindRecent(FName Place, FName Doer, float WithinHours) const
{
	const float Now = static_cast<float>(BCLife::TotalHours(this));
	for (int32 Index = Deeds.Num() - 1; Index >= 0; --Index)
	{
		const FBCDeedRecord& Deed = Deeds[Index];
		if (Now - Deed.Hours <= WithinHours && (Place.IsNone() || Deed.Place == Place) && (Doer.IsNone() || Deed.Doers.Contains(Doer)))
		{
			return Deed.Id;
		}
	}
	return 0;
}

void UBCRecordComponent::Put(const FBCDeedRecord& Deed)
{
	if (Deed.Id <= 0)
	{
		return;
	}
	NextId = FMath::Max(NextId, Deed.Id + 1);
	FBCDeedRecord* Old = Edit(Deed.Id);
	if (!Old)
	{
		Deeds.Add(Deed);
		Trim();
		if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
		{
			const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(FName(TEXT("BC.Event.Life.Deed")), false);
			if (Tag.IsValid())
			{
				Events->Broadcast(Tag, nullptr, nullptr, Deed.Position, Deed.Doers.Num() > 0 ? Deed.Doers[0] : NAME_None, static_cast<float>(Deed.Id));
			}
		}
		Changed.Broadcast(Deed.Id, true);
		return;
	}
	// Only ever more: what has happened cannot unhappen.
	Old->Cents = Deed.Cents;
	Old->Detail = Deed.Detail.IsNone() ? Old->Detail : Deed.Detail;
	Old->Mission = Deed.Mission.IsNone() ? Old->Mission : Deed.Mission;
	for (const FName Doer : Deed.Doers)
	{
		Old->Doers.AddUnique(Doer);
	}
	for (const FName How : Deed.How)
	{
		Old->How.AddUnique(How);
	}
	if (Deed.Dead.Num() > Old->Dead.Num())
	{
		Old->Dead = Deed.Dead;
	}
	Changed.Broadcast(Deed.Id, false);
}

int32 UBCRecordComponent::WriteDeed(const FBCDeedRecord& Deed)
{
	FBCDeedRecord Made = Deed;
	Made.Id = NextId;
	if (Made.Hours <= 0.f)
	{
		Made.Hours = static_cast<float>(BCLife::TotalHours(this));
	}
	Put(Made);
	return Made.Id;
}

void UBCRecordComponent::WriteThing(int32 DeedId, const FBCDeedThing& Thing)
{
	if (FBCDeedRecord* Deed = Edit(DeedId))
	{
		FBCDeedThing* Same = Deed->Things.FindByPredicate([&Thing](const FBCDeedThing& Old) { return Old.Id == Thing.Id && Old.Mark == Thing.Mark && (!Thing.Mark.IsEmpty() || Old.From == Thing.From); });
		if (Same)
		{
			Same->To = Thing.To;
			Same->Count = FMath::Max(Same->Count, Thing.Count);
		}
		else if (Deed->Things.Num() < 12)
		{
			Deed->Things.Add(Thing);
		}
		Changed.Broadcast(DeedId, false);
	}
}

void UBCRecordComponent::WriteHow(int32 DeedId, FName How)
{
	FBCDeedRecord* Deed = Edit(DeedId);
	if (Deed && !How.IsNone() && !Deed->How.Contains(How))
	{
		Deed->How.Add(How);
		Changed.Broadcast(DeedId, false);
	}
}

void UBCRecordComponent::Trim()
{
	while (Deeds.Num() > KeepDeeds)
	{
		const int32 Small = Deeds.IndexOfByPredicate([](const FBCDeedRecord& Deed) { return IsSmall(Deed); });
		if (Small == INDEX_NONE || Small == Deeds.Num() - 1)
		{
			return;
		}
		Deeds.RemoveAt(Small);
	}
}

FString UBCRecordComponent::WriteSave() const
{
	const TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetNumberField(TEXT("next"), NextId);
	TArray<TSharedPtr<FJsonValue>> List;
	for (const FBCDeedRecord& Deed : Deeds)
	{
		const TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
		Json->SetNumberField(TEXT("id"), Deed.Id);
		Json->SetNumberField(TEXT("deed"), static_cast<int32>(Deed.Deed));
		WriteWord(*Json, TEXT("detail"), Deed.Detail);
		WriteNames(*Json, TEXT("how"), Deed.How);
		WriteNames(*Json, TEXT("who"), Deed.Doers);
		WriteWord(*Json, TEXT("victim"), Deed.Victim);
		if (Deed.Dead.Num() > 0)
		{
			TArray<TSharedPtr<FJsonValue>> Dead;
			for (const FString& Name : Deed.Dead)
			{
				Dead.Add(MakeShared<FJsonValueString>(Name));
			}
			Json->SetArrayField(TEXT("dead"), Dead);
		}
		if (Deed.Cents != 0)
		{
			Json->SetNumberField(TEXT("c"), Deed.Cents);
		}
		WriteWord(*Json, TEXT("at"), Deed.Place);
		WriteWord(*Json, TEXT("town"), Deed.Town);
		WriteWord(*Json, TEXT("mission"), Deed.Mission);
		Json->SetNumberField(TEXT("x"), FMath::RoundToDouble(Deed.Position.X));
		Json->SetNumberField(TEXT("y"), FMath::RoundToDouble(Deed.Position.Y));
		Json->SetNumberField(TEXT("z"), FMath::RoundToDouble(Deed.Position.Z));
		Json->SetNumberField(TEXT("h"), FMath::RoundToDouble(Deed.Hours * 10.0) / 10.0);
		if (Deed.Things.Num() > 0)
		{
			TArray<TSharedPtr<FJsonValue>> Things;
			for (const FBCDeedThing& Thing : Deed.Things)
			{
				const TSharedRef<FJsonObject> One = MakeShared<FJsonObject>();
				WriteWord(*One, TEXT("id"), Thing.Id);
				One->SetStringField(TEXT("mark"), Thing.Mark);
				One->SetNumberField(TEXT("n"), Thing.Count);
				One->SetNumberField(TEXT("c"), Thing.Cents);
				WriteWord(*One, TEXT("from"), Thing.From);
				WriteWord(*One, TEXT("to"), Thing.To);
				Things.Add(MakeShared<FJsonValueObject>(One));
			}
			Json->SetArrayField(TEXT("things"), Things);
		}
		List.Add(MakeShared<FJsonValueObject>(Json));
	}
	Root->SetArrayField(TEXT("deeds"), List);
	FString Text;
	const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Text);
	FJsonSerializer::Serialize(Root, Writer);
	return Text;
}

void UBCRecordComponent::ReadSave(const FString& Text, int32 Version)
{
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		return;
	}
	Deeds.Reset();
	NextId = FMath::Max(1, static_cast<int32>(ReadFigure(*Root, TEXT("next"))));
	const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
	if (!Root->TryGetArrayField(TEXT("deeds"), List))
	{
		return;
	}
	for (const TSharedPtr<FJsonValue>& Value : *List)
	{
		const TSharedPtr<FJsonObject>* Object = nullptr;
		if (!Value.IsValid() || !Value->TryGetObject(Object))
		{
			continue;
		}
		const FJsonObject& Json = **Object;
		FBCDeedRecord Deed;
		Deed.Id = static_cast<int32>(ReadFigure(Json, TEXT("id")));
		Deed.Deed = static_cast<EBCDeed>(FMath::Clamp(static_cast<int32>(ReadFigure(Json, TEXT("deed"))), 0, static_cast<int32>(EBCDeed::Story)));
		Deed.Detail = ReadWord(Json, TEXT("detail"));
		ReadNames(Json, TEXT("how"), Deed.How);
		ReadNames(Json, TEXT("who"), Deed.Doers);
		Deed.Victim = ReadWord(Json, TEXT("victim"));
		const TArray<TSharedPtr<FJsonValue>>* Dead = nullptr;
		if (Json.TryGetArrayField(TEXT("dead"), Dead))
		{
			for (const TSharedPtr<FJsonValue>& Name : *Dead)
			{
				Deed.Dead.Add(Name->AsString());
			}
		}
		Deed.Cents = static_cast<int32>(ReadFigure(Json, TEXT("c")));
		Deed.Place = ReadWord(Json, TEXT("at"));
		Deed.Town = ReadWord(Json, TEXT("town"));
		Deed.Mission = ReadWord(Json, TEXT("mission"));
		Deed.Position = FVector(ReadFigure(Json, TEXT("x")), ReadFigure(Json, TEXT("y")), ReadFigure(Json, TEXT("z")));
		Deed.Hours = static_cast<float>(ReadFigure(Json, TEXT("h")));
		const TArray<TSharedPtr<FJsonValue>>* Things = nullptr;
		if (Json.TryGetArrayField(TEXT("things"), Things))
		{
			for (const TSharedPtr<FJsonValue>& Entry : *Things)
			{
				const TSharedPtr<FJsonObject>* One = nullptr;
				if (Entry.IsValid() && Entry->TryGetObject(One))
				{
					FBCDeedThing& Thing = Deed.Things.AddDefaulted_GetRef();
					Thing.Id = ReadWord(**One, TEXT("id"));
					(*One)->TryGetStringField(TEXT("mark"), Thing.Mark);
					Thing.Count = static_cast<int32>(ReadFigure(**One, TEXT("n")));
					Thing.Cents = static_cast<int32>(ReadFigure(**One, TEXT("c")));
					Thing.From = ReadWord(**One, TEXT("from"));
					Thing.To = ReadWord(**One, TEXT("to"));
				}
			}
		}
		if (Deed.Id > 0)
		{
			NextId = FMath::Max(NextId, Deed.Id + 1);
			Deeds.Add(Deed);
		}
	}
}

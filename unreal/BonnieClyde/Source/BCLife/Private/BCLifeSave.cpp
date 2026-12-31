// The save: one short text, the same for the same state. Kept by the host, and by every player in case the host disappears.

#include "BCLifeData.h"
#include "BCLifeStateComponent.h"
#include "BCLifeSubsystem.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
	using FValues = TArray<TSharedPtr<FJsonValue>>;

	/** Numbers with one decimal, so that the text does not change without reason. */
	double RoundShort(float Value)
	{
		return FMath::RoundToDouble(Value * 10.0) / 10.0;
	}

	void WriteJsonHours(FJsonObject& Json, const TCHAR* Field, float Value, float After)
	{
		if (Value > After)
		{
			Json.SetNumberField(Field, RoundShort(Value));
		}
	}

	template <class TNames>
	void WriteNameList(FJsonObject& Json, const TCHAR* Field, const TNames& Names)
	{
		TArray<FString> Sorted;
		for (const FName Name : Names)
		{
			Sorted.Add(Name.ToString());
		}
		if (Sorted.Num() == 0)
		{
			return;
		}
		Sorted.Sort();
		FValues Values;
		for (const FString& Name : Sorted)
		{
			Values.Add(MakeShared<FJsonValueString>(Name));
		}
		Json.SetArrayField(Field, Values);
	}

	void ReadNameList(const FJsonObject& Json, const TCHAR* Field, TArray<FName>& Out)
	{
		const FValues* Values = nullptr;
		if (Json.TryGetArrayField(Field, Values))
		{
			for (const TSharedPtr<FJsonValue>& Value : *Values)
			{
				FString Text;
				if (Value.IsValid() && Value->TryGetString(Text) && !Text.IsEmpty() && Text.Len() < 128)
				{
					Out.Add(FName(*Text));
				}
			}
		}
	}

	FName ReadJsonName(const FJsonObject& Json, const TCHAR* Field)
	{
		FString Text;
		return Json.TryGetStringField(Field, Text) && !Text.IsEmpty() ? FName(*Text) : NAME_None;
	}

	float ReadJsonFloat(const FJsonObject& Json, const TCHAR* Field, float Default = 0.f)
	{
		double Value = Default;
		return Json.TryGetNumberField(Field, Value) ? static_cast<float>(Value) : Default;
	}

	void WriteJsonName(FJsonObject& Json, const TCHAR* Field, FName Name)
	{
		if (!Name.IsNone())
		{
			Json.SetStringField(Field, Name.ToString());
		}
	}

	void WriteJsonPoint(FJsonObject& Json, const FVector& Point)
	{
		Json.SetNumberField(TEXT("x"), FMath::RoundToDouble(Point.X));
		Json.SetNumberField(TEXT("y"), FMath::RoundToDouble(Point.Y));
		Json.SetNumberField(TEXT("z"), FMath::RoundToDouble(Point.Z));
	}

	FVector ReadJsonPoint(const FJsonObject& Json)
	{
		return FVector(ReadJsonFloat(Json, TEXT("x")), ReadJsonFloat(Json, TEXT("y")), ReadJsonFloat(Json, TEXT("z")));
	}

	template <class TCallback>
	void ForEachIn(const FJsonObject& Json, const TCHAR* Field, TCallback&& Callback)
	{
		const FValues* Values = nullptr;
		if (Json.TryGetArrayField(Field, Values))
		{
			for (const TSharedPtr<FJsonValue>& Value : *Values)
			{
				const TSharedPtr<FJsonObject>* Entry = nullptr;
				if (Value.IsValid() && Value->TryGetObject(Entry))
				{
					Callback(**Entry);
				}
			}
		}
	}
}

FString UBCLifeSubsystem::ExportSave() const
{
	if (!bReady)
	{
		return FString();
	}
	const float Time = Now();
	const TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetNumberField(TEXT("version"), 1);
	Root->SetNumberField(TEXT("next"), NextFact);
	WriteNameList(*Root, TEXT("missions"), MissionsDone);
	WriteNameList(*Root, TEXT("emptied"), Emptied);

	FValues Persons;
	for (const TSharedPtr<FBCResidentState>& Entry : People)
	{
		const FBCResidentState& Resident = *Entry;
		const TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
		if (Resident.Opinion.Num() > 0)
		{
			TArray<FName> Casts;
			Resident.Opinion.GetKeys(Casts);
			Casts.Sort(FNameLexicalLess());
			const TSharedRef<FJsonObject> Feelings = MakeShared<FJsonObject>();
			for (const FName CastId : Casts)
			{
				Feelings->SetNumberField(CastId.ToString(), RoundShort(Resident.Opinion[CastId]));
			}
			Json->SetObjectField(TEXT("o"), Feelings);
		}
		if (Resident.Known.Num() > 0)
		{
			FValues Known;
			for (const FBCKnownFact& Item : Resident.Known)
			{
				Known.Add(MakeShared<FJsonValueString>(FString::Printf(TEXT("%d %d %d %s"), Item.Fact, static_cast<int32>(Item.Hops), Item.bNames ? 1 : 0, *Item.From.ToString())));
			}
			Json->SetArrayField(TEXT("k"), Known);
		}
		WriteJsonName(*Json, TEXT("stage"), Resident.Stage);
		if (Resident.Fate != EBCFate::Fine)
		{
			Json->SetNumberField(TEXT("fate"), static_cast<int32>(Resident.Fate));
			Json->SetNumberField(TEXT("until"), RoundShort(Resident.FateUntil));
		}
		if (!Resident.AwayWhy.IsNone())
		{
			Json->SetStringField(TEXT("away"), Resident.AwayWhy.ToString());
			Json->SetNumberField(TEXT("awayfor"), RoundShort(Resident.AwayFor));
			Json->SetBoolField(TEXT("awaymind"), Resident.bAwayByMind);
		}
		if (Resident.Generation > 0)
		{
			Json->SetNumberField(TEXT("gen"), Resident.Generation);
			Json->SetStringField(TEXT("gname"), Resident.StandName);
			Json->SetStringField(TEXT("gline"), Resident.StandLine);
			Json->SetNumberField(TEXT("gseed"), Resident.StandSeed);
		}
		if (Resident.Favour != EBCFavourStage::None)
		{
			Json->SetNumberField(TEXT("favour"), static_cast<int32>(Resident.Favour));
			WriteJsonName(*Json, TEXT("by"), Resident.FavourBy);
		}
		WriteJsonHours(*Json, TEXT("silent"), Resident.SilentUntil, Time);
		WriteNameList(*Json, TEXT("met"), Resident.Met);
		TArray<FName> Said;
		for (const FName Item : Resident.SaidAbout)
		{
			if (!Item.ToString().StartsWith(TEXT("news_")))
			{
				Said.Add(Item);
			}
		}
		WriteNameList(*Json, TEXT("said"), Said);
		if (Json->Values.Num() > 0)
		{
			Json->SetStringField(TEXT("id"), Resident.Data->Id.ToString());
			Persons.Add(MakeShared<FJsonValueObject>(Json));
		}
	}
	Root->SetArrayField(TEXT("people"), Persons);

	TArray<int32> FactIds;
	Facts.GetKeys(FactIds);
	FactIds.Sort();
	FValues Happened;
	for (const int32 Id : FactIds)
	{
		const FBCLifeFact& Fact = Facts[Id];
		const TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
		Json->SetNumberField(TEXT("id"), Id);
		Json->SetNumberField(TEXT("deed"), static_cast<int32>(Fact.Public.Deed));
		WriteNameList(*Json, TEXT("doers"), Fact.Doers);
		WriteNameList(*Json, TEXT("names"), Fact.Public.Names);
		WriteJsonName(*Json, TEXT("place"), Fact.Public.Place);
		WriteJsonName(*Json, TEXT("town"), Fact.Public.Town);
		WriteJsonName(*Json, TEXT("victim"), Fact.Public.Victim);
		WriteJsonName(*Json, TEXT("mission"), Fact.Public.Mission);
		WriteJsonName(*Json, TEXT("detail"), Fact.Public.Detail);
		Json->SetNumberField(TEXT("h"), RoundShort(Fact.Public.Hours));
		if (Fact.Public.PrintDay >= 0)
		{
			Json->SetNumberField(TEXT("day"), Fact.Public.PrintDay);
		}
		if (Fact.Public.Amount != 0)
		{
			Json->SetNumberField(TEXT("sum"), Fact.Public.Amount);
		}
		Json->SetNumberField(TEXT("imp"), Fact.Public.Importance);
		Json->SetNumberField(TEXT("w"), RoundShort(Fact.Weight));
		Json->SetBoolField(TEXT("pub"), Fact.bPublic);
		Json->SetNumberField(TEXT("n"), Fact.Public.Doers);
		WriteJsonPoint(*Json, Fact.Position);
		if (!Fact.Public.Headline.IsEmpty())
		{
			Json->SetStringField(TEXT("head"), Fact.Public.Headline);
			Json->SetStringField(TEXT("body"), Fact.Public.Body);
		}
		Happened.Add(MakeShared<FJsonValueObject>(Json));
	}
	Root->SetArrayField(TEXT("facts"), Happened);

	TArray<FName> PlaceIds;
	Places.GetKeys(PlaceIds);
	PlaceIds.Sort(FNameLexicalLess());
	FValues Changed;
	for (const FName Id : PlaceIds)
	{
		const FBCPlaceRecord& Record = Places[Id];
		const TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
		WriteJsonHours(*Json, TEXT("shut"), Record.ShutUntil, Time);
		WriteJsonHours(*Json, TEXT("boarded"), Record.BoardedUntil, Time);
		WriteJsonHours(*Json, TEXT("guarded"), Record.GuardedUntil, Time);
		WriteJsonHours(*Json, TEXT("burnt"), Record.BurntUntil, Time);
		WriteJsonHours(*Json, TEXT("mourning"), Record.MourningUntil, Time);
		WriteJsonHours(*Json, TEXT("grateful"), Record.GratefulUntil, Time);
		WriteJsonHours(*Json, TEXT("keeper"), Record.KeeperDied, 0.f);
		if (Record.Robbed.Num() > 0)
		{
			FValues Times;
			for (const float When : Record.Robbed)
			{
				Times.Add(MakeShared<FJsonValueNumber>(RoundShort(When)));
			}
			Json->SetArrayField(TEXT("robbed"), Times);
		}
		if (Json->Values.Num() > 0)
		{
			Json->SetStringField(TEXT("id"), Id.ToString());
			Changed.Add(MakeShared<FJsonValueObject>(Json));
		}
	}
	Root->SetArrayField(TEXT("places"), Changed);

	TArray<FName> CastIds;
	Dealings.GetKeys(CastIds);
	CastIds.Sort(FNameLexicalLess());
	FValues Theirs;
	for (const FName CastId : CastIds)
	{
		const FBCLifeDealings& Mine = Dealings[CastId];
		const TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
		TArray<FName> Learnt;
		TArray<FName> Used;
		for (const FBCLifeSecret& Secret : Mine.Secrets)
		{
			Learnt.Add(Secret.Id);
			if (Secret.bUsed)
			{
				Used.Add(Secret.Id);
			}
		}
		WriteNameList(*Json, TEXT("secrets"), Learnt);
		WriteNameList(*Json, TEXT("used"), Used);
		WriteNameList(*Json, TEXT("letters"), Mine.Letters);
		WriteNameList(*Json, TEXT("warned"), Mine.Warned);
		WriteJsonHours(*Json, TEXT("betrayed"), Mine.LastBetrayal, 0.f);
		if (Json->Values.Num() > 0)
		{
			Json->SetStringField(TEXT("id"), CastId.ToString());
			Theirs.Add(MakeShared<FJsonValueObject>(Json));
		}
	}
	Root->SetArrayField(TEXT("dealings"), Theirs);

	FValues Calls;
	for (const FBCTip& Tip : Tips)
	{
		const TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
		WriteJsonName(*Json, TEXT("who"), Tip.Resident);
		WriteJsonName(*Json, TEXT("about"), Tip.CastId);
		WriteJsonName(*Json, TEXT("place"), Tip.Place);
		Json->SetNumberField(TEXT("due"), RoundShort(Tip.Due));
		Json->SetNumberField(TEXT("fact"), Tip.Fact);
		WriteJsonPoint(*Json, Tip.Position);
		Calls.Add(MakeShared<FJsonValueObject>(Json));
	}
	Root->SetArrayField(TEXT("tips"), Calls);

	FValues Prices;
	for (const TPair<FName, TMap<FName, float>>& Pair : PriceFactors)
	{
		for (const TPair<FName, float>& One : Pair.Value)
		{
			const TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
			Json->SetStringField(TEXT("id"), Pair.Key.ToString());
			Json->SetStringField(TEXT("by"), One.Key.ToString());
			Json->SetNumberField(TEXT("f"), FMath::RoundToDouble(One.Value * 100.0) / 100.0);
			Prices.Add(MakeShared<FJsonValueObject>(Json));
		}
	}
	Root->SetArrayField(TEXT("prices"), Prices);

	FString Text;
	const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Text);
	FJsonSerializer::Serialize(Root, Writer);
	return Text;
}

bool UBCLifeSubsystem::ImportSave(const FString& Text)
{
	if (!GetWorld() || GetWorld()->GetNetMode() == NM_Client || Text.IsEmpty())
	{
		return false;
	}
	StartUp();
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
	if (!bReady || !FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		return false;
	}
	TArray<FName> Hiding;
	Dealings.GetKeys(Hiding);
	for (const FName CastId : Hiding)
	{
		EndTalk(CastId, false);
		ComeOut(CastId);
	}
	Facts.Reset();
	Places.Reset();
	Dealings.Reset();
	Tips.Reset();
	MissionsDone.Reset();
	Emptied.Reset();
	LastStory.Reset();
	PriceFactors.Reset();
	const TArray<TSharedPtr<FJsonValue>>* Prices = nullptr;
	if (Root->TryGetArrayField(TEXT("prices"), Prices))
	{
		for (const TSharedPtr<FJsonValue>& Value : *Prices)
		{
			const TSharedPtr<FJsonObject>* Json = nullptr;
			FString Id;
			if (Value.IsValid() && Value->TryGetObject(Json) && (*Json)->TryGetStringField(TEXT("id"), Id))
			{
				FString By;
				PriceFactors.FindOrAdd(FName(*Id)).Add((*Json)->TryGetStringField(TEXT("by"), By) ? FName(*By) : FName(TEXT("mission")), FMath::Clamp(ReadJsonFloat(**Json, TEXT("f"), 1.f), 0.25f, 3.f));
				Places.FindOrAdd(FName(*Id));
			}
		}
	}
	NextFact = FMath::Max(1, static_cast<int32>(ReadJsonFloat(*Root, TEXT("next"), 1.f)));
	TArray<FName> Names;
	ReadNameList(*Root, TEXT("missions"), Names);
	MissionsDone.Append(Names);
	Names.Reset();
	ReadNameList(*Root, TEXT("emptied"), Names);
	Emptied.Append(Names);

	ForEachIn(*Root, TEXT("facts"), [this](const FJsonObject& Json)
	{
		FBCLifeFact Fact;
		Fact.Public.Id = static_cast<int32>(ReadJsonFloat(Json, TEXT("id")));
		Fact.Public.Deed = static_cast<EBCDeed>(FMath::Clamp(static_cast<int32>(ReadJsonFloat(Json, TEXT("deed"))), 0, static_cast<int32>(EBCDeed::Story)));
		ReadNameList(Json, TEXT("doers"), Fact.Doers);
		ReadNameList(Json, TEXT("names"), Fact.Public.Names);
		Fact.Public.Place = ReadJsonName(Json, TEXT("place"));
		Fact.Public.Town = ReadJsonName(Json, TEXT("town"));
		Fact.Public.Victim = ReadJsonName(Json, TEXT("victim"));
		Fact.Public.Mission = ReadJsonName(Json, TEXT("mission"));
		Fact.Public.Detail = ReadJsonName(Json, TEXT("detail"));
		Fact.Public.Hours = ReadJsonFloat(Json, TEXT("h"));
		Fact.Public.AirHours = Fact.Public.Hours + 0.75f;
		Fact.NewsUntil = Fact.Public.Hours + 192.f;
		Fact.Public.PrintDay = static_cast<int32>(ReadJsonFloat(Json, TEXT("day"), -1.f));
		Fact.Public.Amount = static_cast<int32>(ReadJsonFloat(Json, TEXT("sum")));
		Fact.Public.Importance = static_cast<uint8>(FMath::Clamp(static_cast<int32>(ReadJsonFloat(Json, TEXT("imp"))), 0, 100));
		Fact.Public.Doers = static_cast<uint8>(FMath::Clamp(static_cast<int32>(ReadJsonFloat(Json, TEXT("n"), 1.f)), 1, 6));
		Fact.Weight = ReadJsonFloat(Json, TEXT("w"), 1.f);
		Json.TryGetBoolField(TEXT("pub"), Fact.bPublic);
		Fact.Position = ReadJsonPoint(Json);
		Json.TryGetStringField(TEXT("head"), Fact.Public.Headline);
		Json.TryGetStringField(TEXT("body"), Fact.Public.Body);
		if (Fact.Public.Id > 0)
		{
			NextFact = FMath::Max(NextFact, Fact.Public.Id + 1);
			Facts.Add(Fact.Public.Id, Fact);
		}
	});

	for (const TSharedPtr<FBCResidentState>& Entry : People)
	{
		FBCResidentState& Resident = *Entry;
		if (Resident.Body.IsValid() && Resident.BorrowedBy.IsNone())
		{
			Release(Resident);
		}
		Resident.Opinion.Reset();
		Resident.Known.Reset();
		Resident.Seen.Reset();
		Resident.Stage = NAME_None;
		Resident.Fate = EBCFate::Fine;
		Resident.FateUntil = 0.f;
		Resident.AwayWhy = NAME_None;
		Resident.AwayFor = 0.f;
		Resident.bAwayByMind = false;
		Resident.Generation = 0;
		Resident.StandName.Reset();
		Resident.StandLine.Reset();
		Resident.StandSeed = 0;
		Resident.Favour = EBCFavourStage::None;
		Resident.FavourBy = NAME_None;
		Resident.SilentUntil = 0.f;
		Resident.Met.Reset();
		Resident.SaidAbout.Reset();
		Resident.PlanKey = -1;
	}
	ForEachIn(*Root, TEXT("people"), [this](const FJsonObject& Json)
	{
		FBCResidentState* Resident = Find(ReadJsonName(Json, TEXT("id")));
		if (!Resident)
		{
			// Written out of the story since this save was made.
			return;
		}
		const TSharedPtr<FJsonObject>* Feelings = nullptr;
		if (Json.TryGetObjectField(TEXT("o"), Feelings))
		{
			for (const auto& Pair : (*Feelings)->Values)
			{
				double Value = 0.0;
				if (Pair.Value.IsValid() && Pair.Value->TryGetNumber(Value))
				{
					Resident->Opinion.Add(FName(*FString(Pair.Key)), FMath::Clamp(static_cast<float>(Value), -150.f, 150.f));
				}
			}
		}
		const FValues* Known = nullptr;
		if (Json.TryGetArrayField(TEXT("k"), Known))
		{
			for (const TSharedPtr<FJsonValue>& Value : *Known)
			{
				TArray<FString> Parts;
				Value->AsString().ParseIntoArray(Parts, TEXT(" "));
				if (Parts.Num() == 4 && Resident->Known.Num() < 20)
				{
					FBCKnownFact Item;
					Item.Fact = FCString::Atoi(*Parts[0]);
					Item.Hops = static_cast<uint8>(FMath::Clamp(FCString::Atoi(*Parts[1]), 0, 200));
					Item.bNames = Parts[2] == TEXT("1");
					Item.From = Parts[3] == TEXT("None") ? NAME_None : FName(*Parts[3]);
					if (const FBCLifeFact* Fact = Facts.Find(Item.Fact))
					{
						Item.Hours = Fact->Public.Hours;
						Resident->Known.Add(Item);
					}
				}
			}
		}
		Resident->Stage = ReadJsonName(Json, TEXT("stage"));
		Resident->Fate = static_cast<EBCFate>(FMath::Clamp(static_cast<int32>(ReadJsonFloat(Json, TEXT("fate"))), 0, 3));
		Resident->AwayWhy = ReadJsonName(Json, TEXT("away"));
		Resident->AwayFor = ReadJsonFloat(Json, TEXT("awayfor"));
		Json.TryGetBoolField(TEXT("awaymind"), Resident->bAwayByMind);
		Resident->FateUntil = ReadJsonFloat(Json, TEXT("until"));
		Resident->Generation = FMath::Max(0, static_cast<int32>(ReadJsonFloat(Json, TEXT("gen"))));
		Json.TryGetStringField(TEXT("gname"), Resident->StandName);
		Json.TryGetStringField(TEXT("gline"), Resident->StandLine);
		double StandSeed = 0.0;
		Resident->StandSeed = Json.TryGetNumberField(TEXT("gseed"), StandSeed) ? static_cast<int32>(StandSeed) : 0;
		Resident->Favour = static_cast<EBCFavourStage>(FMath::Clamp(static_cast<int32>(ReadJsonFloat(Json, TEXT("favour"))), 0, 2));
		Resident->FavourBy = ReadJsonName(Json, TEXT("by"));
		Resident->SilentUntil = ReadJsonFloat(Json, TEXT("silent"));
		TArray<FName> List;
		ReadNameList(Json, TEXT("met"), List);
		Resident->Met.Append(List);
		List.Reset();
		ReadNameList(Json, TEXT("said"), List);
		Resident->SaidAbout.Append(List);
	});

	ForEachIn(*Root, TEXT("places"), [this](const FJsonObject& Json)
	{
		const FName Id = ReadJsonName(Json, TEXT("id"));
		if (Id.IsNone())
		{
			return;
		}
		FBCPlaceRecord& Record = Places.Add(Id);
		Record.ShutUntil = ReadJsonFloat(Json, TEXT("shut"));
		Record.BoardedUntil = ReadJsonFloat(Json, TEXT("boarded"));
		Record.GuardedUntil = ReadJsonFloat(Json, TEXT("guarded"));
		Record.BurntUntil = ReadJsonFloat(Json, TEXT("burnt"));
		Record.MourningUntil = ReadJsonFloat(Json, TEXT("mourning"));
		Record.GratefulUntil = ReadJsonFloat(Json, TEXT("grateful"));
		Record.KeeperDied = ReadJsonFloat(Json, TEXT("keeper"));
		const FValues* Times = nullptr;
		if (Json.TryGetArrayField(TEXT("robbed"), Times))
		{
			for (const TSharedPtr<FJsonValue>& Value : *Times)
			{
				Record.Robbed.Add(static_cast<float>(Value->AsNumber()));
			}
		}
	});

	ForEachIn(*Root, TEXT("dealings"), [this](const FJsonObject& Json)
	{
		const FName CastId = ReadJsonName(Json, TEXT("id"));
		if (CastId.IsNone())
		{
			return;
		}
		FBCLifeDealings& Mine = Dealings.Add(CastId);
		TArray<FName> Learnt;
		TArray<FName> Used;
		ReadNameList(Json, TEXT("secrets"), Learnt);
		ReadNameList(Json, TEXT("used"), Used);
		for (const FName Id : Learnt)
		{
			if (const FBCResidentSecret* Secret = Data().FindSecret(Id))
			{
				FBCLifeSecret& Known = Mine.Secrets.AddDefaulted_GetRef();
				Known.Id = Id;
				Known.Resident = Secret->Owner;
				Known.bUsed = Used.Contains(Id);
			}
		}
		ReadNameList(Json, TEXT("letters"), Mine.Letters);
		TArray<FName> Warned;
		ReadNameList(Json, TEXT("warned"), Warned);
		Mine.Warned.Append(Warned);
		Mine.LastBetrayal = ReadJsonFloat(Json, TEXT("betrayed"), -1000.f);
	});

	ForEachIn(*Root, TEXT("tips"), [this](const FJsonObject& Json)
	{
		FBCTip Tip;
		Tip.Resident = ReadJsonName(Json, TEXT("who"));
		Tip.CastId = ReadJsonName(Json, TEXT("about"));
		Tip.Place = ReadJsonName(Json, TEXT("place"));
		Tip.Due = ReadJsonFloat(Json, TEXT("due"));
		Tip.Fact = static_cast<int32>(ReadJsonFloat(Json, TEXT("fact")));
		Tip.Position = ReadJsonPoint(Json);
		if (!Tip.CastId.IsNone())
		{
			Tips.Add(Tip);
		}
	});

	TArray<FName> Moved;
	for (const TSharedPtr<FBCResidentState>& Entry : People)
	{
		if (!Entry->Stage.IsNone())
		{
			Moved.Add(FName(*(Entry->Data->Id.ToString() + TEXT(">") + Entry->Stage.ToString())));
		}
	}
	PublishDead();
	StateComponent->SetMoved(Moved);
	// Everybody is where the clock says they are, at once.
	LastPlanHours = -1000.f;
	LastHours = -1.f;
	LastHour = -1;
	PublishPlaces();
	Press(false);
	return true;
}

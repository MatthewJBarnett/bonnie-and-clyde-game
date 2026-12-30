#include "BCLawCourts.h"

#include "BCDataSubsystem.h"
#include "BCLawSettings.h"
#include "BCLawStateComponent.h"
#include "BCLawSubsystem.h"
#include "BCLawWitnesses.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Interfaces/BCLegendInterface.h"
#include "Interfaces/BCWordInterface.h"

void FBCLawCourts::StartUp(UBCDataSubsystem& Data)
{
	for (const TPair<FName, FBCLocation>& Pair : Data.GetLocations())
	{
		if (Pair.Value.Radius > 0.f)
		{
			FCourtTown& Town = Towns.AddDefaulted_GetRef();
			Town.Id = Pair.Key;
			Town.Location = Pair.Value.Position;
			Town.Lean = Pair.Key == TEXT("west_dallas") ? 0.35f : Pair.Key == TEXT("boise_city") ? 0.15f : Pair.Key == TEXT("gibsland") ? 0.05f : Pair.Key == TEXT("dallas") ? -0.1f : 0.f;
		}
	}
}

void FBCLawCourts::Spread(FName OutlawId, FName Deed, float Sympathy, float Weight, const FVector& Where)
{
	if (OutlawId.IsNone() || Weight <= 0.f || Towns.IsEmpty())
	{
		return;
	}
	if (IBCWordInterface* Word = IBCWordInterface::Get(Law.GetWorld()))
	{
		FBCWordNote Note;
		Note.Crime = Deed;
		Note.Names = { OutlawId };
		Note.Truth = Note.Names;
		Note.Position = Where;
		Note.Place = Law.PlaceId(Where);
		Note.Who = TEXT("people who were there");
		Note.Sympathy = Sympathy;
		Note.Weight = Weight;
		if (Word->Learn(Note, FName(*(TEXT("town_") + Word->TownAt(Where).ToString())), EBCWordChannel::Seen) > 0)
		{
			return;
		}
	}
	const FCourtTown* Origin = &Towns[0];
	for (const FCourtTown& Town : Towns)
	{
		if (FVector::DistSquared2D(Town.Location, Where) < FVector::DistSquared2D(Origin->Location, Where))
		{
			Origin = &Town;
		}
	}
	const double Today = Law.Day();
	const double RoadSpeed = FMath::Max(0.05, static_cast<double>(GetDefault<UBCLawSettings>()->GossipSpeed));
	FRumour Rumour;
	Rumour.OutlawId = OutlawId;
	Rumour.Deed = Deed;
	Rumour.Sympathy = Sympathy > 0.f ? FMath::Min(1.f, Sympathy * BCLawTables::CastMod(&Law, OutlawId, TEXT("sympathyGain"))) : Sympathy;
	Rumour.Weight = Weight;
	// Printed at six in the morning, if it is worth printing.
	const double Paper = Weight >= 0.6f ? FMath::CeilToDouble(Today - 0.25) + 0.25 : 1.0e9;
	for (const FCourtTown& Town : Towns)
	{
		const double Kilometres = FVector::Dist2D(Town.Location, Where) / 100000.0;
		double Arrival = Today + (&Town == Origin ? 0.01 : Kilometres / RoadSpeed / 24.0);
		if (&Town != Origin && Weight >= 1.f && Law.Witnesses().IsTrunkUp(Origin->Id) && Law.Witnesses().IsTrunkUp(Town.Id))
		{
			Arrival = FMath::Min(Arrival, Today + 0.5 / 24.0);
		}
		Rumour.Arrivals.Add(Town.Id, &Town == Origin ? Arrival : FMath::Min(Arrival, Paper));
	}
	Rumours.Add(Rumour);
	if (Rumours.Num() > 80)
	{
		Rumours.RemoveAt(0);
	}
}

void FBCLawCourts::Hear(FName OutlawId, FName Deed, float Feeling, float Weight, FName Town, bool bAtHome)
{
	if (OutlawId.IsNone() || Weight <= 0.f || !Towns.ContainsByPredicate([Town](const FCourtTown& Entry) { return Entry.Id == Town; }))
	{
		return;
	}
	FVerdict* Verdict = Verdicts.FindOrAdd(Town).Find(OutlawId);
	if (!Verdict)
	{
		Verdict = &Verdicts.FindOrAdd(Town).Add(OutlawId);
		const FCourtTown* Known = Towns.FindByPredicate([Town](const FCourtTown& Entry) { return Entry.Id == Town; });
		Verdict->Opinion = Known ? Known->Lean : 0.f;
	}
	// Everybody likes a bank robber, except the people whose savings were in the bank.
	const float Sympathy = bAtHome && Deed == TEXT("bank_robbery") ? -0.35f : Feeling;
	Verdict->Opinion = FMath::Clamp(Verdict->Opinion + Sympathy * Weight * (bAtHome ? 0.25f : 0.18f), -1.f, 1.f);
	// The story grows with each telling.
	Verdict->Fame = FMath::Clamp(Verdict->Fame + Weight * (bAtHome ? 0.10f : 0.13f), 0.f, 1.f);
}

void FBCLawCourts::Tick()
{
	const double Today = Law.Day();
	for (int32 Index = Rumours.Num() - 1; Index >= 0; --Index)
	{
		FRumour& Rumour = Rumours[Index];
		// The first town to hear is where it happened.
		FName Home;
		double Earliest = 1.0e12;
		for (const TPair<FName, double>& Pair : Rumour.Arrivals)
		{
			if (Rumour.Arrivals.Num() == Towns.Num() && Pair.Value < Earliest)
			{
				Earliest = Pair.Value;
				Home = Pair.Key;
			}
		}
		for (auto It = Rumour.Arrivals.CreateIterator(); It; ++It)
		{
			if (It.Value() <= Today)
			{
				Hear(Rumour.OutlawId, Rumour.Deed, Rumour.Sympathy, Rumour.Weight, It.Key(), It.Key() == Home);
				It.RemoveCurrent();
			}
		}
		if (Rumour.Arrivals.IsEmpty())
		{
			Rumours.RemoveAt(Index);
		}
	}
	if (LastDay < 0.0)
	{
		LastDay = Today;
	}
	const float Passed = static_cast<float>(FMath::Clamp(Today - LastDay, 0.0, 30.0));
	if (Passed > 0.1f)
	{
		LastDay = Today;
		const IBCLegendInterface* Legend = IBCLegendInterface::Get(Law.GetWorld());
		for (TPair<FName, TMap<FName, FVerdict>>& Town : Verdicts)
		{
			const FCourtTown* Known = Towns.FindByPredicate([&Town](const FCourtTown& Entry) { return Entry.Id == Town.Key; });
			for (TPair<FName, FVerdict>& Verdict : Town.Value)
			{
				// News wears off within weeks. What is left is what people believe them to be.
				const FBCLegendStanding Believed = Legend ? Legend->GetStanding(Verdict.Key) : FBCLegendStanding();
				const float Rest = FMath::Clamp((Known ? Known->Lean : 0.f) + 0.5f * Believed.Heart / 100.f * FMath::Min(1.f, Believed.Name / 50.f), -1.f, 1.f);
				Verdict.Value.Opinion = FMath::Lerp(Verdict.Value.Opinion, Rest, FMath::Min(1.f, Passed * 0.04f));
				Verdict.Value.Fame = FMath::Max(FMath::Min(Verdict.Value.Fame, 0.5f * Believed.Name / 100.f), Verdict.Value.Fame - Passed * 0.03f);
			}
		}
	}
	if (UBCLawStateComponent* State = Law.State())
	{
		TArray<FBCTownVerdict> Out;
		Publish(Out);
		State->SetVerdicts(Out);
	}
}

float FBCLawCourts::Opinion(FName OutlawId, FName Town) const
{
	const TMap<FName, FVerdict>* Court = Verdicts.Find(Town);
	if (const FVerdict* Verdict = Court ? Court->Find(OutlawId) : nullptr)
	{
		return Verdict->Opinion;
	}
	const FCourtTown* Known = Towns.FindByPredicate([Town](const FCourtTown& Entry) { return Entry.Id == Town; });
	return Known ? Known->Lean : 0.f;
}

float FBCLawCourts::Fame(FName OutlawId, FName Town) const
{
	const TMap<FName, FVerdict>* Court = Verdicts.Find(Town);
	const FVerdict* Verdict = Court ? Court->Find(OutlawId) : nullptr;
	return Verdict ? Verdict->Fame : 0.f;
}

float FBCLawCourts::BestFame(FName OutlawId) const
{
	float Best = 0.f;
	for (const FCourtTown& Town : Towns)
	{
		Best = FMath::Max(Best, Fame(OutlawId, Town.Id));
	}
	return Best;
}

float FBCLawCourts::LocalOpinion(FName OutlawId, const FVector& Where) const
{
	FName Nearest;
	double Best = TNumericLimits<double>::Max();
	for (const FCourtTown& Town : Towns)
	{
		const double Distance = FVector::DistSquared2D(Town.Location, Where);
		if (Distance < Best)
		{
			Best = Distance;
			Nearest = Town.Id;
		}
	}
	return Opinion(OutlawId, Nearest);
}

void FBCLawCourts::Publish(TArray<FBCTownVerdict>& Out) const
{
	for (const TPair<FName, TMap<FName, FVerdict>>& Town : Verdicts)
	{
		for (const TPair<FName, FVerdict>& Verdict : Town.Value)
		{
			FBCTownVerdict& Entry = Out.AddDefaulted_GetRef();
			Entry.Town = Town.Key;
			Entry.OutlawId = Verdict.Key;
			Entry.Opinion = FMath::RoundToInt32(Verdict.Value.Opinion * 50.f) * 2;
			Entry.Fame = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Verdict.Value.Fame * 50.f) * 2, 0, 100));
		}
	}
}

void FBCLawCourts::Save(FJsonObject& Root) const
{
	TArray<TSharedPtr<FJsonValue>> Rows;
	for (const TPair<FName, TMap<FName, FVerdict>>& Town : Verdicts)
	{
		for (const TPair<FName, FVerdict>& Verdict : Town.Value)
		{
			const TSharedRef<FJsonObject> Row = MakeShared<FJsonObject>();
			Row->SetStringField(TEXT("town"), Town.Key.ToString());
			Row->SetStringField(TEXT("outlaw"), Verdict.Key.ToString());
			// Three digits: the rest only makes the text new, and every guest would get all of it again.
			Row->SetNumberField(TEXT("opinion"), FMath::RoundToDouble(Verdict.Value.Opinion * 1000.0) / 1000.0);
			Row->SetNumberField(TEXT("fame"), FMath::RoundToDouble(Verdict.Value.Fame * 1000.0) / 1000.0);
			Rows.Add(MakeShared<FJsonValueObject>(Row));
		}
	}
	Root.SetArrayField(TEXT("courts"), Rows);
	TArray<TSharedPtr<FJsonValue>> Travelling;
	for (const FRumour& Rumour : Rumours)
	{
		const TSharedRef<FJsonObject> Row = MakeShared<FJsonObject>();
		Row->SetStringField(TEXT("outlaw"), Rumour.OutlawId.ToString());
		Row->SetStringField(TEXT("deed"), Rumour.Deed.ToString());
		Row->SetNumberField(TEXT("sympathy"), FMath::RoundToDouble(Rumour.Sympathy * 1000.0) / 1000.0);
		Row->SetNumberField(TEXT("weight"), FMath::RoundToDouble(Rumour.Weight * 1000.0) / 1000.0);
		const TSharedRef<FJsonObject> Arrivals = MakeShared<FJsonObject>();
		for (const TPair<FName, double>& Pair : Rumour.Arrivals)
		{
			Arrivals->SetNumberField(Pair.Key.ToString(), FMath::RoundToDouble(Pair.Value * 1000.0) / 1000.0);
		}
		Row->SetObjectField(TEXT("arrivals"), Arrivals);
		Travelling.Add(MakeShared<FJsonValueObject>(Row));
	}
	Root.SetArrayField(TEXT("rumours"), Travelling);
}

void FBCLawCourts::Load(const FJsonObject& Root)
{
	Verdicts.Reset();
	Rumours.Reset();
	const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
	if (Root.TryGetArrayField(TEXT("courts"), Rows) && Rows)
	{
		for (const TSharedPtr<FJsonValue>& Value : *Rows)
		{
			const TSharedPtr<FJsonObject> Row = Value.IsValid() ? Value->AsObject() : nullptr;
			FString Town;
			FString Outlaw;
			double Opinion = 0.0;
			double Fame = 0.0;
			if (Row.IsValid() && Row->TryGetStringField(TEXT("town"), Town) && Row->TryGetStringField(TEXT("outlaw"), Outlaw) && Row->TryGetNumberField(TEXT("opinion"), Opinion) && Row->TryGetNumberField(TEXT("fame"), Fame))
			{
				FVerdict& Verdict = Verdicts.FindOrAdd(FName(*Town)).FindOrAdd(FName(*Outlaw));
				Verdict.Opinion = static_cast<float>(FMath::Clamp(Opinion, -1.0, 1.0));
				Verdict.Fame = static_cast<float>(FMath::Clamp(Fame, 0.0, 1.0));
			}
		}
	}
	const TArray<TSharedPtr<FJsonValue>>* Travelling = nullptr;
	if (Root.TryGetArrayField(TEXT("rumours"), Travelling) && Travelling)
	{
		for (const TSharedPtr<FJsonValue>& Value : *Travelling)
		{
			const TSharedPtr<FJsonObject> Row = Value.IsValid() ? Value->AsObject() : nullptr;
			const TSharedPtr<FJsonObject>* Arrivals = nullptr;
			FString Outlaw;
			FString Deed;
			double Sympathy = 0.0;
			double Weight = 0.0;
			if (!Row.IsValid() || !Row->TryGetStringField(TEXT("outlaw"), Outlaw) || !Row->TryGetStringField(TEXT("deed"), Deed) || !Row->TryGetNumberField(TEXT("sympathy"), Sympathy)
				|| !Row->TryGetNumberField(TEXT("weight"), Weight) || !Row->TryGetObjectField(TEXT("arrivals"), Arrivals) || !Arrivals)
			{
				continue;
			}
			FRumour& Rumour = Rumours.AddDefaulted_GetRef();
			Rumour.OutlawId = FName(*Outlaw);
			Rumour.Deed = FName(*Deed);
			Rumour.Sympathy = static_cast<float>(Sympathy);
			Rumour.Weight = static_cast<float>(Weight);
			for (const auto& Pair : (*Arrivals)->Values)
			{
				Rumour.Arrivals.Add(FName(*Pair.Key), Pair.Value->AsNumber());
			}
		}
	}
	LastDay = Law.Day();
}

#include "BCRadioProgramme.h"

#include "BCAudioSubsystem.h"
#include "BCAudioWorldComponent.h"
#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCSpokenLine.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Interfaces/BCMissionsInterface.h"

namespace
{
	constexpr float NoiseSeconds = 2.2f;

	bool ReadPair(const FJsonObject& Object, const TCHAR* Name, int32& OutFirst, int32& OutLast)
	{
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (!Object.TryGetArrayField(Name, Values) || Values->Num() != 2)
		{
			return false;
		}
		OutFirst = FMath::RoundToInt32((*Values)[0]->AsNumber());
		OutLast = FMath::RoundToInt32((*Values)[1]->AsNumber());
		return true;
	}

	/** First may be later than Last: over midnight, or over the new year. */
	bool IsWithin(int32 Value, int32 First, int32 Last, bool bLastToo)
	{
		const bool bBeforeEnd = bLastToo ? Value <= Last : Value < Last;
		return First <= Last ? Value >= First && bBeforeEnd : Value >= First || bBeforeEnd;
	}

	const TCHAR* NameOfWeather(EBCWeather Weather)
	{
		switch (Weather)
		{
		case EBCWeather::Rain:
		case EBCWeather::Storm:
			return TEXT("rain");
		case EBCWeather::DustStorm:
			return TEXT("duststorm");
		case EBCWeather::Snow:
			return TEXT("snow");
		default:
			return TEXT("");
		}
	}
}

bool FBCRadioProgramme::Load(const UObject* Context)
{
	if (bLoaded)
	{
		return true;
	}
	UBCDataSubsystem* Data = UBCDataSubsystem::Get(Context);
	const TArray<TSharedPtr<FJsonValue>>* Entries = Data ? &Data->GetBucket(TEXT("radio")) : nullptr;
	if (!Entries || Entries->IsEmpty())
	{
		return false;
	}
	bLoaded = true;
	TMap<FString, FVector> Places;
	for (const TSharedPtr<FJsonValue>& Value : Data->GetBucket(TEXT("locations")))
	{
		const TSharedPtr<FJsonObject> Place = Value.IsValid() ? Value->AsObject() : nullptr;
		FString Id;
		double X = 0.0;
		double Y = 0.0;
		if (Place.IsValid() && Place->TryGetStringField(TEXT("id"), Id) && Place->TryGetNumberField(TEXT("ux"), X) && Place->TryGetNumberField(TEXT("uy"), Y))
		{
			Places.Add(Id, FVector(X, Y, 0.0));
		}
	}

	for (const TSharedPtr<FJsonValue>& Value : *Entries)
	{
		const TSharedPtr<FJsonObject> Object = Value.IsValid() ? Value->AsObject() : nullptr;
		FString Id;
		FString Kind;
		if (!Object.IsValid() || !Object->TryGetStringField(TEXT("id"), Id) || !Object->TryGetStringField(TEXT("kind"), Kind))
		{
			continue;
		}
		if (Kind == TEXT("station"))
		{
			FBCRadioStation& Station = Stations.AddDefaulted_GetRef();
			Station.Id = FName(*Id);
			FString Call;
			Object->TryGetStringField(TEXT("call"), Call);
			Object->TryGetStringField(TEXT("name"), Station.Name);
			Station.Name = Call + TEXT(", ") + Station.Name;
			ReadPair(*Object, TEXT("onAir"), Station.Opens, Station.Closes);
			FString At;
			double Watts = 0.0;
			Object->TryGetStringField(TEXT("at"), At);
			Object->TryGetNumberField(TEXT("power"), Watts);
			const FVector* Mast = Places.Find(At);
			if (Mast && Watts < 50000.0)
			{
				Station.Mast = *Mast;
				Station.Reach = 70000.0 * FMath::LogX(10.0, FMath::Max(Watts, 10.0));
			}
			if (Station.Id == TEXT("wdt"))
			{
				Station.Recordings = { TEXT("say_news_weather"), TEXT("say_news_town"), TEXT("say_kitchen"), TEXT("say_drama") };
			}
			else if (Station.Id == TEXT("border"))
			{
				Station.Recordings = { TEXT("say_border_tonic"), TEXT("say_border_oil"), TEXT("say_preacher") };
			}
			else if (Station.Id == TEXT("plains"))
			{
				Station.Recordings = { TEXT("say_farm_prices") };
			}
			continue;
		}

		FBCRadioScript Script;
		Script.Id = FName(*Id);
		FString Text;
		Object->TryGetStringField(TEXT("station"), Text);
		Script.Station = FName(*Text);
		Object->TryGetStringField(TEXT("title"), Script.Title);
		Script.bBulletin = Kind == TEXT("bulletin");
		Text.Reset();
		if (Object->TryGetStringField(TEXT("music"), Text) && !Text.IsEmpty())
		{
			Script.Music = FName(*Text);
		}
		const TArray<TSharedPtr<FJsonValue>>* Lines = nullptr;
		if (Object->TryGetArrayField(TEXT("lines"), Lines))
		{
			for (const TSharedPtr<FJsonValue>& Line : *Lines)
			{
				const TArray<TSharedPtr<FJsonValue>>* Words = nullptr;
				if (!Line.IsValid() || !Line->TryGetArray(Words) || Words->Num() < 2)
				{
					continue;
				}
				FBCRadioScript::FLine& Out = Script.Lines.AddDefaulted_GetRef();
				Out.Speaker = (*Words)[0]->AsString();
				Out.Text = (*Words)[1]->AsString();
				Out.bNoise = Out.Speaker == TEXT("sound");
				Out.Seconds = Out.bNoise ? NoiseSeconds : BCSpokenLine::GetSeconds(Out.Text) + 0.6f;
				Script.Seconds += Out.Seconds;
			}
		}
		const TSharedPtr<FJsonObject>* When = nullptr;
		if (Object->TryGetObjectField(TEXT("when"), When))
		{
			const FJsonObject& Rule = **When;
			Rule.TryGetStringField(TEXT("from"), Script.From);
			Rule.TryGetStringField(TEXT("before"), Script.Before);
			Rule.TryGetStringField(TEXT("weekday"), Script.Weekday);
			Rule.TryGetStringField(TEXT("weather"), Script.Weather);
			Text.Reset();
			if (Rule.TryGetStringField(TEXT("after"), Text) && !Text.IsEmpty())
			{
				Script.After = FName(*Text);
			}
			ReadPair(Rule, TEXT("hours"), Script.FirstHour, Script.LastHour);
			ReadPair(Rule, TEXT("months"), Script.FirstMonth, Script.LastMonth);
		}
		if (Script.Lines.Num() > 0)
		{
			ById.Add(Script.Id, Scripts.Num());
			Scripts.Add(MoveTemp(Script));
		}
	}
	return true;
}

const FBCRadioStation* FBCRadioProgramme::FindStation(FName Id) const
{
	return Stations.FindByPredicate([Id](const FBCRadioStation& Station) { return Station.Id == Id; });
}

const FBCRadioScript* FBCRadioProgramme::FindScript(FName Id) const
{
	const int32* Found = ById.Find(Id);
	return Found ? &Scripts[*Found] : nullptr;
}

float FBCRadioProgramme::GetSignal(FName Station, const FVector& Where) const
{
	const FBCRadioStation* Found = FindStation(Station);
	if (!Found || Found->Reach <= 0.0)
	{
		return 1.f;
	}
	const double Far = FVector::Dist2D(Found->Mast, Where) / Found->Reach;
	return static_cast<float>(FMath::Clamp(1.75 - Far * 0.75, 0.3, 1.0));
}

bool FBCRadioProgramme::Fits(const UObject* Context, const FBCRadioScript& Script) const
{
	const ABCGameState* Game = Context->GetWorld()->GetGameState<ABCGameState>();
	if (!Game)
	{
		return false;
	}
	const FDateTime Date = Game->GetDate();
	if (Game->GetDateDay() < 0 && (Script.From.IsEmpty() || Script.Before.IsEmpty()))
	{
		// 1930: only what was written for it. All other scripts speak of 1932 and later.
		return false;
	}
	const FString Today = FString::Printf(TEXT("%04d-%02d-%02d"), Date.GetYear(), Date.GetMonth(), Date.GetDay());
	if ((!Script.From.IsEmpty() && Today.Compare(Script.From) < 0) || (!Script.Before.IsEmpty() && Today.Compare(Script.Before) >= 0))
	{
		return false;
	}
	if ((Script.FirstHour >= 0 && !IsWithin(Date.GetHour(), Script.FirstHour, Script.LastHour, false)) || (Script.FirstMonth > 0 && !IsWithin(Date.GetMonth(), Script.FirstMonth, Script.LastMonth, true)))
	{
		return false;
	}
	if (!Script.Weekday.IsEmpty())
	{
		static const TCHAR* const Days[] = { TEXT("mon"), TEXT("tue"), TEXT("wed"), TEXT("thu"), TEXT("fri"), TEXT("sat"), TEXT("sun") };
		if (Script.Weekday != Days[(Game->GetWeekday() + 6) % 7])
		{
			return false;
		}
	}
	if (!Script.Weather.IsEmpty())
	{
		const IBCEnvironmentInterface* Sky = IBCEnvironmentInterface::Get(Context);
		const FBCRadioStation* Station = FindStation(Script.Station);
		if (!Sky || !Station || Script.Weather != NameOfWeather(Sky->SampleWeather(Station->Mast).Kind))
		{
			return false;
		}
	}
	if (!Script.After.IsNone())
	{
		const int32* Since = News.Find(Script.After);
		// Without an end it is stale after three days, and what happened before this session is old.
		if (!Since || (Script.Before.IsEmpty() && Game->Day > *Since + 3))
		{
			return false;
		}
	}
	return true;
}

bool FBCRadioProgramme::Choose(const UObject* Context, const FBCRadioStation& Station, FBCOnAir& Out)
{
	const ABCGameState* Game = Context->GetWorld()->GetGameState<ABCGameState>();
	if (!Game || !IsWithin(FMath::FloorToInt32(Game->Hour), Station.Opens, Station.Closes, false))
	{
		return false;
	}
	if (const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(Context))
	{
		for (const FBCRadioScript& Script : Scripts)
		{
			if (!Script.After.IsNone() && !News.Contains(Script.After) && Missions->IsMissionDone(Script.After))
			{
				News.Add(Script.After, bNewsKnown ? Game->Day : -1000);
			}
		}
		bNewsKnown = true;
	}

	const auto Send = [this, &Out, &Station](FName Item, float Seconds)
	{
		Out.Station = Station.Id;
		Out.Item = Item;
		Out.Seconds = Seconds;
		Sent.Add(Item, ++Count);
		return true;
	};
	const auto Length = [Context](FName Sound, float Otherwise)
	{
		// A server without a player has no sounds. Then the piece is cut a little short, for everybody alike.
		const UBCAudioSubsystem* Audio = Context->GetWorld()->GetSubsystem<UBCAudioSubsystem>();
		const FBCSoundEntry* Entry = Audio && Audio->GetBank() ? Audio->Find(Sound) : nullptr;
		return Entry && Entry->Seconds > 1.f ? Entry->Seconds : Otherwise;
	};

	const int32 Turn = Turns.FindOrAdd(Station.Id)++;
	const FBCRadioScript* Best = nullptr;
	int32 BestScore = MAX_int32;
	for (const FBCRadioScript& Script : Scripts)
	{
		if (Script.Station != Station.Id || !Fits(Context, Script))
		{
			continue;
		}
		const int32 Last = Sent.FindRef(Script.Id);
		if (Script.bBulletin && Last == 0)
		{
			// News first, once. After that it takes its turn.
			return Send(Script.Id, Script.Seconds + (Script.Music.IsNone() ? 0.f : SongSeconds));
		}
		// Longest unheard first; among the unheard, a different one every evening.
		const int32 Score = Last > 0 ? 1000 + Last : FMath::RandRange(1, 999);
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = &Script;
		}
	}
	// Every sixth item is what the crew has been up to, every fourth a recording, and there is music in between.
	if (Turn % 6 == 5)
	{
		return Send(TEXT("mus_newsreel"), Length(TEXT("mus_newsreel"), 40.f));
	}
	if (Turn % 4 == 2 && Station.Recordings.Num() > 0)
	{
		const FName Item = Station.Recordings[(Turn / 4) % Station.Recordings.Num()];
		return Send(Item, Length(Item, 25.f));
	}
	if (Turn % 2 == 1 || !Best)
	{
		// Mostly blues, as contributor 2 wants it: every other record.
		static const FName Tunes[] = { FName(TEXT("mus_rec_blues")), FName(TEXT("mus_rec_hotjazz")), FName(TEXT("mus_rec_blues_singer")), FName(TEXT("mus_rec_waltz")), FName(TEXT("mus_rec_blues_piano")), FName(TEXT("mus_rec_stringband")),
			FName(TEXT("mus_rec_blues_road")), FName(TEXT("mus_rec_foxtrot")), FName(TEXT("mus_rec_blues_slide")), FName(TEXT("mus_rec_conjunto")), FName(TEXT("mus_rec_blues_train")), FName(TEXT("mus_rec_gospel")), FName(TEXT("mus_rec_blues_trio")), FName(TEXT("mus_rec_boogie")) };
		const int32 Shift = Stations.IndexOfByPredicate([&Station](const FBCRadioStation& Other) { return Other.Id == Station.Id; });
		// Stations start five records apart.
		const FName Tune = Tunes[(Turn / 2 + Shift * 5) % UE_ARRAY_COUNT(Tunes)];
		return Send(Tune, Length(Tune, 88.f));
	}
	return Send(Best->Id, Best->Seconds + (Best->Music.IsNone() ? 0.f : SongSeconds));
}

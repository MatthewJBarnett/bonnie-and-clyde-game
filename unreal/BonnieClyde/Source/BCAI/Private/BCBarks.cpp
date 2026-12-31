#include "BCBarks.h"

#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCNPCCharacter.h"
#include "BCTestMap.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCMissionsInterface.h"

namespace
{
	/** The last lines anybody spoke, newest last. The world is one conversation: a line is not heard again while others are left. */
	TArray<uint32> BarksSaid;
	constexpr int32 MaxBarksSaid = 160;

	void RememberBark(const FString& Line)
	{
		const uint32 Key = GetTypeHash(Line);
		BarksSaid.Remove(Key);
		if (BarksSaid.Num() >= MaxBarksSaid)
		{
			BarksSaid.RemoveAt(0);
		}
		BarksSaid.Add(Key);
	}

	/** One that was not spoken lately. When all were: with bRepeat the one longest ago, else none. */
	FString FreshBark(const TArray<FString>& Lines, bool bRepeat)
	{
		TArray<int32> Free;
		int32 Oldest = INDEX_NONE;
		int32 OldestAt = MAX_int32;
		for (int32 Index = 0; Index < Lines.Num(); ++Index)
		{
			const int32 At = BarksSaid.Find(GetTypeHash(Lines[Index]));
			if (At == INDEX_NONE)
			{
				Free.Add(Index);
			}
			else if (At < OldestAt)
			{
				Oldest = Index;
				OldestAt = At;
			}
		}
		if (Free.Num() > 0)
		{
			return Lines[Free[FMath::RandRange(0, Free.Num() - 1)]];
		}
		return bRepeat && Oldest != INDEX_NONE ? Lines[Oldest] : FString();
	}

	const TCHAR* RoleOf(EBCAIFaction Faction)
	{
		switch (Faction)
		{
		case EBCAIFaction::Guard: return TEXT("guard");
		case EBCAIFaction::Police:
		case EBCAIFaction::Ranger: return TEXT("police");
		case EBCAIFaction::Criminal: return TEXT("criminal");
		case EBCAIFaction::Gang: return TEXT("gang");
		default: return TEXT("civilian");
		}
	}

	/** Lines that fit only sometimes. */
	struct FSometimes
	{
		FName Town;
		FName PlaceType;
		FName Weather;
		FName Time;
		FName Mood;
		FName Season;
		FName After;
		FName About;
		FName Who;
		FString From;
		FString Before;
		TArray<FString> Texts;

		bool Fits(const FBCBarkScene& Scene, const UObject* WorldContext) const
		{
			if ((!Town.IsNone() && Town != Scene.Town) || (!PlaceType.IsNone() && PlaceType != Scene.PlaceType) || (!Weather.IsNone() && Weather != Scene.Weather)
				|| (!Season.IsNone() && Season != Scene.Season) || (!Mood.IsNone() && !Scene.Moods.Contains(Mood)) || (!About.IsNone() && !Scene.Near.Contains(About)) || (!Who.IsNone() && !Scene.Who.Contains(Who))
				|| (Time == TEXT("morning") && !Scene.bMorning) || (Time == TEXT("night") && !Scene.bNight))
			{
				return false;
			}
			// YYYY-MM compares as text.
			if ((!From.IsEmpty() && Scene.Month.Compare(From) < 0) || (!Before.IsEmpty() && Scene.Month.Compare(Before) >= 0))
			{
				return false;
			}
			const IBCMissionsInterface* Missions = After.IsNone() ? nullptr : IBCMissionsInterface::Get(WorldContext);
			return After.IsNone() || (Missions && Missions->IsMissionDone(After));
		}
	};

	/** Role and event. */
	using FKeyOf = TPair<FName, FName>;

	struct FTable
	{
		TMap<FKeyOf, TArray<FString>> Always;
		TMap<FKeyOf, TArray<FSometimes>> Sometimes;
	};

	FName ReadName(const FJsonObject& Object, const TCHAR* Key)
	{
		FString Value;
		return Object.TryGetStringField(Key, Value) ? FName(*Value) : FName();
	}

	const FTable& GetTable(const UObject* WorldContext)
	{
		static FTable Table;
		if (Table.Always.Num() > 0)
		{
			return Table;
		}
		// All lines are in src/content/dialogue_barks: {role, event, lines} and, for some moments only, {role, event, base, when, lines}.
		UBCDataSubsystem* Data = UBCDataSubsystem::Get(WorldContext);
		if (!Data)
		{
			return Table;
		}
		for (const TSharedPtr<FJsonValue>& Value : Data->GetBucket(TEXT("dialogue_barks")))
		{
			const TSharedPtr<FJsonObject> Object = Value.IsValid() ? Value->AsObject() : nullptr;
			TArray<FString> Extra;
			if (!Object.IsValid() || !Object->TryGetStringArrayField(TEXT("lines"), Extra))
			{
				continue;
			}
			const FName Role = ReadName(*Object, TEXT("role"));
			const FName Base = ReadName(*Object, TEXT("base"));
			const TSharedPtr<FJsonObject>* When = nullptr;
			if (Base.IsNone() || !Object->TryGetObjectField(TEXT("when"), When) || !When)
			{
				Table.Always.FindOrAdd(FKeyOf(Role, ReadName(*Object, TEXT("event")))).Append(Extra);
				continue;
			}
			const FJsonObject& Wanted = **When;
			FSometimes& Entry = Table.Sometimes.FindOrAdd(FKeyOf(Role, Base)).AddDefaulted_GetRef();
			Entry.Town = ReadName(Wanted, TEXT("town"));
			Entry.PlaceType = ReadName(Wanted, TEXT("place_type"));
			Entry.Weather = ReadName(Wanted, TEXT("weather"));
			Entry.Time = ReadName(Wanted, TEXT("time"));
			Entry.Mood = ReadName(Wanted, TEXT("mood"));
			Entry.Season = ReadName(Wanted, TEXT("season"));
			Entry.After = ReadName(Wanted, TEXT("after"));
			Entry.About = ReadName(Wanted, TEXT("about"));
			Entry.Who = ReadName(Wanted, TEXT("who"));
			Wanted.TryGetStringField(TEXT("from"), Entry.From);
			Wanted.TryGetStringField(TEXT("before"), Entry.Before);
			Entry.Texts = MoveTemp(Extra);
		}
		return Table;
	}

	/** Lines that fit the moment win two times in three. Empty when this role has nothing. */
	FString PickRole(const APawn* Person, FName Role, FName Event, const FBCBarkScene& Scene)
	{
		const FTable& Table = GetTable(Person);
		const FKeyOf Key(Role, Event);
		TArray<FString> Fitting;
		if (const TArray<FSometimes>* Some = Table.Sometimes.Find(Key))
		{
			for (const FSometimes& Entry : *Some)
			{
				if (Entry.Fits(Scene, Person))
				{
					Fitting.Append(Entry.Texts);
				}
			}
		}
		const TArray<FString>* Plain = Table.Always.Find(Key);
		const bool bPlain = Plain && Plain->Num() > 0;
		FString Line;
		if (Fitting.Num() > 0 && (!bPlain || FMath::FRand() < 0.67f))
		{
			Line = FreshBark(Fitting, !bPlain);
		}
		if (Line.IsEmpty() && bPlain)
		{
			Line = FreshBark(*Plain, Fitting.IsEmpty());
		}
		if (Line.IsEmpty())
		{
			// Everything was said lately: the one longest ago.
			if (bPlain)
			{
				Fitting.Append(*Plain);
			}
			Line = FreshBark(Fitting, true);
		}
		if (!Line.IsEmpty())
		{
			RememberBark(Line);
		}
		return Line;
	}
}

FBCBarkScene BCBarks::Look(const APawn* Person)
{
	FBCBarkScene Scene;
	const UWorld* World = Person ? Person->GetWorld() : nullptr;
	if (!World)
	{
		return Scene;
	}
	if (const ABCNPCCharacter* Body = Cast<ABCNPCCharacter>(Person))
	{
		Scene.Who.Add(Body->IsFemale() ? FName(TEXT("woman")) : FName(TEXT("man")));
		// The look of somebody with a face of their own is their name; the trade is what they were made from.
		Scene.Who.Add(Body->GetSpawn().Look);
		const FString Kind = Body->GetVoiceKind().ToString();
		Scene.Who.Add(Kind.StartsWith(TEXT("old_")) ? FName(TEXT("old")) : Kind.StartsWith(TEXT("young_")) ? FName(TEXT("young")) : FName(TEXT("grown")));
	}
	const FVector Here = Person->GetActorLocation();
	const UBCDataSubsystem* Data = BCTestMap::Is(World) ? nullptr : UBCDataSubsystem::Get(World);
	if (Data)
	{
		double Best = FMath::Square(4500.0);
		float Smallest = TNumericLimits<float>::Max();
		for (const TPair<FName, FBCLocation>& Pair : Data->GetLocations())
		{
			const double Distance = FVector::DistSquared2D(Pair.Value.Position, Here);
			if (Pair.Value.Radius > 0.f)
			{
				// A town. The smallest one wins where two overlap.
				if (Pair.Value.Radius < Smallest && Distance < FMath::Square(static_cast<double>(Pair.Value.Radius)))
				{
					Smallest = Pair.Value.Radius;
					Scene.Town = Pair.Key;
				}
			}
			else if (Distance < Best)
			{
				Best = Distance;
				Scene.PlaceType = Pair.Value.Type;
			}
		}
	}
	if (const IBCEnvironmentInterface* Environment = IBCEnvironmentInterface::Get(World))
	{
		switch (Environment->SampleWeather(Here).Kind)
		{
		case EBCWeather::Rain: Scene.Weather = TEXT("rain"); break;
		case EBCWeather::Storm: Scene.Weather = TEXT("storm"); break;
		case EBCWeather::Fog: Scene.Weather = TEXT("fog"); break;
		case EBCWeather::DustStorm: Scene.Weather = TEXT("duststorm"); break;
		case EBCWeather::Heat: Scene.Weather = TEXT("heat"); break;
		case EBCWeather::Snow: Scene.Weather = TEXT("snow"); break;
		default: break;
		}
	}
	if (const ABCGameState* State = World->GetGameState<ABCGameState>())
	{
		const FDateTime Date = State->GetDate();
		static const TCHAR* const Seasons[] = { TEXT("winter"), TEXT("spring"), TEXT("summer"), TEXT("autumn") };
		Scene.Month = FString::Printf(TEXT("%04d-%02d"), Date.GetYear(), Date.GetMonth());
		Scene.Season = Seasons[(Date.GetMonth() % 12) / 3];
		Scene.bMorning = State->Hour >= 5.f && State->Hour < 11.f;
		Scene.bNight = State->Hour >= 21.f || State->Hour < 5.f;
		for (const APlayerState* Player : State->PlayerArray)
		{
			const IBCPlayerInterface* Human = Player ? Cast<IBCPlayerInterface>(Player->GetPlayerController()) : nullptr;
			const APawn* Other = Human ? Human->GetPlayerCharacter() : nullptr;
			const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Other);
			if (Character && Other != Person && FVector::DistSquared(Other->GetActorLocation(), Here) < FMath::Square(2500.0))
			{
				Scene.Near.Add(Character->GetCastId());
			}
		}
	}
	if (const ABCPlayerState* Player = Person->GetPlayerState<ABCPlayerState>())
	{
		const IBCLawInterface* Law = IBCLawInterface::Get(World);
		const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person);
		if (Law && Law->GetHeat(Player) >= 1.f)
		{
			Scene.Moods.Add(TEXT("hunted"));
		}
		if (Combatant && Combatant->GetWoundLevel() > 0.5f)
		{
			Scene.Moods.Add(TEXT("hurt"));
		}
		if (Player->Money < 500)
		{
			Scene.Moods.Add(TEXT("broke"));
		}
		else if (Player->Money > 100000)
		{
			Scene.Moods.Add(TEXT("flush"));
		}
	}
	return Scene;
}

FString BCBarks::PickCast(const APawn* Person, FName CastId, FName Event)
{
	return Person && !CastId.IsNone() ? PickRole(Person, CastId, Event, Look(Person)) : FString();
}

FString BCBarks::Pick(const ABCNPCCharacter* Person, FName Event, const TMap<FString, FString>& Words)
{
	const FBCBarkScene Scene = Look(Person);
	const EBCAIFaction Faction = Person->GetFaction();
	// Known companions have words of their own, then the gang's; clerks fall back on the townspeople's, guards on the police's.
	const FName Roles[] = { Person->GetPersonId(), Person->GetAIRole() == EBCAIRole::Clerk ? FName(TEXT("clerk")) : FName(), FName(RoleOf(Faction)), Faction == EBCAIFaction::Guard ? FName(TEXT("police")) : FName() };
	for (const FName Role : Roles)
	{
		FString Line = Role.IsNone() ? FString() : PickRole(Person, Role, Event, Scene);
		if (Line.IsEmpty())
		{
			continue;
		}
		for (const TPair<FString, FString>& Word : Words)
		{
			Line.ReplaceInline(*Word.Key, *Word.Value);
		}
		Line.ReplaceInline(TEXT("{o}"), TEXT("that stranger"));
		Line.ReplaceInline(TEXT("{town}"), TEXT("this town"));
		Line.ReplaceInline(TEXT("{dir}"), TEXT("north"));
		Line.ReplaceInline(TEXT("{n}"), TEXT("some"));
		Line.ReplaceInline(TEXT("{victim}"), TEXT("him"));
		Line.ReplaceInline(TEXT("{place}"), TEXT("the store"));
		return Line;
	}
	return FString();
}

FString BCBarks::Driver(const APawn* Person, FName Event)
{
	return Person ? PickRole(Person, TEXT("driver"), Event, Look(Person)) : FString();
}

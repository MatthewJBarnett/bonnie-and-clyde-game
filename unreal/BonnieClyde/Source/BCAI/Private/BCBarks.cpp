#include "BCBarks.h"

#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCNPCCharacter.h"
#include "BCTestMap.h"
#include "BCVoiceLines.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCMissionsInterface.h"

namespace
{
	/** When each line was last spoken, by whomever. The world is one conversation. Real seconds: two evenings of the calendar can lie in one of the player's. */
	TMap<uint32, double> BarksSaid;

	/** Seconds before a line may be heard again. tools/bark-count.mjs reads these numbers and sets. */
	constexpr double UrgentRest = 600.0;
	/** Cries of fright. There are about twenty, and a street that has cried them all must not be silent for ten minutes. Those without words fill the rest. */
	constexpr double FearRest = 60.0;
	/** When every line of a kind has been said lately, the one longest ago is taken again: after a minute what has a reason, after ten minutes small talk. */
	constexpr double AgainRest = 60.0;
	constexpr double AgainChatRest = 600.0;
	constexpr double WordRest = 1500.0;
	/** Small talk, and with it every joke: once in an evening. */
	constexpr double ChatRest = 10800.0;
	/** One of the ten in the Grapevine game: nothing twice in an hour. */
	constexpr double PartnerRest = 3600.0;
	/** Small talk of up to this many letters is only a word: "Good evening." */
	constexpr int32 ShortLine = 24;

	enum class ERest : uint8 { Urgent, Word, Chat, Partner, Fear };

	ERest RestFor(FName Event)
	{
		static const TSet<FName> ChatEvents = { TEXT("idle"), TEXT("drive_idle"), TEXT("greet"), TEXT("greet_night"), TEXT("greet_warm"), TEXT("greet_cold"), TEXT("gossip"), TEXT("browse"), TEXT("arrive"), TEXT("night"), TEXT("preach"), TEXT("vendor"),
			TEXT("beg"), TEXT("cheer"), TEXT("rain"), TEXT("storm"), TEXT("cold"), TEXT("heat"), TEXT("fog"), TEXT("dust") };
		static const TSet<FName> WordEvents = { TEXT("sale"), TEXT("bye"), TEXT("thanks"), TEXT("calm"), TEXT("bump"), TEXT("horn"), TEXT("tip_clear"), TEXT("drive"), TEXT("switch"), TEXT("robbery"), TEXT("vault"), TEXT("paid"), TEXT("escaped"), TEXT("special"), TEXT("recognised") };
		static const TSet<FName> FearEvents = { TEXT("flee"), TEXT("cower"), TEXT("gawk"), TEXT("scared_gun"), TEXT("phone"), TEXT("body"), TEXT("nearmiss") };
		return FearEvents.Contains(Event) ? ERest::Fear : ChatEvents.Contains(Event) ? ERest::Chat : WordEvents.Contains(Event) ? ERest::Word : ERest::Urgent;
	}

	void RememberBark(const FString& Line)
	{
		const double Now = FPlatformTime::Seconds();
		if (BarksSaid.Num() > 2000)
		{
			for (auto It = BarksSaid.CreateIterator(); It; ++It)
			{
				if (Now - It.Value() > ChatRest)
				{
					It.RemoveCurrent();
				}
			}
		}
		BarksSaid.Add(GetTypeHash(Line), Now);
	}

	/** The Grapevine game (docs/unreal/WORDS.md): what people say in the street has ten words at most. */
	constexpr int32 MostWords = 10;

	int32 CountWords(const FString& Text)
	{
		TArray<FString> Words;
		return Text.ParseIntoArrayWS(Words);
	}

	/** One that has rested long enough. When none has: with bAnyway the one longest ago, else nothing, and the person is silent. */
	FString FreshBark(const TArray<FString>& Lines, ERest Rest, bool bAnyway)
	{
		const double Now = FPlatformTime::Seconds();
		TArray<int32> Free;
		int32 Oldest = INDEX_NONE;
		double OldestAt = TNumericLimits<double>::Max();
		for (int32 Index = 0; Index < Lines.Num(); ++Index)
		{
			const double* At = BarksSaid.Find(GetTypeHash(Lines[Index]));
			const double Pause = Rest == ERest::Fear ? FearRest : Rest == ERest::Partner ? PartnerRest : Rest == ERest::Urgent ? UrgentRest : Rest == ERest::Word || Lines[Index].Len() <= ShortLine ? WordRest : ChatRest;
			if (!At || Now - *At >= Pause)
			{
				Free.Add(Index);
			}
			else if (*At < OldestAt)
			{
				Oldest = Index;
				OldestAt = *At;
			}
		}
		if (Free.Num() > 0)
		{
			return Lines[Free[FMath::RandRange(0, Free.Num() - 1)]];
		}
		const double Again = Rest == ERest::Chat ? AgainChatRest : Rest == ERest::Partner ? PartnerRest : AgainRest;
		return Oldest != INDEX_NONE && (bAnyway || Now - OldestAt >= Again) ? Lines[Oldest] : FString();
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

	/** "Mr. Clyde, can I drive?" is said to Clyde, and only when he is there. */
	bool IsForSomebodyHere(const FString& Text, const FBCBarkScene& Scene)
	{
		return (!Text.Contains(TEXT("Mr. Clyde")) || Scene.Near.Contains(FName(TEXT("clyde")))) && (!Text.Contains(TEXT("Miss Bonnie")) || Scene.Near.Contains(FName(TEXT("bonnie"))));
	}

	/** Lines that fit the moment win two times in three. Empty when this role has nothing, or nothing that has rested. bOutHas: it has lines for this. */
	FString PickRole(const APawn* Person, FName Role, FName Event, const FBCBarkScene& Scene, bool bAnswer, bool* bOutHas = nullptr)
	{
		const FTable& Table = GetTable(Person);
		const FKeyOf Key(Role, Event);
		const ERest Rest = !Cast<ABCNPCCharacter>(Person) && BCTestMap::IsTownGame(Person->GetWorld()) ? ERest::Partner : RestFor(Event);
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
		const TArray<FString>* All = Table.Always.Find(Key);
		TArray<FString> Said;
		if (All)
		{
			Said = All->FilterByPredicate([&Scene](const FString& Text) { return IsForSomebodyHere(Text, Scene); });
		}
		if (BCTestMap::IsTownGame(Person->GetWorld()))
		{
			const auto IsShort = [](const FString& Text) { return CountWords(Text) <= MostWords; };
			const TArray<FString> ShortFitting = Fitting.FilterByPredicate(IsShort);
			const TArray<FString> ShortSaid = Said.FilterByPredicate(IsShort);
			// Orders of the police and answers are better long than missing. Everybody else is silent.
			if (ShortFitting.Num() + ShortSaid.Num() > 0 || (Rest != ERest::Urgent && Rest != ERest::Fear && !bAnswer))
			{
				Fitting = ShortFitting;
				Said = ShortSaid;
			}
			const ABCNPCCharacter* Speaker = Cast<ABCNPCCharacter>(Person);
			{
				// What has a recording comes before what nobody would hear (tools/voice-check.mjs). Small talk without a voice is left out.
				// One of the ten speaks as themselves.
				const FName Kind = Speaker ? Speaker->GetVoiceKind() : Role;
				const auto HasVoice = [Kind](const FString& Text) { return BCVoiceLines::FindKind(Text, Kind) != nullptr || BCVoiceLines::Find(Text, Kind) != nullptr; };
				const TArray<FString> HeardFitting = Fitting.FilterByPredicate(HasVoice);
				const TArray<FString> HeardSaid = Said.FilterByPredicate(HasVoice);
				if (HeardFitting.Num() + HeardSaid.Num() > 0 || (Rest == ERest::Chat && !bAnswer))
				{
					Fitting = HeardFitting;
					Said = HeardSaid;
				}
			}
		}
		const TArray<FString>* Plain = &Said;
		const bool bPlain = Said.Num() > 0;
		if (bOutHas)
		{
			*bOutHas = bPlain || Fitting.Num() > 0;
		}
		FString Line;
		if (const ABCNPCCharacter* Asked = bAnswer ? Cast<ABCNPCCharacter>(Person) : nullptr)
		{
			// Whoever is spoken to answers aloud, if one of the recorded lines has rested.
			const FName Voice = Asked->GetVoiceKind();
			const auto Recorded = [Voice](const FString& Text) { return BCVoiceLines::FindKind(Text, Voice) != nullptr; };
			TArray<FString> Aloud = Fitting.FilterByPredicate(Recorded);
			if (bPlain)
			{
				Aloud.Append(Plain->FilterByPredicate(Recorded));
			}
			Line = FreshBark(Aloud, Rest, false);
		}
		if (Line.IsEmpty() && Fitting.Num() > 0 && (!bPlain || FMath::FRand() < 0.67f))
		{
			Line = FreshBark(Fitting, Rest, false);
		}
		if (Line.IsEmpty() && bPlain)
		{
			Line = FreshBark(*Plain, Rest, false);
		}
		if (Line.IsEmpty())
		{
			Line = FreshBark(Fitting, Rest, false);
		}
		if (Line.IsEmpty() && bAnswer)
		{
			// Everything was said lately, but somebody has asked: the one longest ago.
			if (bPlain)
			{
				Fitting.Append(*Plain);
			}
			Line = FreshBark(Fitting, Rest, true);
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
		// Who stands in a house talks of that house. By the nearest place on the map alone, every clerk within 45 m of the bank asked for a deposit, the butcher too.
		const UBCBuildingService* Buildings = UBCBuildingService::Get(World);
		if (const FBCBuildingInfo* House = Buildings ? Buildings->GetBuildingAt(Here) : nullptr)
		{
			static const TMap<FName, FName> Kinds = {
				{ TEXT("general"), TEXT("store") }, { TEXT("grocery"), TEXT("store") }, { TEXT("guns"), TEXT("gunsmith") }, { TEXT("tailor"), TEXT("clothing") }, { TEXT("dry"), TEXT("clothing") },
				{ TEXT("home"), TEXT("house") }, { TEXT("lobby"), TEXT("hotel") } };
			const FName* Kind = Kinds.Find(House->Use);
			Scene.PlaceType = Kind ? *Kind : House->Use;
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
	return Person && !CastId.IsNone() ? PickRole(Person, CastId, Event, Look(Person), false) : FString();
}

FString BCBarks::Pick(const ABCNPCCharacter* Person, FName Event, const TMap<FString, FString>& Words, bool bAnswer)
{
	const FBCBarkScene Scene = Look(Person);
	const EBCAIFaction Faction = Person->GetFaction();
	// In the town by itself somebody with a name and a part (Knuckles Doyle, Opal Reeves, the guard) does not chat like a passer-by. They cry out like everybody; small talk is their own, or none.
	static const TSet<FName> PasserBy = { TEXT("recognise"), TEXT("cheer"), TEXT("warn"), TEXT("bye"), TEXT("night"), TEXT("morning") };
	const bool bOwnPart = (Faction == EBCAIFaction::Guard || (Faction == EBCAIFaction::Civilian && !Person->GetSpawn().Name.IsEmpty())) && BCTestMap::IsTownGame(Person->GetWorld()) && (RestFor(Event) == ERest::Chat || PasserBy.Contains(Event));
	// Known companions have words of their own, then the gang's; clerks fall back on the townspeople's, guards on the police's.
	const FName Roles[] = { Person->GetPersonId(), Person->GetAIRole() == EBCAIRole::Clerk ? FName(TEXT("clerk")) : FName(), FName(RoleOf(Faction)), Faction == EBCAIFaction::Guard ? FName(TEXT("police")) : FName() };
	for (const FName Role : Roles)
	{
		if (bOwnPart && (Role == TEXT("civilian") || Role == TEXT("police")))
		{
			continue;
		}
		bool bHas = false;
		FString Line = Role.IsNone() ? FString() : PickRole(Person, Role, Event, Scene, bAnswer, &bHas);
		if (Line.IsEmpty())
		{
			if (bHas && Role == TEXT("clerk"))
			{
				// Has said it all lately. The words of a passer-by would be the wrong ones behind a counter.
				return FString();
			}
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
	return Person ? PickRole(Person, TEXT("driver"), Event, Look(Person), false) : FString();
}

FString BCBarks::Answer(const ABCNPCCharacter* Person, FName Event, const TMap<FString, FString>& Words)
{
	// Not every kind of person has lines for every moment: a gang has no greeting, a crook no gossip.
	for (const FName Moment : { Event, FName(TEXT("greet")), FName(TEXT("idle")) })
	{
		const FString Line = Pick(Person, Moment, Words, true);
		if (!Line.IsEmpty())
		{
			return Line;
		}
	}
	return Fresh({ TEXT("Hello. Can I help you?"), TEXT("Hello. How are you today?"), TEXT("Is everything all right here?") }, false, true);
}

FString BCBarks::Fresh(const TArray<FString>& Lines, bool bUrgent, bool bAnswer)
{
	const FString Line = FreshBark(Lines, bUrgent ? ERest::Urgent : ERest::Chat, bAnswer);
	if (!Line.IsEmpty())
	{
		RememberBark(Line);
	}
	return Line;
}

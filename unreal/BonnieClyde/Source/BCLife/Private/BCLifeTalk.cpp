// What players and residents say to each other and do for each other.

#include "BCDataSubsystem.h"
#include "BCTestMap.h"
#include "BCGameFramework.h"
#include "BCLegend.h"
#include "BCLegendStateComponent.h"
#include "BCLifeData.h"
#include "BCLifePlayerComponent.h"
#include "BCLifeSettings.h"
#include "BCLifeStateComponent.h"
#include "BCLifeSubsystem.h"
#include "BCRecordComponent.h"
#include "BCWord.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCHearingInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCMindInterface.h"
#include "Interfaces/BCWorldGenInterface.h"

namespace
{
	const FName HideLock(TEXT("life_hide"));
	const TCHAR* const PromptPrefix = TEXT("life_search_");
	const TCHAR* const WayOutPrefix = TEXT("life_out_");

	bool IsWounded(const APawn* Pawn)
	{
		const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Pawn);
		return Combatant && Combatant->GetCondition() == EBCCondition::Able && Combatant->GetHealth() < Combatant->GetMaxHealth() - 1.f;
	}

	bool IsAble(const APawn* Pawn)
	{
		const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Pawn);
		return Pawn && (!Combatant || Combatant->GetCondition() == EBCCondition::Able);
	}

	int32 PriceOfSilence(const FBCResidentData& Person)
	{
		return Person.PriceCents > 0 ? Person.PriceCents : 500 + FMath::RoundToInt32(15.f * Person.Traits.Greedy) * 100;
	}
}

void UBCLifeSubsystem::Tell(const FBCLifePlayer& Player, const FString& Text, bool bBad) const
{
	if (UBCInteractionServiceBase* Service = UBCInteractionServiceBase::Get(this))
	{
		Service->Notify(Player.Pawn, FText::FromString(Text), bBad);
	}
}

UBCLifePlayerComponent* UBCLifeSubsystem::ComponentOf(APlayerState* Player) const
{
	return Player ? Player->FindComponentByClass<UBCLifePlayerComponent>() : nullptr;
}

// ---------------------------------------------------------------- lines

namespace
{
	/** The Grapevine game (docs/unreal/WORDS.md): one sentence of ten words at most, and one can go. */
	bool IsShortLine(const FString& Text)
	{
		TArray<FString> Words;
		return Text.ParseIntoArrayWS(Words) <= 10;
	}
}

FString UBCLifeSubsystem::Line(FBCResidentState& Resident, FName Kind)
{
	if (Resident.Generation > 0)
	{
		return SuccessorLine(Resident);
	}
	if (BCTestMap::IsLeftOut(GetWorld(), TEXT("strangers")))
	{
		// These promise something the small game does not have: things kept behind the lamp oil, a tunnel, eggs, a sack with silver.
		Kind = Kind == TEXT("wanted") ? FName(TEXT("cold")) : Kind == TEXT("warm") || Kind == TEXT("hint") || Kind == TEXT("helped") || Kind == TEXT("work") ? FName(TEXT("greet")) : Kind;
	}
	if (BCTestMap::IsTownGame(GetWorld()))
	{
		for (const FName One : { Kind, FName(TEXT("greet")) })
		{
			const TArray<FString>* All = Resident.Data->Lines.Find(One);
			const TArray<FString> Short = All ? All->FilterByPredicate(&IsShortLine) : TArray<FString>();
			if (Short.Num() > 0)
			{
				return Short[FMath::RandHelper(Short.Num())];
			}
		}
		return TEXT("Hello. How are you today?");
	}
	TArray<const FString*, TInlineAllocator<8>> Newer;
	for (const FBCLaterLine& Later : Resident.Data->Later)
	{
		if (Later.Event == Kind && IsOpen(Later.Gate))
		{
			Newer.Add(&Later.Text);
		}
	}
	if (Newer.Num() > 0 && FMath::FRand() < 0.65f)
	{
		return *Newer[FMath::RandHelper(Newer.Num())];
	}
	const TArray<FString>* Lines = Resident.Data->Lines.Find(Kind);
	if (!Lines || Lines->Num() == 0)
	{
		Kind = TEXT("greet");
		Lines = Resident.Data->Lines.Find(Kind);
		if (!Lines || Lines->Num() == 0)
		{
			return FString();
		}
	}
	int32 Index = FMath::RandHelper(Lines->Num());
	if (Resident.LastLineOf == Kind && Resident.LastLine == Index)
	{
		Index = (Index + 1) % Lines->Num();
	}
	Resident.LastLineOf = Kind;
	Resident.LastLine = Index;
	return (*Lines)[Index];
}

bool UBCLifeSubsystem::IsHarmKnown(const FBCResidentState& Resident, FName CastId) const
{
	return Resident.Known.ContainsByPredicate([&](const FBCKnownFact& Known)
	{
		const FBCLifeFact* Fact = Known.bNames ? Facts.Find(Known.Fact) : nullptr;
		return Fact && Fact->Doers.Contains(CastId) && FeelAbout(Resident, *Fact) < -4.f;
	});
}

FString UBCLifeSubsystem::Greeting(FBCResidentState& Resident, const FBCLifePlayer& Player)
{
	const FBCResidentData& Person = *Resident.Data;
	const float Opinion = OpinionOf(Resident, Player.CastId);
	const float Friend = UBCLifeSettings::Get().FriendAt;
	const float Time = Now();
	if (Resident.Generation > 0)
	{
		return SuccessorLine(Resident);
	}

	// A letter was delivered for them.
	if (Resident.Favour == EBCFavourStage::Done && Person.Favour.Kind == TEXT("letter") && !Resident.SaidAbout.Contains(TEXT("thanks")))
	{
		Resident.SaidAbout.Add(TEXT("thanks"));
		return Person.Favour.Thanks;
	}
	// Something that changed their life.
	for (const TPair<FName, TArray<FString>>& Pair : Person.Lines)
	{
		FString Mission = Pair.Key.ToString();
		if (Mission.RemoveFromStart(TEXT("done:")) && Pair.Value.Num() > 0)
		{
			const FName Id(*Mission);
			if (MissionsDone.Contains(Id) && !Resident.SaidAbout.Contains(Id))
			{
				Resident.SaidAbout.Add(Id);
				return Pair.Value[FMath::RandHelper(Pair.Value.Num())];
			}
		}
	}
	if (Player.Heat >= 1.f && Opinion > -15.f && HasHeard(Resident, Player.CastId))
	{
		return Line(Resident, TEXT("wanted"));
	}
	const auto Remembers = [&](EBCDeed First, EBCDeed Second, float Hours)
	{
		const FBCResidentLife& Life = LifeOf(Resident);
		return Resident.Known.ContainsByPredicate([&](const FBCKnownFact& Known)
		{
			const FBCLifeFact* Fact = Known.bNames ? Facts.Find(Known.Fact) : nullptr;
			if (!Fact || !Fact->Doers.Contains(Player.CastId) || (Fact->Public.Deed != First && Fact->Public.Deed != Second) || Time - Fact->Public.Hours > Hours)
			{
				return false;
			}
			const bool bMurder = First == EBCDeed::Murder;
			return bMurder || Fact->Public.Victim == Person.Id || Fact->Public.Place == Life.Work.GetId() || Fact->Public.Place == Life.Home.GetId();
		});
	};
	if (Remembers(EBCDeed::Murder, EBCDeed::OfficerKilled, 96.f) && FMath::FRand() < 0.75f)
	{
		return Line(Resident, TEXT("killed"));
	}
	if (Remembers(EBCDeed::Robbery, EBCDeed::BankRobbery, 160.f) && FMath::FRand() < 0.75f)
	{
		return Line(Resident, TEXT("robbed"));
	}
	if (Remembers(EBCDeed::Favour, EBCDeed::Kindness, 60.f) && FMath::FRand() < 0.6f)
	{
		return Line(Resident, TEXT("helped"));
	}
	if (!BCTestMap::IsLeftOut(GetWorld(), TEXT("legend")) && HasHeard(Resident, Player.CastId) && FMath::FRand() < (Resident.Met.Contains(Player.CastId) ? 0.12f : 0.35f + 0.5f * Legend().FaceOf(Player.CastId) / 100.f))
	{
		const FString Known = LegendState()->GetGreeting(Player.CastId, FMath::Rand());
		if (!Known.IsEmpty())
		{
			return Known;
		}
	}
	if (Person.Lines.Contains(Player.CastId) && FMath::FRand() < 0.6f)
	{
		return Line(Resident, Player.CastId);
	}
	if (Opinion <= -20.f)
	{
		return Line(Resident, TEXT("cold"));
	}
	const FBCLifeDealings* Mine = Dealings.Find(Player.CastId);
	const bool bHasSecret = Person.Secrets.ContainsByPredicate([&](const FBCResidentSecret& Secret)
	{
		return IsOpen(Secret.Gate) && (!Mine || !Mine->Secrets.ContainsByPredicate([&](const FBCLifeSecret& Known) { return Known.Id == Secret.Id; }));
	});
	if (Opinion >= Friend)
	{
		return Line(Resident, bHasSecret && FMath::FRand() < 0.4f ? TEXT("hint") : TEXT("warm"));
	}
	if (FMath::FRand() < 0.4f)
	{
		const FBCWeatherSample Weather = WeatherAt(Resident.Position);
		const FName Sky = Weather.Dust > 0.4f ? FName(TEXT("duststorm")) : Weather.Rain > 0.3f ? FName(TEXT("rain")) : Weather.Snowfall > 0.2f || Weather.SnowCover > 0.4f ? FName(TEXT("snow"))
			: Weather.Mist > 0.45f ? FName(TEXT("fog")) : Weather.Heat > 0.5f ? FName(TEXT("heat")) : NAME_None;
		if (!Sky.IsNone() && Person.Lines.Contains(Sky))
		{
			return Line(Resident, Sky);
		}
	}
	const float Hour = FMath::Fmod(Time, 24.f);
	if (FMath::FRand() < 0.45f)
	{
		if (Hour >= 5.f && Hour < 11.f)
		{
			return Line(Resident, TEXT("morning"));
		}
		if (Hour >= 20.f || Hour < 5.f)
		{
			return Line(Resident, TEXT("night"));
		}
		if (Resident.At == LifeOf(Resident).Work.GetId() && Person.Lines.Contains(TEXT("work")))
		{
			return Line(Resident, TEXT("work"));
		}
	}
	return Line(Resident, TEXT("greet"));
}

namespace
{
	struct FGossipForm
	{
		EBCDeed Deed;
		const TCHAR* Text;
	};

	/** What people tell each other, after "They say that"; {when} is " yesterday" or nothing. tools/pressroom.mjs reads this table. */
	const FGossipForm GossipForms[] = {
		{ EBCDeed::Robbery, TEXT("{who} held up {place}{when}") },
		{ EBCDeed::BankRobbery, TEXT("{who} robbed {place}{when}") },
		{ EBCDeed::Mugging, TEXT("{who} robbed {whom} in the street{when}") },
		{ EBCDeed::Assault, TEXT("{who} beat up {whom} {where}{when}") },
		{ EBCDeed::Murder, TEXT("{who} killed {whom} {where}{when}") },
		{ EBCDeed::OfficerKilled, TEXT("{who} killed an officer {where}{when}") },
		{ EBCDeed::Arson, TEXT("{who} burned down {place}{when}") },
		{ EBCDeed::Explosion, TEXT("{who} set off dynamite {where}{when}") },
		{ EBCDeed::RunOver, TEXT("{who} ran over {whom} {where}{when} and didn't stop") },
		{ EBCDeed::HostageTaken, TEXT("{who} took a hostage {where}{when}") },
		{ EBCDeed::HostageFreed, TEXT("{who} let a hostage go{when}, and the hostage wasn't hurt") },
		{ EBCDeed::Kindness, TEXT("{who} gave money to {whom}{when} and didn't want anything for it") },
		{ EBCDeed::Favour, TEXT("{who} helped {whom}{when}") },
		{ EBCDeed::Threat, TEXT("{who} pulled a gun on {whom}{when}") },
		{ EBCDeed::Escape, TEXT("{who} got away from the police{when}") },
		{ EBCDeed::Arrest, TEXT("the police arrested {who}{when}") },
		{ EBCDeed::Betrayal, TEXT("somebody told the police where to look for {who}{when}") },
		{ EBCDeed::Informer, TEXT("{whom} called the police{when}") }
	};
}

FString UBCLifeSubsystem::Gossipy(const FBCLifeFact& Fact, const FBCKnownFact& Known) const
{
	const FBCPublicFact& Public = Fact.Public;
	FString Who = Public.Doers > 1 ? TEXT("some people") : TEXT("somebody");
	if (Known.bNames && Fact.Doers.Num() > 0)
	{
		Who.Reset();
		for (int32 Index = 0; Index < Fact.Doers.Num(); ++Index)
		{
			Who += (Index == 0 ? TEXT("") : Index == Fact.Doers.Num() - 1 ? TEXT(" and ") : TEXT(", ")) + BCLife::CastName(this, Fact.Doers[Index]);
		}
	}
	const FBCResidentData* Victim = Data().Find(Public.Victim);
	const FString Whom = !Public.DeadName.IsEmpty() ? Public.DeadName : Victim ? Victim->Name : FString(Public.Deed == EBCDeed::Kindness || Public.Deed == EBCDeed::Favour ? TEXT("a poor family") : TEXT("a man"));
	const FString Place = BCLife::PlaceText(this, Public.Place);
	FString What;
	for (const FGossipForm& Form : GossipForms)
	{
		if (Form.Deed == Public.Deed)
		{
			What = Form.Text;
			break;
		}
	}
	if (What.IsEmpty())
	{
		// A story of the paper: people repeat its headline.
		return Public.Headline.IsEmpty() ? FString(TEXT("There's been some trouble, but I don't know what happened.")) : FString::Printf(TEXT("Have you seen the newspaper? \"%s.\""), *Public.Headline);
	}
	const float Ago = Now() - Public.Hours;
	const FString When = Ago < 5.f ? TEXT(" just now") : Ago < 20.f ? TEXT(" today") : Ago < 44.f ? TEXT(" yesterday") : TEXT("");
	FString Source;
	if (Known.From == TEXT("paper"))
	{
		Source = TEXT("The paper says that ");
	}
	else if (const FBCResidentData* Teller = Data().Find(Known.From))
	{
		Source = Teller->Name + TEXT(" says that ");
	}
	else
	{
		Source = Known.Hops == 0 ? TEXT("I saw it myself: ") : TEXT("They say that ");
	}
	// Capitals come right only when the sentence is whole.
	What = Source + What.Replace(TEXT("{when}"), *When) + TEXT(".");
	BCLife::PutWord(What, TEXT("{who}"), Who);
	BCLife::PutWord(What, TEXT("{whom}"), Whom);
	BCLife::PutWord(What, TEXT("{place}"), !Place.IsEmpty() ? Place : FString(Public.Deed == EBCDeed::Arson ? TEXT("a house") : TEXT("a store")));
	BCLife::PutWord(What, TEXT("{where}"), Place.IsEmpty() ? FString(TEXT("out on the road")) : BCLife::WhereText(this, Public.Place));
	return What;
}

FString UBCLifeSubsystem::News(FBCResidentState& Resident, const FBCLifePlayer& Player)
{
	const float Opinion = OpinionOf(Resident, Player.CastId);
	FBCLifeDealings& Mine = Dealings.FindOrAdd(Player.CastId);
	// First what may save their skin.
	if (Opinion >= 15.f)
	{
		for (const FBCKnownFact& Known : Resident.Known)
		{
			const FBCLifeFact* Fact = Facts.Find(Known.Fact);
			if (Fact && Fact->Public.Deed == EBCDeed::Informer && Fact->Doers.Contains(Player.CastId) && !Mine.Warned.Contains(Fact->Public.Victim))
			{
				const FBCResidentData* Informer = Data().Find(Fact->Public.Victim);
				Mine.Warned.Add(Fact->Public.Victim);
				Raise(TEXT("BC.Event.Life.Warned"), Player.Pawn, Resident.Body.Get(), Resident.Position, Fact->Public.Victim);
				const bool bStillTime = Tips.ContainsByPredicate([&](const FBCTip& Tip) { return Tip.Fact == Known.Fact; });
				return FString::Printf(TEXT("Listen to me. %s called the police and told them about you. %s"), Informer ? *Informer->Name : TEXT("Somebody"), bStillTime ? TEXT("Leave before they get here.") : TEXT("Be careful what you say there."));
			}
		}
	}
	// Then who has taken a room, and asks what people drive.
	const FName Lodging = Word().GetLodging();
	const FName Room(*FString::Printf(TEXT("hamer_%s"), *Lodging.ToString()));
	if (!Lodging.IsNone() && Opinion >= 0.f && !Resident.SaidAbout.Contains(Room) && Word().TownAt(DoorOf(Lodging)) == Word().TownAt(Resident.Position))
	{
		Resident.SaidAbout.Add(Room);
		return FString::Printf(TEXT("A quiet man rented a room at %s, and he's asking people what kind of car you drive. I think he's a policeman."), *BCLife::PlaceText(this, Lodging));
	}
	const FString Tale = !BCTestMap::IsLeftOut(GetWorld(), TEXT("legend")) && FMath::FRand() < 0.4f ? LegendState()->GetRumour(Word().TownAt(Resident.Position), FMath::Rand()) : FString();
	if (!Tale.IsEmpty())
	{
		return Tale;
	}
	// Then what they have heard, the best first, nothing twice in a row.
	const FBCKnownFact* Best = nullptr;
	float BestValue = 0.f;
	for (const FBCKnownFact& Known : Resident.Known)
	{
		const FBCLifeFact* Fact = Facts.Find(Known.Fact);
		const FName Key(*FString::Printf(TEXT("news_%s_%d"), *Player.CastId.ToString(), Known.Fact));
		if (!Fact || Fact->Public.Deed == EBCDeed::Informer || Fact->Doers.Contains(Player.CastId) || Resident.SaidAbout.Contains(Key))
		{
			continue;
		}
		const float Value = Fact->Public.Importance / (1.f + (Now() - Fact->Public.Hours) / 48.f);
		if (Value > BestValue)
		{
			BestValue = Value;
			Best = &Known;
		}
	}
	if (Best && FMath::FRand() < 0.65f)
	{
		Resident.SaidAbout.Add(FName(*FString::Printf(TEXT("news_%s_%d"), *Player.CastId.ToString(), Best->Fact)));
		return Gossipy(Facts[Best->Fact], *Best);
	}
	TArray<const FBCResidentRumour*, TInlineAllocator<8>> Rumours;
	for (const FBCResidentRumour& Rumour : Resident.Data->Rumours)
	{
		if (Resident.Generation == 0 && IsOpen(Rumour.Gate))
		{
			Rumours.Add(&Rumour);
		}
	}
	if (Rumours.Num() > 0)
	{
		const FBCResidentRumour& Rumour = *Rumours[FMath::RandHelper(Rumours.Num())];
		Raise(TEXT("BC.Event.Life.Overheard"), Player.Pawn, Resident.Body.Get(), Resident.Position, Rumour.About);
		return Rumour.Text;
	}
	return Best ? Gossipy(Facts[Best->Fact], *Best) : Line(Resident, TEXT("greet"));
}

// ---------------------------------------------------------------- the conversation

bool UBCLifeSubsystem::Talk(APawn* Body, APawn* By)
{
	FBCResidentState* Resident = FindByBody(Body);
	const FBCLifePlayer* Player = FindPlayer(By);
	IBCAIPerson* Person = Cast<IBCAIPerson>(Body);
	if (!Resident || !Player || !Person || !Resident->IsAlive() || !Resident->BorrowedBy.IsNone() || Player->bInCar || !IsAble(By) || !Person->IsAliveAndUp() || Resident->Mode == EBCBodyMode::Riding || Resident->Mode == EBCBodyMode::Scared
		|| FVector::DistSquared(Body->GetActorLocation(), By->GetActorLocation()) > FMath::Square(static_cast<double>(UBCLifeSettings::Get().TalkRange) + 60.0))
	{
		return false;
	}
	FBCLifeDealings& Mine = Dealings.FindOrAdd(Player->CastId);
	if (!Mine.HiddenBy.IsNone())
	{
		return false;
	}
	if (!Mine.Talk.Resident.IsNone())
	{
		EndTalk(Player->CastId, false);
	}
	if (Player->bMasked)
	{
		// A face behind a cloth has not come to talk.
		SayAloud(*Resident, Line(*Resident, TEXT("cold")));
		return true;
	}
	if (const IBCHearingInterface* Ears = IBCHearingInterface::Get(this); Ears && !Ears->CanHear(Body))
	{
		SayAloud(*Resident, TEXT("I can't hear you! My ears are still ringing!"));
		return true;
	}
	const bool bSmall = BCTestMap::IsLeftOut(GetWorld(), TEXT("strangers"));
	const FBCResidentLife& Life = LifeOf(*Resident);
	if (bSmall && Resident->At != Life.Home.GetId() && Resident->At != Life.Work.GetId())
	{
		// Somebody from another town at the counter: their own words are about a bridge, a cotton gin or a gym that are not here. They answer like anybody else.
		return false;
	}
	const bool bFirst = !Resident->Met.Contains(Player->CastId);
	Resident->Met.Add(Player->CastId);
	if (bFirst)
	{
		Raise(TEXT("BC.Event.Life.Met"), By, Body, Resident->Position, Resident->Data->Id);
	}
	Resident->Seen.Add(Player->CastId, FBCSighting{ Resident->At, Player->Position, Now() });
	SetMode(*Resident, EBCBodyMode::Talking);
	Person->CommandBehavior(EBCAIBehavior::Talk, By);
	Mine.TalkSince = Seconds();
	const float Liked = OpinionOf(*Resident, Player->CastId);
	const bool bNeeds = (Resident->Data->bHeals && IsWounded(Player->Pawn) && Liked > -30.f) || (Player->Heat >= 0.5f && Liked >= HideNeeds(Player->CastId));
	if (bSmall && !bNeeds)
	{
		// One sentence each time, no page: hello, then what they have heard, then goodbye. A list with "What have you heard?" and "Take care" led nowhere.
		Mine.PlainTimes = Mine.PlainWith == Resident->Data->Id && Seconds() - Mine.PlainAt < 120.0 ? Mine.PlainTimes + 1 : 1;
		Mine.PlainWith = Resident->Data->Id;
		Mine.PlainAt = Seconds();
		FString Said = Mine.PlainTimes == 1 ? Greeting(*Resident, *Player) : Mine.PlainTimes < 4 ? News(*Resident, *Player) : FString();
		if (Said.IsEmpty() || !IsShortLine(Said))
		{
			Said = Mine.PlainTimes == 1 ? TEXT("Hello. How are you today?") : TEXT("I have to get back to work. Goodbye.");
		}
		// StepTalks lets them go after a few seconds. The player's screen hears nothing of it.
		FBCLifeDealings& Live = Dealings.FindOrAdd(Player->CastId);
		Live.Talk.Resident = Resident->Data->Id;
		Live.Talk.Person = Body;
		SayAloud(*Resident, Said);
		return true;
	}
	Offer(*Resident, *Player, Greeting(*Resident, *Player));
	return true;
}

void UBCLifeSubsystem::Offer(FBCResidentState& Resident, const FBCLifePlayer& Player, const FString& LineText)
{
	const UBCLifeSettings& Settings = UBCLifeSettings::Get();
	const FBCResidentData& Person = *Resident.Data;
	const float Opinion = OpinionOf(Resident, Player.CastId);
	const float Time = Now();
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this);
	const int64 Purse = Player.State->Money;
	FBCLifeDealings& Mine = Dealings.FindOrAdd(Player.CastId);

	FBCLifeTalk NewTalk;
	NewTalk.Resident = Person.Id;
	NewTalk.Person = Resident.Body.Get();
	NewTalk.Line = LineText;
	NewTalk.Serial = static_cast<uint8>(Mine.Talk.Serial + 1);
	const auto Add = [&NewTalk](const TCHAR* Id, const FString& Label, bool bEnabled = true)
	{
		FBCLifeOption& Option = NewTalk.Options.AddDefaulted_GetRef();
		Option.Id = Id;
		Option.Label = Label;
		Option.bEnabled = bEnabled;
	};

	const FName Letter = [&]() -> FName
	{
		for (const FName From : Mine.Letters)
		{
			const FBCResidentData* Writer = Data().Find(From);
			if (Writer && Writer->Favour.To == Person.Id)
			{
				return From;
			}
		}
		return NAME_None;
	}();
	if (!Letter.IsNone())
	{
		Add(TEXT("letter"), FString::Printf(TEXT("Hand over the letter from %s"), *Data().Find(Letter)->Name));
	}
	if (Player.Heat >= 0.5f && Opinion >= HideNeeds(Player.CastId) && !Resident.At.IsNone() && (Resident.At == LifeOf(Resident).Home.GetId() || Resident.At == LifeOf(Resident).Work.GetId()))
	{
		Add(TEXT("hide"), TEXT("Hide me"));
	}
	if (Person.bHeals && IsWounded(Player.Pawn) && Opinion > -30.f)
	{
		const int32 Price = Opinion >= Settings.FriendAt ? Settings.DoctorCents / 2 : Settings.DoctorCents;
		Add(TEXT("heal"), FString::Printf(TEXT("Treat me (%s)"), *BCLife::Money(Price)), Purse >= Price);
	}
	const FBCResidentFavour& Favour = Person.Favour;
	const bool bItemFavour = Favour.Kind == TEXT("item");
	// Nobody writes to the Palace when she has gone to Chicago.
	const FBCResidentState* Reader = Favour.Kind == TEXT("letter") ? Find(Favour.To) : nullptr;
	const bool bReader = Favour.Kind != TEXT("letter") || Resident.Favour != EBCFavourStage::None || (Reader && Reader->IsAlive() && IsHere(*Reader));
	// Errands, secrets, alms and threats have rules of their own, about what somebody thinks of you, that nothing in the small game explains.
	const bool bPlain = BCTestMap::IsLeftOut(GetWorld(), TEXT("favours"));
	if (!bPlain && !Favour.Kind.IsNone() && bReader && IsOpen(Favour.Gate) && (!bItemFavour || Economy))
	{
		if (Resident.Favour == EBCFavourStage::None && Opinion > -10.f)
		{
			Add(TEXT("favour"), TEXT("Is there anything you need?"));
		}
		else if (Resident.Favour == EBCFavourStage::Asked && bItemFavour)
		{
			const int32 Have = Economy->CountItem(Player.State, Favour.Item);
			FBCItemInfo Info;
			Economy->GetItemInfo(Favour.Item, Info);
			const FString Wish = Favour.Count > 1 ? FString::Printf(TEXT("%d x %s"), Favour.Count, *Info.Name) : Info.Name;
			Add(TEXT("give"), Have >= Favour.Count ? FString::Printf(TEXT("Here: %s"), *Wish) : FString::Printf(TEXT("I'm still looking for it: %s"), *Wish), Have >= Favour.Count);
		}
		else if (Resident.Favour == EBCFavourStage::Asked && Favour.Kind == TEXT("money"))
		{
			Add(TEXT("give"), FString::Printf(TEXT("Give %s"), *BCLife::Money(Favour.Cents)), Purse >= Favour.Cents);
		}
	}
	if (!bPlain && Resident.Generation == 0 && Person.Secrets.ContainsByPredicate([&](const FBCResidentSecret& Secret)
		{
			return Secret.Find == EBCSecretFind::Trust && IsOpen(Secret.Gate) && Opinion >= Secret.MinTrust && !Mine.Secrets.ContainsByPredicate([&](const FBCLifeSecret& Known) { return Known.Id == Secret.Id; });
		}))
	{
		Add(TEXT("secret"), TEXT("You look worried. What's wrong?"));
	}
	Add(TEXT("news"), TEXT("What have you heard?"));
	if (!bPlain && Person.Traits.Need >= 0.6f && !Resident.SaidAbout.Contains(TEXT("alms")))
	{
		Add(TEXT("alms"), TEXT("Take a dollar"), Purse >= 100);
	}
	const bool bHarm = IsHarmKnown(Resident, Player.CastId);
	if (!bPlain && bHarm && Opinion < 20.f && !Resident.SaidAbout.Contains(FName(*(TEXT("sorry_") + Player.CastId.ToString()))))
	{
		Add(TEXT("sorry"), TEXT("Pay for the harm I did ($20)"), Purse >= 2000);
	}
	const FBCLifeSecret* Hold = Mine.Secrets.FindByPredicate([&](const FBCLifeSecret& Known)
	{
		const FBCResidentSecret* Secret = Known.bUsed ? nullptr : Data().FindSecret(Known.Id);
		return Secret && Secret->Kind == TEXT("blackmail") && (Secret->About == Person.Id || (Secret->About.IsNone() && Secret->Owner == Person.Id));
	});
	if (Hold)
	{
		Add(TEXT("blackmail"), TEXT("I know what you did. Pay me, or I'll tell everybody"));
	}
	if (!bPlain && Resident.SilentUntil < Time && (Player.Heat >= 1.f || bHarm) && Opinion < 40.f)
	{
		if (Person.PriceCents > 0 || Person.Traits.Lawful < 0.7f)
		{
			const int32 Price = PriceOfSilence(Person);
			Add(TEXT("silence"), FString::Printf(TEXT("Don't tell anybody you saw me (%s)"), *BCLife::Money(Price)), Purse >= Price);
		}
		Add(TEXT("threaten"), TEXT("Don't tell anybody you saw me, or you'll be sorry"));
	}
	if (const IBCMindInterface* Minds = IBCMindInterface::Get(this))
	{
		// What they want, and what they are doing about it.
		Minds->AddTalkOptions(Person.Id, Player.State, Opinion, NewTalk.Options);
	}
	Add(TEXT("bye"), TEXT("Take care"));
	Mine.Talk = NewTalk;
	if (UBCLifePlayerComponent* Component = ComponentOf(Player.State))
	{
		Component->SetTalk(NewTalk);
	}
	SayAloud(Resident, LineText);
}

void UBCLifeSubsystem::Finish(FBCResidentState& Resident, const FBCLifePlayer& Player)
{
	Resident.Favour = EBCFavourStage::Done;
	Resident.FavourBy = Player.CastId;
	FBCDeedReport Deed;
	Deed.Deed = EBCDeed::Favour;
	Deed.Doer = Player.Pawn;
	Deed.Resident = Resident.Data->Id;
	Deed.Position = Resident.Position;
	Deed.Weight = 1.2f;
	Report(Deed);
	// The writer of a letter may be on the other side of the map; the thanks are felt all the same.
	Shift(Resident, Player.CastId, 14.f);
	Raise(TEXT("BC.Event.Life.FavourDone"), Player.Pawn, Resident.Body.Get(), Resident.Position, Resident.Data->Id);
}

void UBCLifeSubsystem::Choose(ABCPlayerState* Asker, FName Option, uint8 Serial)
{
	RefreshPlayers();
	const FBCLifePlayer* Found = FindPlayer(Asker);
	FBCLifeDealings* Mine = Found ? Dealings.Find(Found->CastId) : nullptr;
	FBCResidentState* Resident = Mine ? Find(Mine->Talk.Resident) : nullptr;
	if (!Resident || Mine->Talk.Serial != Serial || !Resident->Body.IsValid() || Resident->Mode != EBCBodyMode::Talking || !IsAble(Found->Pawn)
		|| FVector::DistSquared(Resident->Body->GetActorLocation(), Found->Position) > FMath::Square(550.0))
	{
		return;
	}
	const FBCLifeOption* Offered = Mine->Talk.Options.FindByPredicate([Option](const FBCLifeOption& Item) { return Item.Id == Option; });
	if (!Offered || !Offered->bEnabled)
	{
		// Only what was offered, and what they can pay for.
		return;
	}
	// A copy: the list is made anew while events run.
	const FBCLifePlayer Player = *Found;
	const FBCResidentData& Person = *Resident->Data;
	const UBCLifeSettings& Settings = UBCLifeSettings::Get();
	const float Opinion = OpinionOf(*Resident, Player.CastId);
	Mine->TalkSince = Seconds();

	if (Option == TEXT("bye"))
	{
		EndTalk(Player.CastId, true);
		return;
	}
	FString Answer;
	IBCMindInterface* Minds = IBCMindInterface::Get(this);
	if (Minds && Minds->ChooseTalkOption(Person.Id, Player.State, Option, Opinion, Answer))
	{
		// Answered. The next offer has what it changed.
	}
	else if (Option == TEXT("news"))
	{
		Answer = News(*Resident, Player);
	}
	else if (Option == TEXT("favour") && Resident->Favour == EBCFavourStage::None)
	{
		Resident->Favour = EBCFavourStage::Asked;
		Resident->FavourBy = Player.CastId;
		if (Person.Favour.Kind == TEXT("letter"))
		{
			Mine->Letters.AddUnique(Person.Id);
			const FBCResidentData* To = Data().Find(Person.Favour.To);
			Tell(Player, FString::Printf(TEXT("A letter for %s"), To ? *To->Name : TEXT("a friend")), false);
		}
		Raise(TEXT("BC.Event.Life.FavourAsked"), Player.Pawn, Resident->Body.Get(), Resident->Position, Person.Id);
		Answer = Person.Favour.Text;
	}
	else if (Option == TEXT("give") && Resident->Favour == EBCFavourStage::Asked)
	{
		IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this);
		const bool bPaid = Person.Favour.Kind == TEXT("money") ? Player.State->AddMoney(-Person.Favour.Cents)
			: Person.Favour.Kind == TEXT("item") && Economy && Economy->CountItem(Player.State, Person.Favour.Item) >= Person.Favour.Count && Economy->TakeItem(Player.State, Person.Favour.Item, Person.Favour.Count);
		if (bPaid)
		{
			Finish(*Resident, Player);
			Answer = Person.Favour.Thanks;
		}
	}
	else if (Option == TEXT("letter"))
	{
		for (int32 Index = 0; Index < Mine->Letters.Num(); ++Index)
		{
			FBCResidentState* Writer = Find(Mine->Letters[Index]);
			if (Writer && Writer->Data->Favour.To == Person.Id)
			{
				Mine->Letters.RemoveAt(Index);
				Finish(*Writer, Player);
				Shift(*Resident, Player.CastId, 8.f);
				Answer = FString::Printf(TEXT("From %s? Give it here. Thank you for bringing it yourself."), *Writer->Data->Name);
				break;
			}
		}
	}
	else if (Option == TEXT("secret"))
	{
		for (const FBCResidentSecret& Secret : Person.Secrets)
		{
			if (Secret.Find == EBCSecretFind::Trust && IsOpen(Secret.Gate) && Opinion >= Secret.MinTrust && LearnSecret(Player, Secret.Id))
			{
				Answer = Secret.Text;
				break;
			}
		}
	}
	else if (Option == TEXT("alms") && Player.State->AddMoney(-100))
	{
		Resident->SaidAbout.Add(TEXT("alms"));
		FBCDeedReport Deed;
		Deed.Deed = EBCDeed::Kindness;
		Deed.Doer = Player.Pawn;
		Deed.Resident = Person.Id;
		Deed.Position = Resident->Position;
		Deed.Cents = 100;
		Deed.Weight = 0.5f;
		Report(Deed);
		Answer = Line(*Resident, TEXT("helped"));
	}
	else if (Option == TEXT("sorry") && Player.State->AddMoney(-2000))
	{
		Resident->SaidAbout.Add(FName(*(TEXT("sorry_") + Player.CastId.ToString())));
		Shift(*Resident, Player.CastId, 16.f + 16.f * Person.Traits.Kind);
		Answer = Person.Traits.Proud > 0.55f ? TEXT("I'll take it, because it's mine. But I haven't forgiven you.") : TEXT("I didn't think you'd come back and pay. Thank you. I'll remember it.");
	}
	else if (Option == TEXT("silence"))
	{
		if (Player.State->AddMoney(-PriceOfSilence(Person)))
		{
			Resident->SilentUntil = Now() + 60.f;
			Tips.RemoveAll([&](const FBCTip& Tip) { return Tip.Resident == Person.Id && Tip.CastId == Player.CastId; });
			Answer = TEXT("Don't worry. I didn't see you.");
		}
	}
	else if (Option == TEXT("threaten"))
	{
		FBCDeedReport Deed;
		Deed.Deed = EBCDeed::Threat;
		Deed.Doer = Player.Pawn;
		Deed.Resident = Person.Id;
		Deed.Position = Resident->Position;
		Report(Deed);
		if (Person.Traits.Brave < 0.7f)
		{
			// Fear holds for less than a day, and then it turns.
			Resident->SilentUntil = Now() + 20.f * (1.2f - Person.Traits.Brave);
		}
		Answer = Line(*Resident, TEXT("cold"));
	}
	else if (Option == TEXT("blackmail"))
	{
		for (FBCLifeSecret& Known : Mine->Secrets)
		{
			const FBCResidentSecret* Secret = Known.bUsed ? nullptr : Data().FindSecret(Known.Id);
			if (Secret && Secret->Kind == TEXT("blackmail") && (Secret->About == Person.Id || (Secret->About.IsNone() && Secret->Owner == Person.Id)))
			{
				Known.bUsed = true;
				Shift(*Resident, Player.CastId, -40.f);
				if (Person.Traits.Brave > 0.7f && Person.Traits.Lawful > 0.5f)
				{
					Answer = TEXT("Then tell everybody. I won't pay you.");
				}
				else
				{
					const int32 Cents = Person.bRich ? 15000 : Person.IsLawman() ? 7500 : 2500;
					Player.State->AddMoney(Cents);
					Resident->SilentUntil = Now() + 30.f;
					Tell(Player, FString::Printf(TEXT("%s, for silence"), *BCLife::Money(Cents)), false);
					Answer = TEXT("All right, take the money. But don't ever ask me again.");
				}
				break;
			}
		}
	}
	else if (Option == TEXT("heal"))
	{
		IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Player.Pawn);
		const int32 Price = Opinion >= Settings.FriendAt ? Settings.DoctorCents / 2 : Settings.DoctorCents;
		if (Combatant && Person.bHeals && IsWounded(Player.Pawn) && Player.State->AddMoney(-Price))
		{
			Combatant->Heal(Combatant->GetMaxHealth());
			Raise(TEXT("BC.Event.Life.Tended"), Player.Pawn, Resident->Body.Get(), Resident->Position, Person.Id, static_cast<float>(Price));
			Answer = TEXT("Hold still. There, it's bandaged. Keep it dry and clean. I won't tell anybody you were here.");
		}
	}
	else if (Option == TEXT("hide"))
	{
		if (Opinion >= HideNeeds(Player.CastId) && Hide(*Resident, Player))
		{
			return;
		}
		Answer = TEXT("Not now. Somebody's watching us.");
	}
	if (Answer.IsEmpty())
	{
		Answer = Line(*Resident, Opinion < -10.f ? TEXT("cold") : TEXT("greet"));
	}
	// Threats and gifts raise events, and an event may have ended the talk, or made an entry for somebody new, which moves the others.
	Mine = Dealings.Find(Player.CastId);
	if (Mine && Resident->Mode == EBCBodyMode::Talking && Resident->Body.IsValid() && Mine->Talk.Resident == Person.Id)
	{
		Offer(*Resident, Player, Answer);
	}
}

void UBCLifeSubsystem::EndTalk(FName CastId, bool bSayGoodbye)
{
	FBCLifeDealings* Mine = Dealings.Find(CastId);
	if (!Mine || Mine->Talk.Resident.IsNone())
	{
		return;
	}
	const FName Id = Mine->Talk.Resident;
	const uint8 Serial = Mine->Talk.Serial;
	Mine->Talk = FBCLifeTalk();
	Mine->Talk.Serial = static_cast<uint8>(Serial + 1);
	if (const FBCLifePlayer* Player = FindPlayerByCast(CastId))
	{
		if (UBCLifePlayerComponent* Component = ComponentOf(Player->State))
		{
			Component->SetTalk(Mine->Talk);
		}
	}
	FBCResidentState* Resident = Find(Id);
	if (!Resident || Resident->Mode != EBCBodyMode::Talking)
	{
		return;
	}
	for (const TPair<FName, FBCLifeDealings>& Pair : Dealings)
	{
		if (Pair.Value.Talk.Resident == Id)
		{
			// Somebody else is still talking to them.
			return;
		}
	}
	SetMode(*Resident, EBCBodyMode::Settling);
	if (IBCAIPerson* Person = Cast<IBCAIPerson>(Resident->Body.Get()))
	{
		Person->ReleaseCommand();
		if (bSayGoodbye)
		{
			SayAloud(*Resident, OpinionOf(*Resident, CastId) > UBCLifeSettings::Get().FriendAt ? TEXT("Goodbye. Please be careful.") : TEXT("Goodbye."));
		}
	}
}

void UBCLifeSubsystem::StepTalks()
{
	TArray<FName> Over;
	/** Those who have only walked away, or said nothing for a long time. */
	TArray<FName> Left;
	for (const TPair<FName, FBCLifeDealings>& Pair : Dealings)
	{
		if (Pair.Value.Talk.Resident.IsNone())
		{
			continue;
		}
		const FBCLifePlayer* Player = FindPlayerByCast(Pair.Key);
		const FBCResidentState* Resident = Find(Pair.Value.Talk.Resident);
		const APawn* Body = Resident ? Resident->Body.Get() : nullptr;
		const IBCAIPerson* Person = Cast<IBCAIPerson>(Body);
		if (!Player || !Person || !Person->IsAliveAndUp() || !IsAble(Player->Pawn) || Player->bInCar || Resident->Mode != EBCBodyMode::Talking)
		{
			Over.Add(Pair.Key);
		}
		else if (Pair.Value.Talk.Options.IsEmpty() && Seconds() - Pair.Value.TalkSince > 6.0)
		{
			// One sentence, and back to work.
			Over.Add(Pair.Key);
		}
		else if (Seconds() - Pair.Value.TalkSince > 75.0 || FVector::DistSquared(Body->GetActorLocation(), Player->Position) > FMath::Square(520.0))
		{
			Left.Add(Pair.Key);
		}
	}
	for (const FName CastId : Left)
	{
		EndTalk(CastId, true);
	}
	for (const FName CastId : Over)
	{
		EndTalk(CastId, false);
	}
}

// ---------------------------------------------------------------- hiding

bool UBCLifeSubsystem::Hide(FBCResidentState& Resident, const FBCLifePlayer& Player)
{
	IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Player.Pawn);
	FTransform Spot;
	bool bInside = false;
	if (!Character || !FindSpot(Resident.At, TEXT("hide"), BCLife::HashName(Player.CastId), Spot, bInside))
	{
		return false;
	}
	// Not under the eyes of an officer.
	IBCAIService* Minds = AI();
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		const IBCLawWitnessInterface* Badge = BCLaw::Find<IBCLawWitnessInterface>(*It);
		if (Badge && Badge->IsLawman() && *It != Resident.Body.Get() && Minds && FVector::DistSquared(It->GetActorLocation(), Player.Position) < FMath::Square(6000.0) && Minds->CanSee(*It, Player.Pawn, 6000.f))
		{
			return false;
		}
	}
	EndTalk(Player.CastId, false);
	SayAloud(Resident, TEXT("Come in here and get down. Don't make a sound until I tell you."));
	FBCLifeDealings& Mine = Dealings.FindOrAdd(Player.CastId);
	Mine.HiddenBy = Resident.Data->Id;
	Mine.HiddenSince = Seconds();
	Mine.CoolSince = Seconds();
	Mine.HiddenPawn = Player.Pawn;
	Mine.HiddenFrom = Player.Position;
	Character->SetMovementLocked(HideLock, true);
	if (bInside)
	{
		Character->TeleportCharacter(Spot.GetLocation() + FVector(0.0, 0.0, 94.0), Spot.Rotator());
	}
	// Replicated by the engine, for late joiners too. The law treats a hidden actor as out of sight.
	Player.Pawn->SetActorHiddenInGame(true);
	if (IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Player.Pawn))
	{
		Combatant->SetHolstered(true);
	}
	if (UBCInteractionServiceBase* Service = UBCInteractionServiceBase::Get(this))
	{
		Mine.WayOut = Service->SpawnPrompt(FName(*(WayOutPrefix + Player.CastId.ToString())), NSLOCTEXT("BCLife", "ComeOut", "Come out"), (bInside ? Spot.GetLocation() : Player.Position) + FVector(0.0, 0.0, 80.0), 0.6f, 200.f, nullptr);
	}
	Resident.PlanKey = -1;
	Raise(TEXT("BC.Event.Life.Hidden"), Player.Pawn, Resident.Body.Get(), Player.Position, Resident.Data->Id, 1.f);
	return true;
}

void UBCLifeSubsystem::ComeOut(FName CastId)
{
	FBCLifeDealings* Mine = Dealings.Find(CastId);
	if (!Mine || Mine->HiddenBy.IsNone())
	{
		return;
	}
	const FName Host = Mine->HiddenBy;
	APawn* Pawn = Mine->HiddenPawn.Get();
	Mine->HiddenBy = NAME_None;
	Mine->HiddenPawn.Reset();
	if (AActor* WayOut = Mine->WayOut.Get())
	{
		WayOut->Destroy();
	}
	Mine->WayOut.Reset();
	if (Pawn)
	{
		Pawn->SetActorHiddenInGame(false);
		if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Pawn))
		{
			Character->SetMovementLocked(HideLock, false);
			Character->TeleportCharacter(Mine->HiddenFrom, Pawn->GetActorRotation());
		}
		Raise(TEXT("BC.Event.Life.Hidden"), Pawn, nullptr, Mine->HiddenFrom, Host, 0.f);
	}
	if (FBCResidentState* Resident = Find(Host))
	{
		Resident->PlanKey = -1;
	}
}

void UBCLifeSubsystem::StepHidden(float DeltaTime)
{
	TArray<FName> Out;
	for (TPair<FName, FBCLifeDealings>& Pair : Dealings)
	{
		FBCLifeDealings& Mine = Pair.Value;
		if (Mine.HiddenBy.IsNone())
		{
			continue;
		}
		const FBCLifePlayer* Player = FindPlayerByCast(Pair.Key);
		const FBCResidentState* Host = Find(Mine.HiddenBy);
		IBCLawInterface* TheLaw = Law();
		if (!Mine.HiddenPawn.IsValid() || !Host || !Host->IsAlive() || (Player && (Player->Pawn != Mine.HiddenPawn.Get() || !IsAble(Player->Pawn))) || (Player && TheLaw && TheLaw->GetCustody(Player->State) != EBCCustody::Free))
		{
			Out.Add(Pair.Key);
			continue;
		}
		if (!Player || !TheLaw || Seconds() - Mine.CoolSince < 5.0)
		{
			// Somebody who lost the connection stays in the cupboard until they are back.
			continue;
		}
		Mine.CoolSince = Seconds();
		bool bLawNear = false;
		for (TActorIterator<APawn> It(GetWorld()); It && !bLawNear; ++It)
		{
			const IBCLawWitnessInterface* Badge = BCLaw::Find<IBCLawWitnessInterface>(*It);
			bLawNear = Badge && Badge->IsLawman() && *It != Host->Body.Get() && FVector::DistSquared(It->GetActorLocation(), Mine.HiddenPawn->GetActorLocation()) < FMath::Square(1600.0);
		}
		if (bLawNear)
		{
			// They stand in the shop and ask questions. Most friends have the nerve.
			const float Nerve = 0.5f * Host->Data->Traits.Brave + 0.3f * Host->Data->Traits.Loyal + 0.004f * OpinionOf(*Host, Pair.Key);
			if (FMath::FRand() > 0.82f + 0.25f * Nerve)
			{
				Tell(*Player, FString::Printf(TEXT("%s lost their nerve"), *NameOf(*Host)), true);
				Out.Add(Pair.Key);
			}
			continue;
		}
		if (Player->Heat > 0.6f)
		{
			TheLaw->SetHeat(Player->State, FMath::Max(0.f, Player->Heat - 0.4f));
		}
		else if (Player->Heat > 0.f)
		{
			TheLaw->ClearHeat(Player->State);
			Tell(*Player, TEXT("They're gone. You can come out."), false);
		}
	}
	for (const FName CastId : Out)
	{
		ComeOut(CastId);
	}
}

// ---------------------------------------------------------------- secrets

bool UBCLifeSubsystem::LearnSecret(const FBCLifePlayer& Player, FName Id)
{
	const FBCResidentSecret* Secret = Data().FindSecret(Id);
	FBCLifeDealings& Mine = Dealings.FindOrAdd(Player.CastId);
	if (!Secret || Mine.Secrets.ContainsByPredicate([Id](const FBCLifeSecret& Known) { return Known.Id == Id; }))
	{
		return false;
	}
	FBCLifeSecret& Known = Mine.Secrets.AddDefaulted_GetRef();
	Known.Id = Id;
	Known.Resident = Secret->Owner;
	Known.bUsed = Emptied.Contains(Id);
	const FVector Where = Secret->Place.IsNone() ? FVector::ZeroVector : DoorOf(Secret->Place);
	Raise(TEXT("BC.Event.Life.Secret"), Player.Pawn, nullptr, Where, Id);
	const FBCResidentData* Owner = Data().Find(Secret->Owner);
	Tell(Player, FString::Printf(TEXT("You know something about %s"), Owner ? *Owner->Name : TEXT("somebody")), false);
	return true;
}

bool UBCLifeSubsystem::SearchSpot(FName Id, FVector& Out) const
{
	const FBCResidentSecret* Secret = Data().FindSecret(Id);
	const UBCDataSubsystem* Files = UBCDataSubsystem::Get(this);
	const FName Place = !Secret ? NAME_None : Secret->Kind == TEXT("stash") && !Secret->Place.IsNone() ? Secret->Place : Secret->FindAt;
	const FBCLocation* Location = Files ? Files->FindLocation(Place) : nullptr;
	if (!Location)
	{
		return false;
	}
	if (!Secret->Offset.IsNearlyZero())
	{
		// The writer has said exactly where.
		Out = Location->Position + Secret->Offset;
		const UBCWorldMapBase* Map = UBCWorldMapBase::Get(this);
		Out.Z = Map && Map->IsReady() ? Map->GetGroundHeight(Out.X, Out.Y) : DoorOf(Place).Z;
		return true;
	}
	const UBCInteractionServiceBase* Buildings = UBCInteractionServiceBase::Get(this);
	const FBCPlace* Building = Buildings ? Buildings->FindPlace(Place) : nullptr;
	if (Building)
	{
		TArray<const FBCMark*> Fits;
		for (const TCHAR* Kind : { TEXT("wardrobe"), TEXT("bed"), TEXT("stash"), TEXT("work") })
		{
			for (const FBCMark& Mark : Building->Marks)
			{
				if (Mark.Kind == Kind)
				{
					Fits.Add(&Mark);
				}
			}
			if (Fits.Num() > 0)
			{
				Out = Fits[BCLife::HashName(Id) % static_cast<uint32>(Fits.Num())]->Location;
				return true;
			}
		}
	}
	Out = DoorOf(Place);
	return true;
}

void UBCLifeSubsystem::StepSearchPrompts()
{
	UBCInteractionServiceBase* Service = UBCInteractionServiceBase::Get(this);
	if (!Service)
	{
		return;
	}
	for (const FBCResidentSecret* Secret : Data().GetSecrets())
	{
		const bool bStash = Secret->Kind == TEXT("stash");
		const bool bSearch = Secret->Find == EBCSecretFind::Search;
		FVector Where;
		bool bWanted = false;
		if (IsOpen(Secret->Gate) && (bStash || bSearch) && !(bStash && Emptied.Contains(Secret->Id)) && Players.Num() > 0 && SearchSpot(Secret->Id, Where))
		{
			for (const FBCLifePlayer& Player : Players)
			{
				if (FVector::DistSquared(Player.Position, Where) > FMath::Square(3000.0))
				{
					continue;
				}
				const FBCLifeDealings* Mine = Dealings.Find(Player.CastId);
				const bool bKnown = Mine && Mine->Secrets.ContainsByPredicate([Secret](const FBCLifeSecret& Known) { return Known.Id == Secret->Id; });
				// A stash somebody told of, or something that is found by looking.
				bWanted |= bStash ? bKnown || bSearch : !bKnown;
			}
		}
		TWeakObjectPtr<AActor>* Prompt = SearchPrompts.Find(Secret->Id);
		if (bWanted && (!Prompt || !Prompt->IsValid()))
		{
			AActor* Made = Service->SpawnPrompt(FName(*(PromptPrefix + Secret->Id.ToString())), FText::FromString(bStash ? TEXT("Dig it out") : TEXT("Look closer")), Where + FVector(0.0, 0.0, 60.0), bStash ? 3.f : 1.5f, 220.f, nullptr);
			if (Made)
			{
				SearchPrompts.Add(Secret->Id, Made);
			}
		}
		else if (!bWanted && Prompt)
		{
			if (AActor* Old = Prompt->Get())
			{
				Old->Destroy();
			}
			SearchPrompts.Remove(Secret->Id);
		}
	}
}

void UBCLifeSubsystem::OnPrompt(const FBCEvent& Event)
{
	FString Name = Event.Name.ToString();
	const FBCLifePlayer* Player = FindPlayer(Cast<APawn>(Event.Instigator.Get()));
	if (Player && Word().OnPrompt(*Player, Name))
	{
		return;
	}
	if (Player && Name.RemoveFromStart(PromptPrefix))
	{
		Search(*Player, FName(*Name));
	}
	else if (Player && Name.RemoveFromStart(WayOutPrefix))
	{
		ComeOut(FName(*Name));
	}
}

void UBCLifeSubsystem::Search(const FBCLifePlayer& Player, FName Id)
{
	const FBCResidentSecret* Secret = Data().FindSecret(Id);
	FVector Where;
	if (!Secret || !IsOpen(Secret->Gate) || !SearchSpot(Id, Where) || FVector::DistSquared(Player.Pawn->GetActorLocation(), Where) > FMath::Square(450.0))
	{
		return;
	}
	const bool bStash = Secret->Kind == TEXT("stash");
	const FBCLifeDealings* Mine = Dealings.Find(Player.CastId);
	const bool bKnown = Mine && Mine->Secrets.ContainsByPredicate([Id](const FBCLifeSecret& Known) { return Known.Id == Id; });
	if (bStash && !bKnown && Secret->Find != EBCSecretFind::Search)
	{
		// A friend was told of it, this player was not.
		return;
	}
	LearnSecret(Player, Id);
	if (bStash && !Emptied.Contains(Id))
	{
		Emptied.Add(Id);
		Player.State->AddMoney(Secret->Cents);
		Raise(TEXT("BC.Event.Life.Stash"), Player.Pawn, nullptr, Where, Id, static_cast<float>(Secret->Cents));
		Tell(Player, FString::Printf(TEXT("%s, wrapped in newspaper"), *BCLife::Money(Secret->Cents)), false);
		for (TPair<FName, FBCLifeDealings>& Pair : Dealings)
		{
			for (FBCLifeSecret& Known : Pair.Value.Secrets)
			{
				Known.bUsed |= Known.Id == Id;
			}
		}
	}
}

// ---------------------------------------------------------------- what the player is told

void UBCLifeSubsystem::PublishDealings()
{
	for (const FBCLifePlayer& Player : Players)
	{
		UBCLifePlayerComponent* Component = ComponentOf(Player.State);
		if (!Component)
		{
			continue;
		}
		const FBCLifeDealings& Mine = Dealings.FindOrAdd(Player.CastId);
		TArray<FBCLifeAcquaintance> List;
		for (const TSharedPtr<FBCResidentState>& Entry : People)
		{
			const FBCResidentState& Resident = *Entry;
			const bool bWarned = Mine.Warned.Contains(Resident.Data->Id);
			if (!Resident.Met.Contains(Player.CastId) && !bWarned && !Resident.Data->Family.Contains(Player.CastId))
			{
				continue;
			}
			FBCLifeAcquaintance& Item = List.AddDefaulted_GetRef();
			Item.Resident = Resident.Data->Id;
			// In steps of five: enough for a word in the journal, and it does not trickle over the network every hour.
			Item.Opinion = static_cast<int8>(FMath::RoundToInt32(OpinionOf(Resident, Player.CastId) / 5.f) * 5);
			Item.bFavourOpen = Resident.Favour == EBCFavourStage::Asked;
			Item.bFavourDone = Resident.Favour == EBCFavourStage::Done;
			Item.bDead = Resident.Fate == EBCFate::Dead;
			Item.Away = Resident.Fate == EBCFate::Away ? Resident.AwayWhy : FName(NAME_None);
			Item.bWouldHide = Resident.IsAlive() && OpinionOf(Resident, Player.CastId) >= HideNeeds(Player.CastId);
			Item.bInformer = bWarned;
		}
		Component->SetAcquaintances(List);
		Component->SetSecrets(Mine.Secrets);
		Component->SetHiddenBy(Mine.HiddenBy);
	}
}

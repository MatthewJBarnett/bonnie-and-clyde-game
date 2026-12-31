#include "BCMindSubsystem.h"

#include "BCCrowdSubsystem.h"
#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCMindPlayerComponent.h"
#include "BCMindUtil.h"
#include "BCNPCCharacter.h"
#include "BCTestMap.h"
#include "BCWords.h"
#include "BCVoiceLines.h"
#include "Engine/World.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLegendInterface.h"

// Talk that fits what somebody is really doing. Strangers get a cover story, friends the truth, and what they have heard may be wrong.

FString UBCMindSubsystem::Line(FName Id, uint32 Seed) const
{
	const TArray<FString>* Found = Lines.Find(Id);
	return Found && Found->Num() ? (*Found)[BCMind::HashOf(Seed, 17) % static_cast<uint32>(Found->Num())] : FString();
}

FString UBCMindSubsystem::Fill(FString Text, const BCMind::FMind* Mind, FName Place, FName Other, int32 Cents) const
{
	const BCMind::FPlace* Where = Core.FindPlace(Place);
	BCWords::Put(Text, TEXT("{p}"), Where ? Where->Said : FString(TEXT("the usual place")));
	Text = Text.Replace(TEXT("{a}"), *Core.NameOf(Other.IsNone() ? FString() : Other.ToString())).Replace(TEXT("{m}"), *BCMind::Money(Cents));
	return Text.Replace(TEXT("{n}"), Mind ? *Mind->Name : TEXT("Somebody"));
}

bool UBCMindSubsystem::Trusts(const BCMind::FMind& Mind, FName CastId, double More) const
{
	return Core.Feels(Mind, CastId) + More + (Mind.Ally == CastId ? 40.0 : 0.0) >= 24.0 - 14.0 * Mind.T[BCMind::Talk];
}

FString UBCMindSubsystem::WhatDoing(const BCMind::FMind& Mind, bool bTrusts) const
{
	const BCMind::FMethod* Doing = Core.DoingNow(Mind);
	if (!Doing)
	{
		return Core.AmbitionOf(Mind).Say;
	}
	const FString Id = Doing->Id.ToString();
	FString Out = bTrusts || Doing->Wrong <= 0.0 ? FString() : Line(FName(*(TEXT("cover:") + Id)), Mind.Rolls);
	Out = Out.IsEmpty() ? Line(FName(*(TEXT("say:") + Id)), Mind.Rolls) : Out;
	return Fill(Out, &Mind, Mind.At >= 0 ? Core.GetPlaces()[Mind.At].Id : FName(), Mind.Love, Mind.Cash);
}

FString UBCMindSubsystem::WhatNews(const BCMind::FMind& Mind, FName CastId) const
{
	const BCMind::FBelief* Best = nullptr;
	for (const BCMind::FBelief& B : Mind.Known)
	{
		// Not about the one who asks, not about friends, and nobody tells on themselves.
		const bool bAbout = B.K == BCMind::EKnow::Job || B.K == BCMind::EKnow::Till || B.K == BCMind::EKnow::Rich || B.K == BCMind::EKnow::Crook;
		if (!bAbout || B.About == CastId || B.Who == CastId || B.Who == TEXT("me") || Mind.Crew.Contains(B.Who) || Core.Feels(Mind, B.About) > 25.0 || (B.K == BCMind::EKnow::Till && (B.Sure < .3 || (Mind.Side == BCMind::ESide::Crook && !Trusts(Mind, CastId, 0.0)))))
		{
			continue;
		}
		if (!Best || B.At > Best->At)
		{
			Best = &B;
		}
	}
	if (!Best)
	{
		return Line(TEXT("say:news_none"), Mind.Rolls);
	}
	switch (Best->K)
	{
	case BCMind::EKnow::Job: return Fill(Line(Best->Who.IsNone() ? TEXT("say:news_job_unknown") : TEXT("say:news_job"), Mind.Rolls), &Mind, Best->About, Best->Who, Best->Val);
	case BCMind::EKnow::Till: return Fill(Line(TEXT("say:news_till"), Mind.Rolls), &Mind, Best->About, NAME_None, FMath::RoundToInt32(Best->Val / 1000.0) * 1000);
	case BCMind::EKnow::Rich: return Fill(Line(TEXT("say:news_rich"), Mind.Rolls), &Mind, NAME_None, Best->About, Best->Val);
	default: return Fill(Line(TEXT("say:news_crook"), Mind.Rolls), &Mind, NAME_None, Best->About, 0);
	}
}

bool UBCMindSubsystem::IsClose(const BCMind::FMind& A, const BCMind::FMind& B) const
{
	return Core.Feels(A, B.Id) >= 12.0 || A.Spouse == B.Id || A.Love == B.Id || A.Crew.Contains(B.Id) || (A.Job >= 0 && A.Job == B.Job);
}

const BCMind::FMind* UBCMindSubsystem::WhoIsAway(const BCMind::FMind& Asked) const
{
	const BCMind::FMind* Best = nullptr;
	for (const TUniquePtr<BCMind::FMind>& Mind : Core.GetMinds())
	{
		if (Mind->bResident && Mind->Town == Asked.Town && (Mind->State == BCMind::EState::Jail || Mind->State == BCMind::EState::Gone) && (!Best || (IsClose(Asked, *Mind) && !IsClose(Asked, *Best))))
		{
			Best = Mind.Get();
		}
	}
	return Best;
}

FString UBCMindSubsystem::WhyAway(const BCMind::FMind& Asked, const BCMind::FMind& Lost) const
{
	const bool bJail = Lost.State == BCMind::EState::Jail;
	if (IsClose(Asked, Lost))
	{
		FString Who;
		const FName Why = Core.Reason(Lost, Who);
		return Fill(Line(FName(*(TEXT("gone:") + Why.ToString())), Lost.Seed), &Lost, NAME_None, Who.IsEmpty() ? FName() : FName(*Who), 0);
	}
	for (const TUniquePtr<BCMind::FMind>& Mind : Core.GetMinds())
	{
		if (Mind.Get() != &Asked && Mind->bResident && Mind->State == BCMind::EState::Free && Mind->Town == Lost.Town && IsClose(*Mind, Lost))
		{
			return Fill(Line(bJail ? TEXT("gone:ask_jail") : TEXT("gone:ask_gone"), Lost.Seed), &Lost, NAME_None, Mind->Id, 0);
		}
	}
	return Fill(Line(bJail ? TEXT("gone:nobody_jail") : TEXT("gone:nobody_gone"), Lost.Seed), &Lost, NAME_None, NAME_None, 0);
}

FName UBCMindSubsystem::KnownPlace(const BCMind::FMind& Mind) const
{
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this);
	if (!Economy)
	{
		return NAME_None;
	}
	for (const FBCPlaceNote& Note : Economy->GetPlaceNotes())
	{
		const BCMind::FPlace* Place = Core.FindPlace(Note.Place);
		if (Place && Place->Cap && FMath::CountBits64(static_cast<uint64>(Note.Facts & 63)) >= 2 && Core.GetNow() - Place->Last > 336.0 && !Mind.Known.ContainsByPredicate([&Note](const BCMind::FBelief& B) { return B.K == BCMind::EKnow::Till && B.About == Note.Place && B.Sure > .6; }))
		{
			return Note.Place;
		}
	}
	return NAME_None;
}

// ---- small lives

namespace
{
	struct FUseWord
	{
		const TCHAR* Use;
		const TCHAR* Said;
	};

	/** What a building without a place on the map is called in passing. tools/pressroom.mjs reads this table. */
	const FUseWord UseWords[] = {
		{ TEXT("grocery"), TEXT("the grocery store") }, { TEXT("store"), TEXT("the store") }, { TEXT("market"), TEXT("the market") }, { TEXT("cafe"), TEXT("the cafe") }, { TEXT("bank"), TEXT("the bank") },
		{ TEXT("church"), TEXT("church") }, { TEXT("hotel"), TEXT("the hotel") }, { TEXT("lobby"), TEXT("the hotel") }, { TEXT("police"), TEXT("the police station") }, { TEXT("barber"), TEXT("the barber shop") },
		{ TEXT("doctor"), TEXT("the doctor's office") }, { TEXT("hospital"), TEXT("the hospital") }, { TEXT("drugstore"), TEXT("the drugstore") }, { TEXT("drugs"), TEXT("the drugstore") }, { TEXT("warehouse"), TEXT("the warehouse") },
		{ TEXT("mill"), TEXT("the mill") }, { TEXT("factory"), TEXT("the factory") }, { TEXT("garage"), TEXT("the garage") }, { TEXT("parts"), TEXT("the garage") }, { TEXT("clothing"), TEXT("the clothing store") },
		{ TEXT("dry"), TEXT("the clothing store") }, { TEXT("tailor"), TEXT("the tailor's") }, { TEXT("shoes"), TEXT("the shoe store") }, { TEXT("laundry"), TEXT("the laundry") }, { TEXT("hardware"), TEXT("the hardware store") },
		{ TEXT("feed"), TEXT("the feed store") }, { TEXT("pool"), TEXT("the pool hall") }, { TEXT("bar"), TEXT("the bar") }, { TEXT("pawn"), TEXT("the pawnshop") }, { TEXT("office"), TEXT("the office") }, { TEXT("radio"), TEXT("the radio store") }
	};
}

FString UBCMindSubsystem::SmallLife(const ABCNPCCharacter& Person, bool bThing) const
{
	const UBCCrowdSubsystem* Crowd = GetWorld()->GetSubsystem<UBCCrowdSubsystem>();
	FVector From;
	FVector To;
	if (Person.GetCrowdPerson() == INDEX_NONE || !Crowd || !Crowd->GetTripEnds(Person.GetCrowdPerson(), From, To))
	{
		return FString();
	}
	// Where from and where to are the doors of the walk they are really on; why, and what they carry, belong to the door they go to.
	const UBCBuildingService* Buildings = UBCBuildingService::Get(this);
	const auto Door = [Buildings](const FVector& Where) -> const FBCBuildingInfo*
	{
		TArray<const FBCBuildingInfo*> Near;
		if (Buildings)
		{
			Buildings->GetBuildingsNear(Where, 1400.f, Near);
		}
		const FBCBuildingInfo* Best = nullptr;
		for (const FBCBuildingInfo* Building : Near)
		{
			if (!Best || FVector::DistSquared2D(Building->Entrance.GetLocation(), Where) < FVector::DistSquared2D(Best->Entrance.GetLocation(), Where))
			{
				Best = Building;
			}
		}
		return Best;
	};
	const FBCBuildingInfo* Start = Door(From);
	const FBCBuildingInfo* End = Door(To);
	const FName Use = End ? End->Use : FName();
	FString Sort = TEXT("any");
	if (Use == TEXT("grocery") || Use == TEXT("store") || Use == TEXT("market")) { Sort = TEXT("grocery"); }
	else if (Use == TEXT("cafe") || Use == TEXT("bank") || Use == TEXT("church") || Use == TEXT("hotel") || Use == TEXT("police") || Use == TEXT("home") || Use == TEXT("barber")) { Sort = Use.ToString(); }
	else if (Use == TEXT("doctor") || Use == TEXT("hospital") || Use == TEXT("drugstore")) { Sort = TEXT("doctor"); }
	else if (Use == TEXT("warehouse") || Use == TEXT("mill") || Use == TEXT("factory") || Use == TEXT("garage")) { Sort = TEXT("work"); }
	else if (Use == TEXT("clothing") || Use == TEXT("tailor") || Use == TEXT("shoes")) { Sort = TEXT("shop"); }
	const uint32 Seed = static_cast<uint32>(Person.GetIdentity().Seed) + static_cast<uint32>(FMath::Abs(FMath::RoundToInt32(To.X / 100.0)));
	FString Why;
	FString Thing;
	Line(FName(*(TEXT("small:") + Sort)), Seed).Split(TEXT(" / "), &Why, &Thing);
	if (bThing)
	{
		return Thing.IsEmpty() ? FString() : Thing.Left(1).ToUpper() + Thing.Mid(1) + TEXT(".");
	}
	// The places of the map by their names, everything else by what it is. Nobody says "I'm going to Tap Shoes".
	UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	const auto Name = [Data](const FBCBuildingInfo* Building)
	{
		const FString Known = Building && Building->Use != TEXT("home") && Data ? Data->GetPlaceText(Building->Location) : FString();
		if (Known.IsEmpty() && Building)
		{
			for (const FUseWord& Word : UseWords)
			{
				if (Building->Use == Word.Use)
				{
					return FString(Word.Said);
				}
			}
		}
		return Known.IsEmpty() ? FString(TEXT("home")) : Known;
	};
	const FString Whence = Name(Start);
	const FString Whither = Name(End);
	FString Said = Line(Whither == TEXT("home") ? FName(TEXT("small:homeward")) : Whence == Whither ? FName(TEXT("small:near")) : FName(TEXT("small:line")), Seed);
	BCWords::Put(Said, TEXT("{f}"), Whence == TEXT("home") && Whither == TEXT("home") ? FString(TEXT("a neighbor's house")) : Whence);
	BCWords::Put(Said, TEXT("{t}"), Whither);
	BCWords::Put(Said, TEXT("{y}"), Why);
	return Said;
}

FString UBCMindSubsystem::GetBelongings(const AActor* Person) const
{
	const ABCNPCCharacter* Body = Cast<ABCNPCCharacter>(Person);
	const BCMind::FMind* Mind = Core.Find(MindOf(Person));
	if (!Body || !Mind || Mind->Made == 2)
	{
		return Body ? SmallLife(*Body, true) : FString();
	}
	// A place they have looked over and mean to see again.
	const BCMind::FStep* Aim = Mind->Plan.FindByPredicate([this](const BCMind::FStep& Step) { return Step.Place >= 0 && Content.Methods[Step.Method].Aim; });
	if (Aim)
	{
		return Fill(Line(TEXT("note:case"), Mind->Seed), Mind, Core.GetPlaces()[Aim->Place].Id, NAME_None, 0);
	}
	if (!Mind->Lost.IsEmpty() && !Mind->bBlood)
	{
		return Line(TEXT("note:clue"), Mind->Seed);
	}
	if (Mind->Has & BCMind::Ring)
	{
		return Line(TEXT("note:love"), Mind->Seed);
	}
	return Fill(Line(Mind->Cash > 2000 ? TEXT("note:save") : TEXT("note:any"), Mind->Seed), Mind, NAME_None, NAME_None, Mind->Cash);
}

bool UBCMindSubsystem::GetCarThings(const AActor* Car, FString& OutNote, TArray<FName>& OutThings) const
{
	const FBCMindBody* Body = Car ? Bodies.FindByPredicate([Car](const FBCMindBody& One) { return One.Car.Get() == Car; }) : nullptr;
	const BCMind::FMind* Mind = Body ? Core.Find(Body->Mind) : nullptr;
	if (!Mind)
	{
		return false;
	}
	OutNote = GetBelongings(Body->Body.Get());
	const bool bAims = Mind->Plan.ContainsByPredicate([this](const BCMind::FStep& Step) { return Step.Place >= 0 && Content.Methods[Step.Method].Aim; });
	if (bAims)
	{
		OutThings.Append({ FName(TEXT("crowbar")), FName(TEXT("gloves_work")), FName(TEXT("rope")) });
	}
	if (Mind->Has & BCMind::Tools)
	{
		OutThings.Add(TEXT("lockpick"));
	}
	if (Mind->Has & BCMind::Still)
	{
		OutThings.Append({ FName(TEXT("moonshine")), FName(TEXT("moonshine")), FName(TEXT("sugar_sack")) });
	}
	if (Mind->Has & BCMind::Ring)
	{
		OutThings.Add(TEXT("roses"));
	}
	if (OutThings.IsEmpty())
	{
		OutThings.Append({ FName(TEXT("sandwich")), FName(TEXT("blanket")) });
	}
	return true;
}

// ---- conversations with people who are no named residents

bool UBCMindSubsystem::TalkTo(ABCNPCCharacter* Person, APawn* By, int32 Times)
{
	RefreshPlayers();
	const FBCMindPlayer* Player = FindPlayer(By);
	if (!bReady || !Person || !Player || Player->bInCar)
	{
		return false;
	}
	if (BCTestMap::IsLeftOut(GetWorld(), TEXT("strangers")))
	{
		// In the town by itself nobody tells a stranger about plans, grudges or money: one sentence and no page.
		// Every other one says where they are off to, the others do so when asked again. Otherwise BCBarks answers.
		const bool bNow = FMath::Max(Times, 1) == ((Person->GetIdentity().Seed & 1) ? 2 : 1);
		const FString Small = Player->bMasked || !bNow ? FString() : SmallLife(*Person, false);
		TArray<FString> Words;
		if (Small.IsEmpty() || Small.ParseIntoArrayWS(Words) > 10 || !BCVoiceLines::FindKind(Small, Person->GetVoiceKind()))
		{
			// Ten words at most in the street (docs/unreal/WORDS.md), and only what can be heard. BCBarks has a short answer.
			return false;
		}
		Person->Say(Small);
		return true;
	}
	FName Id = MindOf(Person);
	if (Id.IsNone() && Person->GetCrowdPerson() != INDEX_NONE && Person->GetFaction() == EBCAIFaction::Civilian)
	{
		if (Times <= 1)
		{
			const FString Small = SmallLife(*Person, false);
			// Every other passer-by says where they are off to; the rest greet, as before.
			if (Small.IsEmpty() || (Person->GetIdentity().Seed & 1) || Player->bMasked)
			{
				return false;
			}
			Person->Say(Small);
			return true;
		}
		// Asked twice: somebody a player has dealt with is a person from now on.
		const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
		const FBCLocation* Near = Data ? Data->FindNearestLocation(Person->GetActorLocation()) : nullptr;
		const FName New(TEXT("crowd"), Person->GetCrowdPerson() + 1);
		const uint32 Seed = static_cast<uint32>(Person->GetIdentity().Seed);
		if (!Near || !Core.MeetStranger(New, Person->GetPersonName(), Person->IsFemale(), 20 + static_cast<int32>(BCMind::HashOf(Seed, 5) % 45u), Person->GetIdentity().Look, Near->Id))
		{
			return false;
		}
		Id = New;
	}
	const BCMind::FMind* Mind = Core.Find(Id);
	if (!Mind || Mind->State != BCMind::EState::Free)
	{
		return false;
	}
	FBCMindTalk& Talk = Talks.FindOrAdd(Player->CastId);
	Talk.Mind = Id;
	Talk.Person = Person;
	Talk.Name = Mind->Name;
	Talk.Since = Seconds();
	FBCMindBody* Body = FindBody(Id);
	const bool bProposal = Body && Body->Phase == FBCMindBody::EPhase::Approach && Body->Purpose == TEXT("propose");
	const double Feel = Core.Feels(*Mind, Player->CastId);
	const FShare* Share = Shares.FindByPredicate([Id, Player](const FShare& Item) { return Item.Mind == Id && Item.CastId == Player->CastId; });
	// The last thing between the two of them, if it is not too long ago.
	const FString Who = Player->CastId.ToString();
	FName Last;
	FName LastPlace;
	for (const BCMind::FEntry& Entry : Mind->Log)
	{
		if (Entry.Other == Who && Core.GetNow() - Entry.Hours < 336.0)
		{
			Last = Entry.Id;
			LastPlace = Entry.Place;
		}
	}
	Talk.Line = bProposal ? Line(TEXT("say:hired_you"), Mind->Rolls) : Share ? Line(TEXT("say:share_late"), Mind->Rolls) : Feel < -30.0 ? Line(Mind->T[BCMind::Nerve] > .5 ? TEXT("say:grudge") : TEXT("say:afraid"), Mind->Rolls)
		: Last == TEXT("beaten") || Last == TEXT("credit") ? Fill(Line(Last == TEXT("credit") ? TEXT("say:not_you") : TEXT("say:rival"), Mind->Rolls), Mind, LastPlace, NAME_None, 0)
		: Last == TEXT("kindness") ? Line(TEXT("say:thanks"), Mind->Rolls) : WhatDoing(*Mind, Trusts(*Mind, Player->CastId, 0.0));
	if (Talk.Line.IsEmpty())
	{
		Talk.Line = TEXT("Hello. What do you want?");
	}
	if (Body)
	{
		Body->Phase = FBCMindBody::EPhase::Talking;
		Body->Since = Seconds();
		Body->Player = Player->CastId;
	}
	Person->CommandBehavior(EBCAIBehavior::Talk, By);
	Person->SetCommandSoft();
	Offer(Talk, *Mind, *Player);
	Show(Player->CastId);
	return true;
}

void UBCMindSubsystem::Offer(FBCMindTalk& Talk, const BCMind::FMind& Mind, const FBCMindPlayer& Player) const
{
	Talk.Options.Reset();
	const FName Id = Mind.Id;
	const auto Add = [&Talk](FName Option, const FString& Label, bool bEnabled = true)
	{
		FBCLifeOption& New = Talk.Options.AddDefaulted_GetRef();
		New.Id = Option;
		New.Label = Label;
		New.bEnabled = bEnabled;
	};
	if (const FShare* Share = Shares.FindByPredicate([Id, &Player](const FShare& Item) { return Item.Mind == Id && Item.CastId == Player.CastId; }))
	{
		Add(TEXT("share"), Fill(Line(TEXT("talk:share"), 0), &Mind, NAME_None, NAME_None, Share->Cents), Player.State->Money >= Share->Cents);
	}
	Add(TEXT("doing"), Line(TEXT("talk:doing"), 0));
	Add(TEXT("want"), Line(TEXT("talk:want"), 0));
	Add(TEXT("news"), Line(TEXT("talk:news"), 0));
	if (const BCMind::FMind* Lost = WhoIsAway(Mind))
	{
		Add(TEXT("gone"), Fill(Line(TEXT("talk:gone"), 0), Lost, NAME_None, NAME_None, 0));
	}
	const int32 Gift = Mind.Cash < 500 ? 500 : 2000;
	Add(TEXT("give"), Fill(Line(TEXT("talk:give"), 0), &Mind, NAME_None, NAME_None, Gift), Player.State->Money >= Gift);
	Talk.Cents = Gift;
	const FBCMindBody* Body = Bodies.FindByPredicate([Id](const FBCMindBody& Item) { return Item.Mind == Id; });
	if (Mind.Side == BCMind::ESide::Crook && Mind.Ally.IsNone() && ((Body && Body->Purpose == TEXT("propose")) || Trusts(Mind, Player.CastId, 6.0)) && Mind.Plan.ContainsByPredicate([this](const BCMind::FStep& Step) { return Content.Methods[Step.Method].Do == BCMind::EDo::Rob && Content.Methods[Step.Method].Skill == BCMind::Guns; }))
	{
		Add(TEXT("join"), Line(TEXT("talk:join"), 0));
	}
	const FName Place = Mind.Side == BCMind::ESide::Crook ? KnownPlace(Mind) : FName();
	Talk.Place = Place;
	if (!Place.IsNone())
	{
		Add(TEXT("tip"), Fill(Line(TEXT("talk:tip"), 0), &Mind, Place, NAME_None, 0));
	}
	if (Mind.Side == BCMind::ESide::Crook && !Mind.bResident)
	{
		// Only somebody the players themselves have reason to know for a crook: the papers have the name.
		if (Mind.bNamed)
		{
			Add(TEXT("sell"), Line(TEXT("talk:sell"), 0));
		}
	}
	if (Mind.Cash > 200)
	{
		Add(TEXT("lean"), Line(TEXT("talk:lean"), 0));
	}
	Add(TEXT("bye"), Line(TEXT("talk:bye"), 0));
}

void UBCMindSubsystem::Show(FName CastId)
{
	FBCMindTalk* Talk = Talks.Find(CastId);
	const FBCMindPlayer* Player = FindPlayer(CastId);
	UBCMindPlayerComponent* Component = Player ? Player->State->FindComponentByClass<UBCMindPlayerComponent>() : nullptr;
	if (!Component)
	{
		return;
	}
	FBCMindTalkView View;
	if (Talk)
	{
		++Talk->Serial;
		View.bOpen = true;
		View.Name = Talk->Name;
		View.Line = Talk->Line;
		View.Options = Talk->Options;
		View.Serial = Talk->Serial;
		if (ABCNPCCharacter* Person = Cast<ABCNPCCharacter>(Talk->Person.Get()))
		{
			Person->Say(Talk->Line);
		}
	}
	Component->SetTalk(View);
}

void UBCMindSubsystem::StepTalks()
{
	if (Talks.IsEmpty())
	{
		return;
	}
	RefreshPlayers();
	const auto Upset = [](EBCAIBehavior Doing) { return Doing == EBCAIBehavior::Flee || Doing == EBCAIBehavior::Cower || Doing == EBCAIBehavior::Combat || Doing == EBCAIBehavior::Surrender || Doing == EBCAIBehavior::Phone; };
	TMap<FName, bool> Over;
	for (const TPair<FName, FBCMindTalk>& Pair : Talks)
	{
		const FBCMindPlayer* Player = FindPlayer(Pair.Key);
		const ABCNPCCharacter* Person = Cast<ABCNPCCharacter>(Pair.Value.Person.Get());
		const IBCCombatantInterface* Body = Player ? IBCCombatantInterface::Get(Player->Pawn) : nullptr;
		if (!Player || !Person || !Person->IsAliveAndUp() || Player->bInCar || (Body && Body->GetCondition() != EBCCondition::Able) || Upset(Person->GetBehavior()))
		{
			// Shot, run off, arrested, driven away: the page goes at once.
			Over.Add(Pair.Key, false);
		}
		else if (Seconds() - Pair.Value.Since > 75.0 || FVector::DistSquared(Person->GetActorLocation(), Player->Position) > FMath::Square(520.0))
		{
			Over.Add(Pair.Key, true);
		}
	}
	for (const TPair<FName, bool>& One : Over)
	{
		EndTalk(One.Key, One.Value);
	}
}

void UBCMindSubsystem::EndTalk(FName CastId, bool bSayGoodbye)
{
	if (const FBCMindTalk* Talk = Talks.Find(CastId))
	{
		if (ABCNPCCharacter* Person = Cast<ABCNPCCharacter>(Talk->Person.Get()))
		{
			if (bSayGoodbye && Person->IsAliveAndUp())
			{
				const FString Bye = Line(TEXT("say:bye"), Talk->Serial);
				Person->Say(Bye.IsEmpty() ? FString(TEXT("Goodbye.")) : Bye);
			}
			Person->ReleaseCommand();
		}
	}
	Talks.Remove(CastId);
	Show(CastId);
}

void UBCMindSubsystem::Choose(ABCPlayerState* Asker, FName Option, uint8 Serial)
{
	RefreshPlayers();
	const FBCMindPlayer* Found = Asker ? FindPlayer(Asker->CastId) : nullptr;
	FBCMindTalk* Talk = Found ? Talks.Find(Found->CastId) : nullptr;
	const BCMind::FMind* Mind = Talk ? Core.Find(Talk->Mind) : nullptr;
	const FBCLifeOption* Offered = Talk ? Talk->Options.FindByPredicate([Option](const FBCLifeOption& Item) { return Item.Id == Option; }) : nullptr;
	if (Found && (!Mind || !Talk->Person.IsValid() || FVector::DistSquared(Talk->Person->GetActorLocation(), Found->Position) > FMath::Square(550.0)))
	{
		// They have run off, or it was another character who talked to them: the page must not stay.
		EndTalk(Found->CastId);
		return;
	}
	// Only what was offered.
	if (!Mind || Talk->Serial != Serial || !Offered || !Offered->bEnabled)
	{
		return;
	}
	const FBCMindPlayer Player = *Found;
	bool bEnd = false;
	Talk->Since = Seconds();
	Talk->Line = Answer(*Mind, Player, Option, *Talk, bEnd);
	if (bEnd)
	{
		if (ABCNPCCharacter* Person = Cast<ABCNPCCharacter>(Talk->Person.Get()))
		{
			Person->Say(Talk->Line);
		}
		EndTalk(Player.CastId);
		return;
	}
	if (const BCMind::FMind* Still = Core.Find(Talk->Mind))
	{
		Offer(*Talk, *Still, Player);
	}
	Show(Player.CastId);
}

FString UBCMindSubsystem::Answer(const BCMind::FMind& Mind, const FBCMindPlayer& Player, FName Option, FBCMindTalk& Talk, bool& bEnd)
{
	const FName Id = Mind.Id;
	const bool bTrusts = Trusts(Mind, Player.CastId, 0.0);
	const uint32 Seed = Mind.Rolls + Talk.Serial;
	if (Option == TEXT("doing"))
	{
		return WhatDoing(Mind, bTrusts);
	}
	if (Option == TEXT("want"))
	{
		const BCMind::FAmbition& A = Core.AmbitionOf(Mind);
		return (bTrusts ? A.Tell : A.Say).Replace(TEXT("{a}"), !Mind.Lost.IsEmpty() ? *Mind.Lost : *Core.NameOf(Mind.Love.IsNone() ? FString() : Mind.Love.ToString()));
	}
	if (Option == TEXT("news"))
	{
		return WhatNews(Mind, Player.CastId);
	}
	if (Option == TEXT("gone"))
	{
		const BCMind::FMind* Lost = WhoIsAway(Mind);
		return Lost ? WhyAway(Mind, *Lost) : Line(TEXT("say:news_none"), Seed);
	}
	if (Option == TEXT("give"))
	{
		if (Player.State->AddMoney(-Talk.Cents))
		{
			Core.PlayerGives(Player.CastId, Id, Talk.Cents);
			return Line(TEXT("say:take"), Seed);
		}
		return Line(TEXT("say:bye"), Seed);
	}
	if (Option == TEXT("share"))
	{
		const int32 Index = Shares.IndexOfByPredicate([Id, &Player](const FShare& Item) { return Item.Mind == Id && Item.CastId == Player.CastId; });
		if (Index != INDEX_NONE && Player.State->AddMoney(-Shares[Index].Cents))
		{
			Core.PlayerPays(Player.CastId, Id);
			Shares.RemoveAt(Index);
			return Line(TEXT("say:share_ok"), Seed);
		}
		return Line(TEXT("say:share_late"), Seed);
	}
	if (Option == TEXT("join"))
	{
		const BCMind::FStep* Job = Mind.Plan.FindByPredicate([this](const BCMind::FStep& Step) { return Content.Methods[Step.Method].Do == BCMind::EDo::Rob; });
		const FName Place = Job && Job->Place >= 0 ? Core.GetPlaces()[Job->Place].Id : FName();
		Core.PlayerJoins(Player.CastId, Id);
		bEnd = true;
		return Fill(Line(TEXT("say:join_yes"), Seed), &Mind, Place, NAME_None, 0);
	}
	if (Option == TEXT("tip"))
	{
		Core.PlayerTips(Player.CastId, Id, Talk.Place);
		return Fill(Line(TEXT("say:tip_thanks"), Seed), &Mind, Talk.Place, NAME_None, 0);
	}
	if (Option == TEXT("sell"))
	{
		// Behind their back; it reaches the police as any tip does, and may be traced to whoever gave it.
		Core.PlayerSells(Player.CastId, Id);
		Player.State->AddMoney(1000);
		bEnd = true;
		return Line(TEXT("say:bye"), Seed);
	}
	if (Option == TEXT("lean"))
	{
		const bool bGives = Mind.T[BCMind::Nerve] < .62;
		const int32 Cents = bGives ? FMath::Clamp(Mind.Cash / 2, 0, 5000) : 0;
		Core.PlayerHarms(Player.CastId, Id, Cents, bGives ? .7 : .4, !Player.bMasked);
		if (Cents > 0)
		{
			Player.State->AddMoney(Cents);
		}
		bEnd = true;
		return Line(bGives ? TEXT("say:lean") : TEXT("say:lean_no"), Seed);
	}
	bEnd = true;
	return Line(TEXT("say:bye"), Seed);
}

// ---- for the conversations of BCLife

void UBCMindSubsystem::AddTalkOptions(FName ResidentId, const ABCPlayerState* Player, float Opinion, TArray<FBCLifeOption>& Out) const
{
	const BCMind::FMind* Mind = Core.Find(MindOf(ResidentId));
	if (Player && Mind)
	{
		FBCLifeOption& Doing = Out.AddDefaulted_GetRef();
		Doing.Id = TEXT("mind_doing");
		Doing.Label = Line(TEXT("talk:doing"), 0);
		FBCLifeOption& Want = Out.AddDefaulted_GetRef();
		Want.Id = TEXT("mind_want");
		Want.Label = Line(TEXT("talk:want"), 0);
		if (const BCMind::FMind* Lost = WhoIsAway(*Mind))
		{
			FBCLifeOption& Gone = Out.AddDefaulted_GetRef();
			Gone.Id = TEXT("mind_gone");
			Gone.Label = Fill(Line(TEXT("talk:gone"), 0), Lost, NAME_None, NAME_None, 0);
		}
	}
}

bool UBCMindSubsystem::ChooseTalkOption(FName ResidentId, ABCPlayerState* Player, FName Option, float Opinion, FString& OutAnswer)
{
	const BCMind::FMind* Mind = Core.Find(MindOf(ResidentId));
	if (Mind && Player && Option == TEXT("mind_gone"))
	{
		const BCMind::FMind* Lost = WhoIsAway(*Mind);
		OutAnswer = Lost ? WhyAway(*Mind, *Lost) : Line(TEXT("say:news_none"), Mind->Rolls);
		return true;
	}
	if (!Mind || !Player || (Option != TEXT("mind_doing") && Option != TEXT("mind_want")))
	{
		return false;
	}
	const bool bTrusts = Trusts(*Mind, Player->CastId, Opinion * .6);
	const BCMind::FAmbition& A = Core.AmbitionOf(*Mind);
	OutAnswer = Option == TEXT("mind_doing") ? WhatDoing(*Mind, bTrusts) : (bTrusts ? A.Tell : A.Say).Replace(TEXT("{a}"), !Mind->Lost.IsEmpty() ? *Mind->Lost : *Core.NameOf(Mind->Love.IsNone() ? FString() : Mind->Love.ToString()));
	return true;
}

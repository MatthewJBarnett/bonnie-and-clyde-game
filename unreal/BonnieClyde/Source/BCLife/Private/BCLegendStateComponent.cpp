// What the legend sounds like, on every machine, from replicated state; and the doors of the service.

#include "BCLegendStateComponent.h"

#include "BCTestMap.h"
#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCLegend.h"
#include "BCLegendBook.h"
#include "BCLegendLook.h"
#include "BCLegendPlayerComponent.h"
#include "BCLifeSubsystem.h"
#include "BCWord.h"
#include "Dom/JsonObject.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCAudioInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "BCLegend"

namespace
{
	const FName GangId(TEXT("gang"));

	const TCHAR* MoodText(EBCLegendKind Kind)
	{
		switch (Kind)
		{
		case EBCLegendKind::Ghost: return TEXT("ghost");
		case EBCLegendKind::Famous: return TEXT("famous");
		case EBCLegendKind::Hero: return TEXT("hero");
		case EBCLegendKind::Butcher: return TEXT("butcher");
		default: return TEXT("");
		}
	}

	const TCHAR* TwistText(uint8 Twist)
	{
		return Twist == 1 ? TEXT("kind") : Twist == 2 ? TEXT("cruel") : TEXT("plain");
	}

	FString NumberText(int32 Number)
	{
		static const TCHAR* const Words[] = { TEXT("one"), TEXT("two"), TEXT("three"), TEXT("four"), TEXT("five"), TEXT("six"), TEXT("seven"), TEXT("eight"), TEXT("nine"), TEXT("ten"), TEXT("eleven"), TEXT("a dozen") };
		return Words[FMath::Clamp(Number, 1, 12) - 1];
	}

	void StartHigh(FString& Text)
	{
		if (Text.Len() > 0)
		{
			Text[0] = FChar::ToUpper(Text[0]);
		}
	}
}

UBCLegendStateComponent::UBCLegendStateComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UBCLegendStateComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLegendStateComponent, Standings, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLegendStateComponent, Tales, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLegendStateComponent, Truth, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLegendStateComponent, Dead, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLegendStateComponent, Look, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLegendStateComponent, Desk, Params);
}

void UBCLegendStateComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UBCInteractionServiceBase* Service = UBCInteractionServiceBase::Get(this))
	{
		Service->RegisterProvider(this);
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		GetWorld()->GetTimerManager().SetTimer(YardTimer, this, &UBCLegendStateComponent::StepYard, 0.5f, true);
	}
}

void UBCLegendStateComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UBCInteractionServiceBase* Service = UBCInteractionServiceBase::Get(this))
	{
		Service->UnregisterProvider(this);
	}
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(YardTimer);
	}
	Super::EndPlay(Reason);
}

const FBCLegendBook& UBCLegendStateComponent::GetBook() const
{
	if (!Texts.IsValid())
	{
		Texts = MakeShared<FBCLegendBook>();
		if (UBCDataSubsystem* Files = UBCDataSubsystem::Get(this))
		{
			Texts->Load(*Files);
		}
	}
	return *Texts;
}

UBCLifeSubsystem* UBCLegendStateComponent::GetServer() const
{
	UBCLifeSubsystem* Life = GetWorld() && GetWorld()->GetNetMode() != NM_Client ? GetWorld()->GetSubsystem<UBCLifeSubsystem>() : nullptr;
	return Life && Life->IsReady() ? Life : nullptr;
}

bool UBCLegendStateComponent::GetDeskPlace(FName Office, FVector& Out) const
{
	const UBCLifeSubsystem* Life = GetServer();
	return Life && const_cast<UBCLifeSubsystem*>(Life)->Word().GetDeskPlace(Office, Out);
}

FString UBCLegendStateComponent::GetDeskText(int32 Most) const
{
	FString Text;
	for (int32 Index = 0; Index < FMath::Min(Most, Desk.Notes.Num()); ++Index)
	{
		Text += (Text.IsEmpty() ? TEXT("") : TEXT("\n\n")) + NoteText(Desk.Notes[Index]);
	}
	return Text.IsEmpty() ? GetBook().Pick(TEXT("desk/empty"), 0) : Text;
}

// ---------------------------------------------------------------- replicated state

void UBCLegendStateComponent::SetLegend(const TArray<FBCLegendStanding>& NewStandings, const TArray<FBCLegendTale>& NewTales, const TArray<FBCLegendTruth>& NewTruth, const TArray<FBCLegendDead>& NewDead)
{
	bool bChanged = false;
	if (!(Standings == NewStandings))
	{
		Standings = NewStandings;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLegendStateComponent, Standings, this);
		bChanged = true;
	}
	if (!(Tales == NewTales))
	{
		Tales = NewTales;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLegendStateComponent, Tales, this);
		bChanged = true;
	}
	if (!(Truth == NewTruth))
	{
		Truth = NewTruth;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLegendStateComponent, Truth, this);
		bChanged = true;
	}
	if (!(Dead == NewDead))
	{
		Dead = NewDead;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLegendStateComponent, Dead, this);
		bChanged = true;
	}
	if (bChanged)
	{
		OnRep_Legend();
	}
}

void UBCLegendStateComponent::SetLook(const FBCLegendLook& NewLook)
{
	Look = NewLook;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCLegendStateComponent, Look, this);
	OnRep_Look();
}

void UBCLegendStateComponent::SetDesk(const FBCWordDesk& NewDesk)
{
	Desk = NewDesk;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCLegendStateComponent, Desk, this);
	OnRep_Desk();
}

void UBCLegendStateComponent::OnRep_Legend()
{
	LegendChanged.Broadcast();
}

void UBCLegendStateComponent::OnRep_Look()
{
	LegendChanged.Broadcast();
	if (HasBegunPlay() && Look.Id > 0 && !BCTestMap::IsLeftOut(GetWorld(), TEXT("legend")))
	{
		if (UBCUIServiceBase* Screen = UBCUIServiceBase::Get(this))
		{
			Screen->ShowHint(TEXT("legend_look"), TEXT("All these people saw what you did. When the police aren't after you, open the journal and read what they say."), 9.f);
		}
	}
}

void UBCLegendStateComponent::OnRep_Desk()
{
	WordChanged.Broadcast();
}

// ---------------------------------------------------------------- numbers, for those who act on them

FBCLegendStanding UBCLegendStateComponent::GetStanding(FName Id) const
{
	const FBCLegendStanding* Found = Standings.FindByPredicate([Id](const FBCLegendStanding& One) { return One.Id == Id; });
	FBCLegendStanding Nobody;
	Nobody.Id = Id;
	return Found ? *Found : Nobody;
}

FBCLegendStanding UBCLegendStateComponent::GetReputation(FName CastId) const
{
	FBCLegendStanding Own = GetStanding(CastId);
	const FBCLegendStanding All = GetStanding(GangId);
	const float Share = GetBook().Rule(TEXT("own"), 0.5f);
	const bool bOwnName = Own.Name >= GetBook().Rule(TEXT("kinds.name"), 25.f);
	Own.Heart = FMath::RoundToInt32(Share * Own.Heart + (1.f - Share) * All.Heart);
	Own.Name = static_cast<uint8>(FMath::Max(static_cast<int32>(Own.Name), FMath::RoundToInt32(Share * All.Name)));
	if (!bOwnName && All.Kind != EBCLegendKind::Nobody && Own.Kind == EBCLegendKind::Nobody && Own.Name >= GetBook().Rule(TEXT("kinds.name"), 25.f))
	{
		Own.Kind = All.Kind;
	}
	return Own;
}

void UBCLegendStateComponent::GetPublicMood(float& OutFame, float& OutSympathy) const
{
	const FBCLegendStanding All = GetStanding(GangId);
	OutFame = All.Name / 100.f;
	OutSympathy = 0.5f + All.Heart / 200.f;
}

void UBCLegendStateComponent::GetNerves(FName CastId, float& OutFear, float& OutFight) const
{
	const FBCLegendStanding Who = GetReputation(CastId);
	const float Known = FMath::Min(1.f, Who.Name / 50.f);
	const float Bad = FMath::Max(0.f, -Who.Heart / 100.f) * Known;
	const float Good = FMath::Max(0.f, Who.Heart / 100.f) * Known;
	OutFear = Bad * GetBook().Rule(TEXT("effect.fear")) - Good * GetBook().Rule(TEXT("effect.calm"));
	// Somebody who thinks that he will die anyway has nothing to lose.
	OutFight = Bad * GetBook().Rule(TEXT("effect.fight"));
}

// ---------------------------------------------------------------- words

FString UBCLegendStateComponent::WhoText(const TArray<FName>& Names, bool bRivals) const
{
	if (Names.IsEmpty())
	{
		return bRivals ? TEXT("the Satterlees") : TEXT("somebody");
	}
	if (Names.Num() == 1)
	{
		return BCLife::CastName(this, Names[0]);
	}
	if (Names.Num() == 2)
	{
		return BCLife::CastName(this, Names[0]) + TEXT(" and ") + BCLife::CastName(this, Names[1]);
	}
	static const FName Barrows[] = { FName(TEXT("clyde")), FName(TEXT("buck")), FName(TEXT("bonnie")), FName(TEXT("blanche")) };
	for (const FName One : Barrows)
	{
		if (Names.Contains(One))
		{
			return TEXT("the Barrow gang");
		}
	}
	FString Before;
	if (Names[0] == TEXT("st_clair"))
	{
		return TEXT("the St. Clair gang");
	}
	FString Last = BCLife::CastName(this, Names[0]);
	Last.Split(TEXT(" "), &Before, &Last, ESearchCase::CaseSensitive, ESearchDir::FromEnd);
	return TEXT("the ") + Last + TEXT(" gang");
}

FString UBCLegendStateComponent::Fill(FString Text, const FBCLegendTale& Tale, bool bCapitals) const
{
	const auto Put = [&Text, bCapitals](const TCHAR* Token, const FString& Word) { BCLife::PutWord(Text, Token, Word, bCapitals); };
	const FString Place = BCLife::PlaceText(this, Tale.Place);
	const FString Town = BCLife::PlaceName(this, Tale.Town);
	const bool bOther = Tale.Names.IsEmpty() && !Tale.bRivals && !Tale.Suspect.IsEmpty();
	// A gang is one thing with a verb, and several people with a pronoun.
	const BCLife::EVoice Doers = Text.Contains(TEXT("{n} of them")) || Text.Contains(TEXT("{n} robbers")) ? BCLife::EVoice::Several : bOther ? BCLife::VoiceOfName(this, Tale.Suspect) : Tale.Names.IsEmpty() ? (Tale.bRivals ? BCLife::EVoice::Several : BCLife::EVoice::Somebody) : Tale.Names.Num() > 2 ? BCLife::EVoice::Somebody : BCLife::VoiceOf(Tale.Names);
	BCLife::Speak(Text, Doers, BCLife::VoiceOfName(this, Tale.Victim));
	Put(TEXT("{o}"), bOther ? Tale.Suspect : WhoText(Tale.Names, Tale.bRivals));
	Put(TEXT("{one}"), Tale.Names.Num() > 0 ? BCLife::CastName(this, Tale.Names[0]) : bOther ? Tale.Suspect : FString(TEXT("one of them")));
	Put(TEXT("{place}"), Place.IsEmpty() ? FString(TEXT("a place out on the road")) : Place);
	Put(TEXT("{town}"), Town.IsEmpty() ? FString(TEXT("the next county")) : Town);
	Put(TEXT("{amount}"), Tale.Amount > 0 ? BCLife::Money(Tale.Amount) : FString(Tale.Group == TEXT("gift") ? TEXT("some money") : TEXT("everything")));
	Put(TEXT("{n}"), NumberText(Tale.Count));
	Put(TEXT("{victim}"), Tale.Victim.IsEmpty() ? FString(TEXT("a man")) : Tale.Victim);
	StartHigh(Text);
	return Text;
}

FString UBCLegendStateComponent::GetRumour(FName Town, int32 Seed) const
{
	TArray<const FBCLegendTale*> Told;
	for (const FBCLegendTale& Tale : Tales)
	{
		if (Tale.Stage < 4)
		{
			Told.Add(&Tale);
		}
	}
	if (Told.IsEmpty())
	{
		return FString();
	}
	const uint32 Dice = BCLife::Hash(static_cast<uint32>(Seed), 5);
	const FBCLegendTale& Tale = *Told[Dice % static_cast<uint32>(Told.Num())];
	const bool bHome = Tale.Town == Town;
	// At home they were there. Further away it has grown.
	const int32 Stage = bHome ? FMath::Min<int32>(Tale.Stage, 1) : Tale.Stage;
	FString Text = GetBook().Pick(FString::Printf(TEXT("rumour/%s/%d/%s"), *Tale.Group.ToString(), Stage, Stage < 2 ? TEXT("plain") : TwistText(Tale.Twist)), Dice);
	// Whoever stood in line has seen for themselves, and says no more. The rest have heard how it was done.
	if (Stage > 0 && !Tale.How.IsNone() && BCLife::Hash01(Dice, 11) < 0.55f)
	{
		Text += TEXT(" ") + GetBook().Pick(FString::Printf(TEXT("how/%s/%s"), *Tale.How.ToString(), bHome || !Tale.Told.IsNone() ? TEXT("true") : TEXT("false")), Dice);
	}
	if (Tale.Names.Num() > 1 && BCLife::Hash01(Dice, 12) < 0.6f)
	{
		Text += TEXT(" ") + GetBook().Pick(TEXT("who/") + Tale.Group.ToString(), Dice);
	}
	return Fill(Text, Tale);
}

FString UBCLegendStateComponent::GetGreeting(FName CastId, int32 Seed) const
{
	const FBCLegendStanding Who = GetReputation(CastId);
	if (Who.Kind == EBCLegendKind::Nobody)
	{
		return FString();
	}
	FString Text = GetBook().Pick(FString(TEXT("greet/")) + MoodText(Who.Kind), static_cast<uint32>(Seed));
	BCLegend::Put(Text, TEXT("{o}"), BCLife::CastName(this, CastId));
	StartHigh(Text);
	return Text;
}

void UBCLegendStateComponent::GetBallad(TArray<FString>& OutVerses) const
{
	TArray<const FBCLegendTale*> Sung;
	for (int32 Index = Tales.Num() - 1; Index >= 0 && Sung.Num() < 3; --Index)
	{
		const FBCLegendTale& Tale = Tales[Index];
		// Songs about the crew, or about what the crew is blamed for.
		if (Tale.Stage >= 4 && (Tale.Names.Num() > 0 || (!Tale.bOthers && Tale.Suspect.IsEmpty())) && !Sung.ContainsByPredicate([&Tale](const FBCLegendTale* Other) { return Other->Group == Tale.Group; }))
		{
			Sung.Insert(&Tale, 0);
		}
	}
	if (Sung.IsEmpty())
	{
		return;
	}
	const FBCLegendStanding All = GetStanding(GangId);
	// Without a name it is the song about nobody.
	const FString Mood = Sung.Last()->Names.IsEmpty() ? FString(TEXT("ghost")) : All.Kind == EBCLegendKind::Nobody ? FString(TEXT("famous")) : FString(MoodText(All.Kind));
	const uint32 Seed = static_cast<uint32>(Sung[0]->Id);
	FBCLegendTale Everybody = *Sung.Last();
	OutVerses.Add(Fill(GetBook().Pick(TEXT("verse/open/") + Mood, Seed), Everybody));
	for (const FBCLegendTale* Tale : Sung)
	{
		OutVerses.Add(Fill(GetBook().Pick(FString::Printf(TEXT("verse/%s/%s"), *Tale->Group.ToString(), TwistText(Tale->Twist)), Seed), *Tale));
	}
	OutVerses.Add(Fill(GetBook().Pick(TEXT("verse/close/") + Mood, Seed), Everybody));
}

FString UBCLegendStateComponent::GetRhyme() const
{
	const FBCLegendStanding All = GetStanding(GangId);
	const ABCGameState* Game = GetWorld() ? GetWorld()->GetGameState<ABCGameState>() : nullptr;
	const uint32 Day = Game ? static_cast<uint32>(FMath::Max(0, Game->Day)) : 0u;
	// Every other day it is about the last thing people have been talking of, once the talk has reached the yards.
	const FBCLegendTale* Fresh = nullptr;
	for (const FBCLegendTale& Tale : Tales)
	{
		Fresh = !Tale.bRivals && (Tale.Names.Num() > 0 || (!Tale.bOthers && Tale.Suspect.IsEmpty())) && Tale.Stage >= 2 && GetBook().Count(TEXT("rhyme/") + Tale.Group.ToString()) > 0 && (!Fresh || Tale.Id > Fresh->Id) ? &Tale : Fresh;
	}
	if (Fresh && (Day % 2u == 0u || All.Kind == EBCLegendKind::Nobody))
	{
		return GetBook().Pick(TEXT("rhyme/") + Fresh->Group.ToString(), static_cast<uint32>(Fresh->Id));
	}
	return All.Kind == EBCLegendKind::Nobody ? FString() : GetBook().Pick(FString(TEXT("rhyme/")) + MoodText(All.Kind), Day / 2u);
}

void UBCLegendStateComponent::StepYard()
{
	const ABCGameState* Game = GetWorld()->GetGameState<ABCGameState>();
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const APawn* Person = Player ? Player->GetPawn() : nullptr;
	UBCAudioServiceBase* Audio = UBCAudioServiceBase::Get(this);
	const UBCInteractionServiceBase* Buildings = UBCInteractionServiceBase::Get(this);
	const double Time = GetWorld()->GetTimeSeconds();
	if (!Game || !Person || !Audio || !Buildings || Time < YardNext || BCTestMap::IsLeftOut(GetWorld(), TEXT("legend")))
	{
		return;
	}
	if (YardLines.Num() > 0)
	{
		const FString Line = YardLines[0];
		YardLines.RemoveAt(0);
		if (!Yard || FVector::DistSquared(Yard->GetActorLocation(), Person->GetActorLocation()) > FMath::Square(5500.0))
		{
			YardLines.Reset();
			return;
		}
		const float Seconds = Audio->Speak(Yard, Line, TEXT("child"));
		if (UBCUIServiceBase* Screen = UBCUIServiceBase::Get(this))
		{
			Screen->ShowSubtitle(TEXT("Behind the fence"), Line, FMath::Max(Seconds, 1.8f), Yard);
		}
		YardNext = Time + FMath::Max(Seconds, 1.8f) + 0.25;
		return;
	}
	YardNext = Time + 3.0;
	// After school, by daylight, and never where somebody is shooting or being looked for.
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	if (Game->Hour < 15.f || Game->Hour > 18.5f || (Law && Law->IsWanted(Person)))
	{
		return;
	}
	const uint32 Now = static_cast<uint32>(Game->Day * 24 + FMath::FloorToInt32(Game->Hour));
	const FVector Ears = Person->GetActorLocation();
	for (const FBCPlace& Place : Buildings->GetPlaces())
	{
		if (Place.Use != TEXT("home") || FVector::DistSquared2D(Place.Transform.GetLocation(), Ears) > FMath::Square(4500.0))
		{
			continue;
		}
		// The same yard for everybody, without a word over the network.
		const uint32 Key = BCLife::Hash(BCLife::HashName(Place.Id), Now);
		if (Key % 9u != 0u || Key == YardDone)
		{
			continue;
		}
		const FString Rhyme = GetRhyme();
		if (Rhyme.IsEmpty())
		{
			return;
		}
		YardDone = Key;
		Rhyme.ParseIntoArray(YardLines, TEXT("\n"));
		const FVector Behind = Place.Transform.TransformPositionNoScale(FVector(-Place.HalfSize.X - 700.0, 0.0, 110.0));
		if (!Yard)
		{
			FActorSpawnParameters Params;
			Params.ObjectFlags |= RF_Transient;
			Yard = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FTransform(Behind), Params);
			if (Yard)
			{
				USceneComponent* Root = NewObject<USceneComponent>(Yard);
				Root->SetMobility(EComponentMobility::Movable);
				Yard->SetRootComponent(Root);
				Root->RegisterComponent();
			}
		}
		if (Yard)
		{
			Yard->SetActorLocation(Behind);
		}
		return;
	}
}

FBCLegendBill UBCLegendStateComponent::MakeBill(const FBCWordNote& Note, const FString& Office, FName Picture) const
{
	FBCLegendBill Bill;
	Bill.Note = Note.Id;
	Bill.Picture = Picture;
	Bill.Office = Office;
	const uint32 Seed = static_cast<uint32>(Note.Id);
	const FBCLegendBook::FDeedRule* Deed = GetBook().FindDeed(Note.Crime);
	Bill.Head = Deed && Deed->Group == TEXT("killing") ? TEXT("WANTED FOR MURDER") : TEXT("WANTED");
	FString Who = Note.Suspect;
	if (Note.Suspect.IsEmpty())
	{
		for (const FName Name : Note.Names)
		{
			Who += (Who.IsEmpty() ? TEXT("") : Name == Note.Names.Last() ? TEXT(" and ") : TEXT(", ")) + BCLife::CastName(this, Name);
		}
	}
	Bill.Name = Who.IsEmpty() ? FString(TEXT("NAME NOT KNOWN")) : Who.ToUpper();
	const auto Add = [&](const TCHAR* Part)
	{
		FString Text = GetBook().Pick(FString(TEXT("bill/")) + Part, Seed);
		const FString Place = BCLife::PlaceText(this, Note.Place);
		BCLegend::Put(Text, TEXT("{place}"), Place.IsEmpty() ? FString(TEXT("a county road")) : Place);
		BCLegend::Put(Text, TEXT("{time}"), BCLegend::TimeText(this, Note.Hours));
		BCLegend::Put(Text, TEXT("{car}"), (Note.Look.CarColour.IsNone() ? FString() : Note.Look.CarColour.ToString().Replace(TEXT("_"), TEXT(" ")).Replace(TEXT("grey"), TEXT("gray")) + TEXT(" ")) + BCLegend::CarText(Note.Look.CarModel));
		BCLegend::Put(Text, TEXT("{plate}"), Note.Look.Plate.ToString());
		BCLegend::Put(Text, TEXT("{coat}"), BCLegend::CoatText(this, Note.Look.Outfit));
		BCLegend::Put(Text, TEXT("{who}"), Note.Who.IsEmpty() ? FString(TEXT("a citizen")) : Note.Who);
		StartHigh(Text);
		Bill.Lines.Add(Text);
	};
	Add(TEXT("where"));
	if (!Note.Look.Plate.IsNone())
	{
		Add(TEXT("plate"));
	}
	else if (Note.Look.HasCar())
	{
		Add(TEXT("car"));
	}
	if (!Note.Look.Outfit.IsNone())
	{
		Add(TEXT("coat"));
	}
	if (Picture.IsNone())
	{
		Add(Note.Look.bMasked ? TEXT("mask") : Note.bFace ? TEXT("face") : TEXT("noface"));
	}
	const int32 Dollars = FMath::Max(25, FMath::RoundToInt32(Note.Stars * Note.Stars * 2.f) * 25);
	Bill.Reward = FString::Printf(TEXT("$%d REWARD"), Dollars);
	const FBCLegendStanding Known = Note.Names.Num() > 0 ? GetReputation(Note.Names[0]) : FBCLegendStanding();
	Bill.Pencil = Known.Kind == EBCLegendKind::Nobody ? FString() : GetBook().Pick(FString(TEXT("bill/")) + MoodText(Known.Kind), Seed);
	BCLife::Speak(Bill.Pencil, Note.Names.Num() > 0 ? BCLife::VoiceOf(Note.Names) : BCLife::EVoice::Somebody);
	return Bill;
}

FString UBCLegendStateComponent::GetPosterText(FName CastId, int32 BountyDollars) const
{
	const FBCLegendStanding Who = GetStanding(CastId);
	FString Text = GetBook().Pick(FString(TEXT("poster/")) + (Who.Kind == EBCLegendKind::Nobody ? TEXT("famous") : MoodText(Who.Kind)), BCLife::HashName(CastId));
	BCLife::Speak(Text, BCLife::VoiceOf({ CastId }));
	BCLegend::Put(Text, TEXT("{o}"), BCLife::CastName(this, CastId).ToUpper());
	BCLegend::Put(Text, TEXT("{bounty}"), BCLife::Money(BountyDollars * 100));
	return Text;
}

FString UBCLegendStateComponent::GetSignText(int32 Seed) const
{
	const FBCLegendStanding All = GetStanding(GangId);
	return All.Kind == EBCLegendKind::Nobody ? FString() : GetBook().Pick(FString(TEXT("sign/")) + MoodText(All.Kind), static_cast<uint32>(Seed));
}

// ---------------------------------------------------------------- the file, the notebook

FString UBCLegendStateComponent::NoteText(const FBCWordNote& Note) const
{
	static const TCHAR* const Kinds[] = { TEXT("report"), TEXT("sighting"), TEXT("tip"), TEXT("question"), TEXT("missing"), TEXT("photograph"), TEXT("prints"), TEXT("statement") };
	const FBCWordHolder Holder = Note.Held.Num() > 0 ? Note.Held[0] : FBCWordHolder();
	const FBCLegendBook::FNode* From = GetBook().FindNode(Holder.From);
	const uint32 Seed = static_cast<uint32>(Note.Id);
	// The man with the alibi comes from our own list of names. Any other name is somebody who lives here, and may have done it.
	const bool bInvented = GetBook().GetDead().ContainsByPredicate([&Note](const FBCLegendBook::FDead& One) { return One.Name == Note.Suspect; });
	const TCHAR* What = Note.bExposed ? TEXT("exposed") : !Note.Suspect.IsEmpty() && Note.Kind == EBCWordKind::Report ? (bInvented ? TEXT("wrong") : TEXT("suspect")) : Note.Kind == EBCWordKind::Report && From ? TEXT("bulletin") : Kinds[FMath::Clamp(static_cast<int32>(Note.Kind), 0, 7)];
	FString Text = GetBook().Pick(FString(TEXT("desk/")) + What, Seed);
	if (Note.Kind == EBCWordKind::Report && !From && Note.Suspect.IsEmpty())
	{
		// The statement, in the words of whoever gave it.
		const FName Clue = !Note.Look.Plate.IsNone() ? FName(TEXT("plate")) : Note.Look.HasCar() ? FName(TEXT("car")) : Note.bFace ? FName(TEXT("face")) : Note.Look.bMasked ? FName(TEXT("mask")) : !Note.Look.Outfit.IsNone() ? FName(TEXT("coat")) : FName(TEXT("nothing"));
		Text += TEXT(" \"") + GetBook().Pick(TEXT("look/") + Clue.ToString(), Seed) + TEXT("\"");
	}
	const FString Place = BCLife::PlaceText(this, Note.Place);
	const bool bBulletin = FCString::Strcmp(What, TEXT("bulletin")) == 0;
	BCLife::Speak(Text, !Note.Suspect.IsEmpty() ? BCLife::VoiceOfName(this, Note.Suspect) : Note.Names.Num() > 2 || Note.Names.IsEmpty() ? BCLife::EVoice::Somebody : BCLife::VoiceOf(Note.Names));
	const auto Put = [&Text](const TCHAR* Token, const FString& Word) { BCLegend::Put(Text, Token, Word); };
	Put(TEXT("{o}"), !Note.Suspect.IsEmpty() ? Note.Suspect : Note.Names.IsEmpty() ? FString(bBulletin ? TEXT("name not known") : TEXT("somebody")) : WhoText(Note.Names, false));
	Put(TEXT("{who}"), Note.Who.IsEmpty() ? FString(TEXT("a citizen")) : Note.Who);
	Put(TEXT("{place}"), Place.IsEmpty() ? FString(TEXT("the road")) : Place);
	Put(TEXT("{town}"), Place);
	Put(TEXT("{time}"), BCLegend::TimeText(this, Note.Hours));
	Put(TEXT("{from}"), From ? From->Name : FString(TEXT("the next county")));
	Put(TEXT("{car}"), Note.Look.HasCar() ? BCLegend::CarText(Note.Look.CarModel) : FString(TEXT("No car seen")));
	Put(TEXT("{plate}"), Note.Look.Plate.IsNone() ? FString(TEXT("not read")) : Note.Look.Plate.ToString());
	Put(TEXT("{coat}"), BCLegend::CoatText(this, Note.Look.Outfit));
	StartHigh(Text);
	return Text;
}

FString UBCLegendStateComponent::LineText(const FBCWordLine& Line) const
{
	FString Text = GetBook().Pick(TEXT("note/") + Line.Topic.ToString(), static_cast<uint32>(FMath::FloorToInt32(Line.Hours)));
	const FString About = BCLife::PlaceText(this, Line.About);
	// He writes of everybody he is after. That can be one person.
	TArray<FName> Wanted;
	for (const FBCLegendTruth& One : Truth)
	{
		if (One.Id != GangId && One.Robberies + One.Killed > 0)
		{
			Wanted.Add(One.Id);
		}
	}
	BCLife::Speak(Text, Wanted.IsEmpty() ? BCLife::EVoice::Several : BCLife::VoiceOf(Wanted));
	BCLegend::Put(Text, TEXT("{town}"), About);
	BCLegend::Put(Text, TEXT("{place}"), About);
	BCLegend::Put(Text, TEXT("{car}"), BCLegend::CarText(Line.About));
	BCLegend::Put(Text, TEXT("{part}"), BCLegend::PartText(Line.Part));
	return Text;
}

void UBCLegendStateComponent::GetUIJournal(const APlayerController* Player, TArray<FBCUIJournalEntry>& Out) const
{
	if (BCTestMap::IsLeftOut(GetWorld(), TEXT("legend")))
	{
		return;
	}
	const auto Add = [&Out](const TCHAR* Id, const FString& Title, const FString& Body, EBCUIJournalState State = EBCUIJournalState::Open) -> FBCUIJournalEntry&
	{
		FBCUIJournalEntry& Entry = Out.AddDefaulted_GetRef();
		Entry.Id = Id;
		Entry.Kind = EBCUIJournalKind::Paper;
		Entry.State = State;
		Entry.Title = Title;
		Entry.Body = Body;
		return Entry;
	};
	if (Look.Id > 0)
	{
		FString Body = TEXT("Mark this page to go through it again, when nobody is after you.\n");
		for (const FBCLegendView& View : Look.Views)
		{
			FString Line = GetBook().Pick(TEXT("look/") + View.Clue.ToString(), static_cast<uint32>(Look.Id));
			BCLegend::Put(Line, TEXT("{car}"), BCLegend::CarText(View.Detail));
			BCLegend::Put(Line, TEXT("{plate}"), View.Detail.ToString());
			BCLegend::Put(Line, TEXT("{coat}"), BCLegend::CoatText(this, View.Detail));
			Body += TEXT("\n") + View.Who + TEXT(": ") + Line;
		}
		Add(TEXT("legend_look"), TEXT("One last look: ") + BCLife::PlaceName(this, Look.Place), Body, EBCUIJournalState::Active).LocationId = Look.Place;
	}
	if (!Desk.Node.IsNone())
	{
		const FBCLegendBook::FNode* Node = GetBook().FindNode(Desk.Node);
		FString Title = Node ? Node->Name : FString(TEXT("Hamer's notebook"));
		StartHigh(Title);
		FString Body;
		for (const FBCWordLine& Line : Desk.Lines)
		{
			Body += LineText(Line) + TEXT("\n");
		}
		for (const FBCWordNote& Note : Desk.Notes)
		{
			Body += (Body.IsEmpty() ? TEXT("") : TEXT("\n")) + NoteText(Note) + TEXT("\n");
		}
		if (Body.IsEmpty())
		{
			Body = GetBook().Pick(TEXT("desk/empty"), 0);
		}
		Add(TEXT("word_desk"), Title, Body).Date = TEXT("Read ") + BCLegend::TimeText(this, Desk.Hours);
	}
	TArray<FString> Song;
	GetBallad(Song);
	if (Song.Num() > 0)
	{
		Add(TEXT("legend_song"), TEXT("A song people are singing about you"), FString::Join(Song, TEXT("\n\n")));
	}
	// What they say, and beside it what happened.
	const FBCLegendTruth* All = Truth.FindByPredicate([](const FBCLegendTruth& One) { return One.Id == GangId; });
	if (All && (Tales.Num() > 0 || Dead.Num() > 0))
	{
		FString Body = TEXT("What they say\n");
		for (int32 Index = 0; Index < 3; ++Index)
		{
			const FString Line = GetRumour(NAME_None, Index * 977 + Tales.Num());
			Body += Line.IsEmpty() || Body.Contains(*Line) ? FString() : Line + TEXT("\n");
		}
		Body += FString::Printf(TEXT("\nWhat happened\n%d %s. %s taken, %s given away. %d let go."), All->Robberies, All->Robberies == 1 ? TEXT("robbery") : TEXT("robberies"), *BCLife::Money(All->TakenCents), *BCLife::Money(All->GivenCents), All->Spared);
		for (const FBCLegendTruth& One : Truth)
		{
			if (One.Id != GangId && One.Killed > 0)
			{
				Body += FString::Printf(TEXT(" %s killed %s."), *BCLife::CastName(this, One.Id), *NumberText(One.Killed));
			}
		}
		if (Dead.Num() > 0)
		{
			Body += TEXT("\n\nThe dead");
			for (const FBCLegendDead& One : Dead)
			{
				const FBCLegendBook::FDead* Known = GetBook().GetDead().FindByPredicate([&One](const FBCLegendBook::FDead& Entry) { return Entry.Name == One.Name; });
				Body += TEXT("\n") + One.Name + (Known ? TEXT(", ") + Known->Trade : FString()) + TEXT(".");
			}
		}
		Add(TEXT("legend_truth"), TEXT("What they say, and what happened"), Body);
	}
}

void UBCLegendStateComponent::GetUIArticles(const APlayerController* Player, TArray<FBCUIArticle>& Out) const
{
	const IBCPlayerInterface* Controls = Cast<IBCPlayerInterface>(Player);
	const APawn* Pawn = Controls ? Controls->GetPlayerCharacter() : Player ? ToRawPtr(Player->GetPawn()) : nullptr;
	const FName PaperTown = Pawn ? BCLife::PaperTownAt(this, Pawn->GetActorLocation()) : FName(TEXT("dallas"));
	int32 Printed = 0;
	for (int32 Index = Tales.Num() - 1; Index >= 0 && Printed < 2; --Index)
	{
		const FBCLegendTale& Tale = Tales[Index];
		if (Tale.Stage < 2 || Tale.Stage > 3 || Tale.Names.IsEmpty())
		{
			continue;
		}
		TArray<FString> Lines;
		GetBook().Pick(FString::Printf(TEXT("headline/%s/%s"), *Tale.Group.ToString(), TwistText(Tale.Twist)), static_cast<uint32>(Tale.Id)).ParseIntoArray(Lines, TEXT("\n"));
		if (Lines.Num() < 2)
		{
			continue;
		}
		++Printed;
		FBCUIArticle& Article = Out.AddDefaulted_GetRef();
		Article.Headline = Fill(Lines[0], Tale, true);
		Article.Body = Fill(Lines[1], Tale);
		Article.Picture = Tale.Names[0];
		Article.Day = FMath::FloorToInt32((Tale.Hours + GetBook().Rule(Tale.Stage == 2 ? TEXT("stages.2") : TEXT("stages.3"))) / 24.f) + 1;
		Article.Paper = BCLife::PaperName(PaperTown);
	}
}

void UBCLegendStateComponent::GetUIMarkers(const APlayerController* Player, TArray<FBCUIMarker>& Out) const
{
	// Pins copied from the map on their wall. They show what that office believed at that hour, no more.
	const float Now = static_cast<float>(BCLife::TotalHours(this));
	if (Desk.Node.IsNone() || Now - Desk.Hours > 72.f)
	{
		return;
	}
	for (const FBCWordNote& Note : Desk.Notes)
	{
		if (Note.Kind != EBCWordKind::Gap && !Note.bExposed && !FVector(Note.Position).IsNearlyZero())
		{
			FBCUIMarker& Marker = Out.AddDefaulted_GetRef();
			Marker.Id = FName(*FString::Printf(TEXT("word_pin_%d"), Note.Id));
			Marker.Kind = Note.Kind == EBCWordKind::Question ? FName(TEXT("safehouse")) : FName(TEXT("news"));
			Marker.Position = Note.Position;
			Marker.Label = (Note.Kind == EBCWordKind::Question ? TEXT("Question mark on the police map, ") : TEXT("Pin on the police map, ")) + BCLegend::TimeText(this, Note.Hours);
		}
	}
}

bool UBCLegendStateComponent::RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount)
{
	if (Action != TEXT("journal.track") || Id != TEXT("legend_look") || !Player || !Player->IsLocalController() || Look.Id == 0)
	{
		return false;
	}
	if (IsValid(Showing))
	{
		Showing->Destroy();
		Showing = nullptr;
		return true;
	}
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	if (Law && Law->GetHeat(Player->PlayerState) >= 1.f)
	{
		if (UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Player))
		{
			Screen->ShowToast(TEXT("Not now. Lose the police first."), EBCUITone::Bad);
		}
		return true;
	}
	TArray<FString> Lines;
	for (const FBCLegendView& View : Look.Views)
	{
		FString Line = GetBook().Pick(TEXT("look/") + View.Clue.ToString(), static_cast<uint32>(Look.Id));
		BCLegend::Put(Line, TEXT("{car}"), BCLegend::CarText(View.Detail));
		BCLegend::Put(Line, TEXT("{plate}"), View.Detail.ToString());
		BCLegend::Put(Line, TEXT("{coat}"), BCLegend::CoatText(this, View.Detail));
		Lines.Add(Line);
	}
	FActorSpawnParameters Params;
	Params.ObjectFlags |= RF_Transient;
	Showing = GetWorld()->SpawnActor<ABCLegendLookScene>(ABCLegendLookScene::StaticClass(), FTransform::Identity, Params);
	if (Showing)
	{
		Showing->Begin(Player, Look, Lines);
	}
	return true;
}

// ---------------------------------------------------------------- things to do

FName UBCLegendStateComponent::PlaceBeingRobbed(const APawn* By) const
{
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this);
	const UBCInteractionServiceBase* Buildings = UBCInteractionServiceBase::Get(this);
	const FBCPlace* Building = By && Buildings ? Buildings->FindPlaceAt(By->GetActorLocation(), 300.f) : nullptr;
	if (!Economy || !Building)
	{
		return NAME_None;
	}
	const bool bRobbed = Economy->GetRobberies().ContainsByPredicate([Building](const FBCRobberyView& Robbery) { return Robbery.Place == Building->Id; });
	return bRobbed ? Building->Id : NAME_None;
}

void UBCLegendStateComponent::AddOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const
{
	const auto Add = [&Out](const TCHAR* Action, const FText& Label, float Hold, bool bCrime, int32 Order)
	{
		FBCInteractOption& Option = Out.AddDefaulted_GetRef();
		Option.Action = Action;
		Option.Label = Label;
		Option.Hold = Hold;
		Option.bCrime = bCrime;
		Option.Order = Order;
	};
	const UBCInteractionServiceBase* Buildings = UBCInteractionServiceBase::Get(this);
	if (!By || !Buildings || !GetBook().IsReady())
	{
		return;
	}
	if (Target.Actor)
	{
		const IBCAIPerson* Person = Cast<IBCAIPerson>(Target.Actor.Get());
		const EBCAIBehavior Now = Person ? Person->GetBehavior() : EBCAIBehavior::Idle;
		if (Person && (Now == EBCAIBehavior::Surrender || Now == EBCAIBehavior::Cower || Now == EBCAIBehavior::Held) && !PlaceBeingRobbed(By).IsNone())
		{
			Add(TEXT("legend_told"), LOCTEXT("Told", "Tell them that we were civil"), 1.2f, false, 20);
		}
		return;
	}
	if (const FBCDoorInfo* Door = Target.Fixture != 0 ? Buildings->FindDoor(Target.Fixture) : nullptr)
	{
		const UBCDataSubsystem* Files = UBCDataSubsystem::Get(this);
		const FBCLocation* Location = Files && Door->bMain && Buildings->GetPlaces().IsValidIndex(Door->Building) ? Files->FindLocation(Buildings->GetPlaces()[Door->Building].LocationId) : nullptr;
		if (Location && (Location->Type == TEXT("newspaper") || Location->Type == TEXT("train_station") || Location->Type == TEXT("hotel")))
		{
			Add(TEXT("legend_write"), LOCTEXT("Write", "Write to the newspaper"), 0.8f, false, 30);
		}
		return;
	}
	if (const FBCMark* Mark = Target.Fixture != 0 ? Buildings->FindMark(Target.Fixture) : nullptr)
	{
		if (Mark->Kind == TEXT("phone"))
		{
			Add(TEXT("word_call"), LOCTEXT("Call", "Ring the sheriff with a story"), 2.f, true, 25);
		}
		else if ((Mark->Kind == TEXT("counter") || Mark->Kind == TEXT("register") || Mark->Kind == TEXT("safe")) && !PlaceBeingRobbed(By).IsNone())
		{
			// It costs what is dearest in a robbery: time.
			Add(TEXT("legend_rivals"), LOCTEXT("Rivals", "Leave a hat of the Satterlees'"), 3.f, false, 40);
			Add(TEXT("legend_sign"), LOCTEXT("Sign", "Leave your name"), 1.2f, false, 41);
		}
	}
}

bool UBCLegendStateComponent::RunAction(const FBCInteractTarget& Target, APawn* By, FName Action, int32 Payload, FText& OutMessage, bool& bOutWorked)
{
	const bool bScene = Action == TEXT("legend_told") || Action == TEXT("legend_rivals") || Action == TEXT("legend_sign");
	if (!bScene && Action != TEXT("legend_write") && Action != TEXT("word_call"))
	{
		return false;
	}
	bOutWorked = false;
	UBCLifeSubsystem* Life = GetServer();
	const FBCLifePlayer* Found = Life ? Life->FindPlayer(By) : nullptr;
	if (!Found)
	{
		return true;
	}
	const FBCLifePlayer Player = *Found;
	if (Action == TEXT("legend_write"))
	{
		TArray<FBCLifeOption> Options;
		Life->Legend().LetterChoices(Player.CastId, Options);
		if (Options.Num() < 2)
		{
			OutMessage = LOCTEXT("NothingToSay", "You have nothing to say to them today");
			return true;
		}
		if (UBCLegendPlayerComponent* Mine = UBCLegendPlayerComponent::Get(Player.State))
		{
			Mine->OpenDesk(TEXT("letter"), Options);
			bOutWorked = true;
		}
		return true;
	}
	if (Action == TEXT("word_call"))
	{
		const IBCLawInterface* Law = IBCLawInterface::Get(this);
		const UBCInteractionServiceBase* Buildings = UBCInteractionServiceBase::Get(this);
		const FBCMark* Mark = Buildings ? Buildings->FindMark(Target.Fixture) : nullptr;
		const FName Place = Mark && Buildings->GetPlaces().IsValidIndex(Mark->Building) ? Buildings->GetPlaces()[Mark->Building].LocationId : NAME_None;
		if (Law && !Place.IsNone() && !Law->IsPhoneWorking(Place))
		{
			OutMessage = LOCTEXT("Dead", "The line is dead");
			return true;
		}
		Life->Word().FalseCall(Player);
		OutMessage = LOCTEXT("Called", "\"Thank you for calling. Who is this, please?\"");
		bOutWorked = true;
		return true;
	}
	const FName Place = PlaceBeingRobbed(By);
	if (Place.IsNone() || Life->Legend().HasMark(Place))
	{
		OutMessage = LOCTEXT("Once", "One thing left behind is a clue. Two are a joke");
		return true;
	}
	Life->Legend().Mark(Place, Player.CastId, Action == TEXT("legend_told") ? TEXT("told") : Action == TEXT("legend_sign") ? TEXT("sign") : TEXT("rivals"));
	bOutWorked = true;
	return true;
}

// ---------------------------------------------------------------- the service, on the server

void UBCLegendStateComponent::SetPhotograph(FName CastId, bool bOut)
{
	if (UBCLifeSubsystem* Life = GetServer())
	{
		Life->Legend().SetPhotograph(CastId, bOut);
	}
}

int32 UBCLegendStateComponent::Learn(const FBCWordNote& Note, FName Node, EBCWordChannel Channel)
{
	UBCLifeSubsystem* Life = GetServer();
	return Life ? Life->Word().Learn(Note, Node, Channel) : 0;
}

void UBCLegendStateComponent::Book(const FBCWordBooking& Booking)
{
	if (UBCLifeSubsystem* Life = GetServer())
	{
		Life->Word().WriteUp(Booking);
	}
}

void UBCLegendStateComponent::CopyFile(FName From, FName To)
{
	if (UBCLifeSubsystem* Life = GetServer())
	{
		Life->Word().CopyFile(From, To);
	}
}

void UBCLegendStateComponent::SetNotebook(const TArray<FBCWordLine>& Lines, FName Lodging)
{
	if (UBCLifeSubsystem* Life = GetServer())
	{
		Life->Word().SetNotebook(Lines, Lodging);
	}
}

bool UBCLegendStateComponent::Listen(APawn* By, FName Town)
{
	UBCLifeSubsystem* Life = GetServer();
	return Life && Life->Word().Listen(By, Town);
}

FName UBCLegendStateComponent::OfficeAt(const FVector& Where) const
{
	const UBCLifeSubsystem* Life = GetServer();
	return Life ? Life->Word().OfficeAt(Where) : NAME_None;
}

float UBCLegendStateComponent::OfficeStars(FName Office, FName CastId) const
{
	const UBCLifeSubsystem* Life = GetServer();
	return Life ? Life->Word().OfficeStars(Office, CastId) : 0.f;
}

float UBCLegendStateComponent::OfficeFit(FName Office, FName CastId, const FBCLawLook& InLook) const
{
	const UBCLifeSubsystem* Life = GetServer();
	return Life ? Life->Word().OfficeFit(Office, CastId, InLook) : 0.f;
}

bool UBCLegendStateComponent::OfficeNames(FName Office, FName CastId) const
{
	const UBCLifeSubsystem* Life = GetServer();
	return Life && Life->Word().OfficeNames(Office, CastId);
}

bool UBCLegendStateComponent::TownKnows(FName Town, FName CastId) const
{
	const UBCLifeSubsystem* Life = GetServer();
	return Life && Life->Word().TownKnows(Town, CastId);
}

FName UBCLegendStateComponent::TownAt(const FVector& Where) const
{
	const UBCLifeSubsystem* Life = GetServer();
	return Life ? Life->Word().TownAt(Where) : NAME_None;
}

void UBCLegendStateComponent::GetFile(FName Node, TArray<FBCWordNote>& Out) const
{
	if (const UBCLifeSubsystem* Life = GetServer())
	{
		Life->Word().GetFile(Node, Out);
	}
}

FString UBCLegendStateComponent::Explain(const FVector& Where, FName CastId) const
{
	const UBCLifeSubsystem* Life = GetServer();
	return Life ? Life->Word().Explain(Where, CastId) : FString();
}

void UBCLegendStateComponent::Remember(FName CastId, const FVector& Where)
{
	const UBCLifeSubsystem* Life = GetServer();
	const FBCLifePlayer* Player = Life ? Life->FindPlayerByCast(CastId) : nullptr;
	if (UBCLegendPlayerComponent* Mine = Player ? UBCLegendPlayerComponent::Get(Player->State) : nullptr)
	{
		Mine->AddWhy(Life->Word().Explain(Where, CastId));
	}
}

FString UBCLegendStateComponent::WriteSave() const
{
	const UBCLifeSubsystem* Life = GetServer();
	if (!Life)
	{
		return FString();
	}
	const TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	const TSharedRef<FJsonObject> WordPart = MakeShared<FJsonObject>();
	const TSharedRef<FJsonObject> LegendPart = MakeShared<FJsonObject>();
	Life->Word().Save(*WordPart);
	Life->Legend().Save(*LegendPart);
	Root->SetObjectField(TEXT("word"), WordPart);
	Root->SetObjectField(TEXT("legend"), LegendPart);
	FString Text;
	const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Text);
	FJsonSerializer::Serialize(Root, Writer);
	return Text;
}

void UBCLegendStateComponent::ReadSave(const FString& Text, int32 Version)
{
	UBCLifeSubsystem* Life = GetServer();
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
	if (!Life || !FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		return;
	}
	const TSharedPtr<FJsonObject>* Part = nullptr;
	if (Root->TryGetObjectField(TEXT("word"), Part))
	{
		Life->Word().Load(**Part);
	}
	if (Root->TryGetObjectField(TEXT("legend"), Part))
	{
		Life->Legend().Load(**Part);
	}
}

#undef LOCTEXT_NAMESPACE

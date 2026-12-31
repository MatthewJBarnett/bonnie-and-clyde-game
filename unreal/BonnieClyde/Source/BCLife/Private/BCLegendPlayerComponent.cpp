#include "BCLegendPlayerComponent.h"
#include "BCTestMap.h"
#include "GameFramework/GameStateBase.h"
#include "BCLegendStateComponent.h"

#include "BCGameFramework.h"
#include "BCLegend.h"
#include "BCLifeSubsystem.h"
#include "BCWord.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"

namespace
{
	const FName PapersChoice(TEXT("legend_papers"));
	const FName LetterKind(TEXT("letter"));
}

UBCLegendPlayerComponent::UBCLegendPlayerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UBCLegendPlayerComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	Params.Condition = COND_OwnerOnly;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLegendPlayerComponent, Papers, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLegendPlayerComponent, Why, Params);
}

UBCLegendPlayerComponent* UBCLegendPlayerComponent::Get(const APlayerState* Player)
{
	return Player ? Player->FindComponentByClass<UBCLegendPlayerComponent>() : nullptr;
}

APlayerController* UBCLegendPlayerComponent::GetLocalController() const
{
	const AActor* Player = GetOwner();
	APlayerController* Controller = Player ? Cast<APlayerController>(Player->GetOwner()) : nullptr;
	return Controller && Controller->IsLocalController() ? Controller : nullptr;
}

void UBCLegendPlayerComponent::OpenDesk(FName Kind, const TArray<FBCLifeOption>& Options)
{
	Papers.Kind = Kind;
	Papers.Options = Options;
	++Papers.Serial;
	const UBCLifeSubsystem* Life = GetWorld()->GetSubsystem<UBCLifeSubsystem>();
	const FBCLifePlayer* Me = Life ? Life->FindPlayer(Cast<APlayerState>(GetOwner())) : nullptr;
	OpenedAt = Me ? Me->Position : FVector::ZeroVector;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCLegendPlayerComponent, Papers, this);
	OnRep_Papers();
	GetOwner()->ForceNetUpdate();
}

void UBCLegendPlayerComponent::AddWhy(const FString& Text)
{
	if (Text.IsEmpty() || (Why.Num() > 0 && Why[0] == Text))
	{
		return;
	}
	Why.Insert(Text, 0);
	Why.SetNum(FMath::Min(Why.Num(), 3));
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCLegendPlayerComponent, Why, this);
}

void UBCLegendPlayerComponent::OnRep_Papers()
{
	UBCUIServiceBase* Screen = UBCUIServiceBase::Get(GetLocalController());
	if (!Screen)
	{
		return;
	}
	const bool bOpen = !Papers.Kind.IsNone();
	if (bOpen && Screen->GetPage() != EBCUIPage::Choice)
	{
		Screen->OpenPage(EBCUIPage::Choice);
		bPageOpen = true;
	}
	else if (!bOpen && bPageOpen)
	{
		bPageOpen = false;
		Screen->ClosePage(EBCUIPage::Choice);
	}
}

void UBCLegendPlayerComponent::ServerChoose_Implementation(FName Option, uint8 Serial)
{
	const double Time = GetWorld()->GetTimeSeconds();
	UBCLifeSubsystem* Life = GetWorld()->GetSubsystem<UBCLifeSubsystem>();
	const FBCLifePlayer* Me = Life && Life->IsReady() ? Life->FindPlayer(Cast<APlayerState>(GetOwner())) : nullptr;
	const FBCLifeOption* Offered = Papers.Options.FindByPredicate([Option](const FBCLifeOption& Item) { return Item.Id == Option; });
	if (!Me || Papers.Kind.IsNone() || Serial != Papers.Serial || Time - LastAsked < 0.2)
	{
		return;
	}
	LastAsked = Time;
	const FName Kind = Papers.Kind;
	const FBCLifePlayer Player = *Me;
	// The papers are closed first: whatever happens next may open others.
	OpenDesk(NAME_None, TArray<FBCLifeOption>());
	// Only what was offered, and only while they still stand there.
	if (!Offered || FVector::DistSquared(Player.Position, OpenedAt) > FMath::Square(600.0))
	{
		return;
	}
	if (Kind == LetterKind)
	{
		Life->Legend().SendLetter(Player, Option);
	}
	else
	{
		Life->Word().DeskChoose(Player, Kind, Option);
	}
}

bool UBCLegendPlayerComponent::GetUIChoice(const APlayerController* Player, FBCUIChoice& Out) const
{
	if (!Player || Player != GetLocalController() || Papers.Kind.IsNone())
	{
		return false;
	}
	Out.Id = PapersChoice;
	Out.Question = Papers.Kind == LetterKind ? TEXT("Paper and a pencil") : Papers.Kind == TEXT("hamer") ? TEXT("A small black notebook. What it says is in your journal now.") : Papers.Kind == TEXT("word_pouch") ? TEXT("A bag of police papers. A messenger is carrying it.") : TEXT("The file on you. What it says is in your journal now.");
	const AGameStateBase* Game = GetWorld()->GetGameState();
	const UBCLegendStateComponent* State = Game ? Game->FindComponentByClass<UBCLegendStateComponent>() : nullptr;
	if (State && Papers.Kind == State->GetDesk().Node && Papers.Kind != TEXT("hamer"))
	{
		// They came to read it, so it is on the page and not only in the journal.
		Out.Question = State->GetDeskText(3) + (State->GetDesk().Notes.Num() > 3 ? TEXT("\n\nThe rest is in your journal now.") : TEXT(""));
	}
	for (const FBCLifeOption& Option : Papers.Options)
	{
		Out.Options.Add(Option.bEnabled ? Option.Label : FString::Printf(TEXT("(%s)"), *Option.Label));
	}
	Out.Revision = Papers.Serial;
	return true;
}

bool UBCLegendPlayerComponent::RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount)
{
	if (!Player || Player != GetLocalController() || Id != PapersChoice || (Action != TEXT("choice.pick") && Action != TEXT("choice.leave")))
	{
		return false;
	}
	const bool bPicked = Action == TEXT("choice.pick") && Papers.Options.IsValidIndex(Amount);
	if (!bPicked || Papers.Options[Amount].bEnabled)
	{
		ServerChoose(bPicked ? Papers.Options[Amount].Id : FName(TEXT("back")), Papers.Serial);
	}
	return true;
}

void UBCLegendPlayerComponent::GetUIJournal(const APlayerController* Player, TArray<FBCUIJournalEntry>& Out) const
{
	if (!Player || Player != GetLocalController() || BCTestMap::IsLeftOut(GetWorld(), TEXT("legend")))
	{
		return;
	}
	for (int32 Index = 0; Index < Why.Num(); ++Index)
	{
		FBCUIJournalEntry& Entry = Out.AddDefaulted_GetRef();
		Entry.Id = FName(*FString::Printf(TEXT("word_why_%d"), Index));
		Entry.Kind = EBCUIJournalKind::Paper;
		Entry.State = EBCUIJournalState::Done;
		Entry.Title = TEXT("How they knew");
		Entry.Body = Why[Index];
	}
}

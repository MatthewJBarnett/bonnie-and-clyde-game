#include "BCLifePlayerComponent.h"

#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCLifeData.h"
#include "BCLifeStateComponent.h"
#include "BCLifeSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"

namespace
{
	const FName TalkChoice(TEXT("life_talk"));

	const FBCLifeData* DataFor(const UObject* From)
	{
		const UWorld* World = From->GetWorld();
		const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
		const UBCLifeStateComponent* State = GameState ? GameState->FindComponentByClass<UBCLifeStateComponent>() : nullptr;
		return State ? &State->GetData() : nullptr;
	}

	const TCHAR* Standing(int32 Opinion)
	{
		return Opinion >= 70 ? TEXT("Would go to prison for you.") : Opinion >= 38 ? TEXT("A friend. You can hide at their house.") : Opinion >= 20 ? TEXT("Glad to see you.") : Opinion > -15 ? TEXT("Hasn't decided what to think of you.")
			: Opinion > -45 ? TEXT("Doesn't want you around.") : TEXT("Hates you.");
	}
}

UBCLifePlayerComponent::UBCLifePlayerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UBCLifePlayerComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	Params.Condition = COND_OwnerOnly;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLifePlayerComponent, Talk, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLifePlayerComponent, Acquaintances, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLifePlayerComponent, Secrets, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLifePlayerComponent, HiddenBy, Params);
}

APlayerController* UBCLifePlayerComponent::GetLocalController() const
{
	const AActor* Player = GetOwner();
	APlayerController* Controller = Player ? Cast<APlayerController>(Player->GetOwner()) : nullptr;
	return Controller && Controller->IsLocalController() ? Controller : nullptr;
}

ABCPlayerState* UBCLifePlayerComponent::GetPlayer() const
{
	return Cast<ABCPlayerState>(GetOwner());
}

UBCLifeSubsystem* UBCLifePlayerComponent::GetServer() const
{
	UBCLifeSubsystem* Life = GetWorld() && GetWorld()->GetNetMode() != NM_Client ? GetWorld()->GetSubsystem<UBCLifeSubsystem>() : nullptr;
	return Life && Life->IsReady() ? Life : nullptr;
}

bool UBCLifePlayerComponent::Allow()
{
	const double Time = GetWorld()->GetTimeSeconds();
	if (Time - AllowWindow > 1.0)
	{
		AllowWindow = Time;
		AllowCount = 0;
	}
	return ++AllowCount <= 8;
}

// ---- state, set on the server

void UBCLifePlayerComponent::SetTalk(const FBCLifeTalk& NewTalk)
{
	Talk = NewTalk;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCLifePlayerComponent, Talk, this);
	OnRep_Talk();
	if (AActor* Player = GetOwner())
	{
		// Player states are sent about once a second; an answer should not take that long.
		Player->ForceNetUpdate();
	}
}

void UBCLifePlayerComponent::SetAcquaintances(const TArray<FBCLifeAcquaintance>& NewList)
{
	if (!(NewList == Acquaintances))
	{
		Acquaintances = NewList;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLifePlayerComponent, Acquaintances, this);
		OnRep_Any();
	}
}

void UBCLifePlayerComponent::SetSecrets(const TArray<FBCLifeSecret>& NewList)
{
	if (!(NewList == Secrets))
	{
		Secrets = NewList;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLifePlayerComponent, Secrets, this);
		OnRep_Any();
	}
}

void UBCLifePlayerComponent::SetHiddenBy(FName Resident)
{
	if (HiddenBy != Resident)
	{
		HiddenBy = Resident;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLifePlayerComponent, HiddenBy, this);
		OnRep_Any();
	}
}

void UBCLifePlayerComponent::OnRep_Any()
{
	Changed.Broadcast();
}

void UBCLifePlayerComponent::OnRep_Talk()
{
	Changed.Broadcast();
	UBCUIServiceBase* Screen = UBCUIServiceBase::Get(GetLocalController());
	if (!Screen)
	{
		return;
	}
	const bool bTalking = !Talk.Resident.IsNone();
	if (bTalking && Screen->GetPage() != EBCUIPage::Choice)
	{
		Screen->OpenPage(EBCUIPage::Choice);
		bPageOpen = true;
	}
	else if (!bTalking && bPageOpen)
	{
		bPageOpen = false;
		Screen->ClosePage(EBCUIPage::Choice);
	}
}

// ---- requests of the player at this machine

void UBCLifePlayerComponent::RequestTalk(APawn* Person)
{
	ServerTalk(Person);
}

void UBCLifePlayerComponent::RequestOption(FName Option)
{
	ServerOption(Option, Talk.Serial);
}

void UBCLifePlayerComponent::RequestEndTalk()
{
	ServerEndTalk();
}

void UBCLifePlayerComponent::RequestComeOut()
{
	ServerComeOut();
}

void UBCLifePlayerComponent::ServerTalk_Implementation(APawn* Person)
{
	const ABCPlayerState* Player = GetPlayer();
	UBCLifeSubsystem* Life = GetServer();
	if (Life && Player && Person && Allow())
	{
		if (const FBCLifePlayer* Me = Life->FindPlayer(Player))
		{
			Life->Talk(Person, Me->Pawn);
		}
	}
}

void UBCLifePlayerComponent::ServerOption_Implementation(FName Option, uint8 Serial)
{
	UBCLifeSubsystem* Life = GetServer();
	if (Life && GetPlayer() && Allow())
	{
		Life->Choose(GetPlayer(), Option, Serial);
	}
}

void UBCLifePlayerComponent::ServerEndTalk_Implementation()
{
	UBCLifeSubsystem* Life = GetServer();
	if (Life && GetPlayer() && Allow())
	{
		// Esc, or a step away: nobody is left standing without a word.
		Life->EndTalk(GetPlayer()->CastId, true);
	}
}

void UBCLifePlayerComponent::ServerComeOut_Implementation()
{
	UBCLifeSubsystem* Life = GetServer();
	if (Life && GetPlayer() && Allow())
	{
		Life->ComeOut(GetPlayer()->CastId);
	}
}

// ---- the interface

bool UBCLifePlayerComponent::GetUIChoice(const APlayerController* Player, FBCUIChoice& Out) const
{
	if (!Player || Player != GetLocalController())
	{
		return false;
	}
	const FBCLifeData* People = DataFor(this);
	const FBCResidentData* Other = People ? People->Find(Talk.Resident) : nullptr;
	if (!Talk.Resident.IsNone())
	{
		Out.Id = TalkChoice;
		const IBCLifeInterface* Life = IBCLifeInterface::Get(this);
		Out.Speaker = Other && Life ? Life->GetResidentName(Talk.Resident) : FString();
		Out.Question = Talk.Line;
		for (const FBCLifeOption& Option : Talk.Options)
		{
			Out.Options.Add(Option.bEnabled ? Option.Label : FString::Printf(TEXT("(%s)"), *Option.Label));
		}
		Out.Revision = Talk.Serial;
		return true;
	}
	return false;
}

bool UBCLifePlayerComponent::RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount)
{
	if (!Player || Player != GetLocalController())
	{
		return false;
	}
	if (Action == TEXT("choice.leave") && Id == TalkChoice)
	{
		// Putting the page away ends the conversation, or it would open again by itself.
		if (!Talk.Resident.IsNone())
		{
			RequestEndTalk();
		}
		return true;
	}
	if (Action == TEXT("choice.pick") && Id == TalkChoice)
	{
		if (Talk.Options.IsValidIndex(Amount))
		{
			if (Talk.Options[Amount].bEnabled)
			{
				RequestOption(Talk.Options[Amount].Id);
			}
		}
		else
		{
			RequestEndTalk();
		}
		return true;
	}
	return false;
}

void UBCLifePlayerComponent::GetUIJournal(const APlayerController* Player, TArray<FBCUIJournalEntry>& Out) const
{
	const FBCLifeData* People = Player && Player == GetLocalController() ? DataFor(this) : nullptr;
	if (!People)
	{
		return;
	}
	for (const FBCLifeAcquaintance& Friend : Acquaintances)
	{
		const FBCResidentData* Resident = People->Find(Friend.Resident);
		if (!Resident)
		{
			continue;
		}
		FBCUIJournalEntry& Entry = Out.AddDefaulted_GetRef();
		Entry.Id = FName(*(TEXT("life_") + Friend.Resident.ToString()));
		Entry.Kind = EBCUIJournalKind::Person;
		Entry.State = Friend.bDead ? EBCUIJournalState::Failed : Friend.bFavourOpen ? EBCUIJournalState::Active : Friend.bFavourDone ? EBCUIJournalState::Done : EBCUIJournalState::Open;
		const IBCLifeInterface* Life = IBCLifeInterface::Get(this);
		Entry.Title = Life ? Life->GetResidentName(Friend.Resident) : Resident->Name;
		Entry.LocationId = Resident->Life.Work.bHouse ? NAME_None : Resident->Life.Work.Place;
		FString Text = Friend.bDead ? FString(TEXT("Dead.")) : FString(Standing(Friend.Opinion));
		if (!Friend.Away.IsNone() && !Friend.bDead)
		{
			Text += Friend.Away == TEXT("jail") ? TEXT("\nIn jail.") : Friend.Away == TEXT("left") ? TEXT("\nHas moved away.") : TEXT("\nAway on a visit.");
		}
		if (Friend.bInformer && !Friend.bDead)
		{
			Text += TEXT("\nHas been talking to the police.");
		}
		if (Friend.bFavourOpen && !Friend.bDead)
		{
			Text += TEXT("\nAsked: ") + Resident->Favour.Text;
			if (const FBCResidentData* To = People->Find(Resident->Favour.To))
			{
				Text += FString::Printf(TEXT("\nThe letter goes to %s."), *To->Name);
			}
		}
		Entry.Body = Text;
	}
	for (const FBCLifeSecret& Known : Secrets)
	{
		const FBCResidentSecret* Secret = People->FindSecret(Known.Id);
		const FBCResidentData* Owner = Secret ? People->Find(Secret->Owner) : nullptr;
		if (!Secret)
		{
			continue;
		}
		FBCUIJournalEntry& Entry = Out.AddDefaulted_GetRef();
		Entry.Id = Known.Id;
		Entry.Kind = EBCUIJournalKind::Paper;
		Entry.State = Known.bUsed ? EBCUIJournalState::Done : EBCUIJournalState::Open;
		Entry.Title = Owner ? TEXT("Heard about ") + Owner->Name : FString(TEXT("Something heard"));
		Entry.Body = Secret->Text;
		Entry.LocationId = Secret->Place;
	}
}

void UBCLifePlayerComponent::GetUIMarkers(const APlayerController* Player, TArray<FBCUIMarker>& Out) const
{
	const FBCLifeData* People = Player && Player == GetLocalController() ? DataFor(this) : nullptr;
	const UBCDataSubsystem* Files = UBCDataSubsystem::Get(this);
	if (!People || !Files)
	{
		return;
	}
	// Money that lies waiting, and the doors letters go to. Everything else is for the player to remember.
	for (const FBCLifeSecret& Known : Secrets)
	{
		const FBCResidentSecret* Secret = Known.bUsed ? nullptr : People->FindSecret(Known.Id);
		const FBCLocation* Location = Secret && Secret->Kind == TEXT("stash") ? Files->FindLocation(Secret->Place) : nullptr;
		if (Location)
		{
			FBCUIMarker& Marker = Out.AddDefaulted_GetRef();
			Marker.Id = Known.Id;
			Marker.Kind = TEXT("loot");
			Marker.Position = Location->Position;
			Marker.Radius = 1800.f;
			Marker.Label = TEXT("Hidden money");
		}
	}
	for (const FBCLifeAcquaintance& Friend : Acquaintances)
	{
		const FBCResidentData* Resident = Friend.bFavourOpen && !Friend.bDead ? People->Find(Friend.Resident) : nullptr;
		const FBCResidentData* To = Resident && !Resident->Favour.To.IsNone() ? People->Find(Resident->Favour.To) : nullptr;
		const FBCLocation* Location = To ? Files->FindLocation(To->Life.Work.Place) : nullptr;
		if (Location)
		{
			FBCUIMarker& Marker = Out.AddDefaulted_GetRef();
			Marker.Id = FName(*(TEXT("letter_") + Friend.Resident.ToString()));
			Marker.Kind = TEXT("person");
			Marker.Position = Location->Position;
			Marker.Label = TEXT("Letter for ") + To->Name;
		}
	}
}

#include "BCMindPlayerComponent.h"

#include "BCGameFramework.h"
#include "BCMindSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"

UBCMindPlayerComponent::UBCMindPlayerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UBCMindPlayerComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	Params.Condition = COND_OwnerOnly;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCMindPlayerComponent, Talk, Params);
}

APlayerController* UBCMindPlayerComponent::GetLocalController() const
{
	const AActor* Player = GetOwner();
	APlayerController* Controller = Player ? Cast<APlayerController>(Player->GetOwner()) : nullptr;
	return Controller && Controller->IsLocalController() ? Controller : nullptr;
}

void UBCMindPlayerComponent::SetTalk(const FBCMindTalkView& NewTalk)
{
	Talk = NewTalk;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCMindPlayerComponent, Talk, this);
	OnRep_Talk();
	if (AActor* Player = GetOwner())
	{
		// Player states are sent about once a second; an answer should not take that long.
		Player->ForceNetUpdate();
	}
}

void UBCMindPlayerComponent::OnRep_Talk()
{
	UBCUIServiceBase* Screen = UBCUIServiceBase::Get(GetLocalController());
	if (!Screen)
	{
		return;
	}
	if (Talk.bOpen && Screen->GetPage() != EBCUIPage::Choice)
	{
		Screen->OpenPage(EBCUIPage::Choice);
		bPageOpen = true;
	}
	else if (!Talk.bOpen && bPageOpen)
	{
		bPageOpen = false;
		Screen->ClosePage(EBCUIPage::Choice);
	}
}

void UBCMindPlayerComponent::ServerChoose_Implementation(FName Option, uint8 Serial)
{
	const double Time = GetWorld()->GetTimeSeconds();
	if (Time - Window > 1.0)
	{
		Window = Time;
		Requests = 0;
	}
	ABCPlayerState* Player = Cast<ABCPlayerState>(GetOwner());
	UBCMindSubsystem* Minds = GetWorld()->GetSubsystem<UBCMindSubsystem>();
	if (!Player || !Minds || !Minds->IsReady() || ++Requests > 8)
	{
		return;
	}
	if (Option.IsNone())
	{
		Minds->EndTalk(Player->CastId, true);
	}
	else
	{
		Minds->Choose(Player, Option, Serial);
	}
}

bool UBCMindPlayerComponent::GetUIChoice(const APlayerController* Player, FBCUIChoice& Out) const
{
	if (!Talk.bOpen || !Player || Player != GetLocalController())
	{
		return false;
	}
	Out.Id = TEXT("mind_talk");
	Out.Speaker = Talk.Name;
	Out.Question = Talk.Line;
	for (const FBCLifeOption& Option : Talk.Options)
	{
		Out.Options.Add(Option.bEnabled ? Option.Label : FString::Printf(TEXT("(%s)"), *Option.Label));
	}
	Out.Revision = Talk.Serial;
	return true;
}

bool UBCMindPlayerComponent::RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount)
{
	if (!Player || Player != GetLocalController() || Id != TEXT("mind_talk") || (Action != TEXT("choice.pick") && Action != TEXT("choice.leave")))
	{
		return false;
	}
	if (!Talk.bOpen)
	{
		return true;
	}
	// Putting the page away ends the conversation, or it would open again by itself.
	if (Action == TEXT("choice.leave") || !Talk.Options.IsValidIndex(Amount))
	{
		ServerChoose(NAME_None, Talk.Serial);
	}
	else if (Talk.Options[Amount].bEnabled)
	{
		ServerChoose(Talk.Options[Amount].Id, Talk.Serial);
	}
	return true;
}

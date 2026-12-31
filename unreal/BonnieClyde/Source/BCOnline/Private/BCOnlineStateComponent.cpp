#include "BCOnlineStateComponent.h"

#include "BCOnlineSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"

UBCOnlineStateComponent::UBCOnlineStateComponent()
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = false;
}

UBCOnlineStateComponent* UBCOnlineStateComponent::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	return State ? State->FindComponentByClass<UBCOnlineStateComponent>() : nullptr;
}

void UBCOnlineStateComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBCOnlineStateComponent, Crew);
	DOREPLIFETIME(UBCOnlineStateComponent, Code);
	DOREPLIFETIME(UBCOnlineStateComponent, Access);
}

const FBCCrewMember* UBCOnlineStateComponent::FindMember(int32 PlayerId) const
{
	return Crew.FindByPredicate([PlayerId](const FBCCrewMember& Member) { return Member.PlayerId == PlayerId; });
}

void UBCOnlineStateComponent::SetCrew(const TArray<FBCCrewMember>& NewCrew)
{
	if (GetOwner() && GetOwner()->HasAuthority() && Crew != NewCrew)
	{
		const TArray<FBCCrewMember> Old = Crew;
		Crew = NewCrew;
		Tell(Old);
	}
}

void UBCOnlineStateComponent::SetGame(const FString& NewCode, EBCJoinAccess NewAccess)
{
	if (GetOwner() && GetOwner()->HasAuthority() && (Code != NewCode || Access != NewAccess))
	{
		Code = NewCode;
		Access = NewAccess;
		OnRep_Game();
	}
}

void UBCOnlineStateComponent::OnRep_Game()
{
	if (UBCOnlineSubsystem* Online = UBCOnlineSubsystem::Get(this))
	{
		Online->OnChanged.Broadcast();
	}
}

void UBCOnlineStateComponent::OnRep_Crew(const TArray<FBCCrewMember>& Old)
{
	Tell(Old);
}

void UBCOnlineStateComponent::Tell(const TArray<FBCCrewMember>& Old)
{
	UBCOnlineSubsystem* Online = UBCOnlineSubsystem::Get(this);
	if (!Online)
	{
		return;
	}
	// The first list is who was here already: no news.
	if (bKnown)
	{
		const UWorld* World = GetWorld();
		const APlayerController* Local = World ? World->GetFirstPlayerController() : nullptr;
		const int32 Me = Local && Local->IsLocalController() && Local->PlayerState ? Local->PlayerState->GetPlayerId() : INDEX_NONE;
		for (const FBCCrewMember& Member : Crew)
		{
			const FBCCrewMember* Before = Old.FindByPredicate([&Member](const FBCCrewMember& One) { return One.PlayerId == Member.PlayerId; });
			if (Member.PlayerId == Me)
			{
				continue;
			}
			if (!Before)
			{
				Online->OnNotice.Broadcast(Member.Name + TEXT(" joined."), false);
			}
			else if (Member.bAway && !Before->bAway)
			{
				Online->OnNotice.Broadcast(Member.Name + TEXT(" lost the connection. Their spot is saved for a minute."), true);
			}
			else if (!Member.bAway && Before->bAway)
			{
				Online->OnNotice.Broadcast(Member.Name + TEXT(" is back."), false);
			}
		}
		for (const FBCCrewMember& Before : Old)
		{
			if (Before.PlayerId != Me && !FindMember(Before.PlayerId))
			{
				Online->OnNotice.Broadcast(Before.Name + TEXT(" left."), false);
			}
		}
	}
	bKnown = true;
	Online->OnChanged.Broadcast();
}

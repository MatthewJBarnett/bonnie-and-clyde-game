#include "BCCombatAbilities.h"

#include "AbilitySystemComponent.h"
#include "BCCombatComponent.h"
#include "BCCombatTags.h"
#include "GameFramework/Actor.h"

UBCGameplayAbility::UBCGameplayAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	NetSecurityPolicy = EGameplayAbilityNetSecurityPolicy::ClientOrServer;
	ActivationBlockedTags.AddTag(BCTags::State_Disabled);
}

void UBCGameplayAbility::Finish()
{
	if (IsActive())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
	}
}

UBCCombatComponent* UBCGameplayAbility::FindCombat(const FGameplayAbilityActorInfo* ActorInfo)
{
	const AActor* Avatar = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	return Avatar ? Avatar->FindComponentByClass<UBCCombatComponent>() : nullptr;
}

UBCAbility_Fire::UBCAbility_Fire()
{
	ActivationOwnedTags.AddTag(BCTags::State_Firing);
}

void UBCAbility_Fire::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	UBCCombatComponent* Combat = FindCombat(ActorInfo);
	if (!Combat)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	Combat->PressTrigger(true);
}

void UBCAbility_Fire::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// This can be called again for an ability that has already ended.
	if (IsEndAbilityValid(Handle, ActorInfo))
	{
		if (UBCCombatComponent* Combat = FindCombat(ActorInfo))
		{
			Combat->PressTrigger(false);
		}
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

UBCAbility_Aim::UBCAbility_Aim()
{
	ActivationOwnedTags.AddTag(BCTags::State_Aiming);
}

void UBCAbility_Aim::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	UBCCombatComponent* Combat = FindCombat(ActorInfo);
	if (!Combat)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	Combat->SetInputBit(BCStateBit::Aiming, true);
}

void UBCAbility_Aim::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// This can be called again for an ability that has already ended.
	if (IsEndAbilityValid(Handle, ActorInfo))
	{
		if (UBCCombatComponent* Combat = FindCombat(ActorInfo))
		{
			Combat->SetInputBit(BCStateBit::Aiming, false);
		}
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

UBCAbility_Block::UBCAbility_Block()
{
	ActivationOwnedTags.AddTag(BCTags::State_Blocking);
}

void UBCAbility_Block::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	UBCCombatComponent* Combat = FindCombat(ActorInfo);
	if (!Combat)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	Combat->SetInputBit(BCStateBit::Blocking, true);
}

void UBCAbility_Block::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// This can be called again for an ability that has already ended.
	if (IsEndAbilityValid(Handle, ActorInfo))
	{
		if (UBCCombatComponent* Combat = FindCombat(ActorInfo))
		{
			Combat->SetInputBit(BCStateBit::Blocking, false);
		}
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

UBCAbility_Reload::UBCAbility_Reload()
{
	ActivationOwnedTags.AddTag(BCTags::State_Reloading);
}

void UBCAbility_Reload::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	UBCCombatComponent* Combat = FindCombat(ActorInfo);
	if (!Combat || !Combat->BeginReload())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
	}
}

void UBCAbility_Reload::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// This can be called again for an ability that has already ended.
	if (IsEndAbilityValid(Handle, ActorInfo))
	{
		if (UBCCombatComponent* Combat = FindCombat(ActorInfo))
		{
			if (bWasCancelled)
			{
				Combat->CancelReload();
			}
		}
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

UBCAbility_Throw::UBCAbility_Throw()
{
	ActivationOwnedTags.AddTag(BCTags::State_Attacking);
}

void UBCAbility_Throw::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	UBCCombatComponent* Combat = FindCombat(ActorInfo);
	if (!Combat || !Combat->BeginThrow())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
	}
}

void UBCAbility_Throw::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// This can be called again for an ability that has already ended.
	if (IsEndAbilityValid(Handle, ActorInfo))
	{
		if (UBCCombatComponent* Combat = FindCombat(ActorInfo))
		{
			Combat->EndThrow(bWasCancelled);
		}
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UBCAbility_Melee::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	UBCCombatComponent* Combat = FindCombat(ActorInfo);
	const bool bDone = Combat && Combat->BeginMelee(IsHeavy());
	EndAbility(Handle, ActorInfo, ActivationInfo, true, !bDone);
}

void UBCAbility_Grapple::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	UBCCombatComponent* Combat = FindCombat(ActorInfo);
	const bool bDone = Combat && Combat->PressGrapple();
	EndAbility(Handle, ActorInfo, ActivationInfo, true, !bDone);
}

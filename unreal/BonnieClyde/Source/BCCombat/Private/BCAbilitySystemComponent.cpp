#include "BCAbilitySystemComponent.h"

#include "BCAttributeSet.h"
#include "BCCombatAbilities.h"
#include "GameplayAbilitySpec.h"

UBCAbilitySystemComponent::UBCAbilitySystemComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(true);
	// Everyone needs the tags; only the owner needs the effects themselves.
	SetReplicationMode(EGameplayEffectReplicationMode::Mixed);
}

void UBCAbilitySystemComponent::Prepare(UAbilitySystemComponent* System)
{
	if (!System || !System->IsOwnerActorAuthoritative())
	{
		return;
	}
	if (!System->GetSet<UBCAttributeSet>())
	{
		System->AddSet<UBCAttributeSet>();
	}
	const TSubclassOf<UGameplayAbility> Classes[] = {
		UBCAbility_Fire::StaticClass(), UBCAbility_Aim::StaticClass(), UBCAbility_Reload::StaticClass(), UBCAbility_Melee::StaticClass(),
		UBCAbility_HeavyMelee::StaticClass(), UBCAbility_Block::StaticClass(), UBCAbility_Grapple::StaticClass(), UBCAbility_Throw::StaticClass()
	};
	for (const TSubclassOf<UGameplayAbility>& Class : Classes)
	{
		if (!System->FindAbilitySpecFromClass(Class))
		{
			System->GiveAbility(FGameplayAbilitySpec(Class, 1));
		}
	}
}

bool UBCAbilitySystemComponent::StartAbility(UAbilitySystemComponent* System, TSubclassOf<UGameplayAbility> Ability)
{
	return System && System->TryActivateAbilityByClass(Ability, true);
}

void UBCAbilitySystemComponent::StopAbility(UAbilitySystemComponent* System, TSubclassOf<UGameplayAbility> Ability)
{
	const FGameplayAbilitySpec* Spec = System ? System->FindAbilitySpecFromClass(Ability) : nullptr;
	if (!Spec || !Spec->IsActive())
	{
		return;
	}
	for (UGameplayAbility* Instance : Spec->GetAbilityInstances())
	{
		if (UBCGameplayAbility* Ours = Cast<UBCGameplayAbility>(Instance))
		{
			Ours->Finish();
		}
	}
}

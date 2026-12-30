#pragma once

#include "AbilitySystemComponent.h"
#include "BCAbilitySystemComponent.generated.h"

class UBCAttributeSet;

/**
 * The one ability system of a person. UBCCombatSubsystem adds it on the server to every ACharacter that has none; it replicates like any component.
 * Other modules grant their own abilities to it: UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Actor) finds it on any machine.
 */
UCLASS(ClassGroup = "BC", meta = (BlueprintSpawnableComponent))
class BCCOMBAT_API UBCAbilitySystemComponent : public UAbilitySystemComponent
{
	GENERATED_BODY()

public:
	UBCAbilitySystemComponent(const FObjectInitializer& ObjectInitializer);

	/** Server: the health set and the combat abilities. Safe to call twice. */
	static void Prepare(UAbilitySystemComponent* System);

	/** Finds the ability of this class and tries to start it, predicted on the owner's machine. */
	static bool StartAbility(UAbilitySystemComponent* System, TSubclassOf<UGameplayAbility> Ability);
	/** Asks a running ability of this class to finish. */
	static void StopAbility(UAbilitySystemComponent* System, TSubclassOf<UGameplayAbility> Ability);
};

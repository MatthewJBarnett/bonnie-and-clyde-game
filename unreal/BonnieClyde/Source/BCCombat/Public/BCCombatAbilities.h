#pragma once

#include "Abilities/GameplayAbility.h"
#include "BCCombatAbilities.generated.h"

class UBCCombatComponent;

/** Base for abilities of this game: one instance per person, predicted by the owner, refused while helpless. */
UCLASS(Abstract)
class BCCOMBAT_API UBCGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UBCGameplayAbility();

	/** Ends it normally on this machine and the other one. */
	void Finish();

protected:
	static UBCCombatComponent* FindCombat(const FGameplayAbilityActorInfo* ActorInfo);
};

/** The trigger of a gun is held. The component sends the shots. */
UCLASS()
class BCCOMBAT_API UBCAbility_Fire : public UBCGameplayAbility
{
	GENERATED_BODY()

public:
	UBCAbility_Fire();
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
};

UCLASS()
class BCCOMBAT_API UBCAbility_Aim : public UBCGameplayAbility
{
	GENERATED_BODY()

public:
	UBCAbility_Aim();
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
};

UCLASS()
class BCCOMBAT_API UBCAbility_Block : public UBCGameplayAbility
{
	GENERATED_BODY()

public:
	UBCAbility_Block();
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
};

/** Active until the gun is loaded; cancelled by shooting, changing weapon or being hurt badly. */
UCLASS()
class BCCOMBAT_API UBCAbility_Reload : public UBCGameplayAbility
{
	GENERATED_BODY()

public:
	UBCAbility_Reload();
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
};

/** One blow. The component times it and the server finds out whom it meets. */
UCLASS()
class BCCOMBAT_API UBCAbility_Melee : public UBCGameplayAbility
{
	GENERATED_BODY()

public:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

protected:
	virtual bool IsHeavy() const { return false; }
};

UCLASS()
class BCCOMBAT_API UBCAbility_HeavyMelee : public UBCAbility_Melee
{
	GENERATED_BODY()

protected:
	virtual bool IsHeavy() const override { return true; }
};

/** Grabs, or shoves away whoever is held. */
UCLASS()
class BCCOMBAT_API UBCAbility_Grapple : public UBCGameplayAbility
{
	GENERATED_BODY()

public:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};

/** Held while winding up; letting go throws. */
UCLASS()
class BCCOMBAT_API UBCAbility_Throw : public UBCGameplayAbility
{
	GENERATED_BODY()

public:
	UBCAbility_Throw();
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
};

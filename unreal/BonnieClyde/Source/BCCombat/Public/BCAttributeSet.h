#pragma once

#include "AbilitySystemComponent.h"
#include "AttributeSet.h"
#include "BCAttributeSet.generated.h"

#define BC_ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/** Health of players and computer-controlled people alike. Other modules may add their own sets to the same ability system. */
UCLASS()
class BCCOMBAT_API UBCAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UBCAttributeSet();

	UPROPERTY(ReplicatedUsing = OnRep_Health) FGameplayAttributeData Health;
	BC_ATTRIBUTE_ACCESSORS(UBCAttributeSet, Health)

	UPROPERTY(ReplicatedUsing = OnRep_MaxHealth) FGameplayAttributeData MaxHealth;
	BC_ATTRIBUTE_ACCESSORS(UBCAttributeSet, MaxHealth)

	/** Share of torso damage stopped, 0 to 0.85. Server only. */
	UPROPERTY() FGameplayAttributeData Armor;
	BC_ATTRIBUTE_ACCESSORS(UBCAttributeSet, Armor)

	/** Effects write here on the server; it becomes a loss of Health at once. */
	UPROPERTY() FGameplayAttributeData IncomingDamage;
	BC_ATTRIBUTE_ACCESSORS(UBCAttributeSet, IncomingDamage)

	UPROPERTY() FGameplayAttributeData IncomingHealing;
	BC_ATTRIBUTE_ACCESSORS(UBCAttributeSet, IncomingHealing)

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

protected:
	UFUNCTION() void OnRep_Health(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_MaxHealth(const FGameplayAttributeData& OldValue);
};

#include "BCCombatEffects.h"

#include "BCAttributeSet.h"
#include "BCCombatTags.h"

namespace
{
	FGameplayModifierInfo AddFromCaller(const FGameplayAttribute& Attribute)
	{
		FSetByCallerFloat Amount;
		Amount.DataTag = BCTags::Data_Amount;

		FGameplayModifierInfo Modifier;
		Modifier.Attribute = Attribute;
		// The first operation has always been "add"; its name differs between engine versions.
		Modifier.ModifierOp = static_cast<EGameplayModOp::Type>(0);
		Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(Amount);
		return Modifier;
	}
}

UBCEffect_Damage::UBCEffect_Damage()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	Modifiers.Add(AddFromCaller(UBCAttributeSet::GetIncomingDamageAttribute()));
}

UBCEffect_Heal::UBCEffect_Heal()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	Modifiers.Add(AddFromCaller(UBCAttributeSet::GetIncomingHealingAttribute()));
}

#pragma once

#include "GameplayEffect.h"
#include "BCCombatEffects.generated.h"

/** Instant loss of health; the size comes with the tag BC.Data.Amount. */
UCLASS()
class BCCOMBAT_API UBCEffect_Damage : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UBCEffect_Damage();
};

/** Instant healing; the size comes with the tag BC.Data.Amount. */
UCLASS()
class BCCOMBAT_API UBCEffect_Heal : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UBCEffect_Heal();
};

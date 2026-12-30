#pragma once

#include "GameFramework/Actor.h"
#include "Interfaces/BCCombatInterface.h"

/** What the character module tells combat, from the actor or from one of its components. */
inline IBCCombatPawnInterface* BCPawnSide(AActor* Actor)
{
	if (!Actor)
	{
		return nullptr;
	}
	if (IBCCombatPawnInterface* Direct = Cast<IBCCombatPawnInterface>(Actor))
	{
		return Direct;
	}
	return Cast<IBCCombatPawnInterface>(Actor->FindComponentByInterface(UBCCombatPawnInterface::StaticClass()));
}

#pragma once

#include "CoreMinimal.h"

class ABCNPCCharacter;

/** What people say when something happens. */
namespace BCBarks
{
	/** Empty when this kind of person has nothing to say about it. Words replace {o}, {n} and so on. */
	FString Pick(const ABCNPCCharacter* Person, FName Event, const TMap<FString, FString>& Words = TMap<FString, FString>());
	/** angry, scared, honked or breakdown. */
	FString Driver(FName Event);
	/** Small talk between two people, three turns long. */
	FString Chat(int32 Conversation, int32 Turn);
}

#pragma once

#include "BCTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCEventSubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FBCEventDelegate, const FBCEvent&);

/** Local event bus. Raise world-changing events on the server only; clients learn results through replicated state. */
UCLASS()
class BCCORE_API UBCEventSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Listens to a tag and all its children. */
	FDelegateHandle Listen(FGameplayTag Tag, FBCEventDelegate::FDelegate&& Delegate);
	void StopListening(FGameplayTag Tag, FDelegateHandle Handle);

	UFUNCTION(BlueprintCallable, Category = "BC")
	void Broadcast(const FBCEvent& Event);

private:
	TMap<FGameplayTag, FBCEventDelegate> Listeners;
};

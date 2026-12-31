#pragma once

#include "BCTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "BCEventSubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FBCEventDelegate, const FBCEvent&);

/**
 * Local event bus. Raise world-changing events on the server only; clients learn results through replicated state.
 * A tag whose comment says "Every machine" is raised separately on each machine from replicated state.
 */
UCLASS()
class BCCORE_API UBCEventSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Null in worlds without subsystems and during shutdown. */
	static UBCEventSubsystem* Get(const UObject* WorldContext);

	/** Listens to a tag and all its children. */
	FDelegateHandle Listen(FGameplayTag Tag, FBCEventDelegate::FDelegate&& Delegate);
	void StopListening(FGameplayTag Tag, FDelegateHandle Handle);
	/** Somebody listens to exactly this tag, not only to one above it. */
	bool HasListener(FGameplayTag Tag) const;

	UFUNCTION(BlueprintCallable, Category = "BC")
	void Broadcast(const FBCEvent& Event);

	/** Short form for C++. */
	void Broadcast(FGameplayTag Id, AActor* Instigator, AActor* Target = nullptr, const FVector& Position = FVector::ZeroVector, FName Name = NAME_None, float Amount = 0.f);

protected:
	virtual void Deinitialize() override;

private:
	TMap<FGameplayTag, FBCEventDelegate> Listeners;
};

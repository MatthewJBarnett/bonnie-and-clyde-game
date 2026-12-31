#include "BCEventSubsystem.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"

UBCEventSubsystem* UBCEventSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UBCEventSubsystem>() : nullptr;
}

void UBCEventSubsystem::Deinitialize()
{
	Listeners.Reset();
	Super::Deinitialize();
}

FDelegateHandle UBCEventSubsystem::Listen(FGameplayTag Tag, FBCEventDelegate::FDelegate&& Delegate)
{
	return Listeners.FindOrAdd(Tag).Add(MoveTemp(Delegate));
}

void UBCEventSubsystem::StopListening(FGameplayTag Tag, FDelegateHandle Handle)
{
	if (FBCEventDelegate* Found = Listeners.Find(Tag))
	{
		Found->Remove(Handle);
	}
}

bool UBCEventSubsystem::HasListener(FGameplayTag Tag) const
{
	const FBCEventDelegate* Found = Tag.IsValid() ? Listeners.Find(Tag) : nullptr;
	return Found && Found->IsBound();
}

void UBCEventSubsystem::Broadcast(const FBCEvent& Event)
{
	for (FGameplayTag Tag = Event.Id; Tag.IsValid(); Tag = Tag.RequestDirectParent())
	{
		// Copied because a listener may add or remove listeners, which can move the map's memory.
		if (const FBCEventDelegate* Found = Listeners.Find(Tag))
		{
			const FBCEventDelegate Copy = *Found;
			Copy.Broadcast(Event);
		}
	}
}

void UBCEventSubsystem::Broadcast(FGameplayTag Id, AActor* Instigator, AActor* Target, const FVector& Position, FName Name, float Amount)
{
	FBCEvent Event;
	Event.Id = Id;
	Event.Instigator = Instigator;
	Event.Target = Target;
	Event.Position = Position;
	Event.Name = Name;
	Event.Amount = Amount;
	Broadcast(Event);
}

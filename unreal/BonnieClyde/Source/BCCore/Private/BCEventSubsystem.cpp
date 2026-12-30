#include "BCEventSubsystem.h"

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

void UBCEventSubsystem::Broadcast(const FBCEvent& Event)
{
	for (FGameplayTag Tag = Event.Id; Tag.IsValid(); Tag = Tag.RequestDirectParent())
	{
		// Copied because a listener may add or remove listeners.
		if (const FBCEventDelegate* Found = Listeners.Find(Tag))
		{
			const FBCEventDelegate Copy = *Found;
			Copy.Broadcast(Event);
		}
	}
}

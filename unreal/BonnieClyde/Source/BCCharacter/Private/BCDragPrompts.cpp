#include "BCDragPrompts.h"

#include "BCCharacter.h"
#include "Engine/World.h"

namespace
{
	const FName DragAction(TEXT("drag_collar"));
}

void UBCDragPrompts::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UBCInteractionServiceBase* Things = InWorld.IsGameWorld() ? UBCInteractionServiceBase::Get(this) : nullptr)
	{
		Things->RegisterProvider(this);
	}
}

void UBCDragPrompts::AddOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const
{
	const ABCCharacter* Person = Cast<ABCCharacter>(Target.Actor.Get());
	const ABCCharacter* Friend = Cast<ABCCharacter>(By);
	if (!Person || !Friend || Person == Friend || !Person->IsDowned() || !Person->IsPlayerSide() || !Friend->IsPlayerSide())
	{
		return;
	}
	const bool bLetGo = Friend->GetDragging() == Person;
	if (!bLetGo && (Friend->GetDragging() || Person->GetHelpless().Dragger))
	{
		return;
	}
	FBCInteractOption& Option = Out.AddDefaulted_GetRef();
	Option.Action = DragAction;
	Option.Label = bLetGo ? NSLOCTEXT("BCCharacter", "DragStop", "Let go of the collar") : NSLOCTEXT("BCCharacter", "DragStart", "Drag by the collar");
	Option.Order = bLetGo ? -20 : 4;
	Option.Range = 200.f;
}

bool UBCDragPrompts::RunAction(const FBCInteractTarget& Target, APawn* By, FName Action, int32 Payload, FText& OutMessage, bool& bOutWorked)
{
	if (Action != DragAction)
	{
		return false;
	}
	ABCCharacter* Person = Cast<ABCCharacter>(Target.Actor.Get());
	if (Person)
	{
		Person->SetDraggedBy(By, Person->GetHelpless().Dragger != By);
	}
	bOutWorked = Person != nullptr;
	return true;
}

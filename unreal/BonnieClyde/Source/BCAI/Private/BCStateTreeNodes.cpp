#include "BCStateTreeNodes.h"

#include "GameFramework/Actor.h"
#include "StateTreeExecutionContext.h"

static UBCBrainComponent* FindBrain(const FStateTreeExecutionContext& Context)
{
	const UObject* Owner = Context.GetOwner();
	const AActor* Actor = Cast<AActor>(Owner);
	if (!Actor)
	{
		const UActorComponent* Component = Cast<UActorComponent>(Owner);
		Actor = Component ? Component->GetOwner() : nullptr;
	}
	return Actor ? Actor->FindComponentByClass<UBCBrainComponent>() : nullptr;
}

bool FBCFactCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	const UBCBrainComponent* Brain = FindBrain(Context);
	return Brain && Brain->HasFact(Data.Fact) != Data.bInvert;
}

FBCBehaviorTask::FBCBehaviorTask()
{
	// The brain ticks itself, at a rate that suits the behaviour.
	bShouldCallTick = false;
	// Choosing the same state again must not restart what the person is doing.
	bShouldStateChangeOnReselect = false;
}

EStateTreeRunStatus FBCBehaviorTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	UBCBrainComponent* Brain = FindBrain(Context);
	if (!Brain)
	{
		return EStateTreeRunStatus::Failed;
	}
	Brain->BeginBehavior(Context.GetInstanceData(*this).Behavior);
	return EStateTreeRunStatus::Running;
}

#pragma once

#include "BCBrainComponent.h"
#include "StateTreeConditionBase.h"
#include "StateTreeTaskBase.h"
#include "BCStateTreeNodes.generated.h"

USTRUCT()
struct FBCFactConditionData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Parameter") EBCFact Fact = EBCFact::Always;
	UPROPERTY(EditAnywhere, Category = "Parameter") bool bInvert = false;
};

/** True while the person's brain holds this fact. */
USTRUCT(meta = (DisplayName = "BC Fact"))
struct BCAI_API FBCFactCondition : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FBCFactConditionData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

USTRUCT()
struct FBCBehaviorTaskData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Parameter") EBCAIBehavior Behavior = EBCAIBehavior::Idle;
};

/** Runs one of the brain's behaviours for as long as the state is active. */
USTRUCT(meta = (DisplayName = "BC Behaviour"))
struct BCAI_API FBCBehaviorTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	FBCBehaviorTask();

	using FInstanceDataType = FBCBehaviorTaskData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

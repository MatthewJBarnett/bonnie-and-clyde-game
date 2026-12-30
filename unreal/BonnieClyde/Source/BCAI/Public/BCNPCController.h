#pragma once

#include "AIController.h"
#include "BCNPCController.generated.h"

class UBCBrainComponent;
class UStateTreeComponent;

/** Server only. Holds the brain and the State Tree that chooses between its behaviours. */
UCLASS()
class BCAI_API ABCNPCController : public AAIController
{
	GENERATED_BODY()

public:
	ABCNPCController(const FObjectInitializer& ObjectInitializer);

	UBCBrainComponent* GetBrain() const { return Brain; }
	/** Runs the tree of this role. False when there is none; the brain then uses the same table in code. */
	bool StartTree(const FString& TreeName);
	void SendRethink();

	virtual void OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result) override;

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "AI") TObjectPtr<UBCBrainComponent> Brain;
	UPROPERTY(Transient) TObjectPtr<UStateTreeComponent> Tree;
};

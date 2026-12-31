#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Interfaces/BCCharacterInterface.h"
#include "BCPartnerController.generated.h"

class ABCCharacter;
struct FBCEvent;

/** Plays the partner of a solo player and anybody whose player has dropped out: follows, takes cover, fights back, revives, gets into the car. Server only. */
UCLASS()
class BCCHARACTER_API ABCPartnerController : public AAIController, public IBCPartnerBrain
{
	GENERATED_BODY()

public:
	ABCPartnerController();

	virtual void SetLeader(APawn* NewLeader) override;
	virtual void GiveOrder(EBCPartnerOrder NewOrder, const FVector& Place) override;
	virtual EBCPartnerOrder GetOrder() const override { return Order; }

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Think();
	void OnFight(const FBCEvent& Event);
	/** Walks there by navigation where there is some, else straight, going over what is in the way. */
	void GoTo(const FVector& Place, float StopAt);
	void Halt();
	void SetPace(float Distance);
	bool HandleCar(ABCCharacter& Me);
	bool HandleFriendDown(ABCCharacter& Me);
	bool HandleEnemy(ABCCharacter& Me);
	ABCCharacter* GetLeaderCharacter() const;

	TWeakObjectPtr<APawn> Leader;
	TWeakObjectPtr<AActor> Enemy;
	TWeakObjectPtr<ABCCharacter> Patient;
	FDelegateHandle FightHandle;
	EBCPartnerOrder Order = EBCPartnerOrder::Follow;
	FVector OrderPlace = FVector::ZeroVector;
	FVector Destination = FVector::ZeroVector;
	FVector LastSpot = FVector::ZeroVector;
	bool bSteering = false;
	bool bAttacking = false;
	float StopDistance = 120.f;
	float ThinkTimer = 0.f;
	float EnemyTime = 0.f;
	float StuckTime = 0.f;
	/** Both have stood still for so long, and how long until the next look round. */
	float StandTime = 0.f;
	float TurnAfter = 1.2f;
	float HopTimer = 0.f;
	TArray<FVector> Path;
	int32 PathIndex = 1;
	float PathTimer = 0.f;
	float LostTime = 0.f;
};

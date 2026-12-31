#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Interfaces/BCCharacterInterface.h"
#include "BCPartnerController.generated.h"

class ABCCharacter;
class IBCVehicleInterface;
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
	/** Two steps aside: from the line of a gun that is aimed, from the way of the leader, and when both stand so close that they look like one body. */
	bool MakeRoom(const ABCCharacter& Me, const ABCCharacter& Boss);
	/** Beside the leader and a little behind, on the side away from the camera. On the other side, or straight behind, when a wall is there. */
	FVector PlaceBeside(const ABCCharacter& Me, const ABCCharacter& Boss) const;
	/** The seat beside the driver first, then those inside whose door is nearest. Never the wheel. */
	int32 ChooseSeat(const ABCCharacter& Me, const IBCVehicleInterface& Car) const;
	bool IsFree(const FVector& From, const FVector& To) const;
	/** Straight there, without looking for a path. */
	void StepTo(const FVector& Place);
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
	/** Seconds without getting nearer: a railing, a stair, a corner. */
	float TrappedTime = 0.f;
	/** Until then the steps aside are finished first. World seconds. */
	double RoomUntil = 0.0;
	/** On the way to a door of the car nobody jumps onto it. */
	bool bNoHops = false;
};

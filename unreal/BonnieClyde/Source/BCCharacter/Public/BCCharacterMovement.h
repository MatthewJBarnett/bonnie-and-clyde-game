#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/CharacterMovementReplication.h"
#include "BCCharacterMovement.generated.h"

struct FMovementBaseInterfaceData;

class ABCCharacter;

/** Values of CustomMovementMode. */
UENUM(BlueprintType)
enum class EBCMoveMode : uint8
{
	None,
	Cover,
	/** Vaulting, stepping or climbing onto something, or sliding over a car. */
	Traverse,
	Ladder,
	Swim
};

UENUM(BlueprintType)
enum class EBCTraverse : uint8
{
	None,
	Vault,
	Step,
	Climb,
	/** Over a bonnet or a counter without slowing. */
	Slide
};

/**
 * Everything the movement prediction needs beyond position, velocity and mode.
 * The client starts every saved move from it, and a correction from the server carries it in full.
 */
struct FBCMoveState
{
	/** 0 to 100 each. */
	float Stamina = 100.f;
	float Breath = 100.f;
	float RegenDelay = 0.f;
	/** Seconds of slow legs left after a hard landing. */
	float LandLag = 0.f;
	float LandLagStart = 0.f;
	bool bExhausted = false;
	bool bSprinting = false;

	/** Cover and ladders: from the wall towards the person. */
	FVector Normal = FVector::ZeroVector;
	/** Where in the cover the person was before leaning out. */
	FVector CoverOrigin = FVector::ZeroVector;
	bool bLowCover = false;
	bool bOpenLeft = false;
	bool bOpenRight = false;
	/** -1 left, 1 right, as seen facing the wall. */
	int8 CoverSide = 1;
	/** 0 behind the wall, 1 leaning out. */
	float Pop = 0.f;
	/** Seconds the stick has pointed away from the wall. */
	float PullTime = 0.f;

	EBCTraverse Traverse = EBCTraverse::None;
	FVector From = FVector::ZeroVector;
	FVector To = FVector::ZeroVector;
	float PeakZ = 0.f;
	float Elapsed = 0.f;
	float Duration = 1.f;
	float ExitSpeed = 0.f;

	void Serialize(FArchive& Ar);
};

/** Adds the client's stamina to each move, so that the server notices when the two drift apart. */
struct FBCNetworkMoveData : public FCharacterNetworkMoveData
{
	typedef FCharacterNetworkMoveData Super;

	uint8 Stamina = 100;

	virtual void ClientFillNetworkMoveData(const FSavedMove_Character& ClientMove, ENetworkMoveType MoveType) override;
	virtual bool Serialize(UCharacterMovementComponent& CharacterMovement, FArchive& Ar, UPackageMap* PackageMap, ENetworkMoveType MoveType) override;
};

struct FBCNetworkMoveDataContainer : public FCharacterNetworkMoveDataContainer
{
	FBCNetworkMoveDataContainer();

	FBCNetworkMoveData Moves[3];
};

struct FBCMoveResponseDataContainer : public FCharacterMoveResponseDataContainer
{
	typedef FCharacterMoveResponseDataContainer Super;

	FBCMoveState State;

	virtual void ServerFillResponseData(const UCharacterMovementComponent& CharacterMovement, const FClientAdjustment& PendingAdjustment) override;
	virtual bool Serialize(UCharacterMovementComponent& CharacterMovement, FArchive& Ar, UPackageMap* PackageMap) override;
};

class FSavedMove_BC : public FSavedMove_Character
{
public:
	typedef FSavedMove_Character Super;

	bool bWantsSprint = false;
	bool bWantsAim = false;
	bool bWantsCover = false;
	bool bWantsTraverse = false;
	FBCMoveState StartState;

	virtual void Clear() override;
	virtual void SetMoveFor(ACharacter* C, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData) override;
	virtual void SetInitialPosition(ACharacter* C) override;
	virtual void PrepMoveFor(ACharacter* C) override;
	virtual uint8 GetCompressedFlags() const override;
	virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* InCharacter, float MaxDelta) const override;
	virtual void CombineWith(const FSavedMove_Character* OldMove, ACharacter* InCharacter, APlayerController* PC, const FVector& OldStartLocation) override;
};

class FNetworkPredictionData_Client_BC : public FNetworkPredictionData_Client_Character
{
public:
	typedef FNetworkPredictionData_Client_Character Super;

	explicit FNetworkPredictionData_Client_BC(const UCharacterMovementComponent& ClientMovement) : Super(ClientMovement) {}

	virtual FSavedMovePtr AllocateNewMove() override;
};

/** Walking with weight, sprinting on stamina, cover, going over things, ladders and swimming. Fully predicted; the server runs the same code. */
UCLASS()
class BCCHARACTER_API UBCCharacterMovement : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UBCCharacterMovement();

	// What the person wants. Set on the machine that controls them; travels in the compressed flags of every move.
	bool bWantsSprint = false;
	bool bWantsAim = false;
	bool bWantsCover = false;
	/** One move only: go over what is ahead, or let go of a ladder. */
	bool bWantsTraverse = false;

	FBCMoveState State;

	UPROPERTY(EditDefaultsOnly, Category = "BC") float AimSpeed = 195.f;
	UPROPERTY(EditDefaultsOnly, Category = "BC") float CoverSpeed = 170.f;
	UPROPERTY(EditDefaultsOnly, Category = "BC") float SwimSpeed = 155.f;
	UPROPERTY(EditDefaultsOnly, Category = "BC") float SwimFastSpeed = 270.f;
	UPROPERTY(EditDefaultsOnly, Category = "BC") float LadderSpeed = 150.f;
	UPROPERTY(EditDefaultsOnly, Category = "BC") float CrawlSpeed = 45.f;
	/** Highest ledge that can be climbed, from the feet. */
	UPROPERTY(EditDefaultsOnly, Category = "BC") float ClimbHeight = 262.f;
	/** Highest thing that is vaulted in one movement. */
	UPROPERTY(EditDefaultsOnly, Category = "BC") float VaultHeight = 130.f;
	UPROPERTY(EditDefaultsOnly, Category = "BC") float CoverReach = 170.f;
	UPROPERTY(EditDefaultsOnly, Category = "BC") float BreathSeconds = 25.f;

	EBCMoveMode GetBCMode() const { return MovementMode == MOVE_Custom ? static_cast<EBCMoveMode>(CustomMovementMode) : EBCMoveMode::None; }
	bool IsBCMode(EBCMoveMode Mode) const { return GetBCMode() == Mode; }

	/** True when there is something ahead to go over. Changes nothing. */
	bool CanTraverse() const;
	bool CanTakeCover() const;
	/** Surface height and current at a place; false on dry land. */
	bool GetWaterAt(const FVector& Location, float& OutSurfaceZ, FVector& OutCurrent) const;

	/** Server: back to full breath and stamina. */
	void ResetState();
	/** Round to a place while they stand. Any step ends it. */
	void TurnTo(const FVector& At, float Seconds);

	// UCharacterMovementComponent
	virtual float GetMaxSpeed() const override;
	virtual float GetMaxAcceleration() const override;
	virtual float GetMaxBrakingDeceleration() const override;
	virtual bool CanAttemptJump() const override;
	virtual bool CanCrouchInCurrentState() const override;
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;
	virtual void UpdateCharacterStateBeforeMovement(float DeltaSeconds) override;
	virtual void UpdateCharacterStateAfterMovement(float DeltaSeconds) override;
	virtual void PhysicsRotation(float DeltaTime) override;
	virtual void PhysicsVolumeChanged(APhysicsVolume* NewVolume) override;
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;
	virtual void ClientHandleMoveResponse(const FCharacterMoveResponseDataContainer& MoveResponse) override;

protected:
	virtual void PhysCustom(float DeltaTime, int32 Iterations) override;
	virtual void ProcessLanded(const FHitResult& Hit, float RemainingTime, int32 Iterations) override;
	virtual void SimulateMovement(float DeltaTime) override;
	virtual bool ClientUpdatePositionAfterServerUpdate() override;
	virtual bool ServerCheckClientError(float ClientTimeStamp, float DeltaTime, const FVector& Accel, const FVector& ClientWorldLocation, const FVector& RelativeClientLocation, FMovementBaseInterfaceData* ClientMovementBase, FName ClientBaseBoneName, uint8 ClientMovementMode) override;

private:
	struct FTraversePlan
	{
		EBCTraverse Kind = EBCTraverse::None;
		bool bLadder = false;
		FVector To = FVector::ZeroVector;
		FVector Normal = FVector::ZeroVector;
		/** Where a thin fence stands; zero for everything else. */
		FVector Over = FVector::ZeroVector;
		float PeakZ = 0.f;
		float Duration = 0.f;
		float ExitSpeed = 0.f;
		float Cost = 0.f;
	};

	ABCCharacter* GetPerson() const;
	FVector GetFeet() const;
	/** First thing on the line that a person cannot walk through and that is not a person. */
	bool TraceSolid(const FVector& Start, const FVector& End, FHitResult& OutHit, ECollisionChannel Channel = ECC_Pawn) const;
	bool FitsAt(const FVector& Centre) const;
	bool FindTraverse(FTraversePlan& Out) const;
	/** Over posts, rails and wires, which are too thin for FindTraverse. */
	bool FindThinVault(const FVector& Forward, float Reach, FTraversePlan& Out) const;
	bool FindCover(FVector& OutNormal, FVector& OutPosition) const;
	void StartTraverse(const FTraversePlan& Plan);
	FVector TraversePoint(float Alpha) const;
	void SpendStamina(float Amount);
	/** In the small game nobody tires: one runs as long as the key is down. The same answer on every machine, it hangs on the map alone. */
	bool IsTireless() const;
	mutable int8 TirelessHere = -1;

	void PhysCover(float DeltaTime);
	void PhysTraverse(float DeltaTime);
	void PhysLadder(float DeltaTime);
	void PhysSwim(float DeltaTime);

	FBCNetworkMoveDataContainer MoveData;
	FBCMoveResponseDataContainer MoveResponse;

	FVector TurnAt = FVector::ZeroVector;
	double TurnUntil = 0.0;
};

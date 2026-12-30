#pragma once

#include "BCGameFramework.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "BCSandboxCharacter.generated.h"

class UBlendSpace;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class USpringArmComponent;
struct FInputActionValue;

/** Walking and running that the player's own computer and the host work out the same way: the wish to run travels with every move. */
UCLASS()
class BCSANDBOX_API UBCSandboxMovement : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	bool bWantsToRun = false;
	/** How often the host has moved this computer's own player back since the start. Stays near zero when both agree. */
	int32 Corrections = 0;

	virtual float GetMaxSpeed() const override;
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;
	virtual void OnClientCorrectionReceived(FNetworkPredictionData_Client_Character& ClientData, float TimeStamp, FVector NewLocation, FVector NewVelocity,
		FMovementBaseInterfaceData* NewMovementBaseInterfaceData, FName NewBaseBoneName, bool bHasBase, bool bBaseRelativePosition, uint8 ServerMovementMode,
		FVector ServerGravityDirection) override;
};

/**
 * A stand-in person for the test map: walks, runs, jumps and looks around. Borrows a body and animations from the engine's own content.
 * Replaced by BCCharacter.
 */
UCLASS()
class BCSANDBOX_API ABCSandboxCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	explicit ABCSandboxCharacter(const FObjectInitializer& ObjectInitializer);

	/** Centimetres per second: a brisk walk and a run. */
	static constexpr float WalkSpeed = 170.f;
	static constexpr float RunSpeed = 480.f;

	UCameraComponent* GetCamera() const { return Camera; }
	UBCSandboxMovement* GetSandboxMovement() const { return CastChecked<UBCSandboxMovement>(GetCharacterMovement()); }

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void LookStick(const FInputActionValue& Value);
	void SetRunning(bool bRunning);
	void CreateInput();

	UPROPERTY(VisibleAnywhere) TObjectPtr<USpringArmComponent> CameraArm;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
	/** Standing at 0, walking at 125. */
	UPROPERTY() TObjectPtr<UBlendSpace> StandToWalk;

	// Made in code so that the sandbox needs no input assets.
	UPROPERTY(Transient) TObjectPtr<UInputMappingContext> Mapping;
	UPROPERTY(Transient) TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> LookAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> LookStickAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> RunAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> JumpAction;
};

/** The normal game rules with the stand-in as everyone's body. Only the test map uses it. */
UCLASS()
class BCSANDBOX_API ABCSandboxGameMode : public ABCGameMode
{
	GENERATED_BODY()

public:
	ABCSandboxGameMode();
};

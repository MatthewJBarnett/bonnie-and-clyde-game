#pragma once

#include "BCGameFramework.h"
#include "GameFramework/Character.h"
#include "BCSandboxCharacter.generated.h"

class UBlendSpace;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class USpringArmComponent;
struct FInputActionValue;

/**
 * A stand-in person for the test map: walks, runs, jumps and looks around. Borrows a body and animations from the engine's own content.
 * Replaced by BCCharacter. Sprinting is not predicted over the network yet, so this is for one player.
 */
UCLASS()
class BCSANDBOX_API ABCSandboxCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ABCSandboxCharacter();

	/** Centimetres per second: a brisk walk and a run. */
	static constexpr float WalkSpeed = 170.f;
	static constexpr float RunSpeed = 480.f;

	UCameraComponent* GetCamera() const { return Camera; }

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

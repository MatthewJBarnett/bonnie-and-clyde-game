#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "BCPlayerController.generated.h"

class ABCCharacter;
class ABCPlayerCameraManager;
struct FInputActionValue;

/** One human: input, camera, and the character they are, which stays theirs while they possess a car. */
UCLASS(Config = Game)
class BCCHARACTER_API ABCPlayerController : public APlayerController, public IBCPlayerInterface
{
	GENERATED_BODY()

public:
	ABCPlayerController();

	ABCCharacter* GetHomeCharacter() const { return HomeCharacter; }
	/** Server. */
	void SetHomeCharacter(ABCCharacter* NewHome);
	ABCPlayerCameraManager* GetBCCamera() const;
	bool IsInputBlocked() const { return InputBlocks.Num() > 0; }

	// IBCPlayerInterface
	virtual APawn* GetPlayerCharacter() const override;
	virtual void SetInputBlocked(FName Source, bool bBlocked) override;
	virtual void AddCameraRecoil(float Pitch, float Yaw) override;
	virtual void AddCameraShake(float Strength) override;
	virtual void SetCameraOverride(AActor* ViewActor, float BlendSeconds) override;
	virtual bool IsFirstPerson() const override;
	virtual void RequestCast(FName CastId) override;
	virtual void RequestSwitchCharacter() override;

	/** The character on this machine has ground under it after a jump across the map. */
	UFUNCTION(Server, Reliable) void ServerGroundReady(FVector_NetQuantize At);

	// APlayerController
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual void PawnLeavingGame() override;
	virtual void OnRep_Pawn() override;

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;

	UFUNCTION(Server, Reliable) void ServerSwitchCharacter();
	UFUNCTION(Server, Reliable) void ServerRequestCast(FName CastId);
	UFUNCTION(Server, Reliable) void ServerOrderPartner(EBCPartnerOrder Order, FVector_NetQuantize Place);
	UFUNCTION(Server, Reliable) void ServerGiveUp();
	UFUNCTION(Server, Unreliable) void ServerSeatView(uint8 Yaw, uint8 Pitch);

	/** Degrees for each unit of mouse movement. */
	UPROPERTY(Config) float MouseSensitivity = 2.f;
	/** Degrees a second at full stick. */
	UPROPERTY(Config) float StickSensitivity = 165.f;
	UPROPERTY(Config) bool bInvertPitch = false;

private:
	void OnMove(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	void OnWalkStart() { bWalking = true; }
	void OnWalkStop() { bWalking = false; }
	void OnSprintStart() { bSprintHeld = true; }
	void OnSprintStop() { bSprintHeld = false; }
	void OnCrouch();
	void OnJump();
	void OnCover();
	void OnAimStart() { bAimHeld = true; }
	void OnAimStop() { bAimHeld = false; }
	void OnFireStart() { bFireHeld = true; }
	void OnFireStop() { bFireHeld = false; }
	void OnReload();
	void OnMeleeStart();
	void OnMeleeStop();
	void OnThrow();
	void OnHolsterStart();
	void OnHolsterStop();
	void OnNextWeapon();
	void OnPreviousWeapon();
	void OnWeapon1() { PickWeapon(0); }
	void OnWeapon2() { PickWeapon(1); }
	void OnWeapon3() { PickWeapon(2); }
	void OnWeapon4() { PickWeapon(3); }
	void OnHandsUp();
	void OnShoulderSwap();
	void OnCameraMode();
	void OnLookBackStart();
	void OnLookBackStop();
	void OnInteractStart();
	void OnInteractStop();
	void OnOrderPartner();

	void PickWeapon(int32 Index);
	IBCCombatantInterface* GetCombatant() const;
	void UpdateIntent();
	void UpdateContexts();
	void UpdateSeatView(float DeltaTime);
	void UpdateFade();
	void BindCombat();
	void OnHurt(FVector From, float Amount);
	void OnCombatAction(EBCCombatAction Action, FName Weapon, float Seconds, int32 Variant);

	/** Only the owner needs it: everybody else reads the player state's pawn or the party. */
	UPROPERTY(Replicated) TObjectPtr<ABCCharacter> HomeCharacter;

	TSet<FName> InputBlocks;
	TWeakObjectPtr<ABCCharacter> BoundCombat;
	bool bWalking = false;
	bool bSprintHeld = false;
	bool bAimHeld = false;
	bool bFireHeld = false;
	bool bFireSent = false;
	bool bAimSent = false;
	bool bBlockSent = false;
	bool bContextsReady = false;
	bool bVehicleContext = false;
	bool bFaded = false;
	float MeleeHeld = -1.f;
	float HolsterHeld = -1.f;
	float GiveUpHeld = -1.f;
	float SeatViewTimer = 0.f;
	float SeatViewAge = 0.f;
	/** Server: requests of this player that may still run now. Refills with time. */
	bool SpendRequest();
	float RequestBudget = 6.f;
	double RequestTime = 0.0;
	uint8 SentViewYaw = 0;
	uint8 SentViewPitch = 0;
	EBCPartnerOrder NextOrder = EBCPartnerOrder::Wait;
};

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "BCPlayerController.generated.h"

class ABCCharacter;
class ABCPlayerCameraManager;
class FBCHeldKeys;
struct FInputActionValue;

/** What a player asks for while bleeding. */
UENUM()
enum class EBCHelplessAct : uint8
{
	Press,
	LetGo,
	Call,
	Point,
	Toss
};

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
	virtual bool IsInputBlocked() const override { return InputBlocks.Num() > 0; }

	// IBCPlayerInterface
	virtual APawn* GetPlayerCharacter() const override;
	virtual void SetInputBlocked(FName Source, bool bBlocked) override;
	virtual void AddCameraRecoil(float Pitch, float Yaw) override;
	virtual void AddCameraShake(float Strength) override;
	virtual void SetCameraOverride(AActor* ViewActor, float BlendSeconds) override;
	virtual bool IsFirstPerson() const override;
	virtual void RequestCast(FName CastId) override;
	virtual void RequestSwitchCharacter() override;
	virtual void ChangeForStory(FName CastId, bool bPartner) override;
	/** A plain sentence on this player's screen. */
	UFUNCTION(Client, Reliable) void ClientTell(const FString& Text);

	/** The character on this machine has ground under it after a jump across the map. */
	UFUNCTION(Server, Reliable) void ServerGroundReady(FVector_NetQuantize At);

	// APlayerController
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PlayerTick(float DeltaTime) override;
	// The older form of the engine stays visible beside it.
	using Super::InputKey;
	virtual bool InputKey(const FInputKeyEventArgs& Params) override;
	virtual void PawnLeavingGame() override;
	virtual void OnRep_Pawn() override;

protected:
	virtual void BeginPlay() override;
	/** Server, for a guest: bc.Net.GuestRange. */
	void ApplyGuestRange();
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;

	UFUNCTION(Server, Reliable) void ServerSwitchCharacter();
	UFUNCTION(Server, Reliable) void ServerRequestCast(FName CastId);
	UFUNCTION(Server, Reliable) void ServerOrderPartner(EBCPartnerOrder Order, FVector_NetQuantize Place);
	UFUNCTION(Server, Reliable) void ServerGiveUp();
	UFUNCTION(Server, Reliable) void ServerLetGo();
	UFUNCTION(Server, Reliable) void ServerHelpless(EBCHelplessAct Act, FVector_NetQuantizeNormal Direction);
	UFUNCTION(Server, Reliable) void ServerSpecial();
	UFUNCTION(Server, Unreliable) void ServerSeatView(uint8 Yaw, uint8 Pitch);

	/** Degrees for each step of the mouse: at 800 steps an inch 19 cm of table are one full turn. */
	UPROPERTY(Config) float MouseSensitivity = 0.06f;
	/** Degrees a second at full stick. */
	UPROPERTY(Config) float StickSensitivity = 185.f;
	UPROPERTY(Config) bool bInvertPitch = false;

private:
	void OnMove(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	/** Seconds of full stick, 0 to 1; the last look came from a stick; there was one in this frame. */
	float StickHeld = 0.f;
	bool bStickLooks = false;
	bool bLookedThisFrame = false;
	void OnWalkStart() { bWalking = true; }
	void OnWalkStop() { bWalking = false; }
	void OnSprintStart()
	{
		bSprintHeld = !bSprintToggles || !bSprintHeld;
		// Aiming that stays on after one press ends when somebody runs for it.
		bAimHeld = bAimHeld && !bAimToggles && !bClickAims;
	}
	void OnSprintStop() { bSprintHeld = bSprintToggles && bSprintHeld; }
	void OnCrouch();
	void OnCrouchStop();
	void OnJump();
	void OnJumpStop();
	void OnCover();
	void OnAimStart();
	void OnAimStop();
	/** The special ability of this member of the cast. */
	void OnSpecial() { ServerSpecial(); }
	void OnSwitchCharacter();
	/** The settings page belongs to the interface module; its values are read twice a second. */
	void ReadSettings(float DeltaTime);
	void OnFireStart();
	/** Somebody of the job is talking: Space and a click go on to the next line (UBCMissionPlayerComponent), and nothing else. */
	bool IsListening() const;
	void OnFireStop() { bFireHeld = false; }
	/** Trackpad: a shot raises the gun by itself, because one finger cannot hold a second button. A moment after the last shot it comes down again. */
	void AimByShooting();
	void WatchClickAim(float DeltaTime);
	/** Space while the left hand aims: see UBCInputSubsystem::SetOneHand. */
	bool ShootWithSpace();
	bool IsScrolling(FName Action) const;
	void OnHandbrakeStart();
	void OnHandbrakeStop();
	void OnReload();
	void OnMeleeStart();
	void OnMeleeStop();
	void OnThrow();
	/** A key that can do nothing now says why. */
	void TellKey(const TCHAR* Text);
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

	/** Who keeps the keys from the body, and the seconds since they last said so. */
	TMap<FName, float> InputBlocks;
	/**
	 * Keys that went down while a page was closing or the game stood still, with the time. What a page uses itself, like the click that closes it, never arrives here.
	 * When the page has gone they count at once if they are still down, or if they were pressed less than a third of a second ago.
	 */
	TMap<FKey, double> EarlyKeys;
	/** Those of them that count as down now, until they are let go. */
	TArray<FKey> LateKeys;
	/** Pictures since nothing blocks the keys any more. */
	int32 OpenPictures = 0;
	double OpenSince = 0.0;
	double FireHeard = 0.0;
	void HearEarlyKeys();
	/** What the hands hold down, whoever hears it: pages, or the game. */
	TSharedPtr<FBCHeldKeys> HeldKeys;
	void PressAgain();
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	/** The one guard for all: whoever cannot move or look for ten seconds without a scene, a page, a game or handcuffs as the reason is let go, and the log says by whom they were held. */
	void WatchStuck(float DeltaTime);
	/** The keys for walking, driving and shooting are asked for once; if they are lost, or came before the player did, they are turned on again. */
	void WatchContexts(float DeltaTime);
	/** Its lines of the page READY, see BCReady.h. */
	void AnswerReady();
	float ContextWait = 0.f;
	float KeysGone = 0.f;
	float StuckFor = 0.f;
	TWeakObjectPtr<ABCCharacter> BoundCombat;
	bool bWalking = false;
	/** The push of the last moment in which it steered, and when it was last seen. */
	FVector2D PushBefore = FVector2D::ZeroVector;
	double PushBeforeAt = -1.0;
	bool bSprintHeld = false;
	bool bAimHeld = false;
	/** Raised by a shot and not by the key for aiming; seconds until it comes down. */
	bool bClickAims = false;
	/** Seconds that the key for aiming has been down, or -1. A tap turns aiming on or off, held it aims until it is let go. */
	float AimDown = -1.f;
	/** This press turned it off: held longer, it was meant to aim after all. */
	bool bAimTurnedOff = false;
	/** They play with the trackpad's keys, but there is a mouse in the hand: its speed, its wheel and no help for the aim. */
	bool bMouseNow = false;
	float ClickAimLeft = 0.f;
	bool bFireHeld = false;
	/** Pressed since the last look, even if it has been let go already: in a slow frame both happen before anybody asks. */
	bool bFireTapped = false;
	bool bFireSent = false;
	bool bAimSent = false;
	double AimAskedAt = 0.0;
	bool bBlockSent = false;
	bool bContextsReady = false;
	bool bSprintToggles = false;
	bool bAimToggles = false;
	/** A trackpad or the arrow keys, from the settings page. */
	bool bOneHand = false;
	bool bSpaceShoots = false;
	/** Somebody who plays on a trackpad has picked up a gamepad: its trigger is held as always. */
	bool bPadAims = false;
	bool bCrouchToggles = true;
	/** Shares of the ordinary speed, from the settings page. */
	float MouseShare = 1.f;
	float StickShare = 1.f;
	float AimShare = 1.f;
	float ShakeShare = 1.f;
	bool bInvertSetting = false;
	float SettingsTimer = 0.f;
	bool bVehicleContext = false;
	bool bFaded = false;
	/** Seconds in handcuffs, for the black before one stands in front of the jail. */
	float CuffedFor = 0.f;
	float MeleeHeld = -1.f;
	float HolsterHeld = -1.f;
	float GiveUpHeld = -1.f;
	float SeatViewTimer = 0.f;
	float SeatViewAge = 0.f;
	/** Server: requests of this player that may still run now. Refills with time. */
	bool SpendRequest();
	/** True when the key was used for somebody who lies bleeding. */
	bool AskHelpless(EBCHelplessAct Act);
	bool bPressing = false;
	float RequestBudget = 6.f;
	double RequestTime = 0.0;
	uint8 SentViewYaw = 0;
	uint8 SentViewPitch = 0;
	EBCPartnerOrder NextOrder = EBCPartnerOrder::Wait;
};

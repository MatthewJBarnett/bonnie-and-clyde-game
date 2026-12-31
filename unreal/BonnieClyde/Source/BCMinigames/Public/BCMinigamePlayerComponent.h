#pragma once

#include "BCMinigameTypes.h"
#include "Components/ActorComponent.h"
#include "Interfaces/BCUIInterface.h"
#include "BCMinigamePlayerComponent.generated.h"

class ABCMinigameSession;
class APlayerController;
class FBCMinigamePainter;
class SWidget;

/**
 * A player's hands in the games: on the player controller, so only that player and the server have it. Reads keys, mouse and gamepad, sends
 * requests, receives what nobody else may see and shows the overlay.
 */
UCLASS()
class BCMINIGAMES_API UBCMinigamePlayerComponent : public UActorComponent, public IBCUIProvider
{
	GENERATED_BODY()

public:
	UBCMinigamePlayerComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** On the server and on the player's own machine; null elsewhere. */
	static UBCMinigamePlayerComponent* Find(const APlayerState* Player);
	/** The person this player is, also while driving. On other people's machines a driver's person is not known and the car is returned. */
	static APawn* GetPerson(const APlayerState* Player);
	static APlayerState* GetPlayerOf(const APawn* Pawn);

	ABCMinigameSession* GetSession() const { return Session; }
	APlayerController* GetController() const;
	APlayerState* GetPlayer() const;

	// ---- For the games, on the player's own machine
	void Act(uint8 Verb, int32 A = 0, int32 B = 0, float Value = 0.f);
	/** At most twenty a second go out; the newest wins. */
	void SendStick(int32 X, int32 Y, uint8 Buttons, float Clock = 0.f);
	const FBCMinigameSecret* GetSecret(uint8 Kind) const;
	void Rumble(float Strength, float Seconds) const;
	/** What the hand holds until the next session: the games keep their local state here. */
	float Local[8] = { 0.f };
	int32 Picked = 0;
	int32 Mask = 0;
	uint8 SeenSerial = 0;

	void Paint(FBCMinigamePainter& Painter) const;

	// ---- Requests
	UFUNCTION(Server, Reliable) void ServerJoin(ABCMinigameSession* Which);
	UFUNCTION(Server, Reliable) void ServerHelp(ABCMinigameSession* Which);
	UFUNCTION(Server, Reliable) void ServerSpot(FName SpotId);
	UFUNCTION(Server, Reliable) void ServerStart(EBCMinigame Game, AActor* Target);
	UFUNCTION(Server, Reliable) void ServerLeave();

	// ---- Server
	void SetSession(ABCMinigameSession* NewSession, const ABCMinigameSession* From);
	void SetSecret(uint8 Kind, const TArray<uint8>& Data);

	// ---- IBCUIProvider
	virtual void GetUIPrompts(const APlayerController* Player, TArray<FBCUIPrompt>& Out) const override;
	virtual bool GetUIObjective(const APlayerController* Player, FBCUIObjective& Out) const override;
	virtual void GetUIMarkers(const APlayerController* Player, TArray<FBCUIMarker>& Out) const override;
	/** Esc leaves the game; where there is money on the table, or a race goes on, only the second time. */
	virtual bool RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount) override;

protected:
	UFUNCTION(Server, Reliable) void ServerAct(ABCMinigameSession* Which, const FBCMinigameAct& What);
	UFUNCTION(Server, Unreliable) void ServerStick(ABCMinigameSession* Which, const FBCMinigameStick& What);

private:
	void ReadInput(FBCMinigameInput& Out, float DeltaTime);
	void FindOffer();
	/** Takes the controls when a game starts and gives them back when it is over. */
	void UpdateControls();
	void ShowOverlay(bool bShow);
	bool AllowStart();

	UPROPERTY(Replicated) TObjectPtr<ABCMinigameSession> Session;
	UPROPERTY(Replicated) TArray<FBCMinigameSecret> Secrets;

	/** What the Interact key would do here. */
	TWeakObjectPtr<ABCMinigameSession> OfferedSession;
	/** Not to sit down there, but to help. */
	bool bOfferHelp = false;
	/** The game they stand beside and look at. */
	TWeakObjectPtr<ABCMinigameSession> Watched;
	FName OfferedSpot;
	FString OfferText;
	FString OfferDetail;
	float OfferIn = 0.f;

	/** The session the local state belongs to. */
	TWeakObjectPtr<ABCMinigameSession> Current;
	EBCMinigameHold Held = EBCMinigameHold::Free;
	bool bHeldControls = false;
	bool bViewSet = false;
	bool bGamepad = false;
	FVector2D LastStick = FVector2D::ZeroVector;
	float CancelFor = 0.f;
	/** Real time until which a second Esc leaves. */
	double LeaveUntil = 0.0;
	/** Seconds that the game has been on the screen without this player in it, or after its end. */
	float Orphan = 0.f;
	/** Taken off the screen, whatever the server says. */
	TWeakObjectPtr<ABCMinigameSession> LetGo;
	double NextStick = 0.0;
	double NextStart = 0.0;
	FBCMinigameStick LastSent;
	int32 IdleSends = 0;
	TSharedPtr<SWidget> Overlay;
};

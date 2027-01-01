#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "BCInteractorComponent.generated.h"

class APlayerController;
class UBCInteractionSubsystem;

/**
 * On every player controller, added by the server. The local half finds what the player looks at and runs the prompt; the server half checks
 * each request against the same rules and keeps its own time for holds, so a changed client cannot use things from afar or faster.
 */
UCLASS()
class BCINTERACTION_API UBCInteractorComponent : public UActorComponent, public IBCPromptInterface, public IBCUIProvider
{
	GENERATED_BODY()

public:
	UBCInteractorComponent();

	// ---- IBCPromptInterface
	virtual const FBCPromptView& GetPrompt() const override { return View; }
	virtual FBCNoticeEvent& OnNotice() override { return Notice; }
	virtual void FindThings(double Radius, TArray<FBCThingView>& Out) const override;
	virtual void ChooseOption(int32 Index) override;
	virtual void GetCarried(TArray<AActor*>& Out) const override;
	virtual void RequestDrop(bool bThrow) override;

	// ---- IBCUIProvider
	virtual void GetUIPrompts(const APlayerController* Player, TArray<FBCUIPrompt>& Out) const override;
	virtual bool GetUIChoice(const APlayerController* Player, FBCUIChoice& Out) const override;
	virtual bool RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount) override;

	UFUNCTION(Client, Reliable) void ClientNotice(const FText& Text, bool bBad);

	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	/** A tap, or the start of a hold. Serial counts up; an old or repeated one is ignored. */
	UFUNCTION(Server, Reliable) void ServerUse(FBCInteractTarget Target, FName Action, int32 Payload, uint32 Serial);
	/** The key was let go before the end. */
	UFUNCTION(Server, Reliable) void ServerRelease(uint32 Serial);
	UFUNCTION(Server, Reliable) void ServerDrop(bool bThrow, FVector_NetQuantizeNormal Direction);
	UFUNCTION(Server, Reliable) void ServerStandUp();
	/** The request with this number is over. */
	UFUNCTION(Client, Reliable) void ClientDone(uint32 Serial, bool bWorked, const FText& Message);

private:
	// Local
	void BindInput();
	void OnPress();
	virtual bool PressLate(bool bStillDown) override;
	virtual void ReleaseLate() override { OnRelease(); }
	void OnRelease();
	/** Passes a line on to whoever shows it. */
	void Tell(const FText& Text, bool bBad);
	void Scan();
	void SetListOpen(bool bOpen);
	void Begin(int32 Index);
	/** A flag on the nearest car that nobody sits in. On the machine of the player. */
	void ShowOtherCar();
	/** The option a tap or a hold means now, or -1. */
	int32 FindOption(bool bHold) const;
	/** Too much for one key: the rest is on a list. */
	bool HasList() const;

	// Server
	void ServerTick(float DeltaTime);
	bool FindValid(const FBCInteractTarget& Target, FName Action, int32 Payload, float Slack, FBCInteractOption& Out, FText& OutRefusal) const;
	void Finish(bool bWorked, const FText& Message);
	void StartClip(const FBCInteractTarget& Target, const FBCInteractOption& Option) const;
	/** What the hands take hold of there. False for things that are not used with the hands. */
	bool FindHandPoint(const FBCInteractTarget& Target, FVector& Out) const;
	void StopClip(FName Clip) const;

	APlayerController* GetController() const;
	APawn* GetPerson() const;
	UBCInteractionSubsystem* GetService() const;
	bool IsOnChair() const;

	FBCPromptView View;
	FBCNoticeEvent Notice;
	bool bBound = false;
	float ScanIn = 0.f;
	bool bKeyDown = false;
	float KeyTime = 0.f;
	/** The key has already done something and must be let go first. */
	bool bKeySpent = false;
	/** It went down while a page or a scene had the keys, and has done nothing. */
	bool bKeyUnheard = false;
	/** Real seconds: when it last did something. */
	double HeardAt = -10.0;
	/** Runs on without the key: chosen from the list. */
	bool bLatched = false;
	uint32 NextSerial = 0;
	/** Waiting for the server to say how it went. 0 when not. */
	/** The clip this machine started before the server answered. */
	FName ShownClip;
	uint32 Pending = 0;
	float PendingTime = 0.f;
	/** Seconds the list of choices has been open. */
	float ListTime = 0.f;
	int32 Revision = 0;
	/** The cord is let go after a moment. */
	TWeakObjectPtr<AActor> WhistleTrain;
	float WhistleTime = 0.f;
	float Regulator = 0.f;

	// Server
	uint32 LastSerial = 0;
	FBCInteractTarget HoldTarget;
	/** Who began it. */
	TWeakObjectPtr<APawn> HoldPerson;
	FBCInteractOption HoldOption;
	/** 0 when nothing is held. */
	uint32 HoldSerial = 0;
	float HoldTime = 0.f;
	/** One press, but the hand needs a moment to get there: letting go of the key does not end it. */
	bool bHoldByItself = false;
	float HoldCheck = 0.f;
	double RateWindow = 0.0;
	int32 RateCount = 0;
};

#pragma once

#include "Components/ActorComponent.h"
#include "Interfaces/BCLifeInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "BCMindPlayerComponent.generated.h"

class ABCPlayerState;
class APlayerController;
class UBCMindSubsystem;

/** The conversation a player has with somebody who is no named resident. */
USTRUCT()
struct FBCMindTalkView
{
	GENERATED_BODY()

	/** False when nobody is talking. */
	UPROPERTY() bool bOpen = false;
	UPROPERTY() FString Name;
	UPROPERTY() FString Line;
	UPROPERTY() TArray<FBCLifeOption> Options;
	/** Changes with every line; sent back with the answer. */
	UPROPERTY() uint8 Serial = 0;
};

/** On each player state, made by the server, sent to that player only. */
UCLASS()
class BCAI_API UBCMindPlayerComponent : public UActorComponent, public IBCUIProvider
{
	GENERATED_BODY()

public:
	UBCMindPlayerComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server. */
	void SetTalk(const FBCMindTalkView& NewTalk);

	// ---- IBCUIProvider
	virtual bool GetUIChoice(const APlayerController* Player, FBCUIChoice& Out) const override;
	virtual bool RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount) override;

protected:
	UFUNCTION() void OnRep_Talk();
	/** Option none ends it. */
	UFUNCTION(Server, Reliable) void ServerChoose(FName Option, uint8 Serial);

private:
	APlayerController* GetLocalController() const;

	UPROPERTY(ReplicatedUsing = OnRep_Talk) FBCMindTalkView Talk;
	/** The page was opened from here. Local. */
	bool bPageOpen = false;
	double Window = 0.0;
	int32 Requests = 0;
};

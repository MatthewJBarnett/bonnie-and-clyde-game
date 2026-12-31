#pragma once

#include "Components/ActorComponent.h"
#include "BCMissionPlayerComponent.generated.h"

class APlayerController;
class APlayerState;
class UBCMissionsComponent;
struct FInputActionInstance;

/** On every player controller: carries what a player asks for to the server, which checks all of it again. The server adds it. */
UCLASS()
class BCMISSIONS_API UBCMissionPlayerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBCMissionPlayerComponent();

	static UBCMissionPlayerComponent* Get(const APlayerController* Player);

	UFUNCTION(Server, Reliable) void ServerVote(int32 RunSerial, int32 BallotSerial, uint8 Option);
	UFUNCTION(Server, Reliable) void ServerSkip(int32 RunSerial, int32 ForSerial);
	/** Out of the camera of a scene, or back into it. */
	UFUNCTION(Server, Reliable) void ServerStepOut(int32 RunSerial, bool bOut);
	UFUNCTION(Server, Reliable) void ServerAccept(FName MissionId);
	/** "Not now" to somebody with work. */
	UFUNCTION(Server, Reliable) void ServerRefuse(FName MissionId);
	UFUNCTION(Server, Reliable) void ServerChapter(bool bNow);
	UFUNCTION(Server, Reliable) void ServerWait(int32 CallSerial, bool bAgree);
	UFUNCTION(Server, Reliable) void ServerJoin(int32 RunSerial);
	/** Out of the mission, back to free roam. Alone this gives the mission up. */
	UFUNCTION(Server, Reliable) void ServerLeave(int32 RunSerial);
	UFUNCTION(Server, Reliable) void ServerCollect(int32 Index);
	/** Opens the briefing of a person this player talked to. */
	UFUNCTION(Client, Reliable) void ClientOffer(FName MissionId);
	/** The small game begins without a scene: where and when, over the street. */
	UFUNCTION(Client, Reliable) void ClientTownTitle();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	APlayerState* GetPlayer() const;
	UBCMissionsComponent* GetMissions() const;
	/** False for somebody who floods the server. */
	bool Allow();
	void BindKeys();
	/** The skip key. */
	void OnSkip();
	void OnClick();
	void OnSkipHeld(const FInputActionInstance& Key);
	float SkipHeld = 0.f;

	double Window = 0.0;
	int32 Calls = 0;
	bool bBound = false;
};

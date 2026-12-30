#pragma once

#include "BCLifeTypes.h"
#include "Components/ActorComponent.h"
#include "Interfaces/BCUIInterface.h"
#include "BCLifePlayerComponent.generated.h"

class UBCLifeSubsystem;

/** One player's dealings with the residents, on their player state. Only that player receives it. */
UCLASS()
class BCLIFE_API UBCLifePlayerComponent : public UActorComponent, public IBCLifePlayerInterface, public IBCUIProvider
{
	GENERATED_BODY()

public:
	UBCLifePlayerComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// ---- Server
	void SetTalk(const FBCLifeTalk& NewTalk);
	void SetAcquaintances(const TArray<FBCLifeAcquaintance>& NewList);
	void SetSecrets(const TArray<FBCLifeSecret>& NewList);
	void SetHiddenBy(FName Resident);

	// ---- IBCLifePlayerInterface
	virtual FBCLifeChanged& OnLifeChanged() override { return Changed; }
	virtual const FBCLifeTalk& GetTalk() const override { return Talk; }
	virtual const TArray<FBCLifeAcquaintance>& GetAcquaintances() const override { return Acquaintances; }
	virtual const TArray<FBCLifeSecret>& GetSecrets() const override { return Secrets; }
	virtual FName GetHiddenBy() const override { return HiddenBy; }
	virtual void RequestTalk(APawn* Person) override;
	virtual void RequestOption(FName Option) override;
	virtual void RequestEndTalk() override;
	virtual void RequestComeOut() override;

	// ---- IBCUIProvider
	virtual bool GetUIChoice(const APlayerController* Player, FBCUIChoice& Out) const override;
	virtual void GetUIPrompts(const APlayerController* Player, TArray<FBCUIPrompt>& Out) const override;
	virtual void GetUIJournal(const APlayerController* Player, TArray<FBCUIJournalEntry>& Out) const override;
	virtual void GetUIMarkers(const APlayerController* Player, TArray<FBCUIMarker>& Out) const override;
	virtual bool RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount) override;

protected:
	UFUNCTION() void OnRep_Talk();
	UFUNCTION() void OnRep_Any();

	UFUNCTION(Server, Reliable) void ServerTalk(APawn* Person);
	UFUNCTION(Server, Reliable) void ServerOption(FName Option, uint8 Serial);
	UFUNCTION(Server, Reliable) void ServerEndTalk();
	UFUNCTION(Server, Reliable) void ServerComeOut();

private:
	UBCLifeSubsystem* GetServer() const;
	class ABCPlayerState* GetPlayer() const;
	/** Null on every machine but the player's own. */
	APlayerController* GetLocalController() const;
	/** At most eight requests a second from one person. */
	bool Allow();

	UPROPERTY(ReplicatedUsing = OnRep_Talk) FBCLifeTalk Talk;
	UPROPERTY(ReplicatedUsing = OnRep_Any) TArray<FBCLifeAcquaintance> Acquaintances;
	UPROPERTY(ReplicatedUsing = OnRep_Any) TArray<FBCLifeSecret> Secrets;
	UPROPERTY(ReplicatedUsing = OnRep_Any) FName HiddenBy;
	/** Whether the page with the answers was opened from here. Local. */
	bool bPageOpen = false;

	FBCLifeChanged Changed;
	double AllowWindow = 0.0;
	int32 AllowCount = 0;
};

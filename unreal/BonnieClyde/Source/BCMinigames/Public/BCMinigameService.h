#pragma once

#include "BCMinigameTypes.h"
#include "Components/ActorComponent.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCOnlineInterface.h"
#include "BCMinigameService.generated.h"

class ABCMinigameSession;
struct FBCMark;

/** On the game state: starts games, knows the places where they are played, and gives every player the component they play with. */
UCLASS()
class BCMINIGAMES_API UBCMinigameServiceComponent : public UActorComponent, public IBCMinigameService, public IBCInteractionProviderInterface, public IBCSaveable
{
	GENERATED_BODY()

public:
	UBCMinigameServiceComponent();

	static UBCMinigameServiceComponent* Find(const UObject* WorldContext);

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// ---- IBCMinigameService
	virtual AActor* StartMinigame(const FBCMinigameRequest& Request, FBCMinigameDone Done) override;
	virtual void CancelMinigame(AActor* Session) override;
	virtual bool ReadOptions(const FString& Game, const TSharedPtr<FJsonObject>& Options, FBCMinigameRequest& InOut) const override;
	virtual FBCMinigameFinished& OnMinigameFinished() override { return Finished; }
	virtual AActor* FindSessionOf(const APlayerState* Player) const override;
	virtual void RegisterSpot(const FBCMinigameSpot& Spot) override;
	virtual void UnregisterSpot(FName Id) override;
	virtual void RequestMinigame(APlayerController* Player, EBCMinigame Game, AActor* Target) override;
	virtual void RequestLeave(APlayerController* Player) override;

	// ---- IBCInteractionProviderInterface: card tables inside buildings
	virtual void AddOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const override;
	virtual bool RunAction(const FBCInteractTarget& Target, APawn* By, FName Action, int32 Payload, FText& OutMessage, bool& bOutWorked) override;

	// ---- IBCSaveable: what a player has on a table, so that a lost line or a change of host does not swallow it
	virtual FName GetSaveName() const override { return TEXT("minigames"); }
	virtual FString WritePlayerSave(const ABCPlayerState* Player) const override;
	virtual void ReadPlayerSave(ABCPlayerState* Player, const FString& Text, int32 Version) override;

	/** Any machine. The open spot this position is at, or null. */
	const FBCMinigameSpot* FindSpot(const FVector& Position) const;

	// ---- Server
	void StartSpot(APlayerState* Player, FName SpotId);
	void StartAlone(APlayerState* Player, EBCMinigame Game, AActor* Target);
	/** Somebody the computer plays lost this many stakes. */
	void NoteLoss(FName Opponent, float Stakes);
	bool IsBroke(FName Opponent) const;
	/** The money of this ticket is back in a pocket: an older record must not pay it again. */
	void NoteSettled(const FString& Ticket);

private:
	static UClass* GetSessionClass(EBCMinigame Game);
	void LoadSpots();
	/** The table in a building this mark belongs to, or null. */
	const FBCMark* FindTable(const FBCInteractTarget& Target, int64& OutStake) const;
	ABCMinigameSession* FindTableSession(EBCMinigame Game, const FVector& Middle) const;
	void WatchCars();
	int32 GetDay() const;

	struct FLoss
	{
		int32 Day = 0;
		float Stakes = 0.f;
	};

	FBCMinigameFinished Finished;
	TMap<FName, FBCMinigameSpot> Spots;
	TMap<FName, FLoss> Losses;
	TSet<FString> Settled;
	/** Drivers who were offered the wires of this car already. */
	TMap<TWeakObjectPtr<APawn>, TWeakObjectPtr<AActor>> Wired;
};

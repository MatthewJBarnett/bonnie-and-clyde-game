#pragma once

#include "BCMinigameSession.h"
#include "Engine/NetSerialization.h"
#include "BCRaceGame.generated.h"

USTRUCT()
struct FBCRacer
{
	GENERATED_BODY()

	/** Gates passed since the start. */
	UPROPERTY() int32 Passed = 0;
	/** Seconds from the start, 0 while running. */
	UPROPERTY() float Time = 0.f;
	/** 1 is first. */
	UPROPERTY() uint8 Place = 1;
	/** Blind drive: how far off the road, 0 to 100. */
	UPROPERTY() uint8 Off = 0;
};

USTRUCT()
struct FBCRaceState
{
	GENERATED_BODY()

	UPROPERTY() TArray<FVector_NetQuantize> Gates;
	UPROPERTY() uint8 Laps = 1;
	UPROPERTY() double StartAt = 0.0;
	UPROPERTY() bool bOnFoot = false;
	/** Hold the road without seeing it. */
	UPROPERTY() bool bBlind = false;
	UPROPERTY() TArray<FBCRacer> Racers;
};

/** Races on wheels or on foot through gates in the open world, among its ordinary traffic. Up to six players and three rivals. */
UCLASS(NotPlaceable)
class ABCRaceGame : public ABCMinigameSession
{
	GENERATED_BODY()

public:
	ABCRaceGame();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FString GetJoinPrompt() const override { return TEXT("Join the race"); }
	virtual int32 GetMaxPlayers() const override { return 6; }
	virtual int32 GetMaxSeats() const override { return 9; }
	virtual int64 GetBuyIn() const override { return FMath::Max<int64>(0, Request.Stake); }
	/** Leaving a running race loses the stake (OnLeft). */
	virtual int64 GetKeep(int32 Seat) const override { return bGone ? 0 : Super::GetKeep(Seat); }
	virtual EBCMinigameHold GetHold() const override { return EBCMinigameHold::Free; }
	virtual void Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const override;
	virtual void GetMarks(const APlayerState* Player, TArray<TPair<FVector, FString>>& Out) const override;

protected:
	virtual bool Setup() override;
	virtual void ServerTick(float DeltaSeconds) override;
	virtual void OnJoined(int32 Seat) override;
	virtual void OnLeft(int32 Seat) override;
	virtual void OnDeadline() override;
	virtual void OnEnded() override;
	virtual void CosmeticTick(float DeltaSeconds) override;
	virtual void MarkState() override;

private:
	int32 GetGoal() const { return State.Gates.Num() * State.Laps; }
	bool MakeRoute(const FVector& From);
	void AddRivals(const FVector& From);
	/** The person, or the car the person sits in. */
	AActor* GetRunner(int32 Seat) const;
	void Track(int32 Seat);
	void WatchRoad(int32 Seat, float DeltaSeconds);
	void Rank();
	void Conclude();

	UPROPERTY(Replicated) FBCRaceState State;
	UPROPERTY(Transient) TArray<TObjectPtr<APawn>> RivalCars;
	/** The men at their wheels. */
	UPROPERTY(Transient) TArray<TObjectPtr<APawn>> RivalDrivers;

	// Server
	TArray<FVector> Last;
	TArray<float> OffFor;
	TArray<FVector> Road;
	bool bGone = false;
	double WaitUntil = 0.0;
	double LastCheck = 0.0;

	// Each machine
	int32 HeardCount = 0;
	int32 HeardPassed = 0;
};

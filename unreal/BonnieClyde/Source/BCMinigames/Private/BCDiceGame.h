#pragma once

#include "BCMinigameSession.h"
#include "BCDiceGame.generated.h"

UENUM()
enum class EBCDiceStage : uint8
{
	/** The others put up their money. */
	Bets,
	/** The shooter has the dice. */
	Shoot,
	Rolling,
	Settled
};

USTRUCT()
struct FBCDiceState
{
	GENERATED_BODY()

	UPROPERTY() EBCDiceStage Stage = EBCDiceStage::Bets;
	UPROPERTY() uint8 Shooter = 0;
	/** 0 before there is one. */
	UPROPERTY() uint8 Point = 0;
	UPROPERTY() uint8 First = 3;
	UPROPERTY() uint8 Second = 4;
	/** 0 to 100 and a seed: every machine throws the dice along the same path. */
	UPROPERTY() uint8 Power = 50;
	UPROPERTY() uint8 Throws = 0;
	UPROPERTY() int32 Round = 1;
	UPROPERTY() double StageStart = 0.0;
	UPROPERTY() double StageEnds = 0.0;
	UPROPERTY() int64 Unit = 0;
	/** Per seat: how many units against the shooter; 255 has not decided. */
	UPROPERTY() TArray<uint8> Bets;
};

/** Street craps. The shooter plays against everybody else, who cover one or two units each. The dice are the server's; the throw is the shooter's. */
UCLASS(NotPlaceable)
class ABCDiceGame : public ABCMinigameSession
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FString GetJoinPrompt() const override { return TEXT("Join the dice"); }
	virtual int32 GetMaxPlayers() const override { return 6; }
	virtual int64 GetBuyIn() const override { return FMath::Max<int64>(0, Request.Stake) * 5; }
	virtual int64 GetKeep(int32 Seat) const override;
	virtual FString GetHelp(bool bGamepad) const override;
	virtual void LocalTick(UBCMinigamePlayerComponent& Me, const FBCMinigameInput& Input, float DeltaSeconds) override;
	virtual void Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const override;

protected:
	virtual bool Setup() override;
	virtual void ServerTick(float DeltaSeconds) override;
	virtual void HandleAct(int32 Seat, const FBCMinigameAct& Act) override;
	virtual void OnJoined(int32 Seat) override;
	virtual void OnLeft(int32 Seat) override;
	virtual void OnDeadline() override { EndGame(); }
	virtual void CosmeticTick(float DeltaSeconds) override;
	virtual void MarkState() override;

private:
	bool CanPlay(int32 Seat) const { return Shared.Seats.IsValidIndex(Seat) && !Shared.Seats[Seat].bEmpty && Shared.Seats[Seat].Stack > 0; }
	int32 NextShooter(int32 From) const;
	int32 CountPlaying(bool bPlayers) const;
	void StartBets(int32 Shooter);
	void Hand(EBCDiceStage Stage, double Seconds);
	void Throw(int32 Power);
	void Land();
	void Settle(bool bShooterWins);
	void EndGame();

	UPROPERTY(Replicated) FBCDiceState State;

	// Server
	double ThinkUntil = 0.0;

	// Each machine
	uint8 HeardThrows = 0;
	int32 Bounces = 0;
};

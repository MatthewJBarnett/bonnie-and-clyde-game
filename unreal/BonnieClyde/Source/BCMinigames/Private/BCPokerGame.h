#pragma once

#include "BCCards.h"
#include "BCMinigameSession.h"
#include "BCPokerGame.generated.h"

UENUM()
enum class EBCPokerStage : uint8
{
	Between,
	FirstBets,
	Draw,
	LastBets,
	Showdown
};

USTRUCT()
struct FBCPokerSeat
{
	GENERATED_BODY()

	/** Was dealt in. */
	UPROPERTY() bool bIn = false;
	UPROPERTY() bool bFolded = false;
	/** Cards taken in the draw; 255 before it. */
	UPROPERTY() uint8 Drew = 255;
	/** BCCards::EMove */
	UPROPERTY() uint8 Move = 0;
	/** Cents this round. */
	UPROPERTY() int64 Bet = 0;
	/** Face up after a showdown. */
	UPROPERTY() TArray<uint8> Shown;
	UPROPERTY() int64 Won = 0;
};

USTRUCT()
struct FBCPokerState
{
	GENERATED_BODY()

	UPROPERTY() EBCPokerStage Stage = EBCPokerStage::Between;
	UPROPERTY() uint8 Turn = 255;
	UPROPERTY() uint8 Dealer = 0;
	UPROPERTY() uint8 Raises = 0;
	UPROPERTY() int32 Hand = 0;
	UPROPERTY() int64 Pot = 0;
	/** What a seat must have bet this round to stay in. */
	UPROPERTY() int64 Price = 0;
	/** Size of a raise in the first round; twice that in the last. */
	UPROPERTY() int64 Unit = 1;
	UPROPERTY() double TurnEnds = 0.0;
	UPROPERTY() TArray<FBCPokerSeat> Seats;
	UPROPERTY() bool bFurniture = true;
};

/** Five card draw with fixed raises, the game of the time. Up to six at the table, players and computer players in any mix; places can change between hands. */
UCLASS(NotPlaceable)
class ABCPokerGame : public ABCMinigameSession
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FString GetJoinPrompt() const override { return TEXT("Sit in at poker"); }
	virtual int32 GetMaxPlayers() const override { return 6; }
	virtual int32 GetMaxSeats() const override { return FMath::Min<int32>(6, Shared.Chairs); }
	virtual int64 GetBuyIn() const override { return Request.Stake > 0 ? Request.Stake : 0; }
	virtual FString GetHelp(bool bGamepad) const override;
	/** For a friend without the money to sit down, or without a chair. */
	virtual FString GetHelpPrompt() const override { return IsBetting() ? FString(TEXT("Read their faces")) : FString(); }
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
	virtual float OnHelped(const FString& Name) override;
	virtual int32 GetChair(int32 Seat) const override;

private:
	static constexpr int32 MaxRaises = 3;

	bool IsBetting() const { return State.Stage == EBCPokerStage::FirstBets || State.Stage == EBCPokerStage::LastBets; }
	bool IsLive(int32 Seat) const { return State.Seats.IsValidIndex(Seat) && State.Seats[Seat].bIn && !State.Seats[Seat].bFolded; }
	int64 GetRaise() const { return State.Stage == EBCPokerStage::LastBets ? State.Unit * 2 : State.Unit; }
	int32 CountLive() const;
	int32 NextSeat(int32 From) const;
	void StartHand();
	void StartRound(EBCPokerStage Stage);
	/** Gives the turn to the next seat that has something to decide, or ends the round. */
	void Advance(int32 From);
	void EndRound();
	void GiveTurn(int32 Seat);
	void Pay(int32 Seat, int64 Cents);
	void Bet(int32 Seat, BCCards::EMove Move);
	void Exchange(int32 Seat, uint8 Discards);
	void Showdown();
	void EndGame();
	void Think(int32 Seat);
	void ShowTell(int32 Seat, const BCCards::FChoice& Choice);
	int32 CountInGame(bool bPlayers) const;

	UPROPERTY(Replicated) FBCPokerState State;

	// Server
	struct FHand
	{
		uint8 Cards[5] = { 0, 0, 0, 0, 0 };
		int64 Paid = 0;
		int32 Raises = 0;
		bool bActed = false;
	};
	TArray<FHand> Hands;
	TArray<uint8> Deck;
	int32 NextCard = 0;
	double StageEnds = 0.0;
	double ThinkUntil = 0.0;

	// Each machine
	uint32 ShownSignature = 0;
	int32 HeardHand = 0;
};

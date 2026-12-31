#pragma once

#include "BCMinigameSession.h"
#include "BCFeelGame.generated.h"

USTRUCT()
struct FBCFeelState
{
	GENERATED_BODY()

	/** Wheel of the safe, or pin of the lock, the hand is on. */
	UPROPERTY() uint8 Track = 0;
	UPROPERTY() uint8 NumTracks = 3;
	/** Bit per wheel or pin that is right. */
	UPROPERTY() uint8 Set = 0;
	/** Dial number, or how far the pin is lifted. */
	UPROPERTY() uint8 Position = 0;
	/** What the pick has suffered, or wrong numbers tried. */
	UPROPERTY() uint8 Strain = 0;
	UPROPERTY() uint8 MaxStrain = 0;
};

/**
 * Safe cracking and lock picking. The server alone knows the combination. The player gets only what the fingers feel at the present position and
 * ten steps to either side, so the answer to the hand is immediate at any ping, and a cheat learns no more than an honest player could feel.
 */
UCLASS(NotPlaceable)
class ABCFeelGame : public ABCMinigameSession
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FString GetHelp(bool bGamepad) const override;
	virtual FString GetHelpPrompt() const override { return IsSafe() ? TEXT("Listen for steps") : TEXT("Hold the lamp"); }
	virtual void LocalTick(UBCMinigamePlayerComponent& Me, const FBCMinigameInput& Input, float DeltaSeconds) override;
	virtual void Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const override;

protected:
	virtual bool Setup() override;
	virtual void HandleAct(int32 Seat, const FBCMinigameAct& Act) override;
	virtual void HandleStick(int32 Seat, const FBCMinigameStick& Stick) override;
	virtual void CosmeticTick(float DeltaSeconds) override;
	virtual void MarkState() override;
	virtual float OnHelped(const FString& Name) override;
	virtual FName GetClip(int32 Seat) const override;

private:
	bool IsSafe() const { return Shared.Game == EBCMinigame::SafeCrack; }
	int32 GetSize() const { return IsSafe() ? 100 : 64; }
	int32 Distance(int32 A, int32 B) const;
	uint8 Feel(int32 Track, int32 Position) const;
	void SendFeel(int32 Seat, bool bForce);
	void MoveTo(int32 Position);
	void Wrong(int32 Seat, bool bBad);
	/** The pin that binds now, or the wheel that is next. */
	int32 GetNext() const;
	/** 0 to 255 at the hand's position, or -1 when the server has not told yet. */
	static int32 ReadFeel(const UBCMinigamePlayerComponent& Me, int32 Track, int32 Position, int32 Size, bool bWrap);
	void PaintSafe(FBCMinigamePainter& Painter, float Position, int32 Felt) const;
	void PaintLock(FBCMinigamePainter& Painter, float Position, int32 Felt, int32 Track) const;

	UPROPERTY(Replicated) FBCFeelState State;

	// Server
	TArray<int32> Gates;
	TArray<int32> Order;
	TArray<FIntPoint> Decoys;
	int32 SentCentre = -1000;
	int32 SentTrack = INDEX_NONE;
	double LastMove = 0.0;
	int32 Grain = 0;
	/** Somebody listens for steps, or holds the lamp: until then the fingers are surer and the hand is quieter. */
	double SureUntil = 0.0;

	// Each machine
	int32 HeardPosition = 0;
	uint8 HeardSet = 0;
	uint8 HeardStrain = 0;
};

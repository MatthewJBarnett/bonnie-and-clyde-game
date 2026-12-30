#pragma once

#include "BCMinigameSession.h"
#include "Engine/NetSerialization.h"
#include "BCFishingGame.generated.h"

UENUM()
enum class EBCLineStage : uint8
{
	/** Rod in hand. */
	Ready,
	Flying,
	Waiting,
	/** The float goes under. */
	Bite,
	Hooked,
	/** In the hand, for all to see. */
	Landed
};

USTRUCT()
struct FBCFishLine
{
	GENERATED_BODY()

	UPROPERTY() EBCLineStage Stage = EBCLineStage::Ready;
	UPROPERTY() FVector_NetQuantize10 Float = FVector_NetQuantize10(ForceInitToZero);
	/** Server time this stage began. */
	UPROPERTY() double Since = 0.0;
	/** 0 to 100; the line breaks above. */
	UPROPERTY() uint8 Tension = 0;
	/** Metres of line out, times four. */
	UPROPERTY() uint8 Out = 0;
	/** Which way the fish runs: -1, 0, 1. */
	UPROPERTY() int8 Run = 0;
	UPROPERTY() FName Fish;
	UPROPERTY() float Pounds = 0.f;
};

USTRUCT()
struct FBCFishState
{
	GENERATED_BODY()

	UPROPERTY() TArray<FBCFishLine> Lines;
	UPROPERTY() uint8 Needed = 1;
	/** Everybody's together. */
	UPROPERTY() uint8 Landed = 0;
	UPROPERTY() float Best = 0.f;
};

/** One kind of fish from minigames.json. */
struct FBCFishKind
{
	FName Id;
	FString Name;
	TArray<FName> Places;
	float MinPounds = 0.5f;
	float MaxPounds = 3.f;
	float Fight = 0.5f;
	float Share = 1.f;
};

/** Cast, wait, strike when the float dives, and tire the fish out without breaking the line. Up to six rods on one bank. */
UCLASS(NotPlaceable)
class ABCFishingGame : public ABCMinigameSession
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FString GetJoinPrompt() const override { return TEXT("Fish along"); }
	virtual int32 GetMaxPlayers() const override { return 6; }
	virtual EBCMinigameHold GetHold() const override { return EBCMinigameHold::Look; }
	virtual FString GetHelp(bool bGamepad) const override;
	virtual void LocalTick(UBCMinigamePlayerComponent& Me, const FBCMinigameInput& Input, float DeltaSeconds) override;
	virtual void Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const override;

protected:
	virtual bool Setup() override;
	virtual void ServerTick(float DeltaSeconds) override;
	virtual void HandleAct(int32 Seat, const FBCMinigameAct& Act) override;
	virtual void HandleStick(int32 Seat, const FBCMinigameStick& Stick) override;
	virtual void OnJoined(int32 Seat) override;
	virtual void OnDeadline() override;
	virtual void CosmeticTick(float DeltaSeconds) override;
	virtual void MarkState() override;
	virtual FName GetClip(int32 Seat) const override { return TEXT("fishing"); }

private:
	struct FAngler
	{
		float Rod = 0.f;
		float Reel = 0.f;
		float Tension = 0.f;
		float Metres = 0.f;
		float Energy = 1.f;
		float Fight = 0.5f;
		float OverFor = 0.f;
		float SlackFor = 0.f;
		double BiteAt = 0.0;
		double TurnAt = 0.0;
	};

	void LoadKinds();
	bool FindWater(const FVector& At, float& OutZ) const;
	void Enter(int32 Seat, EBCLineStage Stage);
	void Lose(int32 Seat, const TCHAR* Text);
	void Hook(int32 Seat);
	void Fight(int32 Seat, float DeltaSeconds);
	void Land(int32 Seat);
	static FString GetFishName(const UObject* WorldContext, FName Fish);

	UPROPERTY(Replicated) FBCFishState State;

	// Server
	TArray<FAngler> Anglers;
	TArray<FBCFishKind> Kinds;
	int32 WrongKind = 0;

	// Each machine
	TArray<EBCLineStage> HeardStages;
};

#pragma once

#include "BCMinigameSession.h"
#include "BCArmWrestleGame.generated.h"

USTRUCT()
struct FBCArm
{
	GENERATED_BODY()

	/** 0 to 100. */
	UPROPERTY() uint8 Breath = 100;
	UPROPERTY() uint8 Push = 0;
	/** Server time the last heave was seen coming; it bites a moment later. */
	UPROPERTY() double Heave = -100.0;
	UPROPERTY() bool bBraced = false;
};

USTRUCT()
struct FBCArmState
{
	GENERATED_BODY()

	/** -100 the second person wins, 100 the first. */
	UPROPERTY() int8 Angle = 0;
	UPROPERTY() double StartAt = 0.0;
	UPROPERTY() bool bWaiting = false;
	UPROPERTY() bool bFurniture = true;
	UPROPERTY() FBCArm First;
	UPROPERTY() FBCArm Second;
};

/** Steady pressure against breath, and heaves that can be seen coming and braced against. Two players, or one against somebody of the place. */
UCLASS(NotPlaceable)
class ABCArmWrestleGame : public ABCMinigameSession
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FString GetJoinPrompt() const override { return TEXT("Take the other hand"); }
	virtual int32 GetMaxPlayers() const override { return 2; }
	virtual int32 GetMaxSeats() const override { return 2; }
	virtual int64 GetBuyIn() const override { return FMath::Max<int64>(0, Request.Stake); }
	virtual int64 GetKeep(int32 Seat) const override;
	virtual FString GetHelp(bool bGamepad) const override;
	virtual void LocalTick(UBCMinigamePlayerComponent& Me, const FBCMinigameInput& Input, float DeltaSeconds) override;
	virtual void Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const override;

protected:
	virtual bool Setup() override;
	virtual void ServerTick(float DeltaSeconds) override;
	virtual void HandleAct(int32 Seat, const FBCMinigameAct& Act) override;
	virtual void HandleStick(int32 Seat, const FBCMinigameStick& Stick) override;
	virtual void OnJoined(int32 Seat) override;
	virtual void OnLeft(int32 Seat) override;
	virtual void CosmeticTick(float DeltaSeconds) override;
	virtual void MarkState() override;
	virtual int32 GetChair(int32 Seat) const override { return Seat == 0 ? 0 : 4; }
	virtual FName GetClip(int32 Seat) const override { return TEXT("arm_wrestle"); }

private:
	FBCArm& Arm(int32 Seat) { return Seat == 0 ? State.First : State.Second; }
	const FBCArm& Arm(int32 Seat) const { return Seat == 0 ? State.First : State.Second; }
	float GetStrength(int32 Seat) const;
	void StartHeave(int32 Seat);
	void Brace(int32 Seat, double When);
	void Think(int32 Seat);
	void Win(int32 Seat);

	UPROPERTY(Replicated) FBCArmState State;

	// Server
	float Angle = 0.f;
	float Breath[2] = { 1.f, 1.f };
	float Push[2] = { 0.f, 0.f };
	double NextHeave = 0.0;
	double AnsweredHeave = -100.0;

	// Each machine
	double HeardHeave[2] = { -100.0, -100.0 };
	float ShownAngle = 0.f;
};

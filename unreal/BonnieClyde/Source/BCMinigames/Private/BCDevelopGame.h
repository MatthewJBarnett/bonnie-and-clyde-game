#pragma once

#include "BCMinigameSession.h"
#include "BCDevelopGame.generated.h"

UENUM()
enum class EBCDevelopStep : uint8
{
	/** The lamp has to be changed before the paper comes off. */
	Lamp,
	/** The picture comes up. Too short: thin. Too long: fog. */
	Developer,
	/** Vinegar: stops it. */
	Stop,
	/** Hypo: makes it safe for light. */
	Fixer,
	Done
};

USTRUCT()
struct FBCDevelopState
{
	GENERATED_BODY()

	UPROPERTY() EBCDevelopStep Step = EBCDevelopStep::Lamp;
	/** Server time at which the film went into this tray. */
	UPROPERTY() double Since = 0.0;
	UPROPERTY() bool bRed = false;
	/** What the light has done so far, 0 to 100. */
	UPROPERTY() uint8 Fog = 0;
	/** Times the tray was rocked in the developer. */
	UPROPERTY() uint8 Rocked = 0;
};

/**
 * One roll of film, three trays and a ruby lamp, half a minute to a minute. The player watches the picture come up and decides when it has had enough.
 * How strong the developer is differs from time to time and is only to be seen on the film itself.
 */
UCLASS(NotPlaceable)
class ABCDevelopGame : public ABCMinigameSession
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual EBCMinigameHold GetHold() const override { return EBCMinigameHold::Full; }
	virtual FString GetHelp(bool bGamepad) const override;
	virtual void LocalTick(UBCMinigamePlayerComponent& Me, const FBCMinigameInput& Input, float DeltaSeconds) override;
	virtual void Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const override;

protected:
	virtual bool Setup() override;
	virtual void HandleAct(int32 Seat, const FBCMinigameAct& Act) override;
	virtual void OnLeft(int32 Seat) override;
	virtual void OnEnded() override { OnLeft(0); }
	virtual void CosmeticTick(float DeltaSeconds) override;
	virtual void MarkState() override;
	virtual FName GetClip(int32 Seat) const override { return TEXT("write"); }

private:
	void Enter(EBCDevelopStep Step);
	/** The film comes out of the last tray, or into the light before its time. */
	void Finished(int32 Seat);
	/** 0 blank, 1 as it should be, 2 black. */
	float Density(double Time) const;

	UPROPERTY(Replicated) FBCDevelopState State;
	/** Seconds this developer takes, 13 to 21. Replicated: the player has to see how dark it is, and gains nothing from knowing it in numbers. */
	UPROPERTY(Replicated) float Need = 16.f;
	double LastRock = 0.0;
	/** The density with which it left the developer. */
	UPROPERTY(Replicated) float Reached = 0.f;
	EBCDevelopStep Heard = EBCDevelopStep::Lamp;
	uint8 HeardRock = 0;
	bool bTaken = false;
};

#pragma once

#include "BCMinigameSession.h"
#include "BCHotWireGame.generated.h"

UENUM()
enum class EBCWireResult : uint8
{
	None,
	Nothing,
	Spark,
	Lamps,
	Horn,
	/** Battery and coil are joined. */
	Ignition,
	TooLean,
	Flooded,
	Running
};

USTRUCT()
struct FBCWireState
{
	GENERATED_BODY()

	/** Colour index per wire. */
	UPROPERTY() TArray<uint8> Wires;
	UPROPERTY() EBCWireResult Result = EBCWireResult::None;
	UPROPERTY() uint8 ResultSerial = 0;
	/** The last two wires touched. */
	UPROPERTY() int8 First = -1;
	UPROPERTY() int8 Second = -1;
	UPROPERTY() bool bIgnition = false;
	/** The starter does not answer before this time. */
	UPROPERTY() double WaitUntil = 0.0;
	UPROPERTY() uint8 Mistakes = 0;
};

/**
 * Under the dash of a car without its key: find the battery wire and the coil wire by what the others do, join them, then hit the starter with
 * the right choke for a cold or warm engine. Used on every car without keys, and by missions without a car.
 */
UCLASS(NotPlaceable)
class ABCHotWireGame : public ABCMinigameSession
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FString GetHelp(bool bGamepad) const override;
	virtual void LocalTick(UBCMinigamePlayerComponent& Me, const FBCMinigameInput& Input, float DeltaSeconds) override;
	virtual void Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const override;

protected:
	virtual bool Setup() override;
	virtual void ServerTick(float DeltaSeconds) override;
	virtual void HandleAct(int32 Seat, const FBCMinigameAct& Act) override;
	virtual void CosmeticTick(float DeltaSeconds) override;
	virtual void MarkState() override;
	virtual FName GetClip(int32 Seat) const override { return TEXT("hotwire"); }

private:
	enum class ERole : uint8 { Battery, Coil, Lamps, Horn, Dead };

	void Touch(int32 Seat, int32 First, int32 Second);
	void Crank(int32 Seat, float Choke);
	void Answer(EBCWireResult Result, const TCHAR* Text);
	void Complete(int32 Seat);

	UPROPERTY(Replicated) FBCWireState State;

	// Server
	TArray<ERole> Roles;
	float Choke = 0.5f;
	bool bCar = false;

	// Each machine
	uint8 HeardSerial = 0;
	float GrindFor = 0.f;
};

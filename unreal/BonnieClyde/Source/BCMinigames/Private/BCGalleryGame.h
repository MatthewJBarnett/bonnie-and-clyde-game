#pragma once

#include "BCMinigameSession.h"
#include "Interfaces/BCCombatInterface.h"
#include "BCGalleryGame.generated.h"

struct FBCEvent;

UENUM()
enum class EBCTargetKind : uint8
{
	/** On a fence. */
	Bottles,
	/** Tin ducks on two chains. */
	Ducks,
	/** Rise and drift with the wind. */
	Balloons,
	/** Painted plates, for something that fires quickly. */
	Plates
};

USTRUCT()
struct FBCGalleryHit
{
	GENERATED_BODY()

	UPROPERTY() uint8 Target = 0;
	UPROPERTY() uint8 Seat = 0;
	UPROPERTY() double Time = 0.0;
};

USTRUCT()
struct FBCGalleryState
{
	GENERATED_BODY()

	UPROPERTY() EBCTargetKind Kind = EBCTargetKind::Bottles;
	UPROPERTY() uint8 Count = 8;
	UPROPERTY() uint8 Needed = 5;
	UPROPERTY() int32 Seed = 0;
	UPROPERTY() double StartAt = 0.0;
	UPROPERTY() FName Weapon;
	/** Height of the ground under the targets, relative to the firing line, cm. */
	UPROPERTY() float Ground = 0.f;
	UPROPERTY() TArray<FBCGalleryHit> Hits;
};

/**
 * Shooting at things that do not shoot back, with the real weapons. Where a target is follows from the seed and the clock, so nothing moving is
 * sent. The shooter's machine says what the shot hit, the server checks that there was a shot, that it was pointed there and that the target was.
 */
UCLASS(NotPlaceable)
class ABCGalleryGame : public ABCMinigameSession
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual FString GetJoinPrompt() const override { return TEXT("Shoot along"); }
	virtual int32 GetMaxPlayers() const override { return 6; }
	virtual EBCMinigameHold GetHold() const override { return EBCMinigameHold::Free; }
	virtual void LocalTick(UBCMinigamePlayerComponent& Me, const FBCMinigameInput& Input, float DeltaSeconds) override;
	virtual void Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const override;

protected:
	virtual bool Setup() override;
	virtual void ServerTick(float DeltaSeconds) override;
	virtual void HandleAct(int32 Seat, const FBCMinigameAct& Act) override;
	virtual void OnJoined(int32 Seat) override;
	virtual void OnLeft(int32 Seat) override;
	virtual void OnDeadline() override;
	virtual void OnEnded() override;
	virtual void CosmeticTick(float DeltaSeconds) override;
	virtual void MarkState() override;

private:
	struct FShooter
	{
		TArray<FBCLoadoutEntry> Loadout;
		FName Equipped;
		bool bLent = false;
		int32 Credits = 0;
		int32 Shots = 0;
		int32 LastSerial = -1;
		int32 PerSerial = 0;
	};
	struct FClaim
	{
		int32 Seat = 0;
		int32 Target = 0;
		int32 Serial = 0;
		double Expires = 0.0;
	};

	/** World position at a moment of server time; false while it is not there. */
	bool GetTarget(int32 Target, double Time, FVector& Out) const;
	float GetTargetRadius() const;
	bool IsHit(int32 Target) const;
	void Lend(int32 Seat);
	void TakeBack(int32 Seat);
	void OnShot(const FBCEvent& Event);
	void OnLocalAction(EBCCombatAction Action, FName Weapon, float Seconds, int32 Variant);
	void Settle(const FClaim& Claim);
	void Conclude();
	void Unbind();

	UPROPERTY(Replicated) FBCGalleryState State;

	// Server
	TArray<FShooter> Shooters;
	TArray<FClaim> Claims;
	FDelegateHandle ShotHandle;

	// Each machine
	TWeakObjectPtr<AActor> Bound;
	FDelegateHandle ActionHandle;
	int32 LocalSerial = 0;
	bool bAskedWeapon = false;
	int32 HeardHits = 0;
};

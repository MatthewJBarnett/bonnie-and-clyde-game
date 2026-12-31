#pragma once

#include "BCAITypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCStaffSubsystem.generated.h"

class ABCNPCCharacter;
struct FBCBuildingInfo;
struct FBCBuildingMarker;

/**
 * Fills open buildings near players with the people who belong there: clerks and tellers at the counter, guards at the door, customers in the seats.
 * They come before a player can see in and go when everybody has left. Named residents keep their own places (BCLife). Server only.
 */
UCLASS()
class BCAI_API UBCStaffSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

private:
	struct FStaffed
	{
		TArray<TWeakObjectPtr<ABCNPCCharacter>> People;
		bool bTrouble = false;
		/** In the small game: since when nobody has stood there because of it. */
		float TroubleAt = -1.f;
	};
	struct FPending
	{
		FName Building;
		FName Marker;
		bool bGuest = false;
		int32 Tries = 0;
		float After = 0.f;
	};

	void Plan(const FBCBuildingInfo& Building);
	bool Place(const FPending& Item);
	bool IsWatched(const FVector& Position) const;
	/** The small game: one person behind the counter of a store. Whoever stood in for the owner leaves when the owner is back. */
	void ThinCounters();
	TArray<TWeakObjectPtr<ABCNPCCharacter>> Leaving;

	TMap<FName, FStaffed> Staffed;
	/** After a robbery or a death nobody works there for a while. */
	TMap<FName, float> ClosedUntil;
	TArray<FPending> Pending;
	float Timer = 0.f;
};

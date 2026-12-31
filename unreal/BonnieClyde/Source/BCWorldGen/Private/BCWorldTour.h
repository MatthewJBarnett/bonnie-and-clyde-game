#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "BCWorldTour.generated.h"

/**
 * A test, only with -BCWorldTour on the command line and only on the whole map: brings the first player to every town, onto every road bridge and into a river,
 * waits for the ground to stream in, and writes one line "TOUR yes" or "TOUR NO" into the log for each. Then the game closes.
 */
UCLASS()
class UBCWorldTour : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FStop
	{
		FString Name;
		FVector Place = FVector::ZeroVector;
		/** Cars and people stand on this, not on the ground below. */
		bool bBridge = false;
		bool bWater = false;
		/** A named place in a town: its houses have to arrive as well. */
		bool bHouses = false;
	};
	void Plan();
	void Arrive(const FStop& Stop);
	void Judge(const FStop& Stop);
	int32 PartsNear(const FVector& Place) const;

	TArray<FStop> Stops;
	int32 Current = INDEX_NONE;
	int32 Wrong = 0;
	double Since = 0.0;
	double Slowest = 0.0;
	double LongestFrame = 0.0;
	double GroundAfter = -1.0;
	double HousesAfter = -1.0;
};

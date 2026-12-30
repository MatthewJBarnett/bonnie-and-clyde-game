#pragma once

#include "BCMissionDef.h"
#include "CoreMinimal.h"
#include "Interfaces/BCCombatInterface.h"

class APawn;
class APlayerController;
class APlayerState;

/** Questions about the world and orders to other modules. All of them put up with modules that are missing. */
namespace BCMissionWorld
{
	/** The person a player is, also while their controller drives a car. Exact on the server and for the local player. */
	APawn* PersonOf(const APlayerState* Player);
	/** People who are here now, whatever they do. */
	int32 CountPlayers(const UWorld* World);
	/** From one hour of the day to another by the shorter way, -12 to 12. */
	float HoursApart(float From, float To);
	/** "nine in the evening" */
	FString HourText(float Hour);
	/** Server. Everybody has agreed to wait: time passes until this hour comes, today or tomorrow. */
	void PassTimeTo(UWorld* World, float Hour);
	const APlayerState* PlayerOf(const AActor* Person);
	/** The car this person sits in, or null. */
	APawn* VehicleOf(const AActor* Person);
	bool IsDriving(const AActor* Person);
	/** cm/s. */
	float SpeedOf(const AActor* Actor);
	/** 0 to 1; 0 for a wreck. */
	float VehicleHealth(const AActor* Vehicle);
	bool IsWrecked(const AActor* Vehicle);

	EBCCondition ConditionOf(const AActor* Person);
	bool IsDead(const AActor* Person);
	/** Dead, knocked out, hands up, held or tied: no longer a danger. */
	bool IsOut(const AActor* Person);
	/** On their feet and free. */
	bool IsAble(const AActor* Person);
	/** Partners of a solo player and companions on the players' side. */
	void GetPartners(const UWorld* World, TArray<APawn*>& Out);

	/** A place from the data, without the ground below it. Anchor: where an encounter happens. */
	FVector PlaceToWorld(const UWorld* World, const FBCPlaceDef& Place, const FVector& Anchor);
	/**
	 * Puts a point on the right surface: road, floor, roof, cellar, or open ground outside of buildings. Works anywhere on the map from data.
	 * True when solid ground was found there, so somebody can stand on it now. Yaw is only changed for roads when bSetYaw.
	 */
	bool Ground(const UWorld* World, FVector& InOut, EBCPlaceSlot Slot, float& Yaw, bool bSetYaw);
	/** Solid floor close below or above this point, now. */
	bool HasFloor(const UWorld* World, FVector& InOut);
	/** Moves a point aside until a person fits. */
	FVector FreeSpot(const UWorld* World, const FVector& Ground, const AActor* Ignore);
	/** No trace of this machine's players or of anybody else can see it. Rough: view cone and distance. */
	bool IsSeen(const UWorld* World, const FVector& Location);
	/** To the nearest person who plays. */
	double DistanceToPlayers(const UWorld* World, const FVector& Location);

	bool FindRoute(const UWorld* World, const FVector& From, const FVector& To, TArray<FVector>& Out);
	bool IsNight(const UWorld* World);
	/** texas, louisiana, missouri, arkansas or oklahoma. */
	FName RegionAt(const UWorld* World, const FVector& Location);

	// ---- Server: other modules
	float HeatOf(const APlayerState* Player);
	/** Neither in cuffs nor in a cell. */
	bool IsAtLarge(const APlayerState* Player);
	void SetHeat(const APlayerState* Player, float Stars);
	/** Rolls in towards Place, or is there at once for a cut. */
	void SetWeather(const UWorld* World, FName Weather, const FVector& Place, bool bInstant);
	void ReleaseWeather(const UWorld* World);
	int32 CountItem(const APlayerState* Player, FName Item);
	bool ChangeItem(APlayerState* Player, FName Item, int32 Count);
	void ChangePlace(const UWorld* World, FName Place, const TMap<FName, float>& Change);
	bool IsWeapon(FName Id);

	FString ItemName(const UWorld* World, FName Item);
	/** "crane_ledger" to "Crane Ledger". */
	FString NiceName(FName Id);
}

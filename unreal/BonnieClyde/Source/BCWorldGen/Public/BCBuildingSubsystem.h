#pragma once

#include "CoreMinimal.h"
#include "Async/Future.h"
#include "BCBuildingDoor.h"
#include "Engine/TimerHandle.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Templates/SharedPointer.h"
#include "BCBuildingSubsystem.generated.h"

class ABCBuildingPart;
class UInstancedStaticMeshComponent;
struct FBCBuildingTable;

/** A door that is not as it was on the first day. */
struct FBCKeptDoor
{
	FBCDoorState State;
	bool bOutside = false;
};

/**
 * The building plan in memory, the doors and lamps that are loaded, and what has been done to doors that are not.
 * The plan is the same file on every machine and is never sent. Doors replicate themselves; this class only remembers them on the server,
 * because the host unloads parts of the map where nobody is.
 */
UCLASS()
class BCWORLDGEN_API UBCBuildingSubsystem : public UBCBuildingService
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	// UBCBuildingService
	virtual const FBCBuildingInfo* FindBuilding(FName Id) const override;
	virtual void GetBuildingsOf(FName LotOrLocation, TArray<const FBCBuildingInfo*>& Out) const override;
	virtual void GetBuildingsNear(const FVector& Position, float Radius, TArray<const FBCBuildingInfo*>& Out) const override;
	virtual const FBCBuildingInfo* GetBuildingAt(const FVector& Position, FName* OutRoom = nullptr) const override;
	virtual void GetMarkers(FName Id, FName Type, TArray<FBCBuildingMarker>& Out) const override;
	virtual bool FindMarker(FName MarkerId, FBCBuildingMarker& Out) const override;
	virtual bool FindNearestMarker(const FVector& Position, FName Type, float Radius, FBCBuildingMarker& Out, FName Role = NAME_None) const override;
	virtual bool IsOpen(FName BuildingId) const override;
	virtual AActor* GetDoor(FName BuildingId, int32 Index) const override;
	virtual bool ReserveMarker(FName MarkerId, AActor* By) override;
	virtual void ReleaseMarker(FName MarkerId, const AActor* By) override;
	virtual void SetLocked(FName BuildingId, bool bLocked) override;
	virtual UInstancedStaticMeshComponent* FindPiece(const FVector& Location, FName Tag, int32& OutItem) const override;
	virtual FString ExportSave() const override;
	virtual bool ImportSave(const FString& Text) override;

	// Parts and doors announce themselves
	void AddPart(ABCBuildingPart* Part);
	void RemovePart(ABCBuildingPart* Part);
	void AddDoor(ABCBuildingDoor* Door);
	void RemoveDoor(ABCBuildingDoor* Door);
	/** bAsInMap: nothing to remember, it stands as on the first day. */
	void KeepDoor(FName BuildingId, int32 Index, bool bOutside, const FBCDoorState& State, bool bAsInMap);
	/** How the door should stand now. False: as it is in the map. */
	bool RecallDoor(FName BuildingId, int32 Index, bool bOutside, FBCDoorState& Out) const;
	/** A business outside its hours, or boarded up. Homes are left unlocked, as people did. */
	bool IsShutForCustomers(FName BuildingId) const;

	/** Pieces round this point stay solid for a while, however far the players are. */
	void WakeAt(const FVector& Location);

private:
	/** The pieces of one part that are solid only close to players. */
	struct FNearSet
	{
		TWeakObjectPtr<ABCBuildingPart> Part;
		FBox Bounds = FBox(ForceInit);
		TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> Pieces;
		TArray<FName> Profiles;
		/** So many of Pieces have their bodies. */
		int32 Awake = 0;
		/** World seconds. */
		double KeepUntil = 0.0;
		double Distance = 0.0;
	};

	/** Gives bodies to what players are near or aim at, a little in each step, and takes them away behind them. */
	void StepNear();
	/** Once, on a map that is there as a whole: which houses of Data/town_houses.json (tools/town-houses.py) have no walls here. */
	void CountHouses();
	/** Waits for the file if somebody asks before it has been read. */
	const FBCBuildingTable& Table() const;
	TArray<ABCBuildingDoor*> LoadedDoors(FName BuildingId) const;
	void Look();
	/** The lamps round every player who is in a house. */
	void LightRooms();
	float GetHour() const;
	void ApplyTo(ABCBuildingPart& Part, float Hour, bool bForce) const;
	/** Without MegaLights only the nearest lamps cast shadows. */
	void BudgetShadows() const;

	mutable TSharedPtr<FBCBuildingTable, ESPMode::ThreadSafe> Loaded;
	mutable TFuture<TSharedPtr<FBCBuildingTable, ESPMode::ThreadSafe>> Loading;

	UPROPERTY(Transient) TArray<TObjectPtr<ABCBuildingPart>> Parts;
	/** The parts of each building that have lamps. */
	TMap<FName, TArray<TWeakObjectPtr<ABCBuildingPart>>> LitParts;
	int32 LookCursor = 0;
	int32 LookStep = 0;
	TArray<FNearSet> NearSets;
	TMap<FName, TMap<int32, TWeakObjectPtr<ABCBuildingDoor>>> Doors;
	TMap<FName, TMap<int32, FBCKeptDoor>> KeptDoors;
	/** For outside doors that have no record of their own. */
	TMap<FName, bool> KeptLocks;
	TMap<FName, TWeakObjectPtr<AActor>> Reserved;
	FTimerHandle LookTimer;
	FTimerHandle NearTimer;
};

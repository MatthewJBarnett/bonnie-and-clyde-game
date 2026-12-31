#pragma once

#include "Interfaces/BCWorldGenInterface.h"
#include "Templates/SharedPointer.h"
#include "BCWorldMapSubsystem.generated.h"

class ABCFoliageManager;
class FBCWorldData;

/** Answers questions about the map. Other modules use it through UBCWorldMapBase. */
UCLASS()
class BCWORLDGEN_API UBCWorldMapSubsystem : public UBCWorldMapBase
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	virtual bool IsReady() const override;
	virtual float GetGroundHeight(double X, double Y) const override;
	virtual FVector GetGroundNormal(double X, double Y) const override;
	virtual EBCGround GetGround(double X, double Y) const override;
	virtual float GetConcealment(double X, double Y) const override;
	virtual bool GetWater(const FVector& Location, FBCWaterSample& Out) const override;
	virtual bool FindNearestRoad(const FVector& Location, float MaxDistance, FBCRoadPoint& Out) const override;
	virtual bool FindRoute(const FVector& From, const FVector& To, TArray<FVector>& Out) const override;
	virtual const TArray<FBCLot>& GetLots() const override;
	virtual const FBCLot* FindLot(FName IdOrLocation) const override;
	virtual const FBCLot* FindLotAt(const FVector& Location) const override;
	virtual const TArray<FBCTunnel>& GetTunnels() const override;
	virtual const FBCTunnel* FindTunnelAt(const FVector& Location) const override;
	virtual bool IsInPlayfield(const FVector& Location) const override;
	virtual int32 GetPlantsWaiting() const override;
	virtual int32 FellPlants(const FVector& Origin, float Radius) override;
	virtual TArray<FBCFelledPlant> GetFelledPlants() const override;
	virtual void SetFelledPlants(const TArray<FBCFelledPlant>& Plants) override;

	void SetFoliageManager(ABCFoliageManager* Manager);

private:
	/** Shared with every other world in the process, read only. */
	TSharedPtr<const FBCWorldData, ESPMode::ThreadSafe> Data;
	TMap<FName, int32> LotIndex;
	/** Lots by 64 m cell. */
	TMap<FIntPoint, TArray<int32>> LotCells;
	/** By cover class. */
	TArray<EBCGround> GroundOfClass;
	TArray<float> HidingOfClass;
	TWeakObjectPtr<ABCFoliageManager> Foliage;
};

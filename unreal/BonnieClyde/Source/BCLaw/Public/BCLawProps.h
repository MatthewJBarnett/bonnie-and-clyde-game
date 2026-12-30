#pragma once

#include "BCLawTypes.h"
#include "GameFramework/Actor.h"
#include "BCLawProps.generated.h"

class UBoxComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UStaticMeshComponent;

/** The terminal box on a wall, or the last pole on the wire out of town. Cutting it silences the telephones behind it for a day. */
UCLASS()
class BCLAW_API ABCLawPhoneBox : public AActor
{
	GENERATED_BODY()

public:
	ABCLawPhoneBox();

	/** Server, before FinishSpawning. */
	void Setup(FName InKey, FName InTown, bool bInPole);
	/** Server. */
	void SetCut(bool bNewCut);

	/** Location id, or trunk_<town>. */
	UPROPERTY(ReplicatedUsing = OnRep_Setup, BlueprintReadOnly, Category = "Law") FName Key;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Law") FName Town;
	UPROPERTY(ReplicatedUsing = OnRep_Setup, BlueprintReadOnly, Category = "Law") bool bPole = false;
	UPROPERTY(ReplicatedUsing = OnRep_Cut, BlueprintReadOnly, Category = "Law") bool bCut = false;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

protected:
	UFUNCTION() void OnRep_Setup();
	UFUNCTION() void OnRep_Cut();

	UPROPERTY(VisibleAnywhere, Category = "Law") TObjectPtr<UStaticMeshComponent> Body;
	/** The loose end, shown once cut. */
	UPROPERTY(VisibleAnywhere, Category = "Law") TObjectPtr<UStaticMeshComponent> LooseWire;

private:
	void ApplyLook();
	bool bWasCut = false;
};

/** Barriers, lanterns and perhaps a nail board across a road. One shoulder is always left open. */
UCLASS()
class BCLAW_API ABCLawRoadblock : public AActor
{
	GENERATED_BODY()

public:
	ABCLawRoadblock();

	/** Server, before FinishSpawning. OpenSide is -1 or 1. */
	void Setup(float InWidth, int32 InOpenSide, bool bInNails);
	int32 GetOpenSide() const { return OpenSide; }
	float GetWidth() const { return Width; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

protected:
	/** Centimetres. */
	UPROPERTY(ReplicatedUsing = OnRep_Layout, BlueprintReadOnly, Category = "Law") float Width = 800.f;
	UPROPERTY(ReplicatedUsing = OnRep_Layout, BlueprintReadOnly, Category = "Law") int32 OpenSide = 1;
	UPROPERTY(ReplicatedUsing = OnRep_Layout, BlueprintReadOnly, Category = "Law") bool bNails = false;
	/** Bit per barrier that a car has gone through. */
	UPROPERTY(ReplicatedUsing = OnRep_Layout, BlueprintReadOnly, Category = "Law") uint8 Broken = 0;

	UFUNCTION() void OnRep_Layout();
	UFUNCTION() void OnBarrierOverlap(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep);
	UFUNCTION() void OnNailOverlap(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep);

	UPROPERTY(VisibleAnywhere, Category = "Law") TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere, Category = "Law") TArray<TObjectPtr<UStaticMeshComponent>> Barriers;
	UPROPERTY(VisibleAnywhere, Category = "Law") TArray<TObjectPtr<UBoxComponent>> BarrierZones;
	UPROPERTY(VisibleAnywhere, Category = "Law") TArray<TObjectPtr<UPointLightComponent>> Lanterns;
	UPROPERTY(VisibleAnywhere, Category = "Law") TObjectPtr<UStaticMeshComponent> NailBoard;
	UPROPERTY(VisibleAnywhere, Category = "Law") TObjectPtr<UBoxComponent> NailZone;
};

/** A cell for one prisoner: used where the station's interior has no cell marked with the tag JailCell_<location id>. */
UCLASS()
class BCLAW_API ABCLawCell : public AActor
{
	GENERATED_BODY()

public:
	ABCLawCell();

	/** Server. */
	void SetOpen(bool bNewOpen);
	bool IsOpen() const { return bOpen; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	/** Bars and floor are hidden when the interior brings its own. */
	UPROPERTY(ReplicatedUsing = OnRep_Open, BlueprintReadOnly, Category = "Law") bool bOwnWalls = true;

protected:
	UPROPERTY(ReplicatedUsing = OnRep_Open, BlueprintReadOnly, Category = "Law") bool bOpen = false;
	UFUNCTION() void OnRep_Open();

	UPROPERTY(VisibleAnywhere, Category = "Law") TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere, Category = "Law") TObjectPtr<UInstancedStaticMeshComponent> Bars;
	UPROPERTY(VisibleAnywhere, Category = "Law") TObjectPtr<UInstancedStaticMeshComponent> DoorBars;
	UPROPERTY(VisibleAnywhere, Category = "Law") TObjectPtr<USceneComponent> DoorHinge;
	UPROPERTY(VisibleAnywhere, Category = "Law") TArray<TObjectPtr<UBoxComponent>> Walls;
	UPROPERTY(VisibleAnywhere, Category = "Law") TObjectPtr<UBoxComponent> DoorBlock;

private:
	bool bWasOpen = false;
};

#pragma once

#include "CoreMinimal.h"
#include "Components/PointLightComponent.h"
#include "Engine/TimerHandle.h"
#include "GameFramework/Actor.h"
#include "BCBuildingPart.generated.h"

class UActorComponent;
class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UPointLightComponent;
class UStaticMesh;

UENUM(BlueprintType)
enum class EBCBuildingLayer : uint8
{
	/** Walls, floors, roof, stairs, windows: seen from far away, stands on every machine that has the cell. */
	Shell,
	/** Furniture, clutter and lamps. Its own World Partition grid with a short range. */
	Interior,
	/** Fences, washing lines, pumps, street lamps. */
	Yard
};

/** Who switches a lamp. See docs/unreal/buildings.md for the hours. */
UENUM(BlueprintType)
enum class EBCLampHabit : uint8
{
	Home,
	Shop,
	Bar,
	Bank,
	Church,
	Work,
	Always,
	Street,
	Off
};

USTRUCT(BlueprintType)
struct BCWORLDGEN_API FBCPieceOptions
{
	GENERATED_BODY()

	/**
	 * What the game may do with these pieces: none = nothing; boards = shown when the place is boarded up; lit0..lit3 = fake rooms behind
	 * windows, lit at different hours; glow = bulbs and shades that shine with the lamps; neon = signs.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") FName Group;
	/** A profile from Config/DefaultEngine.ini, or none for no collision. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") FName Collision;
	/** Component tags, such as BCBreak.Window for the combat module. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") TArray<FName> Tags;
	/** Centimetres; 0 = never culled by distance. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") float CullDistance = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") bool bCastShadow = true;
	/** Solid only while a player is near or aims at it. Everything else about the piece is always there. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") bool bNearOnly = false;
	/** An unseen box that stands for a whole closed house. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") bool bHull = false;
	/** Numbers for the material, PieceFloats for each piece, one piece after the other: colours, places on a page of signs. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") int32 PieceFloats = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") TArray<float> PieceData;
};

USTRUCT()
struct FBCBuildingLamp
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, Category = "Building") TObjectPtr<UPointLightComponent> Light = nullptr;
	UPROPERTY(VisibleAnywhere, Category = "Building") EBCLampHabit Habit = EBCLampHabit::Home;
	/** Cellars, vaults, windowless rooms: lit whenever somebody is up, day or night. */
	UPROPERTY(VisibleAnywhere, Category = "Building") bool bDark = false;
	/** 0 to 1, shifts the hours of this room. */
	UPROPERTY(VisibleAnywhere, Category = "Building") float Shift = 0.f;
};

/**
 * One layer of one building, or of a street: instanced Nanite pieces and lamps, put together by Content/Python/bc/world_buildings.py and saved in the map.
 * Not replicated: everybody has the same map, and what changes (hour, place states, broken panes) reaches everybody through the systems that own it.
 */
UCLASS()
class BCWORLDGEN_API ABCBuildingPart : public AActor
{
	GENERATED_BODY()

public:
	ABCBuildingPart();

	/** Id in buildings.json; none for street furniture. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") FName BuildingId;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") EBCBuildingLayer Layer = EBCBuildingLayer::Shell;
	/** The habit of the fake rooms and signs of this building. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") EBCLampHabit Habit = EBCLampHabit::Home;
	/** Boarded up from the start. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") bool bBoarded = false;

	/** Editor scripts. One component per call; transforms are relative to the actor. Materials: slot order, empty entries keep the mesh's own. */
	UFUNCTION(BlueprintCallable, Category = "Building")
	UInstancedStaticMeshComponent* AddPieces(UStaticMesh* Mesh, const TArray<FTransform>& Transforms, const FBCPieceOptions& Options, const TArray<UMaterialInterface*>& Materials);
	/** Editor scripts. Lumens and kelvin; the reach is where the light is cut off, in centimetres. */
	UFUNCTION(BlueprintCallable, Category = "Building")
	void AddLamp(FVector Location, float Lumens, float Kelvin, float Reach, EBCLampHabit LampHabit, bool bDark, float Shift);

	/** Editor scripts: a World Partition grid for interiors in the open map, or new numbers for the one that is there. False when this engine or map has no such thing. */
	UFUNCTION(BlueprintCallable, Category = "Building")
	static bool MakeInteriorGrid(FName GridName, int32 CellSize, int32 LoadingRange);

	/** The profile a near-only piece gets when it wakes, or none for other components. */
	static FName GetNearProfile(const UActorComponent* Component);

	/** A shot at the plain body of a closed house from far away: its real walls and panes wake, and the next shot breaks the glass. */
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	/** Every machine with a screen: switches lamps and windows for this hour. Cheap when nothing changes. */
	void ApplyHour(float Hour, float OpenHour, float CloseHour, bool bForce);
	/**
	 * Every machine with a screen: a player is in this house, here. Whoever comes in turns on the light, or lights the lantern, at any hour, also where nobody lives any more:
	 * the lamps of this storey burn at once and for a while after they have gone, and nothing in the house goes out by the clock.
	 */
	void LightFor(const FVector& Guest);
	/** Every machine: what the place has been through. */
	void ApplyPlace(bool bNowBoarded, bool bShut, bool bBurnt);
	const TArray<FBCBuildingLamp>& GetLamps() const { return Lamps; }
	/** Burns, or is just coming up. */
	bool IsLampBurning(int32 Index) const { return LampWanted.IsValidIndex(Index) && LampWanted[Index]; }
	/** Lumens when it is fully on. */
	float GetLampLumens(int32 Index) const { return LampFull.IsValidIndex(Index) ? LampFull[Index] : 0.f; }
	/** Do the fixtures glow? */
	bool IsGlassBurning() const;
	/** For tests: as if nobody had been here for a while. */
	void ForgetGuests() { GuestUntil.Reset(); HeldUntil = 0.0; }
	/** Lumens of a lamp once it has come up; its light may still be on the way there. */
	float GetLumens(int32 Lamp) const { return LampFull.IsValidIndex(Lamp) ? LampFull[Lamp] : Lamps.IsValidIndex(Lamp) && Lamps[Lamp].Light ? Lamps[Lamp].Light->Intensity : 0.f; }
	/** Whether the hour has these pieces of glass burning, for signs that flicker. */
	bool IsGroupLit(const UInstancedStaticMeshComponent* Component) const;

	/** Whether a lamp with this habit burns. Shift 0 to 1. Deterministic, so that all players see the same windows. */
	static bool IsLampOn(EBCLampHabit Habit, float Hour, float OpenHour, float CloseHour, bool bDark, float Shift);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void SetGroupLight(UInstancedStaticMeshComponent* Component, float Glow) const;
	/** The small town is always there as a whole, so its things need not vanish at fifty metres. */
	void SeeFurther();
	void SetLamp(int32 Index, bool bOn, bool bAtOnce);
	void StepFades();

	UPROPERTY(VisibleAnywhere, Category = "Building") TArray<FBCBuildingLamp> Lamps;

	/** Pieces with a group, found when play begins. */
	UPROPERTY(Transient) TArray<TObjectPtr<UInstancedStaticMeshComponent>> Grouped;
	/** Their groups, same order. */
	TArray<FName> GroupNames;
	/** 0 to 3 for the fake rooms lit0 to lit3, -1 for other groups. */
	TArray<int8> GroupRooms;
	/** World seconds until which each lamp burns because a player is or was near it. Same order as Lamps. */
	TArray<double> GuestUntil;
	/** World seconds until which nothing here goes out by the clock. */
	double HeldUntil = 0.0;
	bool bPlaceShut = false;
	bool bPlaceBurnt = false;
	bool bPlaceBoarded = false;
	bool bPlaceKnown = false;
	/** Bit per entry of Grouped: lit at the last look. */
	TBitArray<> GroupLit;
	/** Brightness now, 0 to 1, of each group and each lamp; they go to what is wanted in most of a second. */
	TArray<float> GroupGlow;
	TArray<float> LampGlow;
	TArray<float> LampFull;
	TBitArray<> LampWanted;
	FTimerHandle FadeTimer;
};

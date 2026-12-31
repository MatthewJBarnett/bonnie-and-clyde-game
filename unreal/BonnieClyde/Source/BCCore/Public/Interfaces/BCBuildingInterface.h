#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/Interface.h"
#include "BCBuildingInterface.generated.h"

class UInstancedStaticMeshComponent;

/**
 * One use of a spot in or around a building. The type says what it is for:
 * counter register safe loot stash alarm phone vault      economy, robberies
 * guard hostage cover hide stand work seat bed animal      people, police and AI
 * stove wash wardrobe radio piano pool poker dance box     activities and minigames
 * car fuel                                                 vehicles
 */
USTRUCT(BlueprintType)
struct BCCORE_API FBCBuildingMarker
{
	GENERATED_BODY()

	/** Unique in the world: <building>/<number>. Stable, so it can be saved. */
	UPROPERTY(BlueprintReadOnly, Category = "Building") FName Id;
	UPROPERTY(BlueprintReadOnly, Category = "Building") FName Type;
	/** Who belongs here: clerk teller bartender cook guard preacher patron... May be none. */
	UPROPERTY(BlueprintReadOnly, Category = "Building") FName Role;
	/** What is in it: till drawer vault office casino cash boxes whisky rifles medicine clothes... May be none. */
	UPROPERTY(BlueprintReadOnly, Category = "Building") FName Item;
	UPROPERTY(BlueprintReadOnly, Category = "Building") FName Building;
	/** None for markers outdoors. */
	UPROPERTY(BlueprintReadOnly, Category = "Building") FName Room;
	/** On the floor, X forward: the way the person looks. Seats and beds are at the height of the seat. */
	UPROPERTY(BlueprintReadOnly, Category = "Building") FTransform Transform;
	/** Cover: high enough to stand behind. */
	UPROPERTY(BlueprintReadOnly, Category = "Building") bool bHigh = false;
};

USTRUCT(BlueprintType)
struct BCCORE_API FBCBuildingRoom
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Building") FName Id;
	/** shop cafe bar banking teller vault kitchen bed cell hall stair cellar hidden ... */
	UPROPERTY(BlueprintReadOnly, Category = "Building") FName Kind;
	UPROPERTY(BlueprintReadOnly, Category = "Building") FString Name;
	/** -1 cellar, 0 street level. */
	UPROPERTY(BlueprintReadOnly, Category = "Building") int32 Level = 0;
	/** In building space, centimetres. */
	UPROPERTY(BlueprintReadOnly, Category = "Building") FBox Bounds = FBox(ForceInit);
};

USTRUCT(BlueprintType)
struct BCCORE_API FBCBuildingInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Building") FName Id;
	UPROPERTY(BlueprintReadOnly, Category = "Building") FString Name;
	/** grocery cafe bank home warehouse hotel police church ... */
	UPROPERTY(BlueprintReadOnly, Category = "Building") FName Use;
	/** Id from locations.json, or none. */
	UPROPERTY(BlueprintReadOnly, Category = "Building") FName Location;
	/** The ground it stands on. Outbuildings share it with their house. */
	UPROPERTY(BlueprintReadOnly, Category = "Building") FName Lot;
	UPROPERTY(BlueprintReadOnly, Category = "Building") FName Town;
	UPROPERTY(BlueprintReadOnly, Category = "Building") FName District;
	/** A resident id, or none. */
	UPROPERTY(BlueprintReadOnly, Category = "Building") FName Owner;
	/** Middle of the ground floor; X points to the street. */
	UPROPERTY(BlueprintReadOnly, Category = "Building") FTransform Transform;
	/** Depth (X), width (Y) and height (Z) in centimetres. */
	UPROPERTY(BlueprintReadOnly, Category = "Building") FVector Size = FVector::ZeroVector;
	/** 0 to 24; both 0 means shut for good, Open = -1 means never closed. */
	UPROPERTY(BlueprintReadOnly, Category = "Building") float OpenHour = -1.f;
	UPROPERTY(BlueprintReadOnly, Category = "Building") float CloseHour = -1.f;
	UPROPERTY(BlueprintReadOnly, Category = "Building") bool bEnterable = false;
	UPROPERTY(BlueprintReadOnly, Category = "Building") bool bPower = true;
	/** Boarded up long before the player came. */
	UPROPERTY(BlueprintReadOnly, Category = "Building") bool bDerelict = false;
	/** A telephone line leads to it. */
	UPROPERTY(BlueprintReadOnly, Category = "Building") bool bPhoneLine = false;
	/** Where the main door is, on the pavement, looking in. */
	UPROPERTY(BlueprintReadOnly, Category = "Building") FTransform Entrance;
	UPROPERTY(BlueprintReadOnly, Category = "Building") int32 NumDoors = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Building") TArray<FBCBuildingRoom> Rooms;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCDoorInterface : public UInterface
{
	GENERATED_BODY()
};

/** A door. Prompts ask it what can be done; the server does it. */
class BCCORE_API IBCDoorInterface
{
	GENERATED_BODY()

public:
	// ---- Any machine
	virtual bool IsDoorOpen() const = 0;
	/** Locked right now: by its lock, or because the business is closed. */
	virtual bool IsDoorLocked() const = 0;
	/** 0 none, 1 easy to pick or kick in, 2 stout, 3 a vault: only its combination or dynamite opens it. */
	virtual int32 GetLockLevel() const = 0;
	/** False for steel and for doors that slide: then nobody is offered to kick them in. */
	virtual bool CanBeKicked() const { return GetLockLevel() < 3; }
	virtual FName GetDoorBuilding() const = 0;
	/** Position in the building's list of doors. */
	virtual int32 GetDoorIndex() const = 0;
	/** The room on the other side of the door from From, or none for outdoors. */
	virtual FName GetRoomBehind(const FVector& From) const = 0;
	/** Where the hand goes. */
	virtual FVector GetHandlePosition(const FVector& From) const = 0;
	/** Client that asked the server to open or close: moves at once, and moves back if the server does not agree within a second. */
	virtual void PredictUse(const AActor* By) = 0;

	// ---- Server
	/** Opens or closes. False when locked, blocked or broken. Check reach before calling. */
	virtual bool UseDoor(AActor* By) = 0;
	virtual void SetDoorLocked(bool bLocked) = 0;
	/** Picked, unlocked with a key, combination dialled. Opens it if bOpen. */
	virtual void UnlockDoor(AActor* By, bool bOpen) = 0;
	/** Shoulder or boot. True when it gives way. Strength 0 to 1. */
	virtual bool KickDoor(AActor* By, float Strength) = 0;
};

/**
 * Everything the building plan knows, on every machine, whether or not the place is loaded: Content/Data/buildings.json.
 * Changes (doors, reservations) are made on the server.
 */
UCLASS(Abstract)
class BCCORE_API UBCBuildingService : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Null in worlds without buildings. */
	static UBCBuildingService* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		return World ? World->GetSubsystem<UBCBuildingService>() : nullptr;
	}

	// ---- Any machine
	/** By building id, or by the id of a place in locations.json: then its main building. Null when unknown. Stays valid. */
	virtual const FBCBuildingInfo* FindBuilding(FName Id) const PURE_VIRTUAL(UBCBuildingService::FindBuilding, return nullptr;);
	/** All buildings of a lot or place, main one first. */
	virtual void GetBuildingsOf(FName LotOrLocation, TArray<const FBCBuildingInfo*>& Out) const PURE_VIRTUAL(UBCBuildingService::GetBuildingsOf, );
	virtual void GetBuildingsNear(const FVector& Position, float Radius, TArray<const FBCBuildingInfo*>& Out) const PURE_VIRTUAL(UBCBuildingService::GetBuildingsNear, );
	/** The building somebody stands in, and the room. Null outdoors. */
	virtual const FBCBuildingInfo* GetBuildingAt(const FVector& Position, FName* OutRoom = nullptr) const PURE_VIRTUAL(UBCBuildingService::GetBuildingAt, return nullptr;);
	/** Markers of a building, lot or place. Type none: all of them. */
	virtual void GetMarkers(FName Id, FName Type, TArray<FBCBuildingMarker>& Out) const PURE_VIRTUAL(UBCBuildingService::GetMarkers, );
	virtual bool FindMarker(FName MarkerId, FBCBuildingMarker& Out) const PURE_VIRTUAL(UBCBuildingService::FindMarker, return false;);
	/** The closest marker of a type (and role, if given) that nobody has reserved. */
	virtual bool FindNearestMarker(const FVector& Position, FName Type, float Radius, FBCBuildingMarker& Out, FName Role = NAME_None) const PURE_VIRTUAL(UBCBuildingService::FindNearestMarker, return false;);
	/** Business hours, and what has happened to the place. Homes and derelict houses are never open. */
	virtual bool IsOpen(FName BuildingId) const PURE_VIRTUAL(UBCBuildingService::IsOpen, return false;);
	/** The actor implementing IBCDoorInterface, or null while that part of the map is not loaded here. */
	virtual AActor* GetDoor(FName BuildingId, int32 Index) const PURE_VIRTUAL(UBCBuildingService::GetDoor, return nullptr;);

	/**
	 * The piece of a wall with this component tag (BCBreak.Window) whose middle is at Location, solid or not: bodies of panes exist only near
	 * players, so a physics query may find nothing. Null when that part of the map is not loaded.
	 */
	virtual UInstancedStaticMeshComponent* FindPiece(const FVector& Location, FName Tag, int32& OutItem) const { OutItem = INDEX_NONE; return nullptr; }

	// ---- Server
	/** One person per marker. False when somebody else has it. Released by itself when By is gone. */
	virtual bool ReserveMarker(FName MarkerId, AActor* By) PURE_VIRTUAL(UBCBuildingService::ReserveMarker, return false;);
	virtual void ReleaseMarker(FName MarkerId, const AActor* By) PURE_VIRTUAL(UBCBuildingService::ReleaseMarker, );
	/** Outside doors of a building, loaded or not: a missions wants it shut, a robbery locks people in. */
	virtual void SetLocked(FName BuildingId, bool bLocked) PURE_VIRTUAL(UBCBuildingService::SetLocked, );
	/** Doors that are not as they were on the first day, for the save. */
	virtual FString ExportSave() const PURE_VIRTUAL(UBCBuildingService::ExportSave, return FString(););
	virtual bool ImportSave(const FString& Text) PURE_VIRTUAL(UBCBuildingService::ImportSave, return false;);
};

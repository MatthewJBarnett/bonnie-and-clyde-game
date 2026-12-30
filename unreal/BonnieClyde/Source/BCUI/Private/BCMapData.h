#pragma once

#include "Async/Future.h"
#include "CoreMinimal.h"

class UBCDataSubsystem;

enum class EBCMapLine : uint8
{
	Highway,
	Road,
	Dirt,
	Street,
	Alley,
	Path,
	Rail,
	River
};

/** A road, a river or a railway in map metres: X east, Y south. */
struct FBCMapLine
{
	EBCMapLine Kind = EBCMapLine::Road;
	FString Name;
	/** Metres. */
	float Width = 6.f;
	TArray<FVector2f> Points;
	FVector2f Min = FVector2f::ZeroVector;
	FVector2f Max = FVector2f::ZeroVector;
};

struct FBCMapLake
{
	FString Name;
	TArray<FVector2f> Outline;
	/** Engraver's lines across the water, in pairs. */
	TArray<FVector2f> Hatch;
	FVector2f Min = FVector2f::ZeroVector;
	FVector2f Max = FVector2f::ZeroVector;
};

struct FBCMapPlace
{
	FName Id;
	FName Type;
	FString Name;
	FVector2f Position = FVector2f::ZeroVector;
	float Radius = 0.f;
};

/** What is printed on the road map. Read once from the same files the world is built from, on a worker thread; the same on every machine. */
struct FBCMapData
{
	TArray<FBCMapLine> Lines;
	TArray<FBCMapLake> Lakes;
	TArray<FBCMapPlace> Places;

	static FVector2f FromWorld(const FVector& World) { return FVector2f(static_cast<float>(World.Y * 0.01), static_cast<float>(-World.X * 0.01)); }
	static FVector ToWorld(const FVector2f& Map) { return FVector(-Map.Y * 100.0, Map.X * 100.0, 0.0); }

	/** Starts reading. Places and the straight roads used when the network file is missing come from the data subsystem, on the game thread. */
	static TFuture<TSharedPtr<FBCMapData>> Load(UBCDataSubsystem* Data);

	const FBCMapPlace* FindPlace(FName Id) const { return Places.FindByPredicate([Id](const FBCMapPlace& Place) { return Place.Id == Id; }); }
	/** The town somebody stands in, or null. */
	const FBCMapPlace* FindTown(const FVector2f& Map) const;
	/** The street under the feet, or empty. */
	FString FindStreet(const FVector2f& Map) const;
};

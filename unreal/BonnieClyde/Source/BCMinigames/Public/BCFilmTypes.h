#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "BCFilmTypes.generated.h"

class APawn;

/** Somebody in a picture. */
USTRUCT()
struct FBCFilmPerson
{
	GENERATED_BODY()

	/** Cast id or resident id; none for a stranger. */
	UPROPERTY() FName Id;
	/** Sharp enough, large enough, turned this way and not masked. */
	UPROPERTY() bool bFace = false;
	UPROPERTY() bool bGun = false;
};

/** One exposure: facts, no picture. What the camera saw is worked out by the server from where everybody stood. */
USTRUCT()
struct FBCFilmFrame
{
	GENERATED_BODY()

	/** 0 to 100: light, focus, framing. */
	UPROPERTY() uint8 Score = 0;
	UPROPERTY() TArray<FBCFilmPerson> People;
	UPROPERTY() FName CarModel;
	/** Only when it can be read. */
	UPROPERTY() FName Plate;
	/** From locations.json, or none on the open road. */
	UPROPERTY() FName Place;
	UPROPERTY() FVector_NetQuantize At = FVector_NetQuantize(ForceInitToZero);
	/** Total game hours. */
	UPROPERTY() float Hours = 0.f;
};

USTRUCT()
struct FBCFilmRoll
{
	GENERATED_BODY()

	UPROPERTY() int32 Id = 0;
	/** Cast id of whoever took them; none for a stranger. */
	UPROPERTY() FName By;
	UPROPERTY() TArray<FBCFilmFrame> Frames;
	UPROPERTY() bool bDeveloped = false;
	/** 0 clear to 100 black: light, or too long in the tray. */
	UPROPERTY() uint8 Fog = 0;

	int32 Quality(int32 Frame) const { return Frames.IsValidIndex(Frame) ? Frames[Frame].Score * (100 - FMath::Min<int32>(Fog, 100)) / 100 : 0; }
	bool Prints(int32 Frame) const { return Quality(Frame) >= 14; }
};

/** What somebody behind a counter has made of the pictures. Never sent to anybody. */
UENUM()
enum class EBCFilmClerk : uint8 { NotSeen, Quiet, Called, Kept, Talked };

/** A roll that has been left with somebody. */
USTRUCT()
struct FBCFilmOrder
{
	GENERATED_BODY()

	UPROPERTY() int32 Roll = 0;
	/** Id of the building or place, as BCInteraction has it. */
	UPROPERTY() FName Place;
	UPROPERTY() float ReadyAt = 0.f;
	/** Collected, but the count was short. */
	UPROPERTY() bool bShort = false;

	UPROPERTY(NotReplicated) FName Keeper;
	UPROPERTY(NotReplicated) FName Cast;
	UPROPERTY(NotReplicated) EBCFilmClerk Clerk = EBCFilmClerk::NotSeen;
	UPROPERTY(NotReplicated) bool bTrusted = false;
	/** When they are looked at; when somebody comes for them, or for the one that was kept. */
	UPROPERTY(NotReplicated) float SeenAt = 0.f;
	UPROPERTY(NotReplicated) float ComesAt = 0.f;
	UPROPERTY(NotReplicated) bool bSeized = false;
	UPROPERTY(NotReplicated) bool bStalled = false;
	/** The picture that was kept. */
	UPROPERTY(NotReplicated) int32 Missing = -1;
};

/** Something the law has and has not looked at yet. */
USTRUCT()
struct FBCFilmEvidence
{
	GENERATED_BODY()

	UPROPERTY() FName Item;
	UPROPERTY() FVector Shelf = FVector::ZeroVector;
	UPROPERTY() FName Found;
	UPROPERTY() float Due = 0.f;
	/** It lies in a sack on that shelf and can be stolen back. Otherwise somebody carries it. */
	UPROPERTY() bool bInSack = false;
	/** The story of a mission prints its own paper. */
	UPROPERTY() bool bNoNews = false;
};

/** A story that is printed once the picture itself has reached the newspaper. */
USTRUCT()
struct FBCFilmNews
{
	GENERATED_BODY()

	UPROPERTY() int32 Note = 0;
	UPROPERTY() FName Paper;
	UPROPERTY() FName Town;
	UPROPERTY() FString Headline;
	UPROPERTY() FString Body;
	UPROPERTY() float Until = 0.f;
};

/** On the floor, or on a wall. */
USTRUCT()
struct FBCFilmPlaced
{
	GENERATED_BODY()

	UPROPERTY() FName Item;
	UPROPERTY() FVector At = FVector::ZeroVector;
	UPROPERTY() float Yaw = 0.f;
	/** A hideout, for what is pinned up. */
	UPROPERTY() FName Place;
	UPROPERTY() float Hours = 0.f;
	UPROPERTY() bool bPinned = false;
	/** This session only. */
	TWeakObjectPtr<AActor> Thing;
};

/** A passer-by who took a picture of the crew. */
USTRUCT()
struct FBCFilmSnapper
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<APawn> Person = nullptr;
	UPROPERTY() int32 Roll = 0;
	UPROPERTY(NotReplicated) FVector At = FVector::ZeroVector;
	/** The newspaper has it from then on. */
	UPROPERTY(NotReplicated) float Due = 0.f;
};

/** Everything there is to save. Server only. */
USTRUCT()
struct FBCFilmArchive
{
	GENERATED_BODY()

	/** Names the pictures of this game on the disk of each player. */
	UPROPERTY() FString Stamp;
	UPROPERTY() int32 LastRoll = 0;
	UPROPERTY() TArray<FBCFilmRoll> Rolls;
	UPROPERTY() TArray<FBCFilmOrder> Orders;
	UPROPERTY() TArray<FBCFilmEvidence> Evidence;
	UPROPERTY() TArray<FBCFilmNews> News;
	UPROPERTY() TArray<FBCFilmPlaced> Placed;
	UPROPERTY() TArray<FBCFilmSnapper> Snappers;
	/** The roll of st_15_the_cigar, which stays in Joplin with everything else. 0: none, or already found. */
	UPROPERTY() int32 JoplinRoll = 0;
};

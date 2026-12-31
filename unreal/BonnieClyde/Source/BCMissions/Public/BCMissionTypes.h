#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "Interfaces/BCCombatInterface.h"
#include "BCMissionTypes.generated.h"

/** Guns that wait for their owner. */
struct FBCOwedWeapons
{
	FName CastId;
	TArray<FBCLoadoutEntry> Loadout;
	FName Equipped;
};

class AActor;
class APlayerState;

/** Everything here is replicated on the run or on the missions component. Data that every machine has in its files is not. */

UENUM(BlueprintType)
enum class EBCRunPhase : uint8
{
	/** People are being moved to where it begins. */
	Preparing,
	Playing,
	/** Everybody chooses: again from the checkpoint, or give up. */
	Failed,
	/** The result is on the screen. */
	Passed,
	Over
};

UENUM(BlueprintType)
enum class EBCMarkerKind : uint8
{
	Goal,
	Person,
	Vehicle,
	Pickup,
	Danger,
	/** A gate of a race. */
	Gate
};

/** Where the task is. The actor may not exist on a machine far away: then Position is used, refreshed about once a second. */
USTRUCT()
struct FBCMissionMarker
{
	GENERATED_BODY()

	UPROPERTY() FName Key;
	UPROPERTY() TObjectPtr<AActor> Actor = nullptr;
	UPROPERTY() FVector_NetQuantize Position = FVector_NetQuantize(ForceInitToZero);
	/** Metres; 0 for a point. */
	UPROPERTY() uint8 Radius = 0;
	UPROPERTY() EBCMarkerKind Kind = EBCMarkerKind::Goal;
	UPROPERTY() FString Label;

	bool operator==(const FBCMissionMarker& Other) const
	{
		return Key == Other.Key && Actor == Other.Actor && Radius == Other.Radius && Kind == Other.Kind && Label == Other.Label && Position == Other.Position;
	}
};

/** Something members can do to a person or a car that belongs to the mission. */
USTRUCT()
struct FBCMissionUse
{
	GENERATED_BODY()

	UPROPERTY() uint8 Id = 0;
	UPROPERTY() TObjectPtr<AActor> Actor = nullptr;
	UPROPERTY() FString Label;
	UPROPERTY() float Hold = 0.f;
	UPROPERTY() float Range = 250.f;
};

/** A second task, for friends who are not busy with the first. */
USTRUCT()
struct FBCMissionFriendJob
{
	GENERATED_BODY()

	UPROPERTY() FString Task;
	UPROPERTY() FName Who;
	/** Not for whoever plays this one: Clyde does not wash cups for people he has not met yet. */
	UPROPERTY() FName Not;
	UPROPERTY() FVector_NetQuantize Place = FVector_NetQuantize(ForceInitToZero);
	UPROPERTY() uint8 Party = 2;
	UPROPERTY() bool bWatch = false;
	UPROPERTY() bool bDone = false;
	/** Who stands at the post now. */
	UPROPERTY() TArray<TObjectPtr<APlayerState>> There;
};

/** The line being spoken. */
USTRUCT()
struct FBCMissionSpeech
{
	GENERATED_BODY()

	/** 0: nothing was said yet. */
	UPROPERTY() uint16 Serial = 0;
	UPROPERTY() FName Speaker;
	/** As shown. Empty for a narrator. */
	UPROPERTY() FString Name;
	UPROPERTY() FString Text;
	UPROPERTY() TObjectPtr<AActor> Actor = nullptr;
	/** Server time. A moment ahead when friends listen, so that all hear it at once. */
	UPROPERTY() float Start = 0.f;
	/** Of the recording, when there is one. */
	UPROPERTY() float Duration = 0.f;
	UPROPERTY() bool bVoiced = false;
};

/** One shot, with places already looked up by the server. Camera movement and lenses are worked out on each machine. */
USTRUCT()
struct FBCMissionShot
{
	GENERATED_BODY()

	/** Actor the camera stands by, or null for a fixed point. */
	UPROPERTY() TObjectPtr<AActor> At = nullptr;
	UPROPERTY() TObjectPtr<AActor> Look = nullptr;
	/** On the ground. The place of the actor when the scene began, for machines that do not have it. */
	UPROPERTY() FVector_NetQuantize10 AtPosition = FVector_NetQuantize10(ForceInitToZero);
	UPROPERTY() FVector_NetQuantize10 LookPosition = FVector_NetQuantize10(ForceInitToZero);
	/** Extra height the data asks for at the point looked at. */
	UPROPERTY() float LookUp = 0.f;
	UPROPERTY() FVector_NetQuantize10 From = FVector_NetQuantize10(ForceInitToZero);
	UPROPERTY() FVector_NetQuantize10 Move = FVector_NetQuantize10(ForceInitToZero);
	/** Vertical, degrees. */
	UPROPERTY() float Fov = 40.f;
	UPROPERTY() float Duration = 4.f;
};

USTRUCT()
struct FBCMissionScene
{
	GENERATED_BODY()

	/** 0 when there is no scene. Every scene of a run has its own number. */
	UPROPERTY() uint16 Serial = 0;
	UPROPERTY() float Start = 0.f;
	UPROPERTY() TArray<FBCMissionShot> Shots;
	/** Who sees it through the camera. Others keep playing and only hear it. */
	UPROPERTY() TArray<TObjectPtr<APlayerState>> Viewers;
	/** Of these, who has nothing to say in it and would rather walk about beside it. They hear it, and nobody can hurt them. */
	UPROPERTY() TArray<TObjectPtr<APlayerState>> Away;
	UPROPERTY() FString Title;
	UPROPERTY() FName Flash;
	UPROPERTY() FName Fade;
	UPROPERTY() FName Ambient;

	float GetLength() const
	{
		float Sum = 0.f;
		for (const FBCMissionShot& Shot : Shots)
		{
			Sum += Shot.Duration;
		}
		return Sum;
	}
};

UENUM(BlueprintType)
enum class EBCBallotKind : uint8
{
	None,
	Choice,
	/** Option 0 tries again, option 1 gives up. */
	Retry,
	/** Option 0 lets the time pass until the hour of the next stage, option 1 goes on now. */
	Wait
};

USTRUCT()
struct FBCMissionVote
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<APlayerState> Player = nullptr;
	UPROPERTY() uint8 Option = 0;
};

USTRUCT()
struct FBCMissionBallot
{
	GENERATED_BODY()

	UPROPERTY() EBCBallotKind Kind = EBCBallotKind::None;
	/** Votes for an older question are thrown away. */
	UPROPERTY() uint16 Serial = 0;
	/** Choice: whose answer counts. The others give advice, which decides only when the time is up. */
	UPROPERTY() TObjectPtr<APlayerState> Decider = nullptr;
	UPROPERTY() FString Question;
	UPROPERTY() TArray<FString> Options;
	UPROPERTY() TArray<FBCMissionVote> Votes;
	/** Server time, 0 for no limit. */
	UPROPERTY() float End = 0.f;
};

/** What the result page shows. */
USTRUCT()
struct FBCMissionResult
{
	GENERATED_BODY()

	UPROPERTY() float Seconds = 0.f;
	UPROPERTY() int32 Cents = 0;
	UPROPERTY() uint8 Kills = 0;
	/** One bit per medal in the data. */
	UPROPERTY() uint8 Medals = 0;
	/** Who was hurt: "unhurt" is a medal for each of them alone. */
	UPROPERTY() TArray<FName> Hurt;
	UPROPERTY() FString Text;
};

/** A mission that is behind us. */
USTRUCT()
struct FBCMissionRecord
{
	GENERATED_BODY()

	UPROPERTY() FName Id;
	UPROPERTY() FName Ending;
	UPROPERTY() uint8 Medals = 0;
	UPROPERTY() uint16 BestSeconds = 0;
};

/** Work that can be had now. */
USTRUCT()
struct FBCMissionOffer
{
	GENERATED_BODY()

	UPROPERTY() FName Id;
	UPROPERTY() FVector_NetQuantize Position = FVector_NetQuantize(ForceInitToZero);
	/** The one who gives it, while they have a body. */
	UPROPERTY() TObjectPtr<AActor> Giver = nullptr;
	/** Why not now: empty, or a short sentence. */
	UPROPERTY() FString Refusal;

	bool operator==(const FBCMissionOffer& Other) const
	{
		return Id == Other.Id && Position == Other.Position && Giver == Other.Giver && Refusal == Other.Refusal;
	}
};

#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "UObject/Interface.h"
#include "BCMinigamesInterface.generated.h"

class AActor;
class APawn;
class APlayerController;
class APlayerState;
class FJsonObject;

/**
 * Safe cracking, cards, races and the rest, for missions, the economy and the law.
 *
 *   if (IBCMinigameService* Games = IBCMinigameService::Get(this))
 *   {
 *       FBCMinigameRequest Request;
 *       Request.Game = EBCMinigame::SafeCrack;
 *       Request.Players.Add(Pawn);
 *       Request.Target = Safe;
 *       Request.Difficulty = 2;
 *       Games->StartMinigame(Request, FBCMinigameDone::CreateUObject(this, &UMyThing::OnSafeDone));
 *   }
 */

UENUM(BlueprintType)
enum class EBCMinigame : uint8
{
	None,
	SafeCrack,
	LockPick,
	HotWire,
	Poker,
	Dice,
	ArmWrestle,
	Race,
	ShootingGallery,
	Fishing,
	Photo,
	Sax,
	Poem,
	/** A roll of film by red light. Item: the roll. Started by the film itself, not by a mission. */
	Develop
};

/** Somebody the computer plays. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCMinigameOpponent
{
	GENERATED_BODY()

	/** Resident or mission id. A person with this id or name within 40 m sits down; without one the seat has no body. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") FName Id;
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") FString Name;
	/** 0 to 1. Negative takes it from the difficulty. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") float Skill = -1.f;
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") TObjectPtr<APawn> Pawn = nullptr;
	/** When set and nobody was found, a person with this look is made for the length of the game. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") FName Look;
};

USTRUCT(BlueprintType)
struct BCCORE_API FBCMinigameRequest
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Minigame") EBCMinigame Game = EBCMinigame::None;
	/** At least one player. The first decides where the game is when there is no target. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") TArray<TObjectPtr<APawn>> Players;
	/** The safe, the door, the car, the person to photograph. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") TObjectPtr<AActor> Target = nullptr;
	/** Used when bPlaced: middle of the table, front of the safe (X out of the door), firing line (X down the range). */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") FTransform Transform;
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") bool bPlaced = false;
	/** False when a table and chairs stand there already. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") bool bNeedsFurniture = true;
	/** Chairs around the table, evenly spaced; the first is opposite the X axis when there are fewer than eight. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") int32 Chairs = 8;
	/** 1 easy to 5. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") int32 Difficulty = 1;
	/** Seconds; 0 for no limit. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") float TimeLimit = 0.f;
	/** Shown at the top, such as "Whitlock's study safe". */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") FString Label;
	/** Friends nearby may sit down too. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") bool bOpen = true;

	/** Cards, dice, arm wrestling, races. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") TArray<FBCMinigameOpponent> Opponents;
	/** Cents: what each player puts on the table. Who has less plays the rest on credit, paid back from winnings first. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") int64 Stake = 0;
	/** False refuses players who cannot pay the whole stake. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") bool bCredit = true;
	/** Hands or throws; 0 plays until people leave. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") int32 Rounds = 0;
	/** Poker: goes on until one side has nothing left. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") bool bToTheEnd = false;
	/** 0 to 1: how often the opponents cheat. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") float Edge = 0.f;

	/** Song, poem theme, kind of target, fish, race mode or photograph subject. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") FName Variant;
	/** Weapon of the shooting gallery, or the roll of film to develop. Photography: own_film exposes the film in the player's own camera. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") FName Item;
	/** Targets, fish or poem lines. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") int32 Count = 0;
	/** Beats per minute of a song; 0 as written. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") float Tempo = 0.f;
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") FString Title;
	/** A text to learn and say, instead of writing one. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") TArray<FString> Lines;

	/** Poem: the words will not keep still. For fever and drink. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") bool bScramble = false;

	/** Race: the gates in order, world space. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") TArray<FVector> Points;
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") int32 Laps = 1;
	/** Vehicle models of the rivals. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") TArray<FName> Rivals;
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") bool bOnFoot = false;
};

USTRUCT(BlueprintType)
struct BCCORE_API FBCMinigamePlayerResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Minigame") TObjectPtr<APlayerState> Player = nullptr;
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") bool bWon = false;
	/** 0 to 1. */
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") float Score = 0.f;
	/** Cents won or lost. Already paid. */
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") int64 Money = 0;
};

USTRUCT(BlueprintType)
struct BCCORE_API FBCMinigameResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Minigame") EBCMinigame Game = EBCMinigame::None;
	/** False when everybody walked away, lost the connection or was hurt before the end. */
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") bool bFinished = false;
	/** At least one player did it. */
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") bool bSuccess = false;
	/** Best score of a player, 0 to 1. */
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") float Score = 0.f;
	/** All players together, cents. Already paid. */
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") int64 Money = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") float Seconds = 0.f;
	/** Fish landed, targets hit, hands won. */
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") int32 Count = 0;
	/** The finished poem, or the caption of the photograph. */
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") FString Text;
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") TArray<FBCMinigamePlayerResult> Players;
};

/** A place where a game can always be played. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCMinigameSpot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Minigame") FName Id;
	/** "Sit in at the back table". */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") FString Prompt;
	/** Middle of the table or firing line, on the floor. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") FTransform Transform;
	/** Height is known. When false the floor under the player counts. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") bool bExactHeight = true;
	/** Centimetres. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") float Radius = 250.f;
	/** Open between these hours; equal for always. May cross midnight. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") float OpenHour = 0.f;
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") float CloseHour = 0.f;
	/** Players, Transform and Target are filled in when somebody starts it. */
	UPROPERTY(BlueprintReadWrite, Category = "Minigame") FBCMinigameRequest Request;
};

DECLARE_DELEGATE_OneParam(FBCMinigameDone, const FBCMinigameResult&);
DECLARE_MULTICAST_DELEGATE_OneParam(FBCMinigameFinished, const FBCMinigameResult&);

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCMinigameService : public UInterface
{
	GENERATED_BODY()
};

/** Lives on the game state, on every machine. */
class IBCMinigameService
{
	GENERATED_BODY()

public:
	/** Null before the world has started. */
	static IBCMinigameService* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const AGameStateBase* State = World ? World->GetGameState() : nullptr;
		return State ? Cast<IBCMinigameService>(State->FindComponentByInterface(UBCMinigameService::StaticClass())) : nullptr;
	}

	// ---- Server
	/**
	 * Starts at once and returns the session, or null when it cannot be played here: then Done is never called.
	 * Otherwise Done is called exactly once, also when it is broken off, unless the world ends. A player who is in another game leaves it.
	 */
	virtual AActor* StartMinigame(const FBCMinigameRequest& Request, FBCMinigameDone Done) = 0;
	/** Breaks a session off. Stakes go back. */
	virtual void CancelMinigame(AActor* Session) = 0;
	/** Understands the "minigame" stages of missions.json: the game's name and its "opts". Adds to InOut. False for an unknown game. */
	virtual bool ReadOptions(const FString& Game, const TSharedPtr<FJsonObject>& Options, FBCMinigameRequest& InOut) const = 0;
	/** Every finished or broken off game. */
	virtual FBCMinigameFinished& OnMinigameFinished() = 0;

	// ---- Any machine
	/** The game this player is in, or null. */
	virtual AActor* FindSessionOf(const APlayerState* Player) const = 0;
	/** A table in an interior. Call it on every machine with the same Id: the place is not replicated. */
	virtual void RegisterSpot(const FBCMinigameSpot& Spot) = 0;
	virtual void UnregisterSpot(FName Id) = 0;

	// ---- Local player: asks the server
	/** Things that need no place: fishing, photography, saxophone, poem, dice. Target is optional. */
	virtual void RequestMinigame(APlayerController* Player, EBCMinigame Game, AActor* Target) = 0;
	virtual void RequestLeave(APlayerController* Player) = 0;
};

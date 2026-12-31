#pragma once

#include "CoreMinimal.h"
#include "Interfaces/BCMinigamesInterface.h"
#include "BCMinigameTypes.generated.h"

class APawn;
class APlayerState;

BCMINIGAMES_API DECLARE_LOG_CATEGORY_EXTERN(LogBCMinigames, Log, All);

UENUM(BlueprintType)
enum class EBCMinigamePhase : uint8
{
	/** Just made. */
	Setup,
	Playing,
	Won,
	Lost,
	/** Everybody left. */
	Broken
};

/** Somebody taking part: a player when Player is set, else played by the computer. */
USTRUCT(BlueprintType)
struct BCMINIGAMES_API FBCMinigameSeat
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Minigame") TObjectPtr<APlayerState> Player = nullptr;
	/** Body of a computer player. May be null. */
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") TObjectPtr<APawn> Body = nullptr;
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") FString Name;
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") bool bComputer = false;
	/** Left the game; the place can be taken again. */
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") bool bEmpty = false;
	/** Cents on the table. */
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") int64 Stack = 0;
	/** 0 to 1. */
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") float Score = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") bool bWon = false;
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") int32 Count = 0;
};

/** What every session shares with everybody near it. */
USTRUCT(BlueprintType)
struct BCMINIGAMES_API FBCMinigameShared
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Minigame") EBCMinigame Game = EBCMinigame::None;
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") EBCMinigamePhase Phase = EBCMinigamePhase::Setup;
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") TArray<FBCMinigameSeat> Seats;
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") FString Label;
	/** The last thing that happened, in words. */
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") FString Notice;
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") uint8 NoticeSerial = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") TObjectPtr<AActor> Target = nullptr;
	/** Server world time. */
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") double StartTime = 0.0;
	/** Server world time, 0 for none. */
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") double Deadline = 0.0;
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") uint8 Difficulty = 1;
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") bool bOpen = false;
	/** Server world time from which a friend can help again. */
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") double HelpAt = 0.0;
	/** Cents each player puts down. */
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") int64 BuyIn = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") uint8 Chairs = 8;
	/** Hands or throws; 0 for no end. */
	UPROPERTY(BlueprintReadOnly, Category = "Minigame") int32 Rounds = 0;
};

/** One decision of a player: a request, checked by the server. */
USTRUCT()
struct BCMINIGAMES_API FBCMinigameAct
{
	GENERATED_BODY()

	/** Meaning depends on the game. */
	UPROPERTY() uint8 Verb = 0;
	UPROPERTY() int16 A = 0;
	UPROPERTY() int16 B = 0;
	UPROPERTY() float Value = 0.f;
	/** The player's idea of server time when the button went down. */
	UPROPERTY() double Time = 0.0;
};

/** Where the hands are, twenty times a second, unreliable: only the newest counts. */
USTRUCT()
struct BCMINIGAMES_API FBCMinigameStick
{
	GENERATED_BODY()

	/** -100 to 100, or a dial position. */
	UPROPERTY() int8 X = 0;
	UPROPERTY() int8 Y = 0;
	UPROPERTY() uint8 Buttons = 0;
	/** Hundredths of a second since the session's StartTime, for games that keep time. */
	UPROPERTY() int32 Clock = 0;
};

/** Something only one player may know: a hand of cards, what the fingers feel right here. */
USTRUCT()
struct BCMINIGAMES_API FBCMinigameSecret
{
	GENERATED_BODY()

	UPROPERTY() uint8 Kind = 0;
	UPROPERTY() uint8 Serial = 0;
	UPROPERTY() TArray<uint8> Data;
};

/** One frame of keyboard, mouse or gamepad, read by the player component. */
struct FBCMinigameInput
{
	/** Keys or left stick, -1 to 1, up and right positive. */
	FVector2D Stick = FVector2D::ZeroVector;
	/** Mouse movement or right stick, in degrees this frame, up and right positive. */
	FVector2D Drag = FVector2D::ZeroVector;
	/** Mouse wheel notches. */
	float Wheel = 0.f;
	bool bPrimary = false;
	bool bPrimaryPressed = false;
	bool bPrimaryReleased = false;
	bool bSecondary = false;
	bool bSecondaryPressed = false;
	bool bLeft = false;
	bool bRight = false;
	bool bUp = false;
	bool bDown = false;
	bool bPrevious = false;
	bool bNext = false;
	bool bCancel = false;
	bool bGamepad = false;
};

/** What the game takes away from the player's normal controls. */
enum class EBCMinigameHold : uint8
{
	/** Nothing: races and shooting. */
	Free,
	/** May look around but not walk or shoot. */
	Look,
	/** Hands and eyes on the table. */
	Full
};

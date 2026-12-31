#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "BCMinigameSettings.generated.h"

/** Config/DefaultBCMinigames.ini */
UCLASS(config = BCMinigames, defaultconfig, meta = (DisplayName = "BC Minigames"))
class BCMINIGAMES_API UBCMinigameSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** A UWorldSubsystem that implements IBCWaterProviderInterface. */
	UPROPERTY(config, EditAnywhere, Category = "Classes", meta = (MetaClass = "/Script/Engine.WorldSubsystem"))
	FSoftClassPath WaterProviderClass;

	/** Opens the game with the wires by itself when a player sits in a car without keys. Off: the first person who played had no idea what it wanted. The car starts by itself instead. */
	UPROPERTY(config, EditAnywhere, Category = "Play") bool bAutoHotWire = false;
	/** Reads the Interact key for spots and tables. Turn it off when BCInteraction calls the service instead. */
	UPROPERTY(config, EditAnywhere, Category = "Play") bool bOwnInteractKey = true;
	/** Centimetres a player may move away before leaving the game. Races have no limit. */
	UPROPERTY(config, EditAnywhere, Category = "Play") float LeaveRadius = 450.f;
	/** Seconds the last picture stays after the end. */
	UPROPERTY(config, EditAnywhere, Category = "Play") float EndSeconds = 5.f;

	/** Seconds per decision at a table. */
	UPROPERTY(config, EditAnywhere, Category = "Tables") float TurnSeconds = 30.f;
	/** A person who lost this many stakes to players goes home until the next day. */
	UPROPERTY(config, EditAnywhere, Category = "Tables") int32 OpponentStakesPerDay = 4;
	/** Dealt hands per decision of a computer player. More is a better judge of cards and slower. */
	UPROPERTY(config, EditAnywhere, Category = "Tables") int32 PokerSamples = 160;

	/** How wide the gates of a safe or lock can be felt; 1 is as designed. */
	UPROPERTY(config, EditAnywhere, Category = "Locks") float FeelWidth = 1.f;

	/** Longest delay, in seconds, that is allowed for when an answer depends on the moment it was given. */
	UPROPERTY(config, EditAnywhere, Category = "Net") float MaxLagAllowance = 0.35f;
	/** Requests per second from one player. */
	UPROPERTY(config, EditAnywhere, Category = "Net") int32 MaxRequestsPerSecond = 15;

	static const UBCMinigameSettings& Get() { return *GetDefault<UBCMinigameSettings>(); }
};

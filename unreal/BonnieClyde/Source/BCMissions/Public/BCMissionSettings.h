#pragma once

#include "Engine/DeveloperSettings.h"
#include "BCMissionSettings.generated.h"

class UBCMissionLook;

/** Tuning. Project Settings, Game, BC Missions; saved in DefaultGame.ini. Lengths in metres, times in seconds. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "BC Missions"))
class BCMISSIONS_API UBCMissionSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return FName(TEXT("Game")); }
	static const UBCMissionSettings& Get() { return *GetDefault<UBCMissionSettings>(); }

	/** Made by Content/Python/bc/missions.py. Without it the built-in looks are used. */
	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<UBCMissionLook> Look = TSoftObjectPtr<UBCMissionLook>(FSoftObjectPath(TEXT("/Game/Generated/Missions/DA_MissionLook.DA_MissionLook")));

	/** Friends this close when somebody starts a mission are in it from the first second. Everybody else gets an invitation. */
	UPROPERTY(Config, EditAnywhere, Category = "Crew") float StartRadius = 60.f;
	/** Missions running at once. A second one never touches the clock or the weather. */
	UPROPERTY(Config, EditAnywhere, Category = "Crew") int32 MaxMissions = 2;
	/** Each member gets the reward times (1 + this * (members - 1)) / members. */
	UPROPERTY(Config, EditAnywhere, Category = "Crew") float ShareBonus = 0.6f;
	/** Extra hostile people per member above the first, as a share of a group or wave. */
	UPROPERTY(Config, EditAnywhere, Category = "Crew") float ExtraEnemies = 0.22f;

	/** Side jobs on the map at the same time. The story does not count. Not in the small game. */
	UPROPERTY(Config, EditAnywhere, Category = "Offers") int32 MaxOffers = 6;
	/** A job that nobody has taken for so many lived hours makes room, if others are waiting. It comes back later. */
	UPROPERTY(Config, EditAnywhere, Category = "Offers") float OfferHours = 72.f;

	/** After the first vote the others have this long. */
	UPROPERTY(Config, EditAnywhere, Category = "Votes") float VoteSeconds = 15.f;
	/** Nobody has to answer a question at once, but the game goes on after this. Only with two or more members. */
	UPROPERTY(Config, EditAnywhere, Category = "Votes") float VoteLongest = 45.f;
	UPROPERTY(Config, EditAnywhere, Category = "Votes") float RetrySeconds = 30.f;

	/** Pause before a story mission that begins by itself. */
	UPROPERTY(Config, EditAnywhere, Category = "Story") float ChainSeconds = 45.f;
	UPROPERTY(Config, EditAnywhere, Category = "Story") float FirstSeconds = 3.f;
	/** After a chapter or another mission nothing big happens by itself for this long. */
	UPROPERTY(Config, EditAnywhere, Category = "Story") float RestSeconds = 75.f;
	/** After an encounter, a night's sleep, a chase or a cell. */
	UPROPERTY(Config, EditAnywhere, Category = "Story") float ShortRestSeconds = 45.f;
	/** After "Not yet". */
	UPROPERTY(Config, EditAnywhere, Category = "Story") float PostponeSeconds = 900.f;

	/** People and cars of a mission appear when a player is this close to their place. */
	UPROPERTY(Config, EditAnywhere, Category = "World") float WakeDistance = 230.f;
	/** Leftovers of a mission disappear when nobody is this close and nobody sees them. */
	UPROPERTY(Config, EditAnywhere, Category = "World") float CleanDistance = 90.f;
	UPROPERTY(Config, EditAnywhere, Category = "World") float CleanSeconds = 240.f;

	/** Members further than this from a scene do not get its camera. */
	UPROPERTY(Config, EditAnywhere, Category = "Scenes") float SceneDistance = 180.f;
	/** Seconds per letter of a spoken line, and the shortest and longest line. */
	UPROPERTY(Config, EditAnywhere, Category = "Scenes") float LetterSeconds = 0.058f;
	UPROPERTY(Config, EditAnywhere, Category = "Scenes") float LineMin = 1.7f;
	UPROPERTY(Config, EditAnywhere, Category = "Scenes") float LineMax = 9.f;

	/** Seconds of full sight at 10 m before a guard is sure. */
	UPROPERTY(Config, EditAnywhere, Category = "Stealth") float DetectSeconds = 1.1f;
	UPROPERTY(Config, EditAnywhere, Category = "Stealth") float DetectDistance = 32.f;

	/** Quiet minutes between encounters for one group of players. */
	UPROPERTY(Config, EditAnywhere, Category = "Encounters") float EncounterMinMinutes = 5.f;
	UPROPERTY(Config, EditAnywhere, Category = "Encounters") float EncounterMaxMinutes = 11.f;
	/** Players this close to each other are one group. */
	UPROPERTY(Config, EditAnywhere, Category = "Encounters") float GroupDistance = 220.f;
	UPROPERTY(Config, EditAnywhere, Category = "Encounters") float EncounterNear = 90.f;
	UPROPERTY(Config, EditAnywhere, Category = "Encounters") float EncounterFar = 210.f;
	/** An encounter nobody goes to ends after this. */
	UPROPERTY(Config, EditAnywhere, Category = "Encounters") float EncounterIdleSeconds = 240.f;
};

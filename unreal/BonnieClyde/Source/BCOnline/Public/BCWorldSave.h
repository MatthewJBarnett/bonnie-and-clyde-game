#pragma once

#include "CoreMinimal.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "BCWorldSave.generated.h"

class ABCPlayerState;
class APawn;
class UWorld;

/** Everything one player has, stored as one section of the saved game. */
USTRUCT()
struct FBCPlayerSave
{
	GENERATED_BODY()

	UPROPERTY() FString Name;
	/** Typed by the player. Not set in older saves: their names may be those of computers and are not shown. */
	UPROPERTY() bool bNamed = false;
	UPROPERTY() FName CastId;
	/** False until the player has had a character. */
	UPROPERTY() bool bHasBody = false;
	UPROPERTY() FBCCharacterRecord Body;
	UPROPERTY() TArray<FBCLoadoutEntry> Loadout;
	UPROPERTY() FName Equipped;
	UPROPERTY() bool bHolstered = true;
	/** Cents. */
	UPROPERTY() int64 Money = 0;
	/** Sacks on the back. */
	UPROPERTY() TArray<FBCBagContents> Bags;
	/** The car they sit in, by its plate, and the seat. */
	UPROPERTY() FString Plate;
	UPROPERTY() int32 Seat = INDEX_NONE;
	/** Who goes with somebody who plays alone: their guns, clothes and wounds. Not in older saves. */
	UPROPERTY() bool bHasPartner = false;
	UPROPERTY() FBCCharacterRecord PartnerBody;
	UPROPERTY() TArray<FBCLoadoutEntry> PartnerLoadout;
	UPROPERTY() FName PartnerEquipped;
	/** From modules that implement IBCSaveable. */
	UPROPERTY() TMap<FString, FString> Extra;
	UPROPERTY() TMap<FString, int32> ExtraVersions;
};

USTRUCT()
struct FBCVehicleSaveList
{
	GENERATED_BODY()

	UPROPERTY() TArray<FBCVehicleRecord> Vehicles;
};

USTRUCT()
struct FBCLooseBag
{
	GENERATED_BODY()

	UPROPERTY() FVector Location = FVector::ZeroVector;
	UPROPERTY() FBCBagContents Contents;
	/** The car it lies in. Empty on the ground, and in older saves. */
	UPROPERTY() FString Plate;
};

USTRUCT()
struct FBCLooseBagList
{
	GENERATED_BODY()

	UPROPERTY() TArray<FBCLooseBag> Bags;
};

struct FBCSaveSection
{
	int32 Version = 1;
	FString Text;
};

/**
 * One saved game: a few facts and named sections of text. The same thing goes to disk and to the players who may have to take over,
 * the latter as a patch with only the sections that changed. Sections nobody knows (a module that is switched off) are kept.
 */
struct FBCWorldSave
{
	/** Raise it when the layout of this structure changes, and read older ones in BCWorldSave.cpp. */
	static constexpr int32 Format = 1;
	/** Raise it when something in a module is written or meant differently, although the layout stays: the file as it was is then kept once beside the new one, as .before. */
	static constexpr int32 Edition = 1;

	FString GameId;
	FString Code;
	/** Known to the crew only: proves that a machine which claims to continue the game was in it. */
	FString Secret;
	/** Goes up by one with every new host. */
	int32 Generation = 1;
	FString Title;
	/** Unix time. */
	int64 SavedAt = 0;
	double Seconds = 0.0;
	bool bFromAnotherHost = false;
	TArray<FString> Players;
	/** By name. Those of players are called player:<id>. */
	TMap<FName, FBCSaveSection> Sections;
	/** Only in patches. */
	TArray<FName> Removed;

	bool IsValid() const { return !GameId.IsEmpty(); }
};

enum class EBCSaveResult : uint8
{
	Ok,
	Missing,
	Damaged,
	/** Written by a newer version of the game. */
	TooNew
};

namespace BCSave
{
	/** Largest unpacked size that is accepted from a file or from another machine. */
	constexpr int32 MaxBytes = 8 * 1024 * 1024;
	/** The section with the name of the map the game is played on. */
	inline const FName MapSection(TEXT("map"));
	/** "town" for the small game of one town, "full" for the whole one. */
	inline const FName KindSection(TEXT("kind"));
	/** Who may join, as the number of EBCJoinAccess. Continued in the same way. Older saves do not have it: alone. */
	inline const FName AccessSection(TEXT("access"));
	/** Only in a copy in which a finished mission is played again: "st_05_guitar_strings,3", with the size of the crew. Such a world is never written to disk. */
	inline const FName ReplaySection(TEXT("replay"));
	/** FBCWorldSave::Edition as text. Older saves do not have it. */
	inline const FName EditionSection(TEXT("edition"));
	/** Older saves name no map: they are of the town. */
	FString GetMap(const FBCWorldSave& Save);
	/** For the list of saved games. */
	FString GetPlace(const FBCWorldSave& Save);

	bool Pack(const FBCWorldSave& Save, TArray<uint8>& Out);
	EBCSaveResult Unpack(const TArray<uint8>& Bytes, FBCWorldSave& Out);

	uint32 HashSection(const FBCSaveSection& Section);
	/** What somebody who has Known still needs. False when nothing changed. Without bTalk: what people know, plan and tell each other waits for another time. */
	bool MakePatch(const FBCWorldSave& Now, const TMap<FName, uint32>& Known, FBCWorldSave& OutPatch, TMap<FName, uint32>& OutKnown, bool bTalk = true);
	void ApplyPatch(FBCWorldSave& Base, FBCWorldSave&& Patch);

	/** Writes beside the old file first, so that a crash never leaves half a save; the one before is kept as .old. */
	bool WriteFile(const FString& Path, const FBCWorldSave& Save);
	/** Falls back to the .old file when the newest is damaged. */
	EBCSaveResult ReadFile(const FString& Path, FBCWorldSave& Out);

	// ---- Server: between the world and a save
	/** All sections except the players'. Waiting: vehicles of the loaded save that are not back in the world yet. */
	void CaptureWorld(UWorld* World, const TArray<FBCVehicleRecord>& Waiting, const TArray<FBCLooseBag>& WaitingBags, FBCWorldSave& InOut);
	/** The first half of it, one module after the other, until Seconds are over. Next: 0 to begin with. True when all have been read. */
	bool CaptureModules(UWorld* World, FBCWorldSave& InOut, int32& Next, double Seconds);
	/** Seconds that the slowest module has needed since the program started. */
	double GetSlowestPart();
	/** The second half, always in one go: clock, cars, sacks, stashes, missions. */
	void CaptureThings(UWorld* World, const TArray<FBCVehicleRecord>& Waiting, const TArray<FBCLooseBag>& WaitingBags, FBCWorldSave& InOut);
	/** Vehicles and the sacks in them are returned, not created: they must wait for the ground under them. */
	void ApplyWorld(UWorld* World, const FBCWorldSave& Save, TArray<FBCVehicleRecord>& OutVehicles, TArray<FBCLooseBag>& OutBags);
	/** What could not be read, in words for the player: "the jobs". Asked for once, then forgotten. */
	TArray<FString> TakeTrouble();
	/** What was in a file against what the world says after loading it. Names the first differences. */
	FString Compare(const FBCWorldSave& Was, const FBCWorldSave& Is, int32& OutDifferent);
	/** Pawn may be null: then what Out says about the body stays. */
	void CapturePlayer(const ABCPlayerState* Player, APawn* Pawn, FBCPlayerSave& Out);
	/** Weapons, health, clothes, position. bPlace moves the body to where it was. */
	void ApplyBody(APawn* Pawn, const FBCPlayerSave& Save, bool bPlace, bool bBags);
	/** The same for the partner, who stays where they stand. */
	void ApplyPartner(APawn* Partner, const FBCPlayerSave& Save);
	void ApplyExtras(ABCPlayerState* Player, const FBCPlayerSave& Save);

	FName PlayerSection(const FString& Id);
	bool IsPlayerSection(FName Name);
	bool ReadPlayer(const FBCWorldSave& Save, const FString& Id, FBCPlayerSave& Out);
	void WritePlayer(FBCWorldSave& Save, const FString& Id, const FBCPlayerSave& Player);

	/**
	 * On the machine that takes over: the copy it holds is some seconds old, but it has seen the crew, the money, the clock and nearby cars until the end.
	 * Ids: player id in the world to id in the save.
	 */
	void FreshenFromClientWorld(UWorld* World, const TMap<int32, FString>& Ids, FBCWorldSave& InOut);

	APawn* GetPerson(const APlayerState* Player);
	FString Describe(const UWorld* World);
}

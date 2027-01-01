#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "BCOnlineSettings.generated.h"

/** Config/DefaultBCOnline.ini */
UCLASS(config = BCOnline, defaultconfig, meta = (DisplayName = "BC Online"))
class BCONLINE_API UBCOnlineSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	static const UBCOnlineSettings& Get() { return *GetDefault<UBCOnlineSettings>(); }

	/** The world that is loaded when hosting. */
	UPROPERTY(config, EditAnywhere, Category = "Hosting") FString Map = TEXT("/Game/Generated/Slice/L_Grapevine");
	/** Play on the whole map. The switch -BCWholeMap does the same. Never decided by what lies on the disk. */
	UPROPERTY(config, EditAnywhere, Category = "Hosting") bool bWholeMap = false;
	/** The whole map. bc/world.py writes Content/Data/world_ready.txt once enough of it stands. */
	UPROPERTY(config, EditAnywhere, Category = "Hosting") FString WorldMap = TEXT("/Game/Generated/World/BC_World");
	/** Somebody has asked for the whole map, and enough of it stands. */
	bool IsWholeMapOpen() const;
	/** Where a new game begins: Map, or WorldMap when that is open. */
	FString GetHostMap() const;
	/** A game can be played there on this computer now: the map exists, and it is the one of new games. With the whole map open, every map. */
	bool CanOpen(const FString& Wanted) const;
	/** Raise it when two builds can no longer play together although ProjectVersion is the same. */
	UPROPERTY(config, EditAnywhere, Category = "Hosting") int32 Protocol = 2;
	UPROPERTY(config, EditAnywhere, Category = "Hosting") int32 GamePort = 7777;
	/** UDP. Answers "which game has this code?" on the local network and for known addresses. */
	UPROPERTY(config, EditAnywhere, Category = "Hosting") int32 BeaconPort = 14555;
	/** Use Epic Online Services for games that are open to invited people and friends, when it is set up. */
	UPROPERTY(config, EditAnywhere, Category = "Hosting") bool bUseEpicOnlineServices = true;

	/** How long the place, the character and everything carried are kept for somebody whose line dropped. */
	UPROPERTY(config, EditAnywhere, Category = "Reconnecting") float GraceSeconds = 60.f;
	/**
	 * Silence after which the line counts as weak, and as lost. The first half minute after joining is more patient.
	 * Lost means loading the map again, so a break of ten seconds has to fit in. It must stay below ConnectionTimeout of the net driver (DefaultEngine.ini).
	 */
	UPROPERTY(config, EditAnywhere, Category = "Reconnecting") float WeakSeconds = 2.5f;
	UPROPERTY(config, EditAnywhere, Category = "Reconnecting") float LostSeconds = 14.f;
	UPROPERTY(config, EditAnywhere, Category = "Reconnecting") float LostSecondsWhileLoading = 30.f;
	/** A first try to reach the old host again before anybody takes over. */
	UPROPERTY(config, EditAnywhere, Category = "Reconnecting") float ProbeSeconds = 5.f;
	/** How long the next in line waits for a sign of the one before. */
	UPROPERTY(config, EditAnywhere, Category = "Reconnecting") float HeirPatience = 8.f;
	/** A guest stops waiting for a new host after this. */
	UPROPERTY(config, EditAnywhere, Category = "Reconnecting") float GiveUpSeconds = 90.f;
	UPROPERTY(config, EditAnywhere, Category = "Reconnecting") float ConnectSeconds = 25.f;

	/** The copy of the world that every player holds. Only what changed is sent. */
	UPROPERTY(config, EditAnywhere, Category = "Saving") float SnapshotSeconds = 10.f;
	UPROPERTY(config, EditAnywhere, Category = "Saving") float AutosaveSeconds = 60.f;
	/** Bytes a second and player for that copy. */
	UPROPERTY(config, EditAnywhere, Category = "Saving") int32 SnapshotBytesPerSecond = 8000;

	/** Name=Value, set at start if the variable exists. A scalability level or the command line still wins. */
	UPROPERTY(config, EditAnywhere, Category = "Network") TArray<FString> ConsoleVariables;
	/** How simulated people are smoothed on other machines. Seconds and centimetres. */
	UPROPERTY(config, EditAnywhere, Category = "Network") float SmoothLocationTime = 0.12f;
	UPROPERTY(config, EditAnywhere, Category = "Network") float SmoothRotationTime = 0.08f;
	UPROPERTY(config, EditAnywhere, Category = "Network") float SmoothMaxDistance = 256.f;
	UPROPERTY(config, EditAnywhere, Category = "Network") float SmoothTeleportDistance = 500.f;
};

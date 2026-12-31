#pragma once

#include "CoreMinimal.h"
#include "Interfaces/BCOnlineInterface.h"
#include "BCWorldSave.h"
#include "BCOnlineTypes.generated.h"

/** Who takes over if the host disappears, and where the others find that machine. */
USTRUCT()
struct FBCHeir
{
	GENERATED_BODY()

	UPROPERTY() FString Id;
	UPROPERTY() int32 PlayerId = 0;
	/** IP without port, as the host saw it. Empty for connections through Epic Online Services. */
	UPROPERTY() FString Address;
};

/** What a player needs to come back to this game, wherever it is hosted. Sent to its owner only: Key is a password. */
USTRUCT()
struct FBCTicket
{
	GENERATED_BODY()

	UPROPERTY() FString GameId;
	UPROPERTY() FString Code;
	UPROPERTY() FString Key;
	UPROPERTY() FString Secret;
	UPROPERTY() int32 Generation = 0;
	/** In order. The one who has played longest comes first. */
	UPROPERTY() TArray<FBCHeir> Heirs;
	/** Address is not filled in: a guest knows where it connected to. */
	UPROPERTY() FBCHeir Host;

	bool IsValid() const { return !GameId.IsEmpty() && !Key.IsEmpty(); }
};

UENUM()
enum class EBCFarewell : uint8
{
	/** The host leaves; the next in line takes over. */
	HostLeaves,
	/** The host opens another saved game. Same code. */
	HostReloads,
	/** Removed by the host. */
	Kicked
};

/** A game this computer was in, kept on disk. */
USTRUCT()
struct FBCKnownGame
{
	GENERATED_BODY()

	UPROPERTY() FBCTicket Ticket;
	/** Where it was hosted last. */
	UPROPERTY() FString Address;
	/** Unix time. */
	UPROPERTY() int64 LastSeen = 0;
	/** The line dropped or the program ended: offer to go back. */
	UPROPERTY() bool bUnfinished = false;
};

/** Saved/Online/profile.json */
USTRUCT()
struct FBCOnlineProfile
{
	GENERATED_BODY()

	UPROPERTY() FString Name;
	UPROPERTY() FName WantedCast;
	UPROPERTY() TArray<FBCKnownGame> Games;
};

/** An open game that answered a search. */
struct FBCFoundGame
{
	FString GameId;
	FString Code;
	FString HostName;
	FString Version;
	/** ip:port. For Epic Online Services empty: SessionIndex counts. */
	FString Address;
	int32 Generation = 0;
	int32 Players = 0;
	EBCJoinAccess Access = EBCJoinAccess::Invited;
	/** False while a new host is still loading the world. */
	bool bReady = true;
	/** Showed that it knows the secret of the game. */
	bool bProven = false;
	/** Index into the last session search, or none. */
	int32 SessionIndex = INDEX_NONE;
	/** FPlatformTime::Seconds */
	double SeenAt = 0.0;
};

/** How the next world is to be hosted. */
struct FBCHostPlan
{
	/** Empty sections for a new game. */
	FBCWorldSave Save;
	EBCJoinAccess Access = EBCJoinAccess::Solo;
	bool bInternet = false;
	bool bTakeover = false;
	/** This machine's own place. */
	FString HostKey;
	/** Ids of players who will follow after a change of host: their places are kept. */
	TArray<FString> Expected;

	bool IsValid() const { return Save.IsValid(); }
};

namespace BCOnline
{
	/** Public name of a player in one game, made from the secret key. */
	FString HashKey(const FString& Key);
	FString MakeKey();
	/** Five letters without those that are misread aloud. */
	FString MakeCode();
	/** What stands in a public list instead of the code: whoever knows the code finds the game, whoever reads the list does not learn the code. */
	FString HashCode(const FString& Code);
	/** In the same house, or in a private network of the players' own (100.64 to 100.127, as such programs use). With or without a port. */
	bool IsHomeAddress(const FString& Address);
	/** For the log: an address of the internet says roughly where somebody lives. */
	FString HideAddress(const FString& Address);
	/** Upper case and only valid letters; empty when it is no code. */
	FString CleanCode(const FString& Text);
	/** 1 to 16 printable characters. */
	FString CleanName(const FString& Text);
	/** Names travel in URLs, where a blank or a question mark would end them. */
	FString EncodeName(const FString& Name);
	FString DecodeName(const FString& Text);
	/** "0.1.0-2-5.8-5F3A90C2-1767168300-8E4EA3": project version, protocol, engine, a checksum of the data every machine must have alike, and the time and the first letters of the commit
	 * that was compiled. Those two come from Content/Data/build.txt, written by Scripts/build_mac.sh; 0 and "none" without it. */
	const FString& GetVersion();
	/** The same for people: "31 December, 8:05 (8E4EA3)", by the clock of Greenwich, so that it reads alike everywhere. */
	FString GetVersionText();
	/** Why two versions cannot play together, for the person at the guest's computer. */
	FString ExplainVersions(const FString& Guest, const FString& Host);
	/** Why nobody is found: this computer may not send into the home network. */
	FString ExplainBlocked();
	/** A refusal that passes by itself. */
	inline const TCHAR* const BusyText = TEXT("The host is busy. Try again in a moment.");
	/** Reply to Nonce that only the crew can make. */
	FString Prove(const FString& Secret, const FString& Nonce);
}

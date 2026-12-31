#pragma once

#include "CoreMinimal.h"

/** A recorded line: how long it takes and how loud it is on the way. The sound itself belongs to BCAudio. */
struct BCCORE_API FBCVoiceLine
{
	/** Values of loudness a second, the same as LEVELS in assets-src/audio/voices.mjs. */
	static constexpr float LevelsPerSecond = 25.f;

	float Seconds = 0.f;
	/** One letter for each value, from '0' to 'o'. */
	FString Levels;
	/** Its file: vo_<hash>, or vo_<hash>_<cast id>. */
	FName Name;
	/** Whose voice it is, when several people say these words. None: only one person ever says them. */
	FName By;

	/** 0 to 1 at this second of the recording. */
	float GetLevel(float At) const;
};

/**
 * Which lines of dialogue are recorded: Content/Data/voices.json, written by assets-src/audio/voices.mjs. The server decides by it how long a line
 * takes, also a server that has no sound, and every machine comes to the same answer. Game thread only.
 */
namespace BCVoiceLines
{
	/** FNV-1a over UTF-8, the same as assets-src/audio/line-id.mjs. */
	BCCORE_API uint32 Hash(const FString& Text);
	/** vo_ and eight hex digits; with a speaker, _ and their id behind it. */
	BCCORE_API FName GetName(const FString& Line, FName Speaker = NAME_None);
	/** This line in the voice of this person: their own recording first, then the one without a name, if it is theirs. Null: they murmur. */
	BCCORE_API const FBCVoiceLine* Find(const FString& Line, FName Speaker);
	/** The files that may be wanted for this line when these people play. */
	BCCORE_API void FindAll(const FString& Line, const TArray<FName>& Party, TArray<FName>& Out);
}

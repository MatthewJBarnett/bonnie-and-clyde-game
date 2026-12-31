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
	/** vo_ and eight hex digits. */
	BCCORE_API FName GetName(const FString& Line);
	/** Null when nobody has recorded this line. */
	BCCORE_API const FBCVoiceLine* Find(const FString& Line);
}

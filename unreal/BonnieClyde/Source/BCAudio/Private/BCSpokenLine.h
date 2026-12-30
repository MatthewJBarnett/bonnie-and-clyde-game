#pragma once

#include "CoreMinimal.h"

/** Lines of text as sound: the name of their recording, or syllables to murmur. */
namespace BCSpokenLine
{
	struct FSyllable
	{
		float Time = 0.f;
		/** 0 to 9, the number in syl_m_0. */
		int32 Vowel = 0;
		float Pitch = 1.f;
		float Volume = 1.f;
	};

	/** FNV-1a over UTF-8, the same as assets-src/audio/line-id.mjs. */
	uint32 Hash(const FString& Text);
	/** vo_ and eight hex digits. */
	FName GetRecordingName(const FString& Line);
	/** Returns the seconds it takes. */
	float Split(const FString& Line, TArray<FSyllable>& Out);
	float GetSeconds(const FString& Line);
}

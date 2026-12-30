#pragma once

#include "CoreMinimal.h"

/**
 * From light to paper, as plain arithmetic on arrays: no objects of the engine, so all of it may run on any thread.
 * The same negative with the same number and the same fog always gives the same print, down to the dust.
 */
namespace BCDarkroom
{
	/** The large picture, at most. Screens with fewer lines give what they have. */
	constexpr int32 MostWide = 1920;
	/** The picture friends receive: always exactly this large, so nothing in it has to be trusted or unpacked. Four bits a point. */
	constexpr int32 SmallWide = 192;
	constexpr int32 SmallHigh = 128;
	constexpr int32 SmallBytes = SmallWide * SmallHigh / 2;

	/** Grey values, 3 by 2. */
	struct FNegative
	{
		int32 Wide = 0;
		int32 High = 0;
		TArray<uint8> Grey;
		bool IsValid() const { return Wide > 8 && High > 8 && Grey.Num() == Wide * High; }
	};

	struct FPrint
	{
		int32 Wide = 0;
		int32 High = 0;
		TArray<FColor> Pixels;
		bool IsValid() const { return Wide > 0 && High > 0 && Pixels.Num() == Wide * High; }
	};

	/** The middle of the screen, 3 by 2 and as high as the screen, on film that hardly sees red. */
	FNegative Expose(const TArray<FColor>& Screen, int32 ScreenWide, int32 ScreenHigh);
	TArray<uint8> Shrink(const FNegative& Negative);
	/** Empty when the size is wrong. */
	FNegative Enlarge(const TArray<uint8>& Small);
	/** Silver on paper with a white border. Fog 0 to 100. Smaller 1: full size, 2: half... */
	FPrint Print(const FNegative& Negative, int32 Fog, int32 Number, int32 Smaller);
}

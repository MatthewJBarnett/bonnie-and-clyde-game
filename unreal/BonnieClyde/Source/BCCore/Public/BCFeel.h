#pragma once

#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"

/** The numbers a hand feels first, to be changed in the console while playing (docs/unreal/feel.md). 1 is always what the game was tuned to. */
namespace BCFeel
{
	/** Turning with the mouse, the stick, and how far a full stick speeds up. */
	extern BCCORE_API TAutoConsoleVariable<float> Mouse;
	extern BCCORE_API TAutoConsoleVariable<float> Stick;
	extern BCCORE_API TAutoConsoleVariable<float> AimAssist;
	extern BCCORE_API TAutoConsoleVariable<float> AimTime;
	extern BCCORE_API TAutoConsoleVariable<float> Recoil;
	extern BCCORE_API TAutoConsoleVariable<float> Spread;
	extern BCCORE_API TAutoConsoleVariable<float> Steer;
	extern BCCORE_API TAutoConsoleVariable<float> Grip;
	extern BCCORE_API TAutoConsoleVariable<float> Brake;
	extern BCCORE_API TAutoConsoleVariable<float> CarHold;
	extern BCCORE_API TAutoConsoleVariable<float> CarCamera;

	inline float Get(const TAutoConsoleVariable<float>& Value) { return FMath::Clamp(Value.GetValueOnAnyThread(), 0.f, 5.f); }
}

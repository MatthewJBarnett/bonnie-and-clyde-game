#include "BCQuietGarbage.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCCharacterInterface.h"
#include "UObject/UObjectGlobals.h"

namespace BCQuietGarbage
{
	TAutoConsoleVariable<int32> CVarQuiet(TEXT("bc.Gc.Quiet"), 1, TEXT("1: unused objects are thrown away while the player stands about or the game is paused. 0: only by the clock of the engine."), ECVF_Default);

	/** Seconds between two rounds at least, and of standing about before one. */
	constexpr double Between = 75.0;
	constexpr double Standing = 2.5;

	double LastRound = 0.0;
	double StillSince = 0.0;
	double NextLook = 0.0;
	/** Gigabytes in use after the last round. */
	double After = 0.0;

	double InUse()
	{
		return static_cast<double>(FPlatformMemory::GetStats().UsedPhysical) / 1073741824.0;
	}

	/** Who drives across the whole map leaves its pieces behind in memory until the next round, and a host does so for every guest. */
	bool IsFilling(double Now)
	{
		if (Now < NextLook)
		{
			return false;
		}
		NextLook = Now + 5.0;
		const double Use = InUse();
		// The first look after a round, when what it found has been destroyed.
		After = After <= 0.0 || Use < After ? Use : After;
		return Use - After > (FPlatformMemory::GetConstants().TotalPhysicalGB <= 18 ? 0.8 : 2.0);
	}

	bool IsQuiet(const UWorld& World)
	{
		if (World.IsPaused())
		{
			return true;
		}
		const APlayerController* Player = World.GetFirstPlayerController();
		const APawn* Pawn = Player ? ToRawPtr(Player->GetPawn()) : nullptr;
		const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn);
		return Pawn && Pawn->GetVelocity().SizeSquared() < 400.0 && !(Person && (Person->IsAimingNow() || Person->IsInCover()));
	}

	void Tick(UWorld* World, double Now)
	{
		static const FDelegateHandle Listening = FCoreUObjectDelegates::GetPostGarbageCollect().AddLambda([] { LastRound = FPlatformTime::Seconds(); After = 0.0; NextLook = LastRound + 20.0; });
		LastRound = LastRound > 0.0 ? LastRound : Now;
		if (!World || !GEngine || CVarQuiet.GetValueOnGameThread() == 0 || Now - LastRound < Between || (!IsQuiet(*World) && !IsFilling(Now)))
		{
			StillSince = 0.0;
			return;
		}
		StillSince = StillSince > 0.0 ? StillSince : Now;
		if (Now - StillSince > Standing || !IsQuiet(*World))
		{
			// Not all at once: what was found is destroyed over the next frames, 2 ms in each.
			GEngine->ForceGarbageCollection(false);
			LastRound = Now;
			StillSince = 0.0;
		}
	}
}

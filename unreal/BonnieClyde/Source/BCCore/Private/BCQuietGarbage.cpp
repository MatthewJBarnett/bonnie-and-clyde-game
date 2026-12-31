#include "BCQuietGarbage.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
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
		static const FDelegateHandle Listening = FCoreUObjectDelegates::GetPostGarbageCollect().AddLambda([] { LastRound = FPlatformTime::Seconds(); });
		LastRound = LastRound > 0.0 ? LastRound : Now;
		if (!World || !GEngine || CVarQuiet.GetValueOnGameThread() == 0 || Now - LastRound < Between || !IsQuiet(*World))
		{
			StillSince = 0.0;
			return;
		}
		StillSince = StillSince > 0.0 ? StillSince : Now;
		if (Now - StillSince > Standing)
		{
			// Not all at once: what was found is destroyed over the next frames, 2 ms in each.
			GEngine->ForceGarbageCollection(false);
			LastRound = Now;
			StillSince = 0.0;
		}
	}
}

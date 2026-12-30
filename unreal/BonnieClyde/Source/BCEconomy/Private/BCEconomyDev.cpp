#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

#include "BCEconomySubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"

namespace BCEconomyDev
{
	void RunSleep(const TArray<FString>& Args, UWorld* World)
	{
		UBCEconomySubsystem* Economy = World ? World->GetSubsystem<UBCEconomySubsystem>() : nullptr;
		const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		if (Economy && Player)
		{
			Economy->SleepHere(UBCEconomySubsystem::PersonOf(Player->PlayerState));
		}
	}

	FAutoConsoleCommandWithWorldAndArgs SleepCommand(TEXT("BC.Sleep"), TEXT("BC.Sleep: the host's character lies down where they are and sleeps until morning, if all the others sleep too. Host only."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunSleep));
}

#endif

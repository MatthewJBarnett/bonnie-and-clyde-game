#include "BCFilmComponent.h"
#include "BCMinigameTypes.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/BCHearingInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "GameFramework/PlayerController.h"

#if !UE_BUILD_SHIPPING

namespace
{
	// BC.Film: what is on every roll, who has it, what is on its way. BC.Film hurry: everything that is waiting is due now.
	FAutoConsoleCommandWithWorldAndArgs FilmCommand(TEXT("BC.Film"), TEXT("BC.Film: lists rolls, orders and evidence. BC.Film hurry: everything that is waiting is due now. Host only."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UBCFilmComponent* Film = World && World->GetNetMode() != NM_Client ? UBCFilmComponent::Find(World) : nullptr)
			{
				UE_LOG(LogBCMinigames, Display, TEXT("%s"), *Film->Report(Args.Num() > 0 && Args[0] == TEXT("hurry")));
			}
		}));

	// BC.Ears: how well this player hears. BC.Ears 170: a bang of so many decibels one metre away.
	FAutoConsoleCommandWithWorldAndArgs EarsCommand(TEXT("BC.Ears"), TEXT("BC.Ears: how deaf this player is now. BC.Ears <decibels>: a bang one metre away. Host only."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			IBCHearingInterface* Hearing = World && World->GetNetMode() != NM_Client ? IBCHearingInterface::Get(World) : nullptr;
			const IBCPlayerInterface* Me = World ? Cast<IBCPlayerInterface>(World->GetFirstPlayerController()) : nullptr;
			const APawn* Person = Me ? Me->GetPlayerCharacter() : nullptr;
			if (!Hearing || !Person)
			{
				return;
			}
			if (Args.Num() > 0)
			{
				Hearing->Bang(Person->GetActorLocation() + FVector(100.0, 0.0, 62.0), FCString::Atof(*Args[0]), nullptr, false);
			}
			const float Level = Hearing->GetDeafness(Person);
			UE_LOG(LogBCMinigames, Display, TEXT("Deaf %.2f, ringing %.2f, clear in %.0f s. \"%s\""), Level, Hearing->GetRinging(Person), BCHearing::SecondsFrom(Hearing->GetRinging(Person)),
				*BCHearing::Broken(TEXT("Look out behind you, he is coming in by the back door!"), Level));
		}));
}

#endif

#include "BCGameFramework.h"

#include "Net/UnrealNetwork.h"

void ABCGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABCGameState, Day);
	DOREPLIFETIME(ABCGameState, Hour);
	DOREPLIFETIME(ABCGameState, TimeScale);
}

void ABCPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABCPlayerState, CastId);
	DOREPLIFETIME(ABCPlayerState, Money);
}

ABCGameMode::ABCGameMode()
{
	GameStateClass = ABCGameState::StaticClass();
	PlayerStateClass = ABCPlayerState::StaticClass();
	bUseSeamlessTravel = true;
}

void ABCGameMode::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
	if (ErrorMessage.IsEmpty() && GetNumPlayers() >= MaxPlayers)
	{
		ErrorMessage = TEXT("This game already has six players.");
	}
}

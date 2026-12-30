#pragma once

#include "Engine/GameInstance.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "BCGameFramework.generated.h"

UCLASS()
class BCCORE_API UBCGameInstance : public UGameInstance
{
	GENERATED_BODY()
};

/** What the server decides and everyone sees. Systems with more to share add their own replicated component to the game state. */
UCLASS()
class BCCORE_API ABCGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	/** Days since 1 March 1932. */
	UPROPERTY(Replicated, BlueprintReadOnly) int32 Day = 0;
	/** 0 to 24. Clients advance it between updates using TimeScale. */
	UPROPERTY(Replicated, BlueprintReadOnly) float Hour = 9.f;
	/** Game seconds per real second. */
	UPROPERTY(Replicated, BlueprintReadOnly) float TimeScale = 60.f;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};

UCLASS()
class BCCORE_API ABCPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	/** One of the ten ids in Content/Data/cast.json. No two players share one. */
	UPROPERTY(Replicated, BlueprintReadOnly) FName CastId;
	/** Money in cents. */
	UPROPERTY(Replicated, BlueprintReadOnly) int64 Money = 1200;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};

/** Up to six players, on a listen server or a dedicated one. */
UCLASS()
class BCCORE_API ABCGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ABCGameMode();

	static constexpr int32 MaxPlayers = 6;

	virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
};

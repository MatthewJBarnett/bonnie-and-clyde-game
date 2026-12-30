#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/OnlineReplStructs.h"
#include "GameFramework/PlayerState.h"
#include "UObject/SoftObjectPtr.h"
#include "BCGameFramework.generated.h"

class ABCPlayerState;
class AHUD;
class UActorComponent;

UCLASS()
class BCCORE_API UBCGameInstance : public UGameInstance
{
	GENERATED_BODY()
};

/** The game clock at one moment of server time. Everyone works out the present from it, so it is only sent when somebody changes it. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCClock
{
	GENERATED_BODY()

	/** Days since 1 March 1932. */
	UPROPERTY(BlueprintReadOnly, Category = "BC") int32 Day = 0;
	/** 0 to 24. */
	UPROPERTY(BlueprintReadOnly, Category = "BC") float Hour = 9.f;
	/** Game seconds per real second. */
	UPROPERTY(BlueprintReadOnly, Category = "BC") float TimeScale = 60.f;
	/** Server world time, in seconds, at which Day and Hour were true. */
	UPROPERTY() double ServerTime = 0.0;
};

/**
 * What the server decides and everyone sees. Systems with more to share put their own replicated component on the game state:
 * list its class in Config/DefaultGame.ini under [/Script/BCCore.BCGameState], or call RegisterService in StartupModule.
 * The server creates it; clients and late joiners receive it with the game state.
 */
UCLASS(Config = Game)
class BCCORE_API ABCGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	ABCGameState();

	/** The present, smooth on every machine. Read only: use SetClock and SetTimeScale on the server. */
	UPROPERTY(BlueprintReadOnly, Category = "BC") int32 Day = 0;
	UPROPERTY(BlueprintReadOnly, Category = "BC") float Hour = 9.f;
	UPROPERTY(BlueprintReadOnly, Category = "BC") float TimeScale = 60.f;

	/** Days and hours as one number, for comparing and storing times. */
	UFUNCTION(BlueprintPure, Category = "BC")
	double GetTotalHours() const { return Day * 24.0 + Hour; }
	/** The calendar date, starting on 1 March 1932. */
	UFUNCTION(BlueprintPure, Category = "BC")
	FDateTime GetDate() const;

	/** Server. Sleeping, missions, loading a save. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "BC")
	void SetClock(int32 NewDay, float NewHour);
	/** Server. 0 stops the clock. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "BC")
	void SetTimeScale(float NewTimeScale);

	/** Call from StartupModule. The class is loaded when the first world starts. */
	static void RegisterService(const TSoftClassPtr<UActorComponent>& ComponentClass);

	virtual void PostInitializeComponents() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	/** Components the server adds to the game state. */
	UPROPERTY(Config) TArray<TSoftClassPtr<UActorComponent>> ServiceComponents;
	/** Left out on test maps (BCTestMap.h): what only makes sense in the real world, or what the test map brings itself. */
	UPROPERTY(Config) TArray<TSoftClassPtr<UActorComponent>> ServicesOffOnTestMap;

	UFUNCTION() void OnRep_Clock();

private:
	void UpdateClock(bool bExact);

	UPROPERTY(ReplicatedUsing = OnRep_Clock) FBCClock Clock;
};

UCLASS()
class BCCORE_API ABCPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	/** One of the ten ids in Content/Data/cast.json. No two players share one. Change it through ABCGameMode::RequestCast. */
	UPROPERTY(ReplicatedUsing = OnRep_CastId, BlueprintReadOnly, Category = "BC") FName CastId;
	/** Money in cents. Change it with AddMoney or SetMoney. */
	UPROPERTY(ReplicatedUsing = OnRep_Money, BlueprintReadOnly, Category = "BC") int64 Money = 1200;

	/** Server. */
	void SetCastId(FName NewCastId);
	/** Server. A negative amount spends; returns false, and changes nothing, when there is not enough. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "BC")
	bool AddMoney(int64 Cents);
	/** Server. For loading a save. */
	void SetMoney(int64 Cents);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	/** Seamless travel and reconnecting keep the character and the money. */
	virtual void CopyProperties(APlayerState* PlayerState) override;
	virtual void OverrideWith(APlayerState* PlayerState) override;

	UFUNCTION() void OnRep_CastId();
	UFUNCTION() void OnRep_Money(int64 OldMoney);
};

/** Fill in Error to refuse the player. */
DECLARE_MULTICAST_DELEGATE_FourParams(FBCPreLogin, const FString& /*Options*/, const FString& /*Address*/, const FUniqueNetIdRepl& /*UniqueId*/, FString& /*Error*/);

/** Up to six players, on a listen server or a dedicated one. Classes from other modules are named in Config/DefaultGame.ini. */
UCLASS(Config = Game)
class BCCORE_API ABCGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ABCGameMode();

	static constexpr int32 MaxPlayers = 6;

	/** Server. True when nobody else plays or reserves this character. */
	bool IsCastFree(FName CastId, const APlayerState* AskedBy = nullptr) const;
	/** Server. Gives the player this character if it exists and is free. Does not change the pawn. */
	virtual bool RequestCast(ABCPlayerState* Player, FName CastId);
	/** Server. Keeps a place and a character for somebody who lost the connection. The place counts as taken for everybody else. */
	void ReserveCast(FName CastId);
	void ReleaseCast(FName CastId);

	/** Runs after the engine's own checks and before the count of players. */
	FBCPreLogin OnPreLogin;

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;

protected:
	virtual FString InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal = TEXT("")) override;
	virtual APawn* SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot) override;
	/** Beside another player if there is one, else at a player start, else at SpawnLocation. */
	virtual FTransform FindSpawnTransform(const AController* NewPlayer, const AActor* StartSpot) const;
	/** True for somebody who returns within the grace period, who may enter a full game because a place is kept. */
	virtual bool IsReturningPlayer(const FString& Options, const FUniqueNetIdRepl& UniqueId) const { return false; }

	UPROPERTY(Config) TSoftClassPtr<APawn> PlayerPawnClass;
	UPROPERTY(Config) TSoftClassPtr<APlayerController> PlayerControllerClassPath;
	UPROPERTY(Config) TSoftClassPtr<AHUD> HudClassPath;
	/** An id from locations.json. */
	UPROPERTY(Config) FName SpawnLocation;

private:
	TSet<FName> ReservedCast;
};

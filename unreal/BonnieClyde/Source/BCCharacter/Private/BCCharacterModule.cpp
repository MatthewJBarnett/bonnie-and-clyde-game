#include "BCGameFramework.h"
#include "BCPlayerController.h"
#include "BCCharacter.h"
#include "BCPreparing.h"
#include "Engine/World.h"
#include "GameFramework/DefaultPawn.h"
#include "GameFramework/GameModeBase.h"
#include "HAL/PlatformMemory.h"
#include "Modules/ModuleManager.h"

class FBCCharacterModule : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override
	{
		ABCGameState::RegisterService(TSoftClassPtr<UActorComponent>(FSoftObjectPath(TEXT("/Script/BCCharacter.BCPartyComponent"))));
		ABCGameState::RegisterService(TSoftClassPtr<UActorComponent>(FSoftObjectPath(TEXT("/Script/BCCharacter.BCHearingComponent"))));

		// Without an entry in DefaultGame.ini, and before build_all.py has made the Blueprint, the game still starts with these classes.
		// The game mode reads its config after this event, so an entry there wins.
		GameModeHandle = FGameModeEvents::OnGameModeInitializedEvent().AddLambda([](AGameModeBase* Mode)
		{
			// A mode that has chosen its own pawn, such as the stand-in of BCSandbox, keeps it, and the controller that goes with it.
			if (Mode && Mode->IsA<ABCGameMode>() && (!Mode->DefaultPawnClass || Mode->DefaultPawnClass == ADefaultPawn::StaticClass()))
			{
				Mode->DefaultPawnClass = ABCPlayerCharacter::StaticClass();
				Mode->PlayerControllerClass = ABCPlayerController::StaticClass();
			}
		});
		// Behind the curtain of the first start: whom one can play, so that nobody stands there in grey later. With little memory only the two.
		ShowHandle = FBCPreparing::OnShow().AddLambda([](UWorld& World, const FTransform& Eye, TArray<TWeakObjectPtr<AActor>>& Out)
		{
			static const TCHAR* const Cast[] = { TEXT("clyde"), TEXT("bonnie"), TEXT("blanche"), TEXT("buck"), TEXT("dillinger"), TEXT("floyd"), TEXT("nelson"), TEXT("kelly"), TEXT("ma_barker"), TEXT("st_clair") };
			const int32 Count = FPlatformMemory::GetConstants().TotalPhysicalGB > 18 ? static_cast<int32>(UE_ARRAY_COUNT(Cast)) : 2;
			const double Yaw = Eye.Rotator().Yaw;
			const FVector Ahead = FRotator(0.0, Yaw, 0.0).Vector();
			const FVector Side(-Ahead.Y, Ahead.X, 0.0);
			FActorSpawnParameters Spawn;
			Spawn.ObjectFlags |= RF_Transient;
			Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const FVector Place = Eye.GetLocation() - FVector(0.0, 0.0, 137.0) + Ahead * 340.0 + Side * ((Index - (Count - 1) * 0.5) * 62.0);
				if (ABCPlayerCharacter* Person = World.SpawnActor<ABCPlayerCharacter>(ABCPlayerCharacter::StaticClass(), FTransform(FRotator(0.0, Yaw + 180.0, 0.0), Place), Spawn))
				{
					Person->SetCast(FName(Cast[Index]));
					Out.Add(Person);
				}
			}
		});
	}

	virtual void ShutdownModule() override
	{
		FGameModeEvents::OnGameModeInitializedEvent().Remove(GameModeHandle);
		FBCPreparing::OnShow().Remove(ShowHandle);
	}

private:
	FDelegateHandle GameModeHandle;
	FDelegateHandle ShowHandle;
};

IMPLEMENT_MODULE(FBCCharacterModule, BCCharacter);

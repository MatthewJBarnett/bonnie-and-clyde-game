#include "BCGameFramework.h"
#include "BCPlayerController.h"
#include "BCCharacter.h"
#include "GameFramework/GameModeBase.h"
#include "Modules/ModuleManager.h"

class FBCCharacterModule : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override
	{
		ABCGameState::RegisterService(TSoftClassPtr<UActorComponent>(FSoftObjectPath(TEXT("/Script/BCCharacter.BCPartyComponent"))));

		// Without an entry in DefaultGame.ini, and before build_all.py has made the Blueprint, the game still starts with these classes.
		// The game mode reads its config after this event, so an entry there wins.
		GameModeHandle = FGameModeEvents::OnGameModeInitializedEvent().AddLambda([](AGameModeBase* Mode)
		{
			if (Mode && Mode->IsA<ABCGameMode>())
			{
				Mode->DefaultPawnClass = ABCPlayerCharacter::StaticClass();
				Mode->PlayerControllerClass = ABCPlayerController::StaticClass();
			}
		});
	}

	virtual void ShutdownModule() override
	{
		FGameModeEvents::OnGameModeInitializedEvent().Remove(GameModeHandle);
	}

private:
	FDelegateHandle GameModeHandle;
};

IMPLEMENT_MODULE(FBCCharacterModule, BCCharacter);

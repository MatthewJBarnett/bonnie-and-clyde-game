#include "BCGameFramework.h"
#include "BCPlayerController.h"
#include "BCCharacter.h"
#include "GameFramework/DefaultPawn.h"
#include "GameFramework/GameModeBase.h"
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
	}

	virtual void ShutdownModule() override
	{
		FGameModeEvents::OnGameModeInitializedEvent().Remove(GameModeHandle);
	}

private:
	FDelegateHandle GameModeHandle;
};

IMPLEMENT_MODULE(FBCCharacterModule, BCCharacter);

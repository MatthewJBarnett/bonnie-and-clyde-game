#include "BCGameFramework.h"
#include "BCMinigameService.h"
#include "Modules/ModuleManager.h"
#include "UObject/SoftObjectPath.h"

DEFINE_LOG_CATEGORY(LogBCMinigames);

class FBCMinigamesModule final : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override
	{
		// A path and not StaticClass: the class may not be registered yet at this point.
		ABCGameState::RegisterService(TSoftClassPtr<UActorComponent>(FSoftObjectPath(TEXT("/Script/BCMinigames.BCMinigameServiceComponent"))));
		ABCGameState::RegisterService(TSoftClassPtr<UActorComponent>(FSoftObjectPath(TEXT("/Script/BCMinigames.BCFilmComponent"))));
	}
};

IMPLEMENT_MODULE(FBCMinigamesModule, BCMinigames);

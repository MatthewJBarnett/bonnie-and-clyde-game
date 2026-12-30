#include "BCGameFramework.h"
#include "Modules/ModuleManager.h"
#include "UObject/SoftObjectPath.h"

class FBCInteractionModule : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override
	{
		ABCGameState::RegisterService(TSoftClassPtr<UActorComponent>(FSoftObjectPath(TEXT("/Script/BCInteraction.BCInteractionStateComponent"))));
	}
};

IMPLEMENT_MODULE(FBCInteractionModule, BCInteraction);

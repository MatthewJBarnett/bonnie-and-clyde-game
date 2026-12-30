#include "BCGameFramework.h"
#include "BCLifeStateComponent.h"
#include "Modules/ModuleManager.h"
#include "UObject/SoftObjectPath.h"

class FBCLifeModule final : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override
	{
		// A path and not StaticClass: the class may not be registered yet at this point.
		ABCGameState::RegisterService(TSoftClassPtr<UActorComponent>(FSoftObjectPath(TEXT("/Script/BCLife.BCLifeStateComponent"))));
	}
};

IMPLEMENT_MODULE(FBCLifeModule, BCLife);

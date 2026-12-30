#include "BCGameFramework.h"
#include "Components/ActorComponent.h"
#include "Modules/ModuleManager.h"
#include "UObject/SoftObjectPath.h"

class FBCAIModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		// The game state creates it on the server; clients receive it.
		ABCGameState::RegisterService(TSoftClassPtr<UActorComponent>(FSoftObjectPath(TEXT("/Script/BCAI.BCAIWorldComponent"))));
	}
};

IMPLEMENT_MODULE(FBCAIModule, BCAI);

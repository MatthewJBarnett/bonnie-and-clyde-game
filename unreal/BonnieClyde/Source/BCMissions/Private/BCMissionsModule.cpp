#include "BCGameFramework.h"
#include "Components/ActorComponent.h"
#include "Modules/ModuleManager.h"
#include "UObject/SoftObjectPath.h"

class FBCMissionsModule : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override
	{
		ABCGameState::RegisterService(TSoftClassPtr<UActorComponent>(FSoftObjectPath(TEXT("/Script/BCMissions.BCMissionsComponent"))));
	}
};

IMPLEMENT_MODULE(FBCMissionsModule, BCMissions);

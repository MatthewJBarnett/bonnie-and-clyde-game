#include "BCEnvironmentTags.h"
#include "BCGameFramework.h"
#include "Modules/ModuleManager.h"

namespace BCEnvironmentTags
{
	UE_DEFINE_GAMEPLAY_TAG(Changed, "BC.Event.Weather.Changed");
	UE_DEFINE_GAMEPLAY_TAG(Warning, "BC.Event.Weather.Warning");
	UE_DEFINE_GAMEPLAY_TAG(Lightning, "BC.Event.Weather.Lightning");
	UE_DEFINE_GAMEPLAY_TAG(Thunder, "BC.Event.Weather.Thunder");
}

class FBCEnvironmentModule : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override
	{
		ABCGameState::RegisterService(TSoftClassPtr<UActorComponent>(FSoftObjectPath(TEXT("/Script/BCEnvironment.BCEnvironmentComponent"))));
	}
};

IMPLEMENT_MODULE(FBCEnvironmentModule, BCEnvironment);

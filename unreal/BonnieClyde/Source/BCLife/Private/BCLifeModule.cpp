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
		ABCGameState::RegisterService(TSoftClassPtr<UActorComponent>(FSoftObjectPath(TEXT("/Script/BCLife.BCRecordComponent"))));
		ABCGameState::RegisterService(TSoftClassPtr<UActorComponent>(FSoftObjectPath(TEXT("/Script/BCLife.BCLegendStateComponent"))));
		ABCGameState::RegisterService(TSoftClassPtr<UActorComponent>(FSoftObjectPath(TEXT("/Script/BCLife.BCSignStateComponent"))));
	}
};

IMPLEMENT_MODULE(FBCLifeModule, BCLife);

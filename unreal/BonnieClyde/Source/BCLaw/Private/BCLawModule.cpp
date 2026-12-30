#include "BCGameFramework.h"
#include "Components/ActorComponent.h"
#include "Modules/ModuleManager.h"
#include "UObject/SoftObjectPath.h"

class FBCLawModule : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override
	{
		ABCGameState::RegisterService(TSoftClassPtr<UActorComponent>(FSoftObjectPath(TEXT("/Script/BCLaw.BCLawStateComponent"))));
	}
};

IMPLEMENT_MODULE(FBCLawModule, BCLaw);

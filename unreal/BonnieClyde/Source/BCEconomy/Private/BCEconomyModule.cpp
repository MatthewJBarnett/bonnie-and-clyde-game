#include "BCGameFramework.h"
#include "Modules/ModuleManager.h"
#include "UObject/SoftObjectPath.h"

class FBCEconomyModule : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override
	{
		ABCGameState::RegisterService(TSoftClassPtr<UActorComponent>(FSoftObjectPath(TEXT("/Script/BCEconomy.BCEconomyStateComponent"))));
	}
};

IMPLEMENT_MODULE(FBCEconomyModule, BCEconomy);

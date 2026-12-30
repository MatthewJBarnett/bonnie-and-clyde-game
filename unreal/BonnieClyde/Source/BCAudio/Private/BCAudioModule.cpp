#include "BCAudioLog.h"

#include "BCAudioWorldComponent.h"
#include "BCGameFramework.h"
#include "Modules/ModuleManager.h"
#include "UObject/SoftObjectPath.h"

DEFINE_LOG_CATEGORY(LogBCAudio);

class FBCAudioModule : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override
	{
		ABCGameState::RegisterService(TSoftClassPtr<UActorComponent>(FSoftObjectPath(TEXT("/Script/BCAudio.BCAudioWorldComponent"))));
	}
};

IMPLEMENT_MODULE(FBCAudioModule, BCAudio);

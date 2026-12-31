#include "BCGameFramework.h"
#include "BCLog.h"
#include "BCOnlineSettings.h"
#include "BCReady.h"
#include "GameMapsSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CoreDelegates.h"
#include "Modules/ModuleManager.h"

class FBCOnlineModule : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override
	{
		ABCGameState::RegisterService(TSoftClassPtr<UActorComponent>(FSoftObjectPath(TEXT("/Script/BCOnline.BCOnlineStateComponent"))));

		// The core cannot name a class of ours. A game mode chosen in Config/DefaultEngine.ini other than the core's own wins.
		if (UGameMapsSettings::GetGlobalDefaultGameMode() == TEXT("/Script/BCCore.BCGameMode"))
		{
			UGameMapsSettings::SetGlobalDefaultGameMode(TEXT("/Script/BCOnline.BCOnlineGameMode"));
		}

		for (const FString& Line : UBCOnlineSettings::Get().ConsoleVariables)
		{
			FString Name;
			FString Value;
			if (!Line.Split(TEXT("="), &Name, &Value))
			{
				continue;
			}
			if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(*Name))
			{
				Variable->Set(*Value, ECVF_SetByProjectSetting);
			}
			else
			{
				UE_LOG(LogBC, Warning, TEXT("DefaultBCOnline.ini: this engine has no console variable %s."), *Name);
			}
		}
	}
};

IMPLEMENT_MODULE(FBCOnlineModule, BCOnline);

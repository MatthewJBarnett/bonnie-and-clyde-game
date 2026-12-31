#include "BCGameFramework.h"
#include "Containers/Ticker.h"
#include "BCLog.h"
#include "BCOnlineSettings.h"
#include "BCReady.h"
#include "GameMapsSettings.h"
#include "HAL/IConsoleManager.h"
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
				// Perhaps its module only starts after this one: once more when the program runs.
				FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Name, Value](float)
				{
					if (IConsoleVariable* Late = IConsoleManager::Get().FindConsoleVariable(*Name))
					{
						Late->Set(*Value, ECVF_SetByProjectSetting);
					}
					else
					{
						BCReady::Silent(FName(*Name), TEXT("DefaultBCOnline.ini sets it and this engine has no such setting."));
					}
					return false;
				}));
			}
		}
	}
};

IMPLEMENT_MODULE(FBCOnlineModule, BCOnline);

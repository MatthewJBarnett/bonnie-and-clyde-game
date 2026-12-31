#include "BCGameFramework.h"
#include "BCNextCheck.h"
#include "BCPairCheck.h"
#include "Components/ActorComponent.h"
#include "Containers/Ticker.h"
#include "Modules/ModuleManager.h"
#include "UObject/SoftObjectPath.h"

class FBCMissionsModule : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override
	{
		ABCGameState::RegisterService(TSoftClassPtr<UActorComponent>(FSoftObjectPath(TEXT("/Script/BCMissions.BCMissionsComponent"))));
#if !UE_BUILD_SHIPPING
		// Outlives every world: it goes from the first page into a new game and into a saved one.
		if (const TSharedPtr<FBCNextCheck> Check = FBCNextCheck::Create())
		{
			CheckTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Check](float) { return Check->Tick(); }));
		}
		else if (const TSharedPtr<FBCPairCheck> Pair = FBCPairCheck::Create())
		{
			CheckTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Pair](float) { return Pair->Tick(); }));
		}
#endif
	}

	virtual void ShutdownModule() override
	{
		if (CheckTicker.IsValid())
		{
			FTSTicker::GetCoreTicker().RemoveTicker(CheckTicker);
			CheckTicker.Reset();
		}
	}

private:
	FTSTicker::FDelegateHandle CheckTicker;
};

IMPLEMENT_MODULE(FBCMissionsModule, BCMissions);

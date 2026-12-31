#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BCEnvironmentRig.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"

namespace
{
	/** Three minutes of play: the light of sun and sky never changes by more than a twentieth in a second, unless the screen is black. The shadows of single clouds are not in the number. */
	class FBCLightWatch : public IAutomationLatentCommand
	{
	public:
		explicit FBCLightWatch(FAutomationTestBase* InTest) : Test(InTest) {}

		virtual bool Update() override
		{
			const double Now = FPlatformTime::Seconds();
			Began = Began == 0.0 ? Now : Began;
			if (Now - Began > 180.0)
			{
				Test->TestTrue(TEXT("there was daylight to look at"), Looks > 60);
				Test->AddInfo(FString::Printf(TEXT("the largest change in a second was %.1f percent"), Largest * 100.0));
				return true;
			}
			if (Now - Last < 1.0)
			{
				return false;
			}
			const double Passed = Now - Last;
			Last = Now;
			const ABCEnvironmentRig* Rig = nullptr;
			const APlayerController* Player = nullptr;
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				UWorld* World = Context.World();
				if (World && World->IsGameWorld() && World->GetFirstPlayerController())
				{
					Player = World->GetFirstPlayerController();
					for (TActorIterator<ABCEnvironmentRig> It(World); It; ++It)
					{
						Rig = *It;
					}
				}
			}
			if (!Rig || !Player || !Player->PlayerCameraManager)
			{
				return false;
			}
			const double Light = Rig->GetDaylight();
			const bool bBlack = Rig->IsChangingInTheDark() || (Player->PlayerCameraManager->bEnableFading && Player->PlayerCameraManager->FadeAmount > 0.9f);
			if (Before > 0.0 && Light > 0.0 && !bBlack && !bWasBlack)
			{
				++Looks;
				const double Change = FMath::Abs(FMath::Loge(Light / Before)) / Passed;
				Largest = FMath::Max(Largest, Change);
				if (Change > 0.05)
				{
					Test->AddError(FString::Printf(TEXT("after %.0f s: from %.0f to %.0f lux in %.1f s"), Now - Began, Before, Light, Passed));
				}
			}
			Before = Light;
			bWasBlack = bBlack;
			return false;
		}

	private:
		FAutomationTestBase* Test;
		double Began = 0.0;
		double Last = 0.0;
		double Before = 0.0;
		double Largest = 0.0;
		int32 Looks = 0;
		bool bWasBlack = false;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBCLightTest, "BC.Look.Light", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FBCLightTest::RunTest(const FString&)
{
	AddCommand(new FBCLightWatch(this));
	return true;
}

#endif

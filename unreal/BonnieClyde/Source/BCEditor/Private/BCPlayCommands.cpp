#include "BCLog.h"
#include "CoreMinimal.h"
#include "Editor.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "HAL/IConsoleManager.h"
#include "Misc/PackageName.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlayNetworkEmulationSettings.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "UObject/Package.h"

// BC.Play 6 100 2: starts the open map with six players in this editor, one of them the host, over a line with 100 ms round trip and 2% loss.
// Scripts/play.* does the same with separate programs, which is closer to the truth and needs more memory.

namespace
{
	const TCHAR* const TestMap = TEXT("/Game/Generated/Sandbox/L_Sandbox");

	/** Map: empty for the map that is open. */
	void Start(const TArray<FString>& Args, int32 UsualRoundTrip, int32 UsualLoss, const FString& Map)
	{
		if (!GEditor || GEditor->PlayWorld)
		{
			UE_LOG(LogBC, Warning, TEXT("BC.Play: stop the running session first."));
			return;
		}
		const int32 Players = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 1, 6) : 2;
		const int32 RoundTrip = Args.Num() > 1 ? FMath::Clamp(FCString::Atoi(*Args[1]), 0, 2000) : UsualRoundTrip;
		const int32 Loss = Args.Num() > 2 ? FMath::Clamp(FCString::Atoi(*Args[2]), 0, 50) : UsualLoss;

		// A copy, so that the settings of the Play button stay as they are.
		ULevelEditorPlaySettings* Settings = DuplicateObject<ULevelEditorPlaySettings>(GetDefault<ULevelEditorPlaySettings>(), GetTransientPackage());
		Settings->SetPlayNetMode(Players > 1 ? EPlayNetMode::PIE_ListenServer : EPlayNetMode::PIE_Standalone);
		Settings->SetPlayNumberOfClients(Players);
		Settings->SetRunUnderOneProcess(true);
		Settings->bLaunchSeparateServer = false;

		// Each machine delays what it sends and what it receives, so a round trip on a client passes two of these.
		FLevelEditorPlayNetworkEmulationSettings& Network = Settings->NetworkEmulationSettings;
		Network.bIsNetworkEmulationEnabled = Players > 1 && (RoundTrip > 0 || Loss > 0);
		Network.EmulationTarget = NetworkEmulationTarget::Client;
		Network.OutPackets.MinLatency = RoundTrip / 2;
		Network.OutPackets.MaxLatency = RoundTrip / 2;
		Network.OutPackets.PacketLossPercentage = Loss;
		Network.InPackets.MinLatency = RoundTrip / 2;
		Network.InPackets.MaxLatency = RoundTrip / 2;
		Network.InPackets.PacketLossPercentage = Loss;

		FRequestPlaySessionParams Params;
		Params.WorldType = EPlaySessionWorldType::PlayInEditor;
		Params.EditorPlaySettings = Settings;
		Params.GlobalMapOverride = Map;
		const UWorld* Open = GEditor->GetEditorWorldContext().World();
		if (!Map.IsEmpty() || (Open && Open->GetOutermost()->GetName() == TestMap))
		{
			// The test map names the stand-in's game mode in its world settings. By path: this module does not know BCOnline.
			Params.GameModeOverride = LoadClass<AGameModeBase>(nullptr, TEXT("/Script/BCOnline.BCOnlineGameMode"));
			if (!Params.GameModeOverride)
			{
				UE_LOG(LogBC, Error, TEXT("BC.Play: BCOnline is not in this build, so the map's own game mode is used."));
			}
		}
		GEditor->RequestPlaySession(Params);
		UE_LOG(LogBC, Log, TEXT("BC.Play: %d players, %d ms round trip, %d%% loss each way."), Players, RoundTrip, Loss);
	}

	void Play(const TArray<FString>& Args)
	{
		Start(Args, 100, 2, FString());
	}

	// BC.First 2: our own characters on the test map, with a perfect line. docs/unreal/first-playable.md says what to look for.
	void First(const TArray<FString>& Args)
	{
		TArray<FString> Numbers = Args;
		if (Numbers.IsEmpty())
		{
			Numbers.Add(TEXT("1"));
		}
		Start(Numbers, 0, 0, TestMap);
	}

	// BC.Slice 2 100 2: the Grapevine bank job on a piece of the real map. BC.Slice st_01_hot_chocolate 1: another mission, the first chapters of the story on a stage of their own.
	// docs/unreal/slice.md says what to look for.
	void Slice(const TArray<FString>& Args)
	{
		if (!GEditor || GEditor->PlayWorld)
		{
			UE_LOG(LogBC, Warning, TEXT("BC.Slice: stop the running session first."));
			return;
		}
		TArray<FString> Numbers = Args;
		FString Mission;
		if (Numbers.Num() > 0 && !Numbers[0].IsNumeric())
		{
			Mission = Numbers[0];
			Numbers.RemoveAt(0);
		}
		if (IConsoleVariable* Wanted = IConsoleManager::Get().FindConsoleVariable(TEXT("BC.Slice.Mission")))
		{
			Wanted->Set(*Mission, ECVF_SetByConsole);
		}
		const FString Stage = Mission.StartsWith(TEXT("st_06")) ? TEXT("L_Stringtown")
			: Mission.StartsWith(TEXT("st_")) && !Mission.StartsWith(TEXT("st_04")) && !Mission.StartsWith(TEXT("st_05_")) ? TEXT("L_WestDallas") : TEXT("L_Grapevine");
		const FString Map = TEXT("/Game/Generated/Slice/") + Stage;
		if (!FPackageName::DoesPackageExist(Map))
		{
			UE_LOG(LogBC, Display, TEXT("BC.Slice: the place does not exist yet and is built now. That takes a few minutes, once."));
			GEditor->Exec(GEditor->GetEditorWorldContext().World(), *FString::Printf(TEXT("py import build_all; from bc import slice; slice.build('%s')"), *Stage));
		}
		if (!FPackageName::DoesPackageExist(Map))
		{
			UE_LOG(LogBC, Error, TEXT("BC.Slice: there is no %s. Run build_all.run(['slice']) in the Python console and look at the lines that begin with slice:"), *Map);
			return;
		}
		if (Numbers.IsEmpty())
		{
			Numbers.Add(TEXT("1"));
		}
		Start(Numbers, 0, 0, Map);
	}

	FAutoConsoleCommand SliceCommand(TEXT("BC.Slice"), TEXT("BC.Slice [mission] <players 1 to 6> <round trip ms> <loss %>: the Grapevine bank job, or another mission such as st_01_hot_chocolate. Without numbers: one player, perfect line."), FConsoleCommandWithArgsDelegate::CreateStatic(&Slice));
	FAutoConsoleCommand FirstCommand(TEXT("BC.First"), TEXT("BC.First <players 1 to 6> <round trip ms> <loss %>: our own characters on the test map. Without numbers: one player, perfect line."), FConsoleCommandWithArgsDelegate::CreateStatic(&First));
	FAutoConsoleCommand PlayCommand(TEXT("BC.Play"), TEXT("BC.Play <players 1 to 6> <round trip ms> <loss %>. Without numbers: 2 100 2."), FConsoleCommandWithArgsDelegate::CreateStatic(&Play));
}

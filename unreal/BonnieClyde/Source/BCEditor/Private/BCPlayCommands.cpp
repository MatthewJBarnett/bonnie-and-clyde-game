#include "BCLog.h"
#include "CoreMinimal.h"
#include "Editor.h"
#include "HAL/IConsoleManager.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlayNetworkEmulationSettings.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "UObject/Package.h"

// BC.Play 6 100 2: starts the open map with six players in this editor, one of them the host, over a line with 100 ms round trip and 2% loss.
// Scripts/play.* does the same with separate programs, which is closer to the truth and needs more memory.

namespace
{
	void Play(const TArray<FString>& Args)
	{
		if (!GEditor || GEditor->PlayWorld)
		{
			UE_LOG(LogBC, Warning, TEXT("BC.Play: stop the running session first."));
			return;
		}
		const int32 Players = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 1, 6) : 2;
		const int32 RoundTrip = Args.Num() > 1 ? FMath::Clamp(FCString::Atoi(*Args[1]), 0, 2000) : 100;
		const int32 Loss = Args.Num() > 2 ? FMath::Clamp(FCString::Atoi(*Args[2]), 0, 50) : 2;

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
		GEditor->RequestPlaySession(Params);
		UE_LOG(LogBC, Log, TEXT("BC.Play: %d players, %d ms round trip, %d%% loss each way."), Players, RoundTrip, Loss);
	}

	FAutoConsoleCommand PlayCommand(TEXT("BC.Play"), TEXT("BC.Play <players 1 to 6> <round trip ms> <loss %>. Without numbers: 2 100 2."), FConsoleCommandWithArgsDelegate::CreateStatic(&Play));
}

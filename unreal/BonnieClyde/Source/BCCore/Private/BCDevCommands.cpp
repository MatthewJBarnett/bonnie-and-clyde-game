#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCGameUserSettings.h"
#include "BCLog.h"
#include "CoreMinimal.h"
#include "Engine/Engine.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCWorldGenInterface.h"

// Console commands for development. Those that change the game work only on the machine that owns the truth.

#if !UE_BUILD_SHIPPING

namespace
{
	ABCGameState* ServerState(const UWorld* World)
	{
		ABCGameState* State = World && World->GetNetMode() != NM_Client ? World->GetGameState<ABCGameState>() : nullptr;
		if (!State)
		{
			UE_LOG(LogBC, Warning, TEXT("This command works in a running game on the host or the server."));
		}
		return State;
	}

	void NetEmulation(const TArray<FString>& Args, UWorld* World)
	{
#if DO_ENABLE_NET_TEST
		UNetDriver* Driver = World ? World->GetNetDriver() : nullptr;
		if (!Driver)
		{
			UE_LOG(LogBC, Warning, TEXT("BC.Net: no connection in this world."));
			return;
		}
		FPacketSimulationSettings Settings;
		Settings.PktLag = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 0, 2000) : 0;
		Settings.PktLoss = Args.Num() > 1 ? FMath::Clamp(FCString::Atoi(*Args[1]), 0, 90) : 0;
		Settings.PktLagVariance = Args.Num() > 2 ? FMath::Clamp(FCString::Atoi(*Args[2]), 0, 1000) : 0;
		Driver->SetPacketSimulationSettings(Settings);
		UE_LOG(LogBC, Log, TEXT("BC.Net: this machine now sends %d ms late (+-%d) and loses %d%%."), Settings.PktLag, Settings.PktLagVariance, Settings.PktLoss);
#else
		UE_LOG(LogBC, Warning, TEXT("BC.Net: this build has no network emulation."));
#endif
	}

	void SetTime(const TArray<FString>& Args, UWorld* World)
	{
		if (ABCGameState* State = ServerState(World))
		{
			const float Hour = Args.Num() > 0 ? FCString::Atof(*Args[0]) : 12.f;
			State->SetClock(Args.Num() > 1 ? FCString::Atoi(*Args[1]) : State->Day, Hour, Args.Num() > 1);
		}
	}

	void SetTimeScale(const TArray<FString>& Args, UWorld* World)
	{
		if (ABCGameState* State = ServerState(World))
		{
			State->SetTimeScale(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 60.f);
		}
	}

	void GiveMoney(const TArray<FString>& Args, UWorld* World)
	{
		if (const ABCGameState* State = ServerState(World))
		{
			for (APlayerState* Player : State->PlayerArray)
			{
				if (ABCPlayerState* Ours = Cast<ABCPlayerState>(Player))
				{
					Ours->AddMoney(100 * static_cast<int64>(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 100));
				}
			}
		}
	}

	void GoTo(const TArray<FString>& Args, UWorld* World)
	{
		const UBCDataSubsystem* Data = UBCDataSubsystem::Get(World);
		const FBCLocation* Location = Data && Args.Num() > 0 ? Data->FindLocation(FName(*Args[0])) : nullptr;
		if (!ServerState(World) || !Location)
		{
			UE_LOG(LogBC, Warning, TEXT("BC.Goto <location id>, from Content/Data/locations.json"));
			return;
		}
		const APlayerController* Controller = World->GetFirstPlayerController();
		if (APawn* Pawn = Controller ? ToRawPtr(Controller->GetPawn()) : nullptr)
		{
			const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
			const FVector Place = Location->Position + FVector(0.0, 0.0, Map && Map->IsReady() ? Map->GetGroundHeight(Location->Position.X, Location->Position.Y) + 150.0 : 30000.0);
			if (IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn))
			{
				// Waits in place until the ground has streamed in.
				Person->TeleportCharacter(Place, Pawn->GetActorRotation());
			}
			else
			{
				Pawn->TeleportTo(Place, Pawn->GetActorRotation(), false, true);
			}
		}
	}

	/** The test map with the real rules and characters, open to others on this network. In the editor BCEditor has a command of the same name that starts a play session. */
	void FirstPlayable(const TArray<FString>& Args, UWorld* World)
	{
		if (!World || !GEngine || World->IsPlayInEditor() || !World->IsGameWorld())
		{
			UE_LOG(LogBC, Warning, TEXT("BC.Host is for the game itself. In the editor use BC.First <players>."));
			return;
		}
		if (!FParse::Param(FCommandLine::Get(), TEXT("bcplay")))
		{
			// Straight into the world, without the title page.
			FCommandLine::Append(TEXT(" -bcplay"));
		}
		const FString Cast = Args.Num() > 0 ? TEXT("?Cast=") + Args[0] : FString();
		GEngine->SetClientTravel(World, *(TEXT("/Game/Generated/Sandbox/L_Sandbox?listen?game=/Script/BCOnline.BCOnlineGameMode") + Cast), TRAVEL_Absolute);
	}

	void SetGraphics(const TArray<FString>& Args)
	{
		if (UBCGameUserSettings* Settings = UBCGameUserSettings::Get())
		{
			const int32 Level = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : static_cast<int32>(Settings->DetectPreset());
			Settings->SetPreset(static_cast<EBCGraphicsPreset>(FMath::Clamp(Level, 0, 4)));
		}
	}

	FAutoConsoleCommandWithWorldAndArgs NetCommand(TEXT("BC.Net"), TEXT("BC.Net <lag ms> <loss %> <jitter ms>: spoils what this machine sends. Use half the wanted round trip on both ends. No numbers: off."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&NetEmulation));
	FAutoConsoleCommandWithWorldAndArgs TimeCommand(TEXT("BC.Time"), TEXT("BC.Time <hour> <day>: sets the game clock."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SetTime));
	FAutoConsoleCommandWithWorldAndArgs TimeScaleCommand(TEXT("BC.TimeScale"), TEXT("BC.TimeScale <game seconds per second>: 60 is normal, 0 stops."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SetTimeScale));
	FAutoConsoleCommandWithWorldAndArgs MoneyCommand(TEXT("BC.Money"), TEXT("BC.Money <dollars>: gives every player money."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&GiveMoney));
	FAutoConsoleCommandWithWorldAndArgs GoToCommand(TEXT("BC.Goto"), TEXT("BC.Goto <location id>: moves the host's character above a place."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&GoTo));
	FAutoConsoleCommandWithWorldAndArgs FirstCommand(TEXT("BC.Host"), TEXT("BC.Host <cast id>: opens the test map with our own characters, for others to join with 'open <address>'."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FirstPlayable));
	FAutoConsoleCommand GraphicsCommand(TEXT("BC.Graphics"), TEXT("BC.Graphics <0 to 4>: Low, Medium, High, Ultra, Cinematic. No number: what suits this computer."), FConsoleCommandWithArgsDelegate::CreateStatic(&SetGraphics));
}

#endif

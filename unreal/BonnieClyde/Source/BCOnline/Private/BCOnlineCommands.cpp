#include "BCLog.h"
#include "BCOnlineGameMode.h"
#include "BCOnlineStateComponent.h"
#include "BCOnlineSubsystem.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

// For the console. The menus do the same through IBCUIProvider.

namespace
{
	using FCommand = void (*)(UBCOnlineSubsystem&, const TArray<FString>&);

	template <FCommand Command>
	void Run(const TArray<FString>& Args, UWorld* World)
	{
		if (UBCOnlineSubsystem* Online = UBCOnlineSubsystem::Get(World))
		{
			Command(*Online, Args);
		}
		else
		{
			UE_LOG(LogBC, Warning, TEXT("This command works in a running game."));
		}
	}

	int32 Number(const TArray<FString>& Args, int32 Index, int32 Default)
	{
		return Args.IsValidIndex(Index) ? FCString::Atoi(*Args[Index]) : Default;
	}

	void Host(UBCOnlineSubsystem& Online, const TArray<FString>& Args)
	{
		Online.StartGame(Args.Num() > 1 ? Args[1] : FString(), static_cast<EBCJoinAccess>(FMath::Clamp(Number(Args, 0, 1), 0, 3)));
	}

	void Open(UBCOnlineSubsystem& Online, const TArray<FString>& Args)
	{
		Online.SetAccess(static_cast<EBCJoinAccess>(FMath::Clamp(Number(Args, 0, 1), 0, 3)));
	}

	void Join(UBCOnlineSubsystem& Online, const TArray<FString>& Args)
	{
		if (Args.Num() > 0)
		{
			Online.Join(Args[0]);
		}
	}

	void Rejoin(UBCOnlineSubsystem& Online, const TArray<FString>& Args)
	{
		Online.Rejoin();
	}

	void Leave(UBCOnlineSubsystem& Online, const TArray<FString>& Args)
	{
		Online.Leave();
	}

	void ChangeCast(UBCOnlineSubsystem& Online, const TArray<FString>& Args)
	{
		if (Args.Num() > 0)
		{
			Online.ChooseCast(FName(*Args[0]));
		}
	}

	void Kick(UBCOnlineSubsystem& Online, const TArray<FString>& Args)
	{
		Online.Kick(Number(Args, 0, -1), Number(Args, 1, 0) != 0);
	}

	void Mute(UBCOnlineSubsystem& Online, const TArray<FString>& Args)
	{
		const int32 PlayerId = Number(Args, 0, -1);
		Online.SetMuted(PlayerId, !Online.IsMuted(PlayerId));
	}

	void SaveNow(UBCOnlineSubsystem& Online, const TArray<FString>& Args)
	{
		Online.SaveGame();
	}

	void Saves(UBCOnlineSubsystem& Online, const TArray<FString>& Args)
	{
		TArray<FBCSavedGame> Games;
		Online.GetSavedGames(Games);
		for (const FBCSavedGame& Game : Games)
		{
			UE_LOG(LogBC, Display, TEXT("%s  %s  %s  %.1f h  %s"), *Game.Id, *Game.SavedAt.ToString(), *Game.Title, Game.HoursPlayed, *FString::Join(Game.Players, TEXT(", ")));
		}
	}

	void Crew(UBCOnlineSubsystem& Online, const TArray<FString>& Args)
	{
		const UWorld* World = Online.GetWorld();
		UE_LOG(LogBC, Display, TEXT("%s, code %s. %s %s"), *StaticEnum<EBCOnlineState>()->GetNameStringByValue(static_cast<int64>(Online.GetState())), *Online.GetCode(), *Online.GetStatusText(), *Online.GetError());
		if (const ABCOnlineGameMode* Mode = World ? World->GetAuthGameMode<ABCOnlineGameMode>() : nullptr)
		{
			TArray<FString> Lines;
			Mode->Describe(Lines);
			for (const FString& Line : Lines)
			{
				UE_LOG(LogBC, Display, TEXT("%s"), *Line);
			}
			return;
		}
		TArray<FBCCrewMember> Members;
		Online.GetCrew(Members);
		for (const FBCCrewMember& Member : Members)
		{
			UE_LOG(LogBC, Display, TEXT("  %d %s as %s%s%s"), Member.PlayerId, *Member.Name, *Member.CastId.ToString(), Member.bHost ? TEXT(", host") : TEXT(""), Member.bAway ? TEXT(", away") : TEXT(""));
		}
	}

	FAutoConsoleCommandWithWorldAndArgs HostCommand(TEXT("BC.Online.Host"), TEXT("BC.Online.Host <0 alone, 1 invited, 2 friends, 3 local network> <saved game>: starts a game."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Run<&Host>));
	FAutoConsoleCommandWithWorldAndArgs OpenCommand(TEXT("BC.Online.Open"), TEXT("BC.Online.Open <0 to 3>: changes who may join the running game."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Run<&Open>));
	FAutoConsoleCommandWithWorldAndArgs JoinCommand(TEXT("BC.Online.Join"), TEXT("BC.Online.Join <code, address, or code@address>"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Run<&Join>));
	FAutoConsoleCommandWithWorldAndArgs RejoinCommand(TEXT("BC.Online.Rejoin"), TEXT("Back to the game this computer dropped out of."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Run<&Rejoin>));
	FAutoConsoleCommandWithWorldAndArgs LeaveCommand(TEXT("BC.Online.Leave"), TEXT("Leaves. A host hands the game to the next player."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Run<&Leave>));
	FAutoConsoleCommandWithWorldAndArgs CastCommand(TEXT("BC.Online.Cast"), TEXT("BC.Online.Cast <cast id>: plays another character, if nobody else does."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Run<&ChangeCast>));
	FAutoConsoleCommandWithWorldAndArgs KickCommand(TEXT("BC.Online.Kick"), TEXT("BC.Online.Kick <player id> <1 to keep them out>"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Run<&Kick>));
	FAutoConsoleCommandWithWorldAndArgs MuteCommand(TEXT("BC.Online.Mute"), TEXT("BC.Online.Mute <player id>: on and off, for this machine."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Run<&Mute>));
	FAutoConsoleCommandWithWorldAndArgs SaveCommand(TEXT("BC.Online.Save"), TEXT("Saves the game now."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Run<&SaveNow>));
	FAutoConsoleCommandWithWorldAndArgs SavesCommand(TEXT("BC.Online.Saves"), TEXT("Lists the saved games."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Run<&Saves>));
	FAutoConsoleCommandWithWorldAndArgs CrewCommand(TEXT("BC.Online.Crew"), TEXT("Who is here, with ping and bytes a second on the host."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Run<&Crew>));
}

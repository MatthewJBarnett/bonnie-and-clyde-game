#include "BCGameFramework.h"
#include "BCLifeData.h"
#include "BCLifeScenes.h"
#include "BCLifeStateComponent.h"
#include "BCLifeSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"

bool UBCLifeSubsystem::ForceScene(FName Id)
{
	return Scenes.IsValid() && Scenes->Force(Id);
}

bool UBCLifeSubsystem::ForceTip(FName Id)
{
	FBCResidentState* Resident = Find(Id);
	if (!Resident || Players.Num() == 0)
	{
		return false;
	}
	Resident->Seen.Add(Players[0].CastId, FBCSighting{ NearestPlace(Players[0].Position, 6000.f), Players[0].Position, Now() });
	return TryBetray(*Resident, Players[0], true);
}

// Console commands for development, on the host only.
#if !UE_BUILD_SHIPPING

namespace
{
	UBCLifeSubsystem* ServerLife(const UWorld* World)
	{
		UBCLifeSubsystem* Life = World && World->GetNetMode() != NM_Client ? World->GetSubsystem<UBCLifeSubsystem>() : nullptr;
		if (!Life || !Life->IsReady())
		{
			UE_LOG(LogBCLife, Warning, TEXT("This command works in a running game on the host."));
			return nullptr;
		}
		return Life;
	}

	void RunWho(const TArray<FString>& Args, UWorld* World)
	{
		const UBCLifeSubsystem* Life = ServerLife(World);
		if (!Life)
		{
			return;
		}
		for (const TSharedPtr<FBCResidentState>& Resident : Life->GetPeople())
		{
			if (Args.Num() == 0 || FName(*Args[0]) == Resident->Data->Id || FName(*Args[0]) == Resident->At)
			{
				UE_LOG(LogBCLife, Log, TEXT("%s"), *Life->Describe(Resident->Data->Id));
			}
		}
	}

	void RunGoTo(const TArray<FString>& Args, UWorld* World)
	{
		const UBCLifeSubsystem* Life = ServerLife(World);
		const FBCResidentState* Resident = Life && Args.Num() > 0 ? Life->Find(FName(*Args[0])) : nullptr;
		if (Resident && Life->GetPlayers().Num() > 0)
		{
			// Two hundred metres up: the ground needs time to load.
			Life->GetPlayers()[0].Pawn->TeleportTo(Resident->Position + FVector(900.0, 0.0, 20000.0), FRotator::ZeroRotator, false, true);
		}
	}

	void RunLike(const TArray<FString>& Args, UWorld* World)
	{
		UBCLifeSubsystem* Life = ServerLife(World);
		if (!Life || Life->GetPlayers().Num() == 0 || Args.Num() < 2)
		{
			UE_LOG(LogBCLife, Warning, TEXT("BC.Life.Like <resident or all> <points>"));
			return;
		}
		for (const TSharedPtr<FBCResidentState>& Resident : Life->GetPeople())
		{
			if (Args[0] == TEXT("all") || FName(*Args[0]) == Resident->Data->Id)
			{
				Life->Shift(*Resident, Life->GetPlayers()[0].CastId, FCString::Atof(*Args[1]));
				UE_LOG(LogBCLife, Log, TEXT("%s: %.0f"), *Resident->Data->Id.ToString(), Life->OpinionOf(*Resident, Life->GetPlayers()[0].CastId));
			}
		}
	}

	void RunScene(const TArray<FString>& Args, UWorld* World)
	{
		UBCLifeSubsystem* Life = ServerLife(World);
		if (Life && (Args.Num() == 0 || !Life->ForceScene(FName(*Args[0]))))
		{
			UE_LOG(LogBCLife, Warning, TEXT("BC.Life.Scene <id>, from Private/BCLifeScenes.cpp"));
		}
	}

	void RunTip(const TArray<FString>& Args, UWorld* World)
	{
		UBCLifeSubsystem* Life = ServerLife(World);
		if (Life && (Args.Num() == 0 || !Life->ForceTip(FName(*Args[0]))))
		{
			UE_LOG(LogBCLife, Warning, TEXT("BC.Life.Tip <resident>: did not happen (dead, borrowed, no telephone, or somebody has already called)"));
		}
	}

	void RunPlace(const TArray<FString>& Args, UWorld* World)
	{
		UBCLifeSubsystem* Life = ServerLife(World);
		if (!Life || Args.Num() < 2)
		{
			UE_LOG(LogBCLife, Warning, TEXT("BC.Life.Place <location id> <shut|board|guard|burn|restore> <hours>"));
			return;
		}
		const float Hours = Args.Num() > 2 ? FCString::Atof(*Args[2]) : 48.f;
		const EBCPlaceChange Change = Args[1] == TEXT("shut") ? EBCPlaceChange::Shut : Args[1] == TEXT("board") ? EBCPlaceChange::Board : Args[1] == TEXT("guard") ? EBCPlaceChange::Guard : Args[1] == TEXT("burn") ? EBCPlaceChange::Burn : EBCPlaceChange::Restore;
		Life->ChangePlace(FName(*Args[0]), Change, Hours);
	}

	void RunNews(const TArray<FString>& Args, UWorld* World)
	{
		// Works on guests too: it shows what this machine knows.
		const IBCLifeInterface* Life = IBCLifeInterface::Get(World);
		if (!Life)
		{
			return;
		}
		TArray<FBCNewsStory> Stories;
		Life->GetNews(Args.Num() > 0 ? FName(*Args[0]) : NAME_None, 12, Stories);
		for (const FBCNewsStory& Story : Stories)
		{
			UE_LOG(LogBCLife, Log, TEXT("[%s, day %d, %d] %s | %s"), *Story.Paper, Story.Day, Story.Importance, *Story.Headline, *Story.Body);
		}
		TArray<FString> Lines;
		Life->GetRadioLines(8, Lines);
		for (const FString& Text : Lines)
		{
			UE_LOG(LogBCLife, Log, TEXT("[radio] %s"), *Text);
		}
	}

	FAutoConsoleCommandWithWorldAndArgs LifeWhoCommand(TEXT("BC.Life.Who"), TEXT("BC.Life.Who <resident or place>: where they are and what they do. Nothing: everybody."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunWho));
	FAutoConsoleCommandWithWorldAndArgs LifeGoToCommand(TEXT("BC.Life.Goto"), TEXT("BC.Life.Goto <resident>: moves the host near them."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunGoTo));
	FAutoConsoleCommandWithWorldAndArgs LifeLikeCommand(TEXT("BC.Life.Like"), TEXT("BC.Life.Like <resident or all> <points>: changes their opinion of the first player."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunLike));
	FAutoConsoleCommandWithWorldAndArgs LifeSceneCommand(TEXT("BC.Life.Scene"), TEXT("BC.Life.Scene <id>: plays a street scene in front of the first player."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunScene));
	FAutoConsoleCommandWithWorldAndArgs LifeTipCommand(TEXT("BC.Life.Tip"), TEXT("BC.Life.Tip <resident>: has them tell the law where the first player is."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunTip));
	FAutoConsoleCommandWithWorldAndArgs LifePlaceStateCommand(TEXT("BC.Life.Place"), TEXT("BC.Life.Place <location id> <shut|board|guard|burn|restore> <hours>"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunPlace));
	FAutoConsoleCommandWithWorldAndArgs LifeNewsCommand(TEXT("BC.Life.News"), TEXT("BC.Life.News <town>: the papers and the radio as this machine has them."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunNews));
}

#endif

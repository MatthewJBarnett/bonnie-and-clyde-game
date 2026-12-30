#include "BCGameFramework.h"
#include "BCLegend.h"
#include "BCLegendStateComponent.h"
#include "BCLifeSubsystem.h"
#include "BCWord.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"

// Console commands for development, on the host only.
#if !UE_BUILD_SHIPPING

namespace
{
	void Print(const FString& Text)
	{
		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines);
		for (const FString& Line : Lines)
		{
			UE_LOG(LogBCLife, Log, TEXT("%s"), *Line);
		}
	}

	void RunLegend(const TArray<FString>& Args, UWorld* World)
	{
		UBCLifeSubsystem* Life = World && World->GetNetMode() != NM_Client ? World->GetSubsystem<UBCLifeSubsystem>() : nullptr;
		if (!Life || !Life->IsReady())
		{
			UE_LOG(LogBCLife, Warning, TEXT("This command works in a running game on the host."));
			return;
		}
		const FString What = Args.Num() > 0 ? Args[0] : FString(TEXT("show"));
		const FBCLifePlayer* Me = Life->GetPlayers().Num() > 0 ? &Life->GetPlayers()[0] : nullptr;
		if (What == TEXT("show"))
		{
			Print(Life->Legend().Describe());
		}
		else if (What == TEXT("word"))
		{
			Print(Life->Word().Describe());
		}
		else if (What == TEXT("table"))
		{
			Print(Life->Word().Table());
		}
		else if (What == TEXT("why") && Me)
		{
			Print(Life->Word().Explain(Me->Position, Me->CastId));
		}
		else if (What == TEXT("song"))
		{
			TArray<FString> Verses;
			Life->LegendState()->GetBallad(Verses);
			Print(Verses.IsEmpty() ? FString(TEXT("Nobody sings of them yet.")) : FString::Join(Verses, TEXT("\n")));
		}
		else if (What == TEXT("rhyme"))
		{
			const FString Rhyme = Life->LegendState()->GetRhyme();
			Print(Rhyme.IsEmpty() ? FString(TEXT("The yards are quiet.")) : Rhyme);
		}
		else if (What == TEXT("posters"))
		{
			Life->Word().HangAll();
			Print(TEXT("Whatever is printed hangs now, by night too. Look beside the doors of the police, the bank, the station and the shops."));
		}
		else if (What == TEXT("courier") && Me)
		{
			Print(Life->Word().ForceCourier(Me->Position));
		}
		else if (What == TEXT("days"))
		{
			Life->Legend().Rehearse(Args.Num() > 1 ? FCString::Atof(*Args[1]) : 7.f);
			Print(Life->Legend().Describe());
		}
		else if (What == TEXT("play") && Me)
		{
			// A handful of deeds in the manner of somebody, here and now, all of them seen. Then: BC.Legend days 30
			const FString Style = Args.Num() > 1 ? Args[1] : FString(TEXT("showman"));
			TArray<EBCDeed> Deeds = { EBCDeed::BankRobbery, EBCDeed::Kindness, EBCDeed::HostageFreed };
			if (Style == TEXT("butcher"))
			{
				Deeds = { EBCDeed::Murder, EBCDeed::Robbery, EBCDeed::OfficerKilled };
			}
			else if (Style == TEXT("ghost"))
			{
				Deeds = { EBCDeed::BankRobbery, EBCDeed::Robbery };
			}
			for (const EBCDeed Deed : Deeds)
			{
				FBCDeedReport Report;
				Report.Deed = Deed;
				Report.CastId = Me->CastId;
				Report.Place = TEXT("dallas_bank");
				Report.Position = Life->DoorOf(TEXT("dallas_bank"));
				Report.Cents = Deed == EBCDeed::BankRobbery ? 124000 : Deed == EBCDeed::Kindness ? 4000 : 0;
				Report.Weight = 1.5f;
				Life->Report(Report);
			}
			Print(Life->Word().Describe());
		}
		else
		{
			UE_LOG(LogBCLife, Warning, TEXT("BC.Legend show | word | table | why | song | rhyme | posters | courier | days <n> | play <showman|butcher|ghost>"));
		}
	}

	FAutoConsoleCommandWithWorldAndArgs LegendCommand(TEXT("BC.Legend"), TEXT("BC.Legend show: what they believe and what is true. word: who knows what, and what is on its way. table: how long news takes now. why: how the office here knows the first player. song, rhyme. posters: hangs them at once. courier: sends a man by road. days <n>: lets the stories, not the calendar, grow older. play <style>: a few deeds."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunLegend));
}

#endif

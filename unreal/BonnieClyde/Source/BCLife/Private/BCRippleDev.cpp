#include "BCGameFramework.h"
#include "BCLifeSubsystem.h"
#include "BCLifeTypes.h"
#include "BCRippleSubsystem.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

// BC.Ripples, on the host only.
#if !UE_BUILD_SHIPPING

namespace
{
	void SayLines(const FString& Text)
	{
		TArray<FString> Lines;
		Text.ParseIntoArray(Lines, TEXT("\n"));
		for (const FString& Line : Lines)
		{
			UE_LOG(LogBCLife, Log, TEXT("%s"), *Line);
		}
	}

	void RunRipples(const TArray<FString>& Args, UWorld* World)
	{
		UBCRippleSubsystem* Ripples = World && World->GetNetMode() != NM_Client ? World->GetSubsystem<UBCRippleSubsystem>() : nullptr;
		if (!Ripples || !Ripples->IsReady())
		{
			UE_LOG(LogBCLife, Warning, TEXT("BC.Ripples works in a running game on the host."));
			return;
		}
		const FString Verb = Args.Num() > 0 ? Args[0] : FString(TEXT("show"));
		if (Verb == TEXT("show"))
		{
			SayLines(Ripples->Describe());
		}
		else if (Verb == TEXT("step"))
		{
			// The real clock moves, as when everybody sleeps: this is the way the game itself does it.
			ABCGameState* State = World->GetGameState<ABCGameState>();
			const int32 Days = Args.Num() > 1 ? FMath::Clamp(FCString::Atoi(*Args[1]), 1, 60) : 1;
			if (State)
			{
				State->SetClock(State->Day + Days, State->Hour);
			}
		}
		else if (Verb == TEXT("act") && Args.Num() > 1)
		{
			const UBCLifeSubsystem* Life = World->GetSubsystem<UBCLifeSubsystem>();
			FBCRippleReport Deed;
			Deed.Kind = FName(*Args[1]);
			Deed.Place = Args.Num() > 2 ? FName(*Args[2]) : NAME_None;
			Deed.Cents = Args.Num() > 3 ? FCString::Atoi(*Args[3]) : 100000;
			Deed.Item = Args.Num() > 4 ? FName(*Args[4]) : NAME_None;
			Deed.Position = Life && Life->GetPlayers().Num() > 0 ? Life->GetPlayers()[0].Position : FVector::ZeroVector;
			Ripples->Report(Deed);
			SayLines(Ripples->Describe());
		}
		else if (Verb == TEXT("bring") && Args.Num() > 1)
		{
			UE_LOG(LogBCLife, Log, TEXT("%s"), Ripples->Bring(FName(*Args[1])) ? TEXT("It is waiting near one of its places. BC.Mission.List shows encounters.") : TEXT("There is no such return in ripples.json."));
		}
		else if (Verb == TEXT("test"))
		{
			SayLines(Ripples->Trial(Args.Num() > 1 ? FMath::Clamp(FCString::Atoi(*Args[1]), 1, 400) : 60));
		}
		else
		{
			UE_LOG(LogBCLife, Log, TEXT("BC.Ripples show | step <days> | act <rob bank fire kill mug car sold gift books free> [place] [cents] [gun wear food] | bring <return> | test <days>"));
		}
	}

	FAutoConsoleCommandWithWorldAndArgs RipplesCommand(TEXT("BC.Ripples"), TEXT("BC.Ripples show | step <days> | act <kind> [place] [cents] [item] | bring <return> | test <days>"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunRipples));
}

#endif

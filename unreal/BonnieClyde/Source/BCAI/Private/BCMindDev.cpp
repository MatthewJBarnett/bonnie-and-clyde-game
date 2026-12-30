#include "BCAITypes.h"
#include "BCMindSubsystem.h"
#include "BCMindUtil.h"
#include "BCNPCCharacter.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "TimerManager.h"

FString UBCMindSubsystem::Describe(FName Id) const
{
	const BCMind::FMind* Mind = Core.Find(MindOf(Id));
	if (!Mind)
	{
		return FString::Printf(TEXT("Nobody called %s."), *Id.ToString());
	}
	const BCMind::FMind& M = *Mind;
	static const TCHAR* const States[] = {TEXT("free"), TEXT("in jail"), TEXT("dead"), TEXT("gone"), TEXT("not here yet")};
	static const TCHAR* const Sides[] = {TEXT("keeps the law"), TEXT("crook"), TEXT("fence"), TEXT("lawman")};
	static const TCHAR* const Kinds[] = {TEXT("till"), TEXT("robbed"), TEXT("shut"), TEXT("crook"), TEXT("sought"), TEXT("rich"), TEXT("seen"), TEXT("killer")};
	static const TCHAR* const Phases[] = {TEXT("walking"), TEXT("driving"), TEXT("there"), TEXT("approach"), TEXT("robbing"), TEXT("fleeing"), TEXT("talking"), TEXT("partner"), TEXT("shaken")};
	const BCMind::FAmbition& A = Core.AmbitionOf(M);
	FString Out = FString::Printf(TEXT("%s (%s), %d, %s, %s, %s, heat %.1f%s\n"), *M.Name, *M.Id.ToString(), M.Age, Sides[static_cast<int32>(M.Side)], States[static_cast<int32>(M.State)], *BCMind::Money(M.Cash), M.Heat, M.bNamed ? TEXT(", known by name") : TEXT(""));
	Out += FString::Printf(TEXT("nerve %.2f greed %.2f conscience %.2f warmth %.2f pride %.2f patience %.2f talk %.2f\n"), M.T[0], M.T[1], M.T[2], M.T[3], M.T[4], M.T[5], M.T[6]);
	Out += FString::Printf(TEXT("wants: %s, step %d of %d. \"%s\"\n"), *A.Id.ToString(), M.Step + 1, A.Steps.Num(), *A.Tell);
	Out += FString::Printf(TEXT("because %s; costs %.0f in their eyes; instead of %s\n"), BCMind::WhyName(M.Why), M.Cost, M.Second >= 0 ? *Content.Methods[M.Second].Id.ToString() : TEXT("nothing"));
	Out += TEXT("plan:");
	for (const BCMind::FStep& Step : M.Plan)
	{
		Out += FString::Printf(TEXT(" > %s x%d%s%s"), *Content.Methods[Step.Method].Id.ToString(), Step.N, Step.Place >= 0 ? TEXT(" at ") : TEXT(""), Step.Place >= 0 ? *Core.GetPlaces()[Step.Place].Id.ToString() : TEXT(""));
	}
	Out += FString::Printf(TEXT("\nnow: %s at %s, %.1f hours left"), M.Go == 1 ? TEXT("busy") : M.Go == 2 ? TEXT("among people") : TEXT("resting"), M.At >= 0 ? *Core.GetPlaces()[M.At].Id.ToString() : TEXT("home"), M.Until - Core.GetNow());
	const FBCMindBody* Body = Bodies.FindByPredicate([&M](const FBCMindBody& Item) { return Item.Mind == M.Id; });
	Out += Body ? FString::Printf(TEXT(", body: %s\nknows:"), Phases[static_cast<int32>(Body->Phase)]) : FString(TEXT(", no body\nknows:"));
	for (const BCMind::FBelief& B : M.Known)
	{
		Out += FString::Printf(TEXT(" %s %s%s%s (%.0f%%, %.0f h, from %s);"), Kinds[static_cast<int32>(B.K)], *B.About.ToString(), B.Who.IsNone() ? TEXT("") : TEXT(" by "), B.Who.IsNone() ? TEXT("") : *B.Who.ToString(), B.Sure * 100.0, Core.GetNow() - B.At, B.From.IsNone() ? TEXT("own eyes") : *B.From.ToString());
	}
	for (const FName Mate : M.Crew)
	{
		Out += TEXT("\nwith ") + Core.NameOf(Mate.ToString());
	}
	for (const BCMind::FEntry& Entry : M.Log)
	{
		Out += FString::Printf(TEXT("\n  day %d: %s"), BCMind::Fl(Entry.Hours / 24.0), *Core.Text(M, Entry));
	}
	return Out;
}

// Console command for development, on the host only.
#if !UE_BUILD_SHIPPING

namespace
{
	FName Followed;
	FTimerHandle FollowTimer;

	void ShowFollowed(TWeakObjectPtr<UWorld> World)
	{
		const UBCMindSubsystem* Minds = World.IsValid() ? World->GetSubsystem<UBCMindSubsystem>() : nullptr;
		if (Minds && GEngine && !Followed.IsNone())
		{
			GEngine->AddOnScreenDebugMessage(0x4D494E44, 1.2f, FColor::White, Minds->Describe(Followed));
		}
	}

	void RunMind(const TArray<FString>& Args, UWorld* World)
	{
		UBCMindSubsystem* Minds = World && World->GetNetMode() != NM_Client ? World->GetSubsystem<UBCMindSubsystem>() : nullptr;
		if (!Minds || !Minds->IsReady())
		{
			UE_LOG(LogBCAI, Warning, TEXT("BC.Mind works in a running game on the host."));
			return;
		}
		if (Args.Num() == 0)
		{
			for (const TUniquePtr<BCMind::FMind>& Mind : Minds->GetCore().GetMinds())
			{
				const BCMind::FMethod* Doing = Minds->GetCore().DoingNow(*Mind);
				if (!Mind->bBound && Mind->State != BCMind::EState::Waiting)
				{
					UE_LOG(LogBCAI, Log, TEXT("%-22s %-14s %-14s %s"), *Mind->Id.ToString(), *Minds->GetCore().AmbitionOf(*Mind).Id.ToString(), Doing ? *Doing->Id.ToString() : TEXT("-"), Mind->At >= 0 ? *Minds->GetCore().GetPlaces()[Mind->At].Id.ToString() : TEXT("home"));
				}
			}
			return;
		}
		FName Id(*Args[0]);
		if (Args[0] == TEXT("off"))
		{
			Followed = NAME_None;
			World->GetTimerManager().ClearTimer(FollowTimer);
			return;
		}
		if (Minds->MindOf(Id).IsNone())
		{
			// Part of a name will do.
			for (const TUniquePtr<BCMind::FMind>& Mind : Minds->GetCore().GetMinds())
			{
				if (Mind->Name.Contains(Args[0]))
				{
					Id = Mind->Id;
					break;
				}
			}
		}
		UE_LOG(LogBCAI, Log, TEXT("%s"), *Minds->Describe(Id));
		if (Args.Num() > 1 && Args[1] == TEXT("follow"))
		{
			Followed = Id;
			const TWeakObjectPtr<UWorld> Weak(World);
			World->GetTimerManager().SetTimer(FollowTimer, FTimerDelegate::CreateLambda([Weak]() { ShowFollowed(Weak); }), 1.f, true);
		}
	}

	FAutoConsoleCommandWithWorldAndArgs MindCommand(TEXT("BC.Mind"), TEXT("BC.Mind: everybody with a goal. BC.Mind <id or part of a name> [follow]: goal, plan, reasons, knowledge and story of one person. BC.Mind off."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunMind));
}

#endif

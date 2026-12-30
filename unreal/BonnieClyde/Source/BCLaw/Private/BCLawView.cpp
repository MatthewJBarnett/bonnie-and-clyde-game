// What this machine shows of the law. Everything comes from replicated state, so somebody who has just joined sees the same.

#include "BCGameFramework.h"
#include "BCLawPlayerComponent.h"
#include "BCLawStateComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

namespace
{
	const FName ArrestQuestion = TEXT("law_arrest");
	const FName JailQuestion = TEXT("law_jail");

	const UBCLawPlayerComponent* LawOf(const APlayerController* Player)
	{
		return Player && Player->PlayerState ? Player->PlayerState->FindComponentByClass<UBCLawPlayerComponent>() : nullptr;
	}

	FString LawDollars(int32 Cents)
	{
		return FString::Printf(TEXT("$%d"), Cents / 100);
	}

	/** The rows of the question to somebody in cuffs. The order is the same when it is shown and when it is answered. */
	void ArrestRows(const UBCLawPlayerComponent& Mine, TArray<EBCArrestChoice>& Rows, TArray<FString>& Texts)
	{
		Rows.Add(EBCArrestChoice::GoQuietly);
		Texts.Add(TEXT("Go quietly"));
		Rows.Add(EBCArrestChoice::TearLoose);
		Texts.Add(TEXT("Tear loose"));
		if (Mine.Prompt.BribePrice > 0)
		{
			Rows.Add(EBCArrestChoice::Bribe);
			Texts.Add(FString::Printf(TEXT("Offer him %s"), *LawDollars(Mine.Prompt.BribePrice)));
		}
	}

	void JailRows(const UBCLawPlayerComponent& Mine, TArray<EBCJailChoice>& Rows, TArray<FString>& Texts)
	{
		if (Mine.Jail.bPicking)
		{
			Rows.Add(EBCJailChoice::StopPicking);
			Texts.Add(TEXT("Hands off the lock"));
		}
		else
		{
			Rows.Add(EBCJailChoice::StartPicking);
			Texts.Add(TEXT("Work on the lock"));
		}
		Rows.Add(EBCJailChoice::PayFine);
		Texts.Add(FString::Printf(TEXT("Pay the fine, %s"), *LawDollars(Mine.Jail.Fine)));
		Rows.Add(EBCJailChoice::BribeTurnkey);
		Texts.Add(FString::Printf(TEXT("Slip the turnkey %s"), *LawDollars(Mine.Jail.TurnkeyPrice)));
	}
}

void UBCLawStateComponent::ShowNotice(const FBCLawNotice& Notice) const
{
	const APlayerController* Player = GetWorld() && GetNetMode() != NM_DedicatedServer ? GetWorld()->GetFirstPlayerController() : nullptr;
	const ABCPlayerState* Me = Player && Player->IsLocalController() ? Cast<ABCPlayerState>(Player->PlayerState) : nullptr;
	UBCUIServiceBase* UI = Me ? UBCUIServiceBase::Get(Player) : nullptr;
	if (!UI || (!Notice.About.IsNone() && Notice.About != Me->CastId))
	{
		return;
	}
	UI->ShowToast(Notice.Speaker.IsEmpty() ? Notice.Text : Notice.Speaker + TEXT(": ") + Notice.Text, EBCUITone::Law, TEXT("police"));
}

void UBCLawStateComponent::GetUIPrompts(const APlayerController* Player, TArray<FBCUIPrompt>& Out) const
{
	const UBCLawPlayerComponent* Mine = LawOf(Player);
	if (Mine && Mine->Custody == EBCCustody::Free && Mine->ArrestProgress > 0)
	{
		FBCUIPrompt& Prompt = Out.AddDefaulted_GetRef();
		Prompt.InputAction = TEXT("Sprint");
		Prompt.Text = TEXT("He has hold of you. Run!");
		Prompt.Progress = Mine->ArrestProgress / 100.f;
		Prompt.bCrime = true;
		Prompt.Priority = 40;
	}
}

void UBCLawStateComponent::GetUIMarkers(const APlayerController* Player, TArray<FBCUIMarker>& Out) const
{
	const UBCLawPlayerComponent* Mine = LawOf(Player);
	const AGameStateBase* Game = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	if (!Mine || !Game)
	{
		return;
	}
	for (const APlayerState* Someone : Game->PlayerArray)
	{
		const UBCLawPlayerComponent* Theirs = Someone && !Someone->IsInactive() ? Someone->FindComponentByClass<UBCLawPlayerComponent>() : nullptr;
		if (!Theirs || Theirs->Zone.Radius5 == 0)
		{
			continue;
		}
		FBCUIMarker& Marker = Out.AddDefaulted_GetRef();
		Marker.Id = FName(*FString::Printf(TEXT("law_zone_%d"), Someone->GetPlayerId()));
		Marker.Kind = TEXT("police");
		Marker.Position = Theirs->Zone.Centre;
		Marker.Radius = Theirs->Zone.RadiusMetres() * 100.f;
		Marker.Label = Theirs == Mine ? FString(TEXT("They are looking for you here")) : FString::Printf(TEXT("They are looking for %s here"), *Someone->GetPlayerName());
	}
	// Whoever is no friend of the law's customers does not care who telephones.
	for (const FBCLawCall& Call : Calls)
	{
		FBCUIMarker& Marker = Out.AddDefaulted_GetRef();
		Marker.Id = FName(*FString::Printf(TEXT("law_call_%d"), Call.Id));
		Marker.Kind = TEXT("danger");
		Marker.Position = Call.Location;
		Marker.Actor = Call.Witness;
		Marker.Label = TEXT("On the way to a telephone");
		Marker.bInWorld = true;
		Marker.bEdge = true;
	}
}

bool UBCLawStateComponent::GetUIChoice(const APlayerController* Player, FBCUIChoice& Out) const
{
	const UBCLawPlayerComponent* Mine = LawOf(Player);
	const AGameStateBase* Game = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	if (!Mine || !Game)
	{
		return false;
	}
	const float Now = static_cast<float>(Game->GetServerWorldTimeSeconds());
	if (Mine->Custody == EBCCustody::Held && Mine->Prompt.bActive)
	{
		TArray<EBCArrestChoice> Rows;
		ArrestRows(*Mine, Rows, Out.Options);
		Out.Id = ArrestQuestion;
		Out.Speaker = Mine->Prompt.Officer;
		Out.Question = TEXT("Hands behind your back. You are coming with me.");
		Out.TimeLeft = FMath::Max(0.f, Mine->Prompt.Deadline - Now);
		Out.Revision = Mine->Prompt.BribePrice;
		return true;
	}
	if (Mine->Custody == EBCCustody::Jailed)
	{
		TArray<EBCJailChoice> Rows;
		JailRows(*Mine, Rows, Out.Options);
		Out.Id = JailQuestion;
		Out.Speaker = TEXT("Behind bars");
		const int32 Steps = FMath::Max(0, FMath::CeilToInt32(Mine->Jail.NextRound - Now));
		Out.Question = FString::Printf(TEXT("The lock: %d of %d pins. "), Mine->Jail.PinsSet, Mine->Jail.PinsTotal)
			+ (Steps <= 5 ? FString(TEXT("Footsteps in the corridor. Hands off!")) : FString(TEXT("The corridor is quiet.")));
		Out.TimeLeft = FMath::Max(0.f, Mine->Jail.ReleaseTime - Now);
		Out.Revision = Mine->Jail.PinsSet * 4 + (Mine->Jail.bPicking ? 2 : 0) + (Steps <= 5 ? 1 : 0);
		return true;
	}
	return false;
}

bool UBCLawStateComponent::RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount)
{
	if (Action != TEXT("choice.pick") || (Id != ArrestQuestion && Id != JailQuestion))
	{
		return false;
	}
	UBCLawPlayerComponent* Mine = const_cast<UBCLawPlayerComponent*>(LawOf(Player));
	if (!Mine)
	{
		return true;
	}
	TArray<FString> Texts;
	if (Id == ArrestQuestion)
	{
		TArray<EBCArrestChoice> Rows;
		ArrestRows(*Mine, Rows, Texts);
		if (Rows.IsValidIndex(Amount))
		{
			Mine->RequestArrestChoice(Rows[Amount]);
		}
		return true;
	}
	TArray<EBCJailChoice> Rows;
	JailRows(*Mine, Rows, Texts);
	if (Rows.IsValidIndex(Amount))
	{
		Mine->RequestJailChoice(Rows[Amount]);
	}
	return true;
}

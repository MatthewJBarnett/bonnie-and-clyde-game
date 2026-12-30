// What this machine shows of the law. Everything comes from replicated state, so somebody who has just joined sees the same.

#include "BCGameFramework.h"
#include "BCLawPlayerComponent.h"
#include "BCLawStateComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCCharacterInterface.h"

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
		const FBCJailState& Jail = Mine.Jail;
		const auto Add = [&Rows, &Texts](EBCJailChoice Choice, const FString& Text)
		{
			Rows.Add(Choice);
			Texts.Add(Text);
		};
		if (Jail.Step == EBCBookStep::Question)
		{
			Add(EBCJailChoice::KeepSilent, TEXT("Say nothing"));
			if (!Jail.Truth.IsEmpty())
			{
				Add(EBCJailChoice::TellTruth, FString::Printf(TEXT("The truth: \"%s.\""), *Jail.Truth));
			}
			if (!Jail.Lie.IsEmpty())
			{
				Add(EBCJailChoice::TellLie, FString::Printf(TEXT("A lie: \"%s.\""), *Jail.Lie));
			}
			if (!Jail.Friend.IsEmpty())
			{
				Add(EBCJailChoice::NameSomebody, FString::Printf(TEXT("\"It was %s.\""), *Jail.Friend.Replace(TEXT("_"), TEXT(" "))));
			}
		}
		else if (Jail.Step == EBCBookStep::Cell)
		{
			Add(Jail.bPicking ? EBCJailChoice::StopPicking : EBCJailChoice::StartPicking, Jail.bPicking ? TEXT("Hands off the lock") : TEXT("Work on the lock"));
			Add(EBCJailChoice::Talk, TEXT("Talk to the next cell"));
			if (Jail.bOffer)
			{
				Add(EBCJailChoice::BuyBlade, TEXT("Buy the blade, $5"));
			}
			Add(EBCJailChoice::Window, Jail.bWindow ? TEXT("Down from the window") : TEXT("Up to the window"));
			if (Jail.bWindow)
			{
				Add(EBCJailChoice::CallOut, TEXT("Call out, or pass a note"));
			}
			Add(EBCJailChoice::BribeTurnkey, FString::Printf(TEXT("Slip the turnkey %s"), *LawDollars(Jail.TurnkeyPrice)));
		}
		// The front door is always there for whoever can pay.
		Add(EBCJailChoice::PayFine, FString::Printf(TEXT("Pay the fine, %s"), *LawDollars(Jail.Fine)));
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
	const IBCPlayerInterface* Controls = Cast<IBCPlayerInterface>(Player);
	const APawn* Person = Controls ? Controls->GetPlayerCharacter() : ToRawPtr(Player->GetPawn());
	// Where they are looking, one knows from seeing them look, or from the set under the dashboard.
	float Metres = 0.f;
	float Bearing = 0.f;
	const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person);
	const bool bTold = (Body && Body->GetSeat().Vehicle != nullptr) || (Mine->GetLawWarning(Metres, Bearing) && Metres < 200.f);
	for (const APlayerState* Someone : Game->PlayerArray)
	{
		const UBCLawPlayerComponent* Theirs = Someone && !Someone->IsInactive() ? Someone->FindComponentByClass<UBCLawPlayerComponent>() : nullptr;
		if (!bTold || !Theirs || Theirs->Zone.Radius5 == 0)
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
		if (!Call.bPlayers || !Person || FVector::DistSquared(Person->GetActorLocation(), Call.Location) > FMath::Square(8000.0))
		{
			// Somebody who runs two streets away is seen by nobody here.
			continue;
		}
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
		const FBCJailState& Cell = Mine->Jail;
		const int32 Steps = FMath::Max(0, FMath::CeilToInt32(Cell.NextRound - Now));
		Out.TimeLeft = FMath::Max(0.f, Cell.ReleaseTime - Now);
		if (Cell.Step != EBCBookStep::Cell)
		{
			Out.Speaker = TEXT("At the desk");
			Out.Question = Cell.Words;
			// A new question for each step, so that a key meant for the last one does not answer this one.
			Out.Revision = 1000 + static_cast<int32>(Cell.Step);
			return true;
		}
		Out.Speaker = Cell.bWindow ? TEXT("At the window") : TEXT("Behind bars");
		Out.Question = Cell.Words + (Cell.Words.IsEmpty() ? TEXT("") : TEXT("  ")) + FString::Printf(TEXT("The lock: %d of %d pins. "), Cell.PinsSet, Cell.PinsTotal)
			+ (Steps <= 5 ? TEXT("Footsteps in the corridor. Hands off!") : (Cell.bWatched ? TEXT("A friend keeps watch.") : TEXT("The corridor is quiet.")));
		Out.Revision = static_cast<int32>(FCrc::StrCrc32(*Cell.Words) % 100000) * 64 + Cell.PinsSet * 8 + (Cell.bPicking ? 4 : 0) + (Steps <= 5 ? 2 : 0) + (Cell.bWatched ? 1 : 0);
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

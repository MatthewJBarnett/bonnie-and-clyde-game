#include "BCLawCustody.h"

#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCLawCourts.h"
#include "BCLawDirector.h"
#include "BCLawOfficer.h"
#include "BCLawPlayerComponent.h"
#include "BCLawProps.h"
#include "BCLawSettings.h"
#include "BCLawSubsystem.h"
#include "BCLawWitnesses.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"

namespace BCLawJail
{
	constexpr int32 Pins = 4;
	/** Seconds of quiet work per pin. */
	constexpr float PinSeconds = 6.f;
	constexpr float ChoiceSeconds = 8.f;
	constexpr float FreeCuffsSeconds = 3.f;
	constexpr float FreeCellSeconds = 6.f;

	static const FBCLocation* Location(const UBCLawSubsystem& Law, FName Id)
	{
		const UGameInstance* GameInstance = Law.GetWorld()->GetGameInstance();
		const UBCDataSubsystem* Data = GameInstance ? GameInstance->GetSubsystem<UBCDataSubsystem>() : nullptr;
		return Data ? Data->FindLocation(Id) : nullptr;
	}
}

void FBCLawCustody::SetState(FBCOutlaw& Outlaw, EBCCustody Custody)
{
	Outlaw.Custody = Custody;
	if (IBCLawSuspectInterface* Suspect = BCLaw::Find<IBCLawSuspectInterface>(Outlaw.Pawn.Get()))
	{
		Suspect->OnCustodyChanged(Custody);
	}
	Law.Raise(TEXT("BC.Event.Law.Custody"), Outlaw.GetPawn(), Outlaw.Captor.Get(), Outlaw.LastSeen, Outlaw.Id, static_cast<float>(Custody));
}

// ---- Hands on

void FBCLawCustody::Touch(FBCOutlaw& Outlaw, ABCLawOfficer& Officer, float DeltaTime)
{
	if (Outlaw.Custody != EBCCustody::Free || Outlaw.Shown < 1.f || Law.Now() < Outlaw.SafeUntil)
	{
		return;
	}
	// Two men do not cuff twice as fast.
	if (Outlaw.ArrestTouched >= Law.Now() - UE_SMALL_NUMBER && Outlaw.Captor.IsValid() && Outlaw.Captor.Get() != &Officer)
	{
		return;
	}
	const bool bEasy = Outlaw.bGaveUp || UBCLawSubsystem::BodyOf(Outlaw).bDown;
	Outlaw.Captor = &Officer;
	Outlaw.ArrestTouched = Law.Now();
	Outlaw.ArrestProgress += DeltaTime / (bEasy ? 1.1f : 2.4f);
	if (Outlaw.ArrestProgress >= 1.f)
	{
		Take(Outlaw, Officer);
	}
}

void FBCLawCustody::Take(FBCOutlaw& Outlaw, ABCLawOfficer& Officer)
{
	UBCLawSubsystem::PutOutOfCar(Outlaw);
	Outlaw.ArrestProgress = 0.f;
	Outlaw.HeldSince = Law.Now();
	Outlaw.bChoiceMade = false;
	Outlaw.Captor = &Officer;
	Outlaw.LastSeen = Outlaw.Pawn.IsValid() ? Outlaw.Pawn->GetActorLocation() : Outlaw.LastSeen;
	SetState(Outlaw, EBCCustody::Held);
	Officer.SetPose(EBCOfficerPose::Cuffing);
	Officer.Say(Outlaw.Shown >= 3.f ? FString(TEXT("You have led us a dance. Turn around.")) : FString(TEXT("Hands behind your back. You're coming with me.")));
	Law.Say(FString(), TEXT("In handcuffs. A friend could still pull you loose."), Outlaw.Id);
}

void FBCLawCustody::Release(FBCOutlaw& Outlaw)
{
	Outlaw.Captor = nullptr;
	Outlaw.ArrestProgress = 0.f;
	Outlaw.bGaveUp = false;
	Outlaw.bChoiceMade = false;
	SetState(Outlaw, EBCCustody::Free);
}

void FBCLawCustody::Surrender(FBCOutlaw& Outlaw)
{
	if (Outlaw.Custody == EBCCustody::Free && Outlaw.Shown >= 1.f && !UBCLawSubsystem::CarOf(Outlaw))
	{
		Outlaw.bGaveUp = true;
		Outlaw.GaveUpAt = Law.Now();
		Law.Raise(TEXT("BC.Event.Law.Surrender"), Outlaw.GetPawn(), nullptr, Outlaw.LastSeen, Outlaw.Id);
	}
}

void FBCLawCustody::Choose(FBCOutlaw& Outlaw, EBCArrestChoice Choice)
{
	ABCLawOfficer* Officer = Outlaw.Captor.Get();
	if (Outlaw.Custody != EBCCustody::Held || Outlaw.bChoiceMade || Law.Now() - Outlaw.HeldSince > BCLawJail::ChoiceSeconds + 0.5)
	{
		return;
	}
	Outlaw.bChoiceMade = true;
	if (Choice == EBCArrestChoice::Bribe)
	{
		const int32 Price = BribePrice(Outlaw);
		if (Price > 0 && Officer && BCLawTables::GetAgency(Officer->Agency).bBribable && Law.TakeMoney(Outlaw, Price, TEXT("bribe")))
		{
			++Outlaw.Bribes;
			const float Odds = FMath::Clamp(0.78f - Outlaw.OfficersKilled * 0.04f, 0.1f, 0.95f);
			if (FMath::FRand() < Odds)
			{
				Officer->Say(TEXT("Funny, my eyes ain't what they were. Be over the county line by supper."));
				Release(Outlaw);
				Outlaw.SafeUntil = Law.Now() + 6.0;
				Law.ClearOutlaw(Outlaw, false, false);
				return;
			}
			Officer->Say(TEXT("You think I'm for sale? That's one more charge, friend."));
			Outlaw.Fine += 2000;
		}
	}
	else if (Choice == EBCArrestChoice::TearLoose)
	{
		// Whoever takes a beating well is hard to hold on to.
		const float Stamina = 1.f / FMath::Max(0.4f, Law.Mod(Outlaw, TEXT("damageTaken")));
		const float Odds = FMath::Clamp(0.55f - Outlaw.Shown * 0.10f + (Stamina - 1.f) * 0.3f, 0.1f, 0.8f);
		if (FMath::FRand() < Odds)
		{
			if (Officer)
			{
				Officer->Stun = 2.4f;
				Officer->SetPose(EBCOfficerPose::Alert);
			}
			Release(Outlaw);
			Outlaw.SafeUntil = Law.Now() + 1.5;
			Law.Witnesses().Record(BCLawTables::GetCrime(TEXT("resisting")), Outlaw, nullptr, Outlaw.LastSeen, 1.f, NAME_None);
			return;
		}
		if (Officer)
		{
			Officer->Say(TEXT("Oh no you don't."));
		}
		Outlaw.Fine += 1000;
	}
}

// ---- Bribes on the open road

int32 FBCLawCustody::BribePrice(const FBCOutlaw& Outlaw) const
{
	if (Outlaw.Shown < 1.f || Outlaw.Shown >= 3.f || Outlaw.bLethal || Outlaw.Custody == EBCCustody::Jailed)
	{
		return 0;
	}
	const float Dollars = 15.f + FMath::Pow(FMath::Max(Outlaw.Shown, 0.5f), 1.7f) * 22.f + Outlaw.Bribes * 6.f;
	return FMath::RoundToInt32(Dollars * Law.Mod(Outlaw, TEXT("bribeCost")) / 5.f) * 500;
}

void FBCLawCustody::Bribe(FBCOutlaw& Outlaw, ABCLawOfficer* Officer)
{
	const APawn* Pawn = Outlaw.Pawn.Get();
	const int32 Price = BribePrice(Outlaw);
	const double Time = Law.Now();
	if (!Pawn || !Officer || !Officer->IsActive() || Price <= 0 || Outlaw.Custody != EBCCustody::Free || Time - Outlaw.LastBribe < 10.0
		|| FVector::Dist(Pawn->GetActorLocation(), Officer->GetActorLocation()) > 350.0 || !BCLawTables::GetAgency(Officer->Agency).bBribable)
	{
		return;
	}
	Outlaw.LastBribe = Time;
	if (!Law.TakeMoney(Outlaw, Price, TEXT("bribe")))
	{
		Law.Say(FString(), TEXT("Not enough money."), Outlaw.Id);
		return;
	}
	++Outlaw.Bribes;
	if (FMath::FRand() < FMath::Clamp(0.78f - Outlaw.OfficersKilled * 0.04f, 0.1f, 0.95f))
	{
		Officer->Say(TEXT("I never saw this motor car. Go on."));
		Outlaw.SafeUntil = Time + 6.0;
		Law.ClearOutlaw(Outlaw, false, false);
	}
	else
	{
		Officer->Say(TEXT("You think I'm for sale?"));
		Law.Witnesses().Record(BCLawTables::GetCrime(TEXT("bribery")), Outlaw, Officer, Pawn->GetActorLocation(), 1.f, NAME_None);
	}
}

int32 FBCLawCustody::GreasePrice(const FBCOutlaw& Outlaw) const
{
	const FVector2D* Memory = Outlaw.Memory.Find(Outlaw.Region);
	return Memory && Memory->X >= 0.8 ? FMath::RoundToInt32(static_cast<float>(Memory->X) * 45.f * Law.Mod(Outlaw, TEXT("bribeCost")) / 5.f) * 500 : 0;
}

void FBCLawCustody::GreaseDesk(FBCOutlaw& Outlaw, FName StationId)
{
	const FBCLocation* Station = BCLawJail::Location(Law, StationId);
	const APawn* Pawn = Outlaw.Pawn.Get();
	const int32 Price = GreasePrice(Outlaw);
	if (!Pawn || !Station || Station->Type != TEXT("police") || Outlaw.Shown >= 1.f || Outlaw.Custody != EBCCustody::Free || Price <= 0 || FVector::Dist2D(Pawn->GetActorLocation(), Station->Position) > 3500.0)
	{
		return;
	}
	if (Law.TakeMoney(Outlaw, Price, TEXT("police")))
	{
		Outlaw.Memory.Remove(Outlaw.Region);
		Outlaw.Bulletin = FBCLawBulletin();
		Law.Say(TEXT("Desk sergeant"), TEXT("That file? Must have fell behind the cabinet."), Outlaw.Id);
	}
	else
	{
		Law.Say(FString(), TEXT("Not enough money."), Outlaw.Id);
	}
}

// ---- Jail

FName FBCLawCustody::NearestJail(const FBCOutlaw& Outlaw) const
{
	const UGameInstance* GameInstance = Law.GetWorld()->GetGameInstance();
	const UBCDataSubsystem* Data = GameInstance ? GameInstance->GetSubsystem<UBCDataSubsystem>() : nullptr;
	const FName Wanted = Outlaw.Peak >= 4.f && Outlaw.Region == TEXT("texas") ? FName(TEXT("prison")) : FName(TEXT("police"));
	FName Best;
	double BestDistance = TNumericLimits<double>::Max();
	if (Data)
	{
		for (const TPair<FName, FBCLocation>& Pair : Data->GetLocations())
		{
			const double Distance = FVector::Dist2D(Pair.Value.Position, Outlaw.LastSeen);
			if (Pair.Value.Type == Wanted && Distance < BestDistance)
			{
				BestDistance = Distance;
				Best = Pair.Key;
			}
		}
	}
	return Best;
}

FTransform FBCLawCustody::CellPlace(FName JailId, int32 Slot, bool& bOutInterior) const
{
	const FName Tag(*(FString(TEXT("JailCell_")) + JailId.ToString()));
	int32 Found = 0;
	for (TActorIterator<AActor> It(Law.GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(Tag) && Found++ == Slot)
		{
			bOutInterior = true;
			return FTransform(It->GetActorRotation(), It->GetActorLocation());
		}
	}
	bOutInterior = false;
	// A row of cells in the yard behind the station.
	const FBCLocation* Station = BCLawJail::Location(Law, JailId);
	FVector Place = (Station ? Station->Position : FVector::ZeroVector) + FVector(-2200.0, (Slot - 2.5) * 260.0, 0.0);
	Law.FindGround(Place);
	return FTransform(FRotator(0.0, 180.0, 0.0), Place + FVector(0.0, 0.0, 12.0));
}

void FBCLawCustody::SendToJail(FBCOutlaw& Outlaw)
{
	const UBCLawSettings* Settings = GetDefault<UBCLawSettings>();
	Outlaw.JailId = NearestJail(Outlaw);
	++Outlaw.Arrests;
	// The court of rumour sits on the bench too: a town that loves them lets them off lightly, a town that hates them does not.
	const float Opinion = Law.Courts().LocalOpinion(Outlaw.Id, Outlaw.LastSeen);
	const float Stars = FMath::Max(Outlaw.Peak, Outlaw.Shown);
	const float Verdict = 1.f - Opinion * 0.35f;
	Outlaw.SentenceLeft = FMath::Clamp(Settings->BaseSentence * (0.6f + Stars * 0.47f) * Verdict * Law.Mod(Outlaw, TEXT("jailTime")), 15.f, Settings->MaxSentence);
	const float Dollars = FMath::Clamp((25.f + Outlaw.Arrests * 20.f + Stars * 35.f) * Verdict, 25.f, 400.f);
	Outlaw.Fine += FMath::RoundToInt32(Dollars / 5.f) * 500;
	Outlaw.PinsSet = 0;
	Outlaw.PinProgress = 0.f;
	Outlaw.bPicking = false;
	Outlaw.RoundIn = 20.f;
	const FString Officer = Outlaw.Captor.IsValid() ? Outlaw.Captor->OfficerName : FString(TEXT("the sheriff"));
	SetState(Outlaw, EBCCustody::Jailed);
	Outlaw.Captor = nullptr;
	Law.ClearOutlaw(Outlaw, false, false);
	Outlaw.Memory.Remove(Outlaw.Region);
	Law.Courts().Spread(Outlaw.Id, TEXT("arrest"), 0.05f, 0.4f + Stars * 0.2f, Outlaw.LastSeen);
	Law.Raise(TEXT("BC.Event.Law.Jailed"), Outlaw.GetPawn(), nullptr, Outlaw.LastSeen, Outlaw.Id, Outlaw.SentenceLeft);
	Law.Say(TEXT("Turnkey"), FString::Printf(TEXT("%s brought you in. The judge sits in the morning."), *Officer), Outlaw.Id);
	PutInCell(Outlaw);
}

void FBCLawCustody::PutInCell(FBCOutlaw& Outlaw)
{
	APawn* Pawn = Outlaw.Pawn.Get();
	if (!Pawn)
	{
		return;
	}
	TSet<int32> Taken;
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
	{
		if (Pair.Value.Get() != &Outlaw && Pair.Value->Custody == EBCCustody::Jailed && Pair.Value->JailId == Outlaw.JailId)
		{
			Taken.Add(Pair.Value->CellSlot);
		}
	}
	int32 Slot = 0;
	while (Taken.Contains(Slot))
	{
		++Slot;
	}
	Outlaw.CellSlot = Slot;
	bool bInterior = false;
	const FTransform Place = CellPlace(Outlaw.JailId, Slot, bInterior);
	if (const TWeakObjectPtr<ABCLawCell>* Old = Cells.Find(Outlaw.Id))
	{
		if (Old->IsValid())
		{
			(*Old)->Destroy();
		}
	}
	ABCLawCell* Cell = Law.GetWorld()->SpawnActorDeferred<ABCLawCell>(ABCLawCell::StaticClass(), Place, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Cell)
	{
		Cell->bOwnWalls = !bInterior;
		Cell->FinishSpawning(Place);
		Cells.Add(Outlaw.Id, Cell);
	}
	Pawn->TeleportTo(Place.GetLocation() + FVector(0.0, 0.0, 100.0), Place.Rotator(), false, true);
	if (UBCLawPlayerComponent* Component = Outlaw.PlayerState.IsValid() ? Outlaw.PlayerState->FindComponentByClass<UBCLawPlayerComponent>() : nullptr)
	{
		Component->BeginTransit();
	}
}

void FBCLawCustody::Reattach(FBCOutlaw& Outlaw)
{
	if (Outlaw.Custody == EBCCustody::Jailed)
	{
		SetState(Outlaw, EBCCustody::Jailed);
		PutInCell(Outlaw);
	}
}

void FBCLawCustody::WalkOut(FBCOutlaw& Outlaw, bool bEscaped, const FString& Words)
{
	const FBCLocation* Station = BCLawJail::Location(Law, Outlaw.JailId);
	if (const TWeakObjectPtr<ABCLawCell>* Cell = Cells.Find(Outlaw.Id))
	{
		if (Cell->IsValid())
		{
			(*Cell)->SetOpen(true);
			(*Cell)->SetLifeSpan(60.f);
		}
		Cells.Remove(Outlaw.Id);
	}
	Outlaw.Fine = 0;
	Outlaw.SentenceLeft = 0.f;
	Outlaw.CellSlot = INDEX_NONE;
	Outlaw.bPicking = false;
	Outlaw.Peak = 0.f;
	Release(Outlaw);
	Outlaw.SafeUntil = Law.Now() + (bEscaped ? 3.0 : 20.0);
	Law.Say(bEscaped ? FString() : FString(TEXT("Turnkey")), Words, Outlaw.Id);
	APawn* Pawn = Outlaw.Pawn.Get();
	if (!Pawn)
	{
		return;
	}
	if (!bEscaped)
	{
		// Out of the front door, a few steps down the street.
		FVector Street = (Station ? Station->Position : Pawn->GetActorLocation()) + FVector(1400.0, 0.0, 0.0);
		Law.FindGround(Street);
		Pawn->TeleportTo(Street + FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator, false, true);
	}
	else
	{
		Law.Raise(TEXT("BC.Event.Law.JailBreak"), Pawn, nullptr, Pawn->GetActorLocation(), Outlaw.JailId);
		Law.Witnesses().Record(BCLawTables::GetCrime(TEXT("jailbreak")), Outlaw, nullptr, Pawn->GetActorLocation(), 0.6f, Outlaw.JailId);
	}
}

void FBCLawCustody::JailChoice(FBCOutlaw& Outlaw, EBCJailChoice Choice)
{
	if (Outlaw.Custody != EBCCustody::Jailed)
	{
		return;
	}
	switch (Choice)
	{
	case EBCJailChoice::PayFine:
		if (Law.TakeMoney(Outlaw, Outlaw.Fine, TEXT("fine")))
		{
			WalkOut(Outlaw, false, TEXT("Paid in full. Mind the step."));
		}
		else
		{
			Law.Say(TEXT("Turnkey"), TEXT("Not enough here to buy you a hot meal."), Outlaw.Id);
		}
		break;
	case EBCJailChoice::BribeTurnkey:
		if (Law.Now() - Outlaw.LastBribe > 15.0)
		{
			FBCJailState State;
			FillJail(Outlaw, State);
			Outlaw.LastBribe = Law.Now();
			if (State.TurnkeyPrice > 0 && Law.TakeMoney(Outlaw, State.TurnkeyPrice, TEXT("bribe")))
			{
				++Outlaw.Bribes;
				if (FMath::FRand() < 0.7f)
				{
					// He forgot to turn the key. It still counts as a break if anyone sees.
					WalkOut(Outlaw, true, TEXT("The turnkey dropped his keys and went for coffee."));
				}
				else
				{
					Law.Say(TEXT("Turnkey"), TEXT("Much obliged. What money?"), Outlaw.Id);
				}
			}
		}
		break;
	case EBCJailChoice::StartPicking:
		Outlaw.bPicking = true;
		break;
	case EBCJailChoice::StopPicking:
		Outlaw.bPicking = false;
		break;
	}
}

void FBCLawCustody::FillPrompt(const FBCOutlaw& Outlaw, FBCArrestPrompt& Out) const
{
	Out = FBCArrestPrompt();
	if (Outlaw.Custody != EBCCustody::Held || Outlaw.bChoiceMade)
	{
		return;
	}
	const ABCLawOfficer* Officer = Outlaw.Captor.Get();
	const AGameStateBase* GameState = Law.GetWorld()->GetGameState();
	const double ServerTime = GameState ? GameState->GetServerWorldTimeSeconds() : Law.Now();
	Out.bActive = true;
	Out.Officer = Officer ? Officer->OfficerName : FString();
	Out.BribePrice = Officer && BCLawTables::GetAgency(Officer->Agency).bBribable ? BribePrice(Outlaw) : 0;
	Out.Deadline = static_cast<float>(ServerTime + BCLawJail::ChoiceSeconds - (Law.Now() - Outlaw.HeldSince));
}

void FBCLawCustody::FillJail(const FBCOutlaw& Outlaw, FBCJailState& Out) const
{
	Out = FBCJailState();
	if (Outlaw.Custody != EBCCustody::Jailed)
	{
		return;
	}
	const AGameStateBase* GameState = Law.GetWorld()->GetGameState();
	const double ServerTime = GameState ? GameState->GetServerWorldTimeSeconds() : Law.Now();
	Out.JailId = Outlaw.JailId;
	Out.ReleaseTime = static_cast<float>(ServerTime + Outlaw.SentenceLeft);
	Out.Fine = Outlaw.Fine;
	Out.TurnkeyPrice = FMath::RoundToInt32(Outlaw.Fine * 0.6f * Law.Mod(Outlaw, TEXT("bribeCost")) / 100.f) * 100;
	Out.PinsSet = static_cast<uint8>(FMath::Clamp(Outlaw.PinsSet, 0, BCLawJail::Pins));
	Out.PinsTotal = BCLawJail::Pins;
	Out.PinProgress = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Outlaw.PinProgress * 20.f) * 5, 0, 100));
	Out.bPicking = Outlaw.bPicking;
	Out.NextRound = static_cast<float>(ServerTime + Outlaw.RoundIn);
}

// ---- Friends

void FBCLawCustody::SetFreeing(FBCOutlaw& Rescuer, FBCOutlaw* Prisoner)
{
	const FName Id = Rescuer.Id;
	Freeing.RemoveAll([Id](const FFreeing& Entry) { return Entry.Rescuer == Id; });
	if (Prisoner && Prisoner != &Rescuer && Rescuer.Custody == EBCCustody::Free && Prisoner->Custody != EBCCustody::Free)
	{
		FFreeing& Entry = Freeing.AddDefaulted_GetRef();
		Entry.Rescuer = Id;
		Entry.Prisoner = Prisoner->Id;
	}
}

void FBCLawCustody::OnBlast(const FVector& Where, float Metres)
{
	TArray<FBCOutlaw*> Out;
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
	{
		if (Pair.Value->Custody == EBCCustody::Jailed && Pair.Value->Pawn.IsValid() && FVector::Dist(Pair.Value->Pawn->GetActorLocation(), Where) < Metres * 100.0)
		{
			Out.Add(Pair.Value.Get());
		}
	}
	for (FBCOutlaw* Outlaw : Out)
	{
		WalkOut(*Outlaw, true, TEXT("The wall is down. Run."));
	}
}

// ---- Time

void FBCLawCustody::TickHeld(FBCOutlaw& Outlaw, float DeltaTime)
{
	ABCLawOfficer* Officer = Outlaw.Captor.Get();
	const APawn* Pawn = Outlaw.Pawn.Get();
	if (!Officer || !Officer->IsActive() || Officer->bWithdrawn || !Pawn || FVector::Dist(Officer->GetActorLocation(), Pawn->GetActorLocation()) > 600.0)
	{
		if (Pawn)
		{
			Law.Say(FString(), TEXT("Nobody has hold of you. Run."), Outlaw.Id);
			Release(Outlaw);
			Outlaw.SafeUntil = Law.Now() + 3.0;
		}
		return;
	}
	Officer->SetPose(EBCOfficerPose::Cuffing);
	const double Held = Law.Now() - Outlaw.HeldSince;
	if (!Outlaw.bChoiceMade && Held > BCLawJail::ChoiceSeconds)
	{
		Outlaw.bChoiceMade = true;
	}
	if (Held > GetDefault<UBCLawSettings>()->HeldSeconds)
	{
		SendToJail(Outlaw);
	}
}

void FBCLawCustody::TickJail(FBCOutlaw& Outlaw, float DeltaTime)
{
	if (!Outlaw.Pawn.IsValid())
	{
		// Not here: time stands still for them.
		return;
	}
	Outlaw.SentenceLeft -= DeltaTime;
	if (Outlaw.SentenceLeft <= 0.f)
	{
		WalkOut(Outlaw, false, TEXT("Time served. Try honest work."));
		return;
	}
	Outlaw.RoundIn -= DeltaTime;
	if (Outlaw.RoundIn <= 0.f && Outlaw.RoundIn > -4.f && Outlaw.bPicking)
	{
		Outlaw.bPicking = false;
		Outlaw.PinsSet = FMath::Max(0, Outlaw.PinsSet - 2);
		Outlaw.PinProgress = 0.f;
		Outlaw.SentenceLeft = FMath::Min(Outlaw.SentenceLeft + 15.f, GetDefault<UBCLawSettings>()->MaxSentence);
		Law.Say(TEXT("Turnkey"), TEXT("What have you got there? Hand it over."), Outlaw.Id);
	}
	if (Outlaw.RoundIn <= -4.f)
	{
		Outlaw.RoundIn = FMath::FRandRange(14.f, 26.f);
	}
	if (Outlaw.bPicking)
	{
		Outlaw.PinProgress += DeltaTime / (BCLawJail::PinSeconds * FMath::Clamp(Law.Mod(Outlaw, TEXT("jailTime")), 0.4f, 1.5f));
		if (Outlaw.PinProgress >= 1.f)
		{
			Outlaw.PinProgress = 0.f;
			if (++Outlaw.PinsSet >= BCLawJail::Pins)
			{
				WalkOut(Outlaw, true, TEXT("The bolt gives. Walk, don't run."));
			}
		}
	}
}

void FBCLawCustody::Tick(float DeltaTime)
{
	TArray<FBCOutlaw*> People;
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
	{
		People.Add(Pair.Value.Get());
	}
	for (FBCOutlaw* Outlaw : People)
	{
		switch (Outlaw->Custody)
		{
		case EBCCustody::Held:
			TickHeld(*Outlaw, DeltaTime);
			break;
		case EBCCustody::Jailed:
			TickJail(*Outlaw, DeltaTime);
			break;
		default:
			if (Law.Now() - Outlaw->ArrestTouched > 0.3 && Outlaw->ArrestProgress > 0.f)
			{
				Outlaw->ArrestProgress = FMath::Max(0.f, Outlaw->ArrestProgress - DeltaTime * 0.8f);
			}
			if (Outlaw->bGaveUp && Law.Now() - Outlaw->GaveUpAt > 1.0 && Outlaw->Pawn.IsValid() && Outlaw->Pawn->GetVelocity().Size2D() > 200.0)
			{
				// Hands up, and then running: that is resisting.
				Outlaw->bGaveUp = false;
				Law.Witnesses().Record(BCLawTables::GetCrime(TEXT("resisting")), *Outlaw, nullptr, Outlaw->Pawn->GetActorLocation(), 1.f, NAME_None);
			}
			break;
		}
	}
	for (int32 Index = Freeing.Num() - 1; Index >= 0; --Index)
	{
		FFreeing& Entry = Freeing[Index];
		FBCOutlaw* Rescuer = Law.FindOutlaw(Entry.Rescuer);
		FBCOutlaw* Prisoner = Law.FindOutlaw(Entry.Prisoner);
		const APawn* A = Rescuer ? Rescuer->GetPawn() : nullptr;
		const APawn* B = Prisoner ? Prisoner->GetPawn() : nullptr;
		if (!A || !B || Rescuer->Custody != EBCCustody::Free || Prisoner->Custody == EBCCustody::Free || FVector::Dist(A->GetActorLocation(), B->GetActorLocation()) > 330.0 || UBCLawSubsystem::BodyOf(*Rescuer).bDown)
		{
			Freeing.RemoveAt(Index);
			continue;
		}
		Entry.Time += DeltaTime;
		const bool bCell = Prisoner->Custody == EBCCustody::Jailed;
		if (Entry.Time >= (bCell ? BCLawJail::FreeCellSeconds : BCLawJail::FreeCuffsSeconds))
		{
			Freeing.RemoveAt(Index);
			Law.Witnesses().RecordHelp(*Rescuer, *Prisoner, 0.9f, A->GetActorLocation());
			if (bCell)
			{
				WalkOut(*Prisoner, true, TEXT("The door is open. Run."));
			}
			else
			{
				if (ABCLawOfficer* Officer = Prisoner->Captor.Get())
				{
					Officer->Stun = 3.f;
					Officer->SetPose(EBCOfficerPose::Alert);
				}
				Release(*Prisoner);
				Prisoner->SafeUntil = Law.Now() + 2.0;
			}
		}
	}
}

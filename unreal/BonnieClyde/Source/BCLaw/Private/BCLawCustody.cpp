#include "BCLawCustody.h"

#include "BCDataSubsystem.h"
#include "BCTestMap.h"
#include "BCGameFramework.h"
#include "BCLawCourts.h"
#include "BCLawDirector.h"
#include "BCLawMan.h"
#include "BCLawProps.h"
#include "BCLawSettings.h"
#include "BCLawSubsystem.h"
#include "BCLawWitnesses.h"
#include "BCLog.h"
#include "BCPair.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCMissionsInterface.h"

namespace BCLawJail
{
	constexpr int32 Pins = 4;
	/** Seconds of quiet work per pin. */
	constexpr float PinSeconds = 6.f;
	constexpr float ChoiceSeconds = 8.f;
	/** In Grapevine: from the handcuffs to the street. */
	constexpr double ShortSeconds = 5.0;
	/** In Grapevine: hands up, and nobody comes. */
	constexpr float ShortHandsUp = 15.f;
	/** The same, while an officer is near or on the way: the first one needs about half a minute. */
	constexpr float ShortHandsUpSeen = 45.f;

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

void FBCLawCustody::Touch(FBCOutlaw& Outlaw, FBCLawMan& Officer, float DeltaTime)
{
	if (Outlaw.Custody != EBCCustody::Free || Outlaw.Shown < 1.f || Law.Now() < Outlaw.SafeUntil)
	{
		return;
	}
	// Two men do not cuff twice as fast.
	if (Outlaw.ArrestTouched >= Law.Now() - UE_SMALL_NUMBER && Outlaw.Captor.IsValid() && Outlaw.Captor.Get() != Officer.Pawn.Get())
	{
		return;
	}
	const bool bEasy = Outlaw.bGaveUp || UBCLawSubsystem::BodyOf(Outlaw).bDown;
	Outlaw.Captor = Officer.Pawn;
	Outlaw.ArrestTouched = Law.Now();
	Outlaw.ArrestProgress += DeltaTime / (bEasy ? 1.1f : 2.4f);
	if (Outlaw.ArrestProgress >= 1.f)
	{
		Take(Outlaw, Officer.Pawn.Get());
	}
}

bool FBCLawCustody::IsShort() const
{
	return BCTestMap::IsTownGame(Law.GetWorld());
}

bool FBCLawCustody::TakeGuns(const FBCOutlaw& Outlaw) const
{
	IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Outlaw.Pawn.Get());
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(Law.GetWorld());
	FBCMissionView View;
	if (!Combatant || !Outlaw.bPlayer || (Missions && Missions->GetMissionView(Outlaw.PlayerState.Get(), View)))
	{
		return false;
	}
	bool bTaken = false;
	TArray<FBCLoadoutEntry> Loadout;
	Combatant->GetLoadout(Loadout);
	for (const FBCLoadoutEntry& Gun : Loadout)
	{
		bTaken |= !Gun.Weapon.IsNone() && Gun.Weapon != TEXT("fists") && Combatant->TakeWeapon(Gun.Weapon);
	}
	return bTaken;
}

void FBCLawCustody::SendHome(FBCOutlaw& Outlaw)
{
	Outlaw.bHomeDue = false;
	const float Stars = FMath::Max(Outlaw.Peak, Outlaw.Shown);
	APawn* Pawn = Outlaw.Pawn.Get();
	++Outlaw.Arrests;
	Law.ClearOutlaw(Outlaw, false, false);
	Law.Witnesses().Settle(Outlaw.Id);
	Outlaw.Memory.Remove(Outlaw.Region);
	Outlaw.Peak = 0.f;
	Outlaw.Fine = 0;
	Outlaw.SentenceLeft = 0.f;
	Outlaw.CellDoor = 0;
	Outlaw.bPicking = false;
	Outlaw.Booking = FBCLawBooking();
	if (IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Pawn))
	{
		Combatant->EndSurrender();
	}
	if (UBCInteractionServiceBase* Houses = Pawn ? UBCInteractionServiceBase::Get(Law.GetWorld()) : nullptr)
	{
		// The sack stays where they were taken, for a friend or for a way back.
		Houses->DropEverything(Pawn);
	}
	Release(Outlaw);
	Outlaw.SafeUntil = Law.Now() + 20.0;
	Outlaw.SettledUntilDay = Law.Day() + 1.0;
	if (TakeGuns(Outlaw))
	{
		Law.Say(FString(), TEXT("The police took your weapons"), Outlaw.Id);
	}
	// 20 dollars at one star, 60 at five. Whoever has less pays what they have.
	const ABCPlayerState* Player = Cast<ABCPlayerState>(Outlaw.PlayerState.Get());
	const int64 Price = Player ? FMath::Clamp<int64>(static_cast<int64>(Player->Money), 0, (10 + 10 * FMath::Clamp(FMath::FloorToInt32(Stars), 1, 5)) * 100) : 0;
	if (Price > 0 && Law.TakeMoney(Outlaw, Price, TEXT("fine")))
	{
		Law.Say(FString(), FString::Printf(TEXT("Fine: $%d"), static_cast<int32>(Price / 100)), Outlaw.Id);
	}
	const AGameStateBase* State = Law.GetWorld()->GetGameState();
	IBCPartyInterface* Party = State ? Cast<IBCPartyInterface>(State->FindComponentByInterface(UBCPartyInterface::StaticClass())) : nullptr;
	if (Party && Pawn && (Outlaw.bPlayer || Party->GetPartner() == Pawn))
	{
		// The partner comes back to the player.
		Party->Respawn(Pawn, Outlaw.bPlayer);
	}
}

void FBCLawCustody::Take(FBCOutlaw& Outlaw, APawn* Officer)
{
	if (Outlaw.Custody != EBCCustody::Free || Outlaw.Shown < 1.f || !Officer || !Outlaw.Pawn.IsValid())
	{
		return;
	}
	UBCLawSubsystem::PutOutOfCar(Outlaw);
	Outlaw.ArrestProgress = 0.f;
	Outlaw.HeldSince = Law.Now();
	// In Grapevine there is nothing to choose: it is over in five seconds.
	Outlaw.bChoiceMade = IsShort();
	Outlaw.Captor = Officer;
	Outlaw.LastSeen = Outlaw.Pawn->GetActorLocation();
	SetState(Outlaw, EBCCustody::Held);
	if (FBCLawMan* Man = Law.Director().FindMan(Officer))
	{
		Man->Order(EBCManTask::Hold, FVector::ZeroVector, Outlaw.Pawn.Get());
	}
	UBCLawSubsystem::LetSpeak(Officer, Outlaw.Shown >= 3.f && Outlaw.Escapes > 0 ? TEXT("We've been looking for you for a long time. Turn around.") : TEXT("Hands behind your back. You're coming with me."));
	Law.Raise(TEXT("BC.Event.Law.Arrested"), Officer, Outlaw.GetPawn(), Outlaw.LastSeen, Outlaw.Id, Outlaw.Shown);
	if (IsShort())
	{
		if (BCPair::Arrest(Outlaw.Pawn.Get(), Officer))
		{
			// The picture is dark when the clip ends, and then they stand before the jail.
			Outlaw.HeldSince -= BCLawJail::ShortSeconds - (BCPair::ArrestSeconds + 0.1);
		}
		return;
	}
	Law.Say(FString(), HelpIsNear(Outlaw) ? TEXT("A friend can still free you") : TEXT("You are under arrest"), Outlaw.Id);
}

void FBCLawCustody::Release(FBCOutlaw& Outlaw)
{
	Outlaw.Captor = nullptr;
	Outlaw.ArrestProgress = 0.f;
	Outlaw.bGaveUp = false;
	Outlaw.bChoiceMade = false;
	SetState(Outlaw, EBCCustody::Free);
}

bool FBCLawCustody::Carry(FBCOutlaw& Outlaw, bool bOfficersThere)
{
	const APawn* Pawn = Outlaw.Pawn.Get();
	if (!Pawn || !Outlaw.bPlayer || Outlaw.Custody != EBCCustody::Free || Outlaw.Shown < 1.f || Outlaw.IsAway())
	{
		return false;
	}
	if (IsShort() && bOfficersThere)
	{
		// Shot down in Grapevine: that is a death, and the doctor's.
		return false;
	}
	if ((bOfficersThere && !Law.Director().OfficersNear(Pawn->GetActorLocation(), 120.f)) || (!IsShort() && NearestJail(Outlaw).IsNone()))
	{
		return false;
	}
	UBCLawSubsystem::PutOutOfCar(Outlaw);
	Outlaw.ArrestProgress = 0.f;
	Outlaw.HeldSince = Law.Now();
	Outlaw.LastSeen = Pawn->GetActorLocation();
	Law.Raise(TEXT("BC.Event.Law.Arrested"), nullptr, Outlaw.GetPawn(), Outlaw.LastSeen, Outlaw.Id, Outlaw.Shown);
	if (IsShort())
	{
		SendHome(Outlaw);
		return true;
	}
	SendToJail(Outlaw, bOfficersThere);
	return true;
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
	FBCLawMan* Officer = Law.Director().FindMan(Outlaw.Captor.Get());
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
				Officer->Say(TEXT("All right, I'll say that I didn't see you. Leave this county today."));
				Release(Outlaw);
				Outlaw.SafeUntil = Law.Now() + 6.0;
				Outlaw.SettledUntilDay = Law.Day() + 0.25;
				Law.ClearOutlaw(Outlaw, false, false);
				return;
			}
			Officer->Say(TEXT("I don't take bribes. Now you're under arrest for that too."));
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
			}
			Release(Outlaw);
			Outlaw.SafeUntil = Law.Now() + 1.5;
			Law.Witnesses().Record(BCLawTables::GetCrime(TEXT("resisting")), Outlaw, nullptr, Outlaw.LastSeen, 1.f, NAME_None);
			return;
		}
		if (Officer)
		{
			Officer->Say(TEXT("Stop that! You're not getting away."));
		}
		Outlaw.Fine += 1000;
	}
	if (!HelpIsNear(Outlaw))
	{
		// It is settled, and nobody is coming: no reason to stand there any longer.
		Outlaw.HeldSince = FMath::Min(Outlaw.HeldSince, Law.Now() - GetDefault<UBCLawSettings>()->HeldSeconds + 2.5);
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

bool FBCLawCustody::Bribe(FBCOutlaw& Outlaw, FBCLawMan* Officer)
{
	const APawn* Pawn = Outlaw.Pawn.Get();
	const int32 Price = BribePrice(Outlaw);
	const double Time = Law.Now();
	if (!Pawn || !Officer || !Officer->IsActive() || Price <= 0 || Outlaw.Custody != EBCCustody::Free || Time - Outlaw.LastBribe < 10.0
		|| FVector::Dist(Pawn->GetActorLocation(), Officer->GetActorLocation()) > 350.0 || !BCLawTables::GetAgency(Officer->Agency).bBribable)
	{
		return false;
	}
	Outlaw.LastBribe = Time;
	if (!Law.TakeMoney(Outlaw, Price, TEXT("bribe")))
	{
		Law.Say(FString(), TEXT("Not enough money."), Outlaw.Id);
		return false;
	}
	++Outlaw.Bribes;
	if (FMath::FRand() < FMath::Clamp(0.78f - Outlaw.OfficersKilled * 0.04f, 0.1f, 0.95f))
	{
		Officer->Say(TEXT("All right, I didn't see this car. Drive on."));
		Outlaw.SafeUntil = Time + 6.0;
		Outlaw.SettledUntilDay = Law.Day() + 0.25;
		Law.ClearOutlaw(Outlaw, false, false);
	}
	else
	{
		Officer->Say(TEXT("I don't take bribes."));
		Law.Witnesses().Record(BCLawTables::GetCrime(TEXT("bribery")), Outlaw, Officer->Pawn.Get(), Pawn->GetActorLocation(), 1.f, NAME_None);
	}
	return true;
}

int32 FBCLawCustody::GreasePrice(const FBCOutlaw& Outlaw) const
{
	const FVector2D* Memory = Outlaw.Memory.Find(Outlaw.Region);
	return Memory && Memory->X >= 0.8 ? FMath::RoundToInt32(static_cast<float>(Memory->X) * 45.f * Law.Mod(Outlaw, TEXT("bribeCost")) / 5.f) * 500 : 0;
}

bool FBCLawCustody::GreaseDesk(FBCOutlaw& Outlaw, FName StationId)
{
	const FBCLocation* Station = BCLawJail::Location(Law, StationId);
	const APawn* Pawn = Outlaw.Pawn.Get();
	const int32 Price = GreasePrice(Outlaw);
	if (!Pawn || !Station || Station->Type != TEXT("police") || Outlaw.Shown >= 1.f || Outlaw.Custody != EBCCustody::Free || Price <= 0 || FVector::Dist2D(Pawn->GetActorLocation(), Station->Position) > 3500.0)
	{
		return false;
	}
	if (Law.TakeMoney(Outlaw, Price, TEXT("police")))
	{
		Outlaw.Memory.Remove(Outlaw.Region);
		Outlaw.Bulletin = FBCLawBulletin();
		Law.Say(TEXT("Desk sergeant"), TEXT("I've taken your file out of the cabinet. Nobody will find it."), Outlaw.Id);
		return true;
	}
	Law.Say(FString(), TEXT("Not enough money."), Outlaw.Id);
	return false;
}

// ---- Jail

FName FBCLawCustody::NearestJail(const FBCOutlaw& Outlaw) const
{
	const UGameInstance* GameInstance = Law.GetWorld()->GetGameInstance();
	const UBCDataSubsystem* Data = GameInstance ? GameInstance->GetSubsystem<UBCDataSubsystem>() : nullptr;
	// The small game has no prison: the police station has to do.
	const FName Wanted = !BCTestMap::IsTownGame(Law.GetWorld()) && Outlaw.Peak >= 4.f && Outlaw.Region == TEXT("texas") ? FName(TEXT("prison")) : FName(TEXT("police"));
	FName Best;
	double BestDistance = TNumericLimits<double>::Max();
	if (Data)
	{
		for (const TPair<FName, FBCLocation>& Pair : Data->GetLocations())
		{
			const double Distance = FVector::Dist2D(Pair.Value.Position, Outlaw.LastSeen);
			if (Pair.Value.Type == Wanted && Distance < BestDistance && BCTestMap::IsPlaceHere(Law.GetWorld(), Pair.Key))
			{
				BestDistance = Distance;
				Best = Pair.Key;
			}
		}
	}
	return Best;
}

bool FBCLawCustody::FindCell(FBCOutlaw& Outlaw) const
{
	Outlaw.CellDoor = 0;
	const UBCInteractionServiceBase* Houses = UBCInteractionServiceBase::Get(Law.GetWorld());
	const FBCPlace* Station = Houses ? Houses->FindPlace(Outlaw.JailId) : nullptr;
	if (!Station)
	{
		return false;
	}
	TSet<uint32> Taken;
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
	{
		if (Pair.Value.Get() != &Outlaw && Pair.Value->Custody == EBCCustody::Jailed && Pair.Value->JailId == Outlaw.JailId)
		{
			Taken.Add(Pair.Value->CellDoor);
		}
	}
	// A prisoner's bunk and the door of the same room. With every cell full the last one is shared.
	const FBCMark* Bunk = nullptr;
	const FBCDoorInfo* Door = nullptr;
	for (const FBCMark& Mark : Station->Marks)
	{
		if (Mark.Role != TEXT("prisoner"))
		{
			continue;
		}
		const FName Room = Mark.Room;
		const FBCDoorInfo* Candidate = Station->Doors.FindByPredicate([Room](const FBCDoorInfo& Entry) { return Entry.RoomA == Room || Entry.RoomB == Room; });
		if (!Candidate)
		{
			continue;
		}
		Bunk = &Mark;
		Door = Candidate;
		if (!Taken.Contains(Candidate->Id))
		{
			break;
		}
	}
	if (!Bunk)
	{
		return false;
	}
	Outlaw.CellDoor = Door->Id;
	// A step from the door, on the floor: beds are not for standing on.
	const FVector Inwards = (Bunk->Location - Door->Location).GetSafeNormal2D();
	Outlaw.CellPlace = Door->Location + Inwards * 130.0;
	return true;
}

void FBCLawCustody::Move(const FBCOutlaw& Outlaw, const FVector& Ground, double Yaw)
{
	APawn* Pawn = Outlaw.Pawn.Get();
	const FVector Place = Ground + FVector(0.0, 0.0, 95.0);
	const FRotator Facing(0.0, Yaw, 0.0);
	if (IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn))
	{
		// Holds them until the ground there has loaded on their machine.
		Person->TeleportCharacter(Place, Facing);
	}
	else if (Pawn)
	{
		Pawn->TeleportTo(Place, Facing, false, true);
		if (const ACharacter* Body = Cast<ACharacter>(Pawn))
		{
			// A companion's cell may lie where nobody is, with no floor loaded: they stay put until they are let out.
			if (Outlaw.Custody == EBCCustody::Jailed)
			{
				Body->GetCharacterMovement()->DisableMovement();
			}
			else
			{
				Body->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
			}
		}
	}
}

FBCOutlaw* FBCLawCustody::HeldNear(const FVector& Where, float Metres) const
{
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
	{
		if (Pair.Value->Custody == EBCCustody::Held && Pair.Value->Pawn.IsValid() && FVector::Dist(Pair.Value->Pawn->GetActorLocation(), Where) < Metres * 100.0)
		{
			return Pair.Value.Get();
		}
	}
	return nullptr;
}

FBCOutlaw* FBCLawCustody::PrisonerBehind(uint32 Door) const
{
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
	{
		if (Door != 0 && Pair.Value->Custody == EBCCustody::Jailed && Pair.Value->CellDoor == Door)
		{
			return Pair.Value.Get();
		}
	}
	return nullptr;
}

bool FBCLawCustody::Judge(const FBCOutlaw& Outlaw, FName& OutJail, float& OutSentence, int32& OutFine) const
{
	const UBCLawSettings* Settings = GetDefault<UBCLawSettings>();
	OutJail = NearestJail(Outlaw);
	// The court of rumour sits on the bench too: a town that loves them lets them off lightly, a town that hates them does not.
	const float Opinion = Law.Courts().LocalOpinion(Outlaw.Id, Outlaw.LastSeen);
	const float Stars = FMath::Max(Outlaw.Peak, Outlaw.Shown);
	const float Verdict = 1.f - Opinion * 0.35f;
	OutSentence = FMath::Clamp(Settings->BaseSentence * (0.6f + Stars * 0.47f) * Verdict * Law.Mod(Outlaw, TEXT("jailTime")), 15.f, LongestSentence());
	const float Dollars = FMath::Clamp((25.f + (Outlaw.Arrests + 1) * 20.f + Stars * 35.f) * Verdict, 25.f, 400.f);
	OutFine = Outlaw.Fine + FMath::RoundToInt32(Dollars / 5.f) * 500;
	return !OutJail.IsNone();
}

float FBCLawCustody::LongestSentence() const
{
	// In the small game somebody who has just been shot stands in the street again within a minute, the handcuffs included.
	const float Most = GetDefault<UBCLawSettings>()->MaxSentence;
	return BCTestMap::IsTownGame(Law.GetWorld()) ? FMath::Min(Most, 35.f) : Most;
}

void FBCLawCustody::SendToJail(FBCOutlaw& Outlaw, bool bShot)
{
	if (IsShort())
	{
		// Whatever the way here was: the small game has no cell.
		SendHome(Outlaw);
		return;
	}
	const float Stars = FMath::Max(Outlaw.Peak, Outlaw.Shown);
	Judge(Outlaw, Outlaw.JailId, Outlaw.SentenceLeft, Outlaw.Fine);
	++Outlaw.Arrests;
	Outlaw.PinsSet = 0;
	Outlaw.PinProgress = 0.f;
	Outlaw.bPicking = false;
	Outlaw.RoundIn = 20.f;
	// The way to the cell counts from here: until the ground there has loaded they are far from it, and that is no escape.
	Outlaw.HeldSince = Law.Now();
	if (Outlaw.bPlayer)
	{
		StartBooking(Outlaw);
	}
	const FBCLawMan* Captor = Law.Director().FindMan(Outlaw.Captor.Get());
	const FString Officer = Captor ? Captor->Name : FString(TEXT("the sheriff"));
	SetState(Outlaw, EBCCustody::Jailed);
	Outlaw.Captor = nullptr;
	Law.ClearOutlaw(Outlaw, false, false);
	Law.Witnesses().Settle(Outlaw.Id);
	Outlaw.Memory.Remove(Outlaw.Region);
	Law.Courts().Spread(Outlaw.Id, TEXT("arrest"), 0.05f, 0.4f + Stars * 0.2f, Outlaw.LastSeen);
	Law.Raise(TEXT("BC.Event.Law.Jailed"), Outlaw.GetPawn(), nullptr, Outlaw.LastSeen, Outlaw.Id, Outlaw.SentenceLeft);
	const FString Cost = FString::Printf(TEXT("You are free in %d seconds, or at once if you pay $%d. %s"), FMath::CeilToInt32(Outlaw.SentenceLeft), Outlaw.Fine / 100, *Outlaw.Booking.Taken);
	Law.Say(bShot ? FString() : FString(TEXT("Jailer")), bShot ? TEXT("You were shot and passed out. The police took you to jail. ") + Cost : FString::Printf(TEXT("%s arrested you. "), *Officer) + Cost, Outlaw.Id);
	PutInCell(Outlaw);
}

void FBCLawCustody::PutInCell(FBCOutlaw& Outlaw)
{
	if (!Outlaw.Pawn.IsValid() || IsShort())
	{
		return;
	}
	if (IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Outlaw.Pawn.Get()))
	{
		// The county doctor has a look at them first.
		Combatant->EndSurrender();
		if (Combatant->GetCondition() == EBCCondition::Down)
		{
			Combatant->Revive(50.f);
		}
	}
	if (!FindCell(Outlaw))
	{
		// No jail stands here: a night on a bench and the bill.
		WalkOut(Outlaw, false, TEXT("There is no free cell here, so we are letting you go."));
		return;
	}
	if (UBCInteractionServiceBase* Houses = UBCInteractionServiceBase::Get(Law.GetWorld()))
	{
		Houses->DropEverything(Outlaw.Pawn.Get());
		Houses->SetDoorOpen(Outlaw.CellDoor, false, nullptr);
		Houses->SetDoorLocked(Outlaw.CellDoor, true);
	}
	Move(Outlaw, Outlaw.CellPlace, 0.0);
	if (Outlaw.bPlayer)
	{
		if (ABCLawBars* Window = BarsOf(Outlaw))
		{
			// They have put in new ones since the last time.
			Window->SetOpen(false);
			Window->SetRope(nullptr);
		}
	}
}

void FBCLawCustody::Reattach(FBCOutlaw& Outlaw)
{
	if (Outlaw.Custody == EBCCustody::Jailed && !IsShort())
	{
		SetState(Outlaw, EBCCustody::Jailed);
		// They are far from the cell until the ground there has loaded: that is no escape.
		Outlaw.HeldSince = Law.Now();
		PutInCell(Outlaw);
	}
}

void FBCLawCustody::WalkOut(FBCOutlaw& Outlaw, bool bEscaped, const FString& Words)
{
	UBCInteractionServiceBase* Houses = UBCInteractionServiceBase::Get(Law.GetWorld());
	const FBCPlace* House = Houses ? Houses->FindPlace(Outlaw.JailId) : nullptr;
	const FBCLocation* Station = BCLawJail::Location(Law, Outlaw.JailId);
	if (Houses && Outlaw.CellDoor != 0)
	{
		Houses->SetDoorLocked(Outlaw.CellDoor, false);
		Houses->SetDoorOpen(Outlaw.CellDoor, true, nullptr);
	}
	Outlaw.CellDoor = 0;
	if (Outlaw.bPlayer)
	{
		if (ABCLawBars* Window = Outlaw.Booking.RopeCar.IsValid() ? BarsOf(Outlaw) : nullptr)
		{
			Window->SetRope(nullptr);
		}
		CloseBook(Outlaw);
		ReturnProperty(Outlaw, !bEscaped);
		Outlaw.Booking = FBCLawBooking();
	}
	Outlaw.Fine = 0;
	Outlaw.SentenceLeft = 0.f;
	Outlaw.bPicking = false;
	Outlaw.Peak = 0.f;
	Release(Outlaw);
	Outlaw.SafeUntil = Law.Now() + (bEscaped ? 3.0 : 20.0);
	// The papers of the arrest lie in this very house. Without a day of grace the first officer at the door would take them back inside.
	Outlaw.SettledUntilDay = bEscaped ? -1.0 : Law.Day() + 1.0;
	Law.Say(bEscaped ? FString() : FString(TEXT("Jailer")), Words, Outlaw.Id);
	if (Outlaw.bPlayer && Outlaw.Evidence.IsValid())
	{
		Law.Say(FString(), TEXT("Your things are at the police station"), Outlaw.Id);
	}
	APawn* Pawn = Outlaw.Pawn.Get();
	if (!Pawn)
	{
		return;
	}
	if (!bEscaped)
	{
		// Out of the front door, a few steps down the street.
		FVector Street = (Station ? Station->Position : Pawn->GetActorLocation()) + FVector(1400.0, 0.0, 0.0);
		double Yaw = 0.0;
		if (House)
		{
			// X points from the house to the street.
			const FVector Out = House->Transform.GetUnitAxis(EAxis::X);
			Street = House->GetDoorLocation() + Out * 260.0;
			Yaw = Out.Rotation().Yaw;
		}
		else
		{
			Law.FindGround(Street);
		}
		const FBCPlace* Home = Houses && BCTestMap::IsTownGame(Law.GetWorld()) ? Houses->FindPlace(TEXT("grapevine_store")) : nullptr;
		if (Home)
		{
			// The small game goes on in its town, and the police station is far outside of it.
			const FVector Out = Home->Transform.GetUnitAxis(EAxis::X);
			Street = Home->GetDoorLocation() + Out * 260.0;
			Yaw = Out.Rotation().Yaw;
			Law.Say(FString(), TEXT("The police drove you back to Grapevine."), Outlaw.Id);
		}
		Move(Outlaw, Street, Yaw);
	}
	else
	{
		const ACharacter* Body = !Outlaw.bPlayer ? Cast<ACharacter>(Pawn) : nullptr;
		if (Body)
		{
			Body->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		}
		Law.Raise(TEXT("BC.Event.Law.JailBreak"), Pawn, nullptr, Pawn->GetActorLocation(), Outlaw.JailId);
		Law.Witnesses().Record(BCLawTables::GetCrime(TEXT("jailbreak")), Outlaw, nullptr, Pawn->GetActorLocation(), 0.6f, Outlaw.JailId);
	}
}

void FBCLawCustody::JailChoice(FBCOutlaw& Outlaw, EBCJailChoice Choice)
{
	if (Outlaw.Custody != EBCCustody::Jailed || CellChoice(Outlaw, Choice))
	{
		return;
	}
	switch (Choice)
	{
	case EBCJailChoice::PayFine:
		if (Law.TakeMoney(Outlaw, Outlaw.Fine, TEXT("fine")))
		{
			WalkOut(Outlaw, false, TEXT("You've paid your fine. You can go."));
		}
		else
		{
			Law.Say(TEXT("Jailer"), TEXT("That isn't enough money to pay your fine."), Outlaw.Id);
		}
		break;
	case EBCJailChoice::BribeTurnkey:
		if (Law.Now() - Outlaw.LastBribe <= 15.0)
		{
			Law.Say(TEXT("Jailer"), TEXT("Not now. Ask me again in a moment."), Outlaw.Id);
		}
		else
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
					WalkOut(Outlaw, true, TEXT("The jailer has left his keys for you and gone away."));
				}
				else
				{
					Law.Say(TEXT("Jailer"), TEXT("Thank you. I won't tell anybody that you paid me."), Outlaw.Id);
				}
			}
			else
			{
				Law.Say(TEXT("Jailer"), TEXT("You don't have that much money."), Outlaw.Id);
			}
		}
		break;
	case EBCJailChoice::StartPicking:
		// Not with an officer in the room.
		Outlaw.bPicking = Outlaw.Booking.Step == EBCBookStep::Cell;
		break;
	case EBCJailChoice::StopPicking:
		Outlaw.bPicking = false;
		break;
	default:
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
	const FBCLawMan* Officer = Law.Director().FindMan(Outlaw.Captor.Get());
	const AGameStateBase* GameState = Law.GetWorld()->GetGameState();
	const double ServerTime = GameState ? GameState->GetServerWorldTimeSeconds() : Law.Now();
	Out.bActive = true;
	Out.Officer = Officer ? Officer->Name : FString();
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
	const FBCLawBooking& Desk = Outlaw.Booking;
	Out.Step = Desk.Step;
	Out.Words = Desk.Words;
	if (Desk.Step == EBCBookStep::Question)
	{
		Out.AskUntil = static_cast<float>(ServerTime + Desk.Left);
		const auto NameOf = [this](FName Id)
		{
			const FBCLocation* Place = Id.IsNone() ? nullptr : BCLawJail::Location(Law, Id);
			return Place ? Place->Name : FString();
		};
		Out.Truth = NameOf(Desk.TruePlace);
		Out.Lie = NameOf(Desk.FalsePlace);
		Out.Friend = Desk.Friend.IsNone() ? FString() : Desk.Friend.ToString();
	}
	Out.bOffer = Desk.bOffer;
	FVector Window = FVector::ZeroVector;
	if (Desk.bWindow && WindowOf(Outlaw, Window, Out.WindowYaw))
	{
		Out.bWindow = true;
		Out.WindowAt = Window;
	}
	Out.bWatched = Outlaw.bPicking && FriendAt(Outlaw, 800.0) != nullptr;
	FBCOutlaw* Driver = nullptr;
	Out.Helper = Desk.Help != EBCCellHelp::None && Desk.HelpStep == 0 ? Desk.HelperName : FString();
	Out.bCar = Desk.bWindow && !Desk.RopeCar.IsValid() && CarAtWindow(Outlaw, Driver) != nullptr;
}

// ---- Friends

bool FBCLawCustody::Free(FBCOutlaw& Rescuer, FBCOutlaw& Prisoner)
{
	const APawn* Body = Rescuer.Pawn.Get();
	if (!Body || &Rescuer == &Prisoner || Rescuer.Custody != EBCCustody::Free || Prisoner.Custody == EBCCustody::Free || !Prisoner.Pawn.IsValid() || FVector::Dist(Body->GetActorLocation(), Prisoner.Pawn->GetActorLocation()) > 600.0)
	{
		return false;
	}
	Law.Witnesses().RecordHelp(Rescuer, Prisoner, 0.9f, Body->GetActorLocation());
	if (Prisoner.Custody == EBCCustody::Jailed)
	{
		WalkOut(Prisoner, true, TEXT("The cell door is open. Run!"));
		return true;
	}
	if (FBCLawMan* Officer = Law.Director().FindMan(Prisoner.Captor.Get()))
	{
		Officer->Stun = 3.f;
	}
	Release(Prisoner);
	Prisoner.SafeUntil = Law.Now() + 2.0;
	return true;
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
		WalkOut(*Outlaw, true, TEXT("There is a hole in the wall. Run!"));
	}
}

// ---- Time

void FBCLawCustody::TickHeld(FBCOutlaw& Outlaw, float DeltaTime)
{
	if (Outlaw.IsAway())
	{
		if (Outlaw.SuppressedBy.IsEmpty() && !Outlaw.Pawn.IsValid())
		{
			// Gone for good: their place has been cleared. Leaving is no way out of handcuffs; they come back to the cell.
			SendToJail(Outlaw);
			return;
		}
		// The clock waits for somebody whose connection is lost.
		Outlaw.HeldSince += DeltaTime;
		return;
	}
	APawn* Officer = Outlaw.Captor.Get();
	const FBCLawMan* Man = Law.Director().FindMan(Officer);
	const IBCCombatantInterface* Fighter = IBCCombatantInterface::Get(Officer);
	APawn* Pawn = Outlaw.Pawn.Get();
	const bool bHolds = Officer && (Man ? Man->IsActive() && !Man->bWithdrawn && Man->Stun <= 0.f : !Fighter || Fighter->GetCondition() == EBCCondition::Able);
	if (!bHolds || !Pawn || FVector::Dist(Officer->GetActorLocation(), Pawn->GetActorLocation()) > 600.0)
	{
		if (Pawn)
		{
			Law.Say(FString(), TEXT("Run!"), Outlaw.Id);
			Release(Outlaw);
			Outlaw.SafeUntil = Law.Now() + 3.0;
		}
		return;
	}
	const double Held = Law.Now() - Outlaw.HeldSince;
	if (!Outlaw.bChoiceMade && Held > BCLawJail::ChoiceSeconds)
	{
		Outlaw.bChoiceMade = true;
	}
	if (IsShort())
	{
		if (Held > BCLawJail::ShortSeconds)
		{
			SendHome(Outlaw);
		}
		return;
	}
	// Friends get a little longer: they have to understand it, turn round and come.
	if (Held > GetDefault<UBCLawSettings>()->HeldSeconds + (HelpIsNear(Outlaw) ? 10.0 : 0.0))
	{
		SendToJail(Outlaw);
	}
}

void FBCLawCustody::TickJail(FBCOutlaw& Outlaw, float DeltaTime)
{
	if (!Outlaw.Pawn.IsValid() || Outlaw.IsAway())
	{
		// Not here: time stands still for them.
		return;
	}
	if (IsShort())
	{
		// Left the game in handcuffs, or an older save: the same fine, now.
		SendHome(Outlaw);
		return;
	}
	if (Outlaw.CellDoor != 0 && FVector::Dist2D(Outlaw.Pawn->GetActorLocation(), Outlaw.CellPlace) > 900.0 && Law.Now() - Outlaw.HeldSince > GetDefault<UBCLawSettings>()->HeldSeconds + 15.0)
	{
		// Somebody forced the lock, and out they went.
		WalkOut(Outlaw, true, TEXT("You are out of the jail. Keep running!"));
		return;
	}
	TickBooking(Outlaw, DeltaTime);
	if (TickRope(Outlaw) || TickHelp(Outlaw, DeltaTime))
	{
		return;
	}
	Outlaw.SentenceLeft -= DeltaTime;
	if (Outlaw.SentenceLeft <= 0.f)
	{
		WalkOut(Outlaw, false, TEXT("Your time in jail is over. You can go."));
		return;
	}
	Outlaw.RoundIn -= DeltaTime;
	if (Outlaw.RoundIn <= 0.f && Outlaw.RoundIn > -4.f && Outlaw.bPicking)
	{
		Outlaw.bPicking = false;
		Outlaw.PinsSet = FMath::Max(0, Outlaw.PinsSet - 2);
		Outlaw.PinProgress = 0.f;
		Outlaw.SentenceLeft = FMath::Min(Outlaw.SentenceLeft + 15.f, LongestSentence());
		Law.Say(TEXT("Jailer"), TEXT("What's that in your hand? Give it to me."), Outlaw.Id);
	}
	if (Outlaw.RoundIn <= -4.f)
	{
		Outlaw.RoundIn = FMath::FRandRange(14.f, 26.f);
	}
	if (Outlaw.bPicking)
	{
		// Whoever does not have to listen for steps works faster.
		const float Calm = FriendAt(Outlaw, 800.0) ? 1.6f : 1.f;
		Outlaw.PinProgress += DeltaTime * Calm / (BCLawJail::PinSeconds * FMath::Clamp(Law.Mod(Outlaw, TEXT("jailTime")), 0.4f, 1.5f));
		if (Outlaw.PinProgress >= 1.f)
		{
			Outlaw.PinProgress = 0.f;
			SetPin(Outlaw);
		}
	}
}

void FBCLawCustody::SetPin(FBCOutlaw& Outlaw)
{
	if (++Outlaw.PinsSet >= BCLawJail::Pins)
	{
		WalkOut(Outlaw, true, TEXT("You picked the lock. Walk out quietly."));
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
		ClearTruck(*Outlaw);
		if (!Outlaw->EvidenceAt.IsZero())
		{
			// The sacks of a saved game come back by themselves, a little earlier or later than this.
			TArray<AActor*> Sacks;
			if (const UBCInteractionServiceBase* Houses = UBCInteractionServiceBase::Get(Law.GetWorld()))
			{
				Houses->GetBags(Sacks);
			}
			for (AActor* Sack : Sacks)
			{
				if (Sack && FVector::Dist2D(Sack->GetActorLocation(), Outlaw->EvidenceAt) < 80.0)
				{
					Outlaw->Evidence = Sack;
					Outlaw->EvidenceAt = FVector::ZeroVector;
					break;
				}
			}
		}
		if (Outlaw->bHomeDue && Outlaw->Pawn.IsValid() && !Outlaw->IsAway())
		{
			SendHome(*Outlaw);
			continue;
		}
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
			else if (Outlaw->bGaveUp && !Law.IsSuppressed() && Law.Now() - Outlaw->GaveUpAt > (IsShort() ? (Outlaw->Pawn.IsValid() && (Law.Director().IsComing(Outlaw->Id) || Law.Director().OfficersNear(Outlaw->Pawn->GetActorLocation(), 90.f)) ? BCLawJail::ShortHandsUpSeen : BCLawJail::ShortHandsUp) : GetDefault<UBCLawSettings>()->HandsUpSeconds) + (Outlaw->ArrestProgress > 0.f ? 10.f : 0.f))
			{
				// The officers are dead, stuck or never came. Nobody has to stand there for good.
				UE_LOG(LogBC, Log, TEXT("Law: %s had the hands up for %.0f s and nobody came: %s."), *Outlaw->Id.ToString(), Law.Now() - Outlaw->GaveUpAt, IsShort() ? TEXT("free to go") : TEXT("taken to the cell"));
				// In Grapevine without the jump to the jail: nobody has arrested them.
				if ((IsShort() || !Carry(*Outlaw, false)) && Outlaw->bPlayer && !Outlaw->IsAway() && Outlaw->Pawn.IsValid() && Outlaw->Shown >= 1.f)
				{
					// No jail anywhere near: they give it up.
					if (IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Outlaw->Pawn.Get()))
					{
						Combatant->EndSurrender();
					}
					Outlaw->bGaveUp = false;
					Outlaw->SafeUntil = Law.Now() + 20.0;
					Law.ClearOutlaw(*Outlaw, false, false);
					Law.Say(FString(), TEXT("You can go"), Outlaw->Id);
				}
				Outlaw->GaveUpAt = Law.Now();
			}
			break;
		}
	}
}

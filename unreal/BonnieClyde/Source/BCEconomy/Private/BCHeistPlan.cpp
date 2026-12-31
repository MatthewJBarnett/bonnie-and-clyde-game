// What comes before a job: looking around, and the plan on the table. Part of UBCRobberySubsystem.

#include "BCDates.h"
#include "BCEconomyStateComponent.h"
#include "BCEconomySubsystem.h"
#include "BCEconomyTables.h"
#include "BCEconomyTags.h"
#include "BCGameFramework.h"
#include "BCRobberySubsystem.h"
#include "BCWalletComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCVehiclesInterface.h"

namespace
{
	struct FFactText
	{
		uint8 Bit;
		const TCHAR* Id;
		const TCHAR* Name;
		const TCHAR* Known;
		const TCHAR* Unknown;
	};

	const FFactText Facts[] = {
		{ BCHeistFact::Guards, TEXT("guards"), TEXT("The guard"), TEXT("You know where he stands. He'll take longer to notice what's going on."), TEXT("Watch the guard for a while.") },
		{ BCHeistFact::Safe, TEXT("safe"), TEXT("The vault"), TEXT("You know who made the lock, so it's easier to open. You also know if it has a time lock."), TEXT("Find a way to see the vault door.") },
		{ BCHeistFact::Hours, TEXT("hours"), TEXT("The busy hours"), TEXT(""), TEXT("Watch the counter.") },
		{ BCHeistFact::BackDoor, TEXT("back"), TEXT("The back door"), TEXT("It will be unlocked on the day of the robbery."), TEXT("Find the back door, from the inside or from the alley.") },
		{ BCHeistFact::PhoneLine, TEXT("line"), TEXT("The telephone"), TEXT("You'll know right away if somebody uses the telephone."), TEXT("Look for the telephone.") },
		{ BCHeistFact::Manager, TEXT("manager"), TEXT("The manager"), TEXT("He's nervous and has a family. He'll open the vault for you."), TEXT("See the manager in his office.") }
	};

	struct FSetupText
	{
		uint8 Bit;
		const TCHAR* Id;
		const TCHAR* Name;
		const TCHAR* Text;
	};

	const FSetupText Setups[] = {
		{ BCHeistSetup::FastCar, TEXT("fast"), TEXT("A fast car"), TEXT("Steal one, change its license plates, and mark it. It will be ready with a full tank.") },
		{ BCHeistSetup::HiddenCar, TEXT("hidden"), TEXT("A second car"), TEXT("Leave one at least 270 yards from the bank. If you switch to it, the police will lose interest in you twice as fast.") },
		{ BCHeistSetup::PhoneLine, TEXT("line"), TEXT("Cut the telephone line"), TEXT("At the box on the wall. It takes the police almost twice as long to find out.") },
		{ BCHeistSetup::Dynamite, TEXT("dynamite"), TEXT("Dynamite"), TEXT("Buy it from a fence. It opens any vault, but it burns some of the money and everybody hears it.") },
		{ BCHeistSetup::Bribe, TEXT("bribe"), TEXT("Pay the captain"), TEXT("At the desk in a police station. His police cars will come later.") },
		{ BCHeistSetup::Disguise, TEXT("disguise"), TEXT("Disguises"), TEXT("Everybody wears a mask or different clothes. The manager will believe you longer.") }
	};

	struct FRoleText
	{
		EBCHeistRole Role;
		const TCHAR* Id;
		const TCHAR* Name;
		const TCHAR* Text;
	};

	const FRoleText Roles[] = {
		{ EBCHeistRole::Driver, TEXT("driver"), TEXT("Driver"), TEXT("Keeps the car ready and drives.") },
		{ EBCHeistRole::Vault, TEXT("vault"), TEXT("Vault"), TEXT("Empties the drawers and opens the safe. The dial is a little easier.") },
		{ EBCHeistRole::Crowd, TEXT("crowd"), TEXT("Crowd"), TEXT("Keeps people calm and on the floor. They obey a little better.") },
		{ EBCHeistRole::Door, TEXT("door"), TEXT("Door"), TEXT("Holds off the first police who come.") },
		{ EBCHeistRole::Lookout, TEXT("lookout"), TEXT("Lookout"), TEXT("Knows right away if there's a silent alarm, and how much time is left.") },
		{ EBCHeistRole::Fixer, TEXT("fixer"), TEXT("Fixer"), TEXT("Takes care of the telephone line, disguises, the manager and bribes.") }
	};

	FBCCounterRow& PlanRow(FBCCounterView& Out, const FString& Id, const TCHAR* Tab, const FString& Name, const FString& Text)
	{
		FBCCounterRow& Row = Out.Rows.AddDefaulted_GetRef();
		Row.Id = FName(*Id);
		Row.Tab = Tab;
		Row.Name = Name;
		Row.Text = Text;
		return Row;
	}

	/** How long a teller remembers a face that asked too much. */
	constexpr double WaryHours = 72.0;

	FString HourText(float Hour)
	{
		return BCDates::TimeText(FMath::FloorToInt32(Hour) % 24, 0);
	}

	const TCHAR* DayName(int32 Day)
	{
		static const TCHAR* const Names[] = { TEXT("Sunday"), TEXT("Monday"), TEXT("Tuesday"), TEXT("Wednesday"), TEXT("Thursday"), TEXT("Friday"), TEXT("Saturday") };
		return Names[FMath::Clamp(Day, 0, 6)];
	}
}

uint8 UBCRobberySubsystem::GetReadySetups(FName Place) const
{
	const UBCEconomyStateComponent* State = GetState();
	return State && State->Plan.Place == Place ? static_cast<uint8>(State->Plan.Chosen & State->Plan.Done) : 0;
}

void UBCRobberySubsystem::SetBribed()
{
	bBribed = true;
	TickPlan();
}

// ---------------------------------------------------------------- looking around

void UBCRobberySubsystem::LearnFact(FName Place, uint8 Fact, APawn* By)
{
	UBCEconomyStateComponent* State = GetState();
	FBCPlaceNote& Note = State->EditNote(Place);
	if (Note.Facts & Fact)
	{
		return;
	}
	Note.Facts |= Fact;
	State->MarkNotes();
	GetEconomy()->Raise(BCEconomyTags::Fact, By, nullptr, By->GetActorLocation(), Place, static_cast<float>(Fact));
	const FFactText* Text = nullptr;
	for (const FFactText& Entry : Facts)
	{
		Text = Entry.Bit == Fact ? &Entry : Text;
	}
	if (Text)
	{
		// The whole crew reads the same plan.
		for (const APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
		{
			if (UBCWalletComponent* Wallet = UBCEconomySubsystem::WalletOf(Player))
			{
				Wallet->SendReceipt(TEXT("fact"), true, FString::Printf(TEXT("On the plan: %s"), Text->Name), 0);
				Wallet->SendCue(TEXT("plan"));
			}
		}
	}
	GetEconomy()->RefreshPlace(NAME_None);
}

void UBCRobberySubsystem::TickCasing(float DeltaTime)
{
	const UBCInteractionServiceBase* Things = GetThings();
	UBCEconomyStateComponent* State = GetState();
	const UBCEconomySubsystem* Economy = GetEconomy();
	for (const APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
	{
		APawn* By = UBCEconomySubsystem::PersonOf(Player);
		const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(By);
		const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(By);
		if (!Person || !Combatant || Combatant->GetCondition() != EBCCondition::Able || Person->IsMasked() || IsArmed(By) || Person->GetSeat().Vehicle)
		{
			continue;
		}
		// The alley behind counts too.
		const FBCPlace* Place = Things->FindPlaceAt(By->GetActorLocation(), 700.f);
		const FBCTakeProfile* Profile = Place ? BCEconomyTables::FindProfile(this, *Place) : nullptr;
		if (!Profile || !Profile->bBank || IsRobbing(Place->Id))
		{
			Looks.Remove(By);
			continue;
		}
		FLook& Look = Looks.FindOrAdd(By);
		if (Look.Place != Place->Id)
		{
			Look = FLook();
			Look.Place = Place->Id;
		}
		const FBCPlaceNote* Note = State->FindNote(Place->Id);
		const uint8 Known = Note ? Note->Facts : 0;
		const bool bInside = Place->Contains(By->GetActorLocation());

		FVector Eye;
		FVector Aim;
		Person->GetAimRay(Eye, Aim);
		uint8 Seen = 0;
		double Best = 0.9;
		const auto Consider = [&](uint8 Fact, const FVector& Where, double Range)
		{
			if (Known & Fact)
			{
				return;
			}
			const FVector To = Where - Eye;
			const double Facing = FVector::DotProduct(To.GetSafeNormal(), Aim);
			if (Facing < Best || To.SizeSquared() > FMath::Square(Range))
			{
				return;
			}
			FCollisionQueryParams Params(SCENE_QUERY_STAT(BCCasing), false, By);
			FHitResult Hit;
			if (!GetWorld()->LineTraceSingleByChannel(Hit, Eye, Where, ECC_Visibility, Params) || FVector::DistSquared(Hit.ImpactPoint, Where) < FMath::Square(130.0) || (Hit.GetActor() && Hit.GetActor()->IsA<APawn>()))
			{
				Best = Facing;
				Seen = Fact;
			}
		};
		const FVector Chest(0.f, 0.f, 120.f);
		for (const FBCMark& Mark : Place->Marks)
		{
			if (!bInside)
			{
				break;
			}
			if (Mark.Kind == TEXT("guard"))
			{
				Consider(BCHeistFact::Guards, Mark.Location + Chest, 1400.0);
			}
			else if (Mark.Kind == TEXT("phone"))
			{
				Consider(BCHeistFact::PhoneLine, Mark.Location + Chest, 700.0);
			}
			else if (Mark.Kind == TEXT("counter") || Mark.Kind == TEXT("register"))
			{
				Consider(BCHeistFact::Hours, Mark.Location + Chest, 900.0);
			}
			else if (Mark.RoomKind == TEXT("manager") && (Mark.Kind == TEXT("work") || Mark.Kind == TEXT("seat")))
			{
				Consider(BCHeistFact::Manager, Mark.Location + Chest, 1000.0);
			}
		}
		FVector SafeAt;
		if (bInside && FindSafePoint(*Place, *Profile, SafeAt) != 0)
		{
			Consider(BCHeistFact::Safe, SafeAt + Chest, 1300.0);
		}
		for (const FBCDoorInfo& Door : Place->Doors)
		{
			if (Door.Kind == TEXT("back") && Door.bOutside)
			{
				Consider(BCHeistFact::BackDoor, Door.Location + Chest, 900.0);
			}
		}

		if (Seen == 0 || Seen != Look.Fact)
		{
			Look.Fact = Seen;
			Look.Time = 0.f;
			continue;
		}
		Look.Time += DeltaTime;
		if (Look.Time < 1.9f)
		{
			continue;
		}
		Look.Time = 0.f;
		Look.Fact = 0;
		++Look.Learnt;
		LearnFact(Place->Id, Seen, By);
		// Four things in one visit is more than a customer wants to know.
		if (Look.Learnt > 3 && Economy->IsPlaceOpen(*Place) && Random.FRand() < 0.3f * UBCEconomySubsystem::Style(By, TEXT("detection")))
		{
			State->EditNote(Place->Id).Facts |= BCHeistFact::Wary;
			State->MarkNotes();
			FBCCharacterRecord Record;
			Person->WriteRecord(Record);
			const FName CastId = Person->GetCastId();
			const FName Here = Place->Id;
			Wary.RemoveAll([CastId, Here](const FWary& Old) { return Old.Place == Here && Old.CastId == CastId; });
			FWary& One = Wary.AddDefaulted_GetRef();
			One.Place = Here;
			One.CastId = CastId;
			One.Outfit = Record.Outfit;
			One.Until = Economy->GetGameHours() + WaryHours;
			GetThings()->Notify(By, FText::FromString(TEXT("The teller is getting suspicious. Come back another day")), true);
		}
	}
}

void UBCRobberySubsystem::TickWary()
{
	UBCEconomyStateComponent* State = GetState();
	const double Hours = GetEconomy()->GetGameHours();
	TArray<FName> Places;
	for (const FBCPlaceNote& Note : State->GetPlaceNotes())
	{
		if (Note.Facts & BCHeistFact::Wary)
		{
			Places.Add(Note.Place);
		}
	}
	if (Places.IsEmpty())
	{
		Wary.Reset();
		return;
	}
	TMap<FName, FName> Wears;
	for (const APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
	{
		if (const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(UBCEconomySubsystem::PersonOf(Player)))
		{
			FBCCharacterRecord Record;
			Person->WriteRecord(Record);
			Wears.Add(Person->GetCastId(), Record.Outfit);
		}
	}
	for (const FName Place : Places)
	{
		if (!Wary.ContainsByPredicate([Place](const FWary& One) { return One.Place == Place; }))
		{
			// From a game saved before anybody wrote down whom they looked at.
			FWary& One = Wary.AddDefaulted_GetRef();
			One.Place = Place;
			One.Until = Hours + WaryHours;
		}
	}
	Wary.RemoveAll([&Places, &Wears, Hours](const FWary& One)
	{
		const FName* Now = One.CastId.IsNone() ? nullptr : Wears.Find(One.CastId);
		return !Places.Contains(One.Place) || Hours >= One.Until || (Now && *Now != One.Outfit);
	});
	bool bChanged = false;
	for (const FName Place : Places)
	{
		if (!Wary.ContainsByPredicate([Place](const FWary& One) { return One.Place == Place; }))
		{
			State->EditNote(Place).Facts &= static_cast<uint8>(~BCHeistFact::Wary);
			bChanged = true;
		}
	}
	if (bChanged)
	{
		State->MarkNotes();
		GetEconomy()->RefreshPlace(NAME_None);
	}
}

// ---------------------------------------------------------------- the plan

void UBCRobberySubsystem::TickPlan()
{
	UBCEconomyStateComponent* State = GetState();
	if (!State)
	{
		return;
	}
	// Changing into the car that was hidden for it.
	const IBCVehicleInterface* Switch = Now() < SwitchUntil ? Cast<IBCVehicleInterface>(SwitchCar.Get()) : nullptr;
	if (Switch)
	{
		IBCLawInterface* Law = IBCLawInterface::Get(this);
		bool bUsed = false;
		for (int32 Seat = 0; Law && Seat < Switch->GetNumSeats(); ++Seat)
		{
			const ABCPlayerState* Player = UBCEconomySubsystem::PlayerOf(Switch->GetOccupant(Seat));
			if (Player && Law->GetHeat(Player) > 0.f)
			{
				Law->SetHeat(Player, Law->GetHeat(Player) * 0.5f);
				bUsed = true;
				if (UBCWalletComponent* Wallet = UBCEconomySubsystem::WalletOf(Player))
				{
					Wallet->SendReceipt(TEXT("switch"), true, TEXT("The police are looking for the other car"), 0);
				}
			}
		}
		if (bUsed)
		{
			SwitchUntil = 0.0;
		}
	}

	FBCHeistPlan& Plan = State->Plan;
	if (Plan.Place.IsNone())
	{
		return;
	}
	const FBCHeistPlan Before = Plan;
	uint8 Done = 0;
	float Slots = 1.f;
	bool bDressed = !Plan.Crew.IsEmpty();
	bool bDynamite = false;
	for (FBCHeistMember& Member : Plan.Crew)
	{
		if (!IsValid(Member.Player) || Member.Player->IsInactive())
		{
			Member.Player = nullptr;
			for (APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
			{
				const ABCPlayerState* Mine = Cast<ABCPlayerState>(Player);
				if (Mine && !Mine->IsInactive() && Mine->CastId == Member.CastId)
				{
					Member.Player = Player;
				}
			}
		}
		const ABCPlayerState* Player = Cast<ABCPlayerState>(Member.Player);
		const APawn* Pawn = UBCEconomySubsystem::PersonOf(Player);
		const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn);
		if (!Person)
		{
			continue; // somebody who is away does not hold up the others
		}
		Slots = FMath::Max(Slots, UBCEconomySubsystem::Style(Pawn, TEXT("planningSlots")));
		bDynamite |= GetEconomy()->Count(Player, TEXT("dynamite")) > 0;
		FBCCharacterRecord Record;
		Person->WriteRecord(Record);
		bDressed &= Person->IsMasked() || (!Record.Outfit.IsNone() && Record.Outfit != TEXT("default")) || GetEconomy()->Count(Player, TEXT("bandana")) > 0;
	}
	Plan.Slots = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(2.f * Slots), 2, BCHeistSetup::Count));
	const auto Runs = [](const AActor* Actor)
	{
		const IBCVehicleInterface* Car = IsValid(Actor) ? Cast<IBCVehicleInterface>(Actor) : nullptr;
		FBCVehicleReadout Readout;
		if (Car)
		{
			Car->GetReadout(Readout);
		}
		return Car && !Readout.bWrecked;
	};
	const UBCInteractionServiceBase* Things = GetThings();
	const FBCPlace* Bank = Things->FindPlace(Plan.Place);
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	Done |= Runs(Plan.FastCar) ? BCHeistSetup::FastCar : 0;
	if (Runs(Plan.HiddenCar) && Bank)
	{
		Plan.HiddenCarAt = Plan.HiddenCar->GetActorLocation();
		Done |= FVector::Dist2D(Plan.HiddenCar->GetActorLocation(), Bank->GetDoorLocation()) > 24000.0 ? BCHeistSetup::HiddenCar : 0;
	}
	Done |= Law && Bank && !Bank->LocationId.IsNone() && !Law->IsPhoneWorking(Bank->LocationId) ? BCHeistSetup::PhoneLine : 0;
	Done |= bDynamite ? BCHeistSetup::Dynamite : 0;
	Done |= bBribed ? BCHeistSetup::Bribe : 0;
	Done |= bDressed ? BCHeistSetup::Disguise : 0;
	Plan.Done = Done;

	bool bChanged = Before.Done != Plan.Done || Before.Slots != Plan.Slots || !FVector(Before.HiddenCarAt).Equals(FVector(Plan.HiddenCarAt), 300.0);
	for (int32 Index = 0; Index < Plan.Crew.Num(); ++Index)
	{
		bChanged |= Before.Crew[Index].Player != Plan.Crew[Index].Player;
	}
	if (bChanged)
	{
		State->MarkPlan();
		GetEconomy()->RefreshPlace(NAME_None);
	}
}

void UBCRobberySubsystem::ChangePlan(const TCHAR* Cue)
{
	UBCEconomyStateComponent* State = GetState();
	for (FBCHeistMember& Member : State->Plan.Crew)
	{
		Member.bAgreed = false;
		if (UBCWalletComponent* Wallet = UBCEconomySubsystem::WalletOf(Member.Player))
		{
			Wallet->SendCue(Cue);
		}
	}
	State->MarkPlan();
}

void UBCRobberySubsystem::EvenShares(int32 Mine, int32 MyShare)
{
	TArray<FBCHeistMember>& Crew = GetState()->Plan.Crew;
	const int32 Others = Crew.Num() - (Crew.IsValidIndex(Mine) ? 1 : 0);
	int32 Left = 100;
	if (Crew.IsValidIndex(Mine))
	{
		// Nobody can be left with less than five.
		MyShare = Others > 0 ? FMath::Clamp(MyShare, 5, 100 - 5 * Others) : 100;
		Crew[Mine].Share = static_cast<uint8>(MyShare);
		Left -= MyShare;
	}
	int32 Rest = Others;
	for (int32 Index = 0; Index < Crew.Num(); ++Index)
	{
		if (Index != Mine)
		{
			const int32 Part = Left / FMath::Max(1, Rest);
			Crew[Index].Share = static_cast<uint8>(Part);
			Left -= Part;
			--Rest;
		}
	}
}

void UBCRobberySubsystem::PlanRows(const UBCWalletComponent& Wallet, FBCCounterView& Out) const
{
	const UBCEconomyStateComponent* State = GetState();
	const UBCInteractionServiceBase* Things = GetThings();
	const ABCGameState* Game = GetWorld()->GetGameState<ABCGameState>();
	const ABCPlayerState* Me = Wallet.GetPlayer();
	if (!State || !Things || !Game || !Me)
	{
		return;
	}
	const FBCHeistPlan& Plan = State->Plan;
	const FBCPlace* Bank = Things->FindPlace(Plan.Place);
	if (!Bank)
	{
		Out.Title = TEXT("The plan");
		Out.Line = TEXT("You aren't planning anything yet. Pick a bank.");
		for (const FBCPlace& Place : Things->GetPlaces())
		{
			if (Place.Use != TEXT("bank") || Place.LocationId.IsNone())
			{
				continue;
			}
			const FBCPlaceNote* Note = State->FindNote(Place.Id);
			FBCCounterRow& Row = PlanRow(Out, TEXT("pick:") + Place.Id.ToString(), TEXT("Banks"), Place.Name, Note && Note->Facts ? TEXT("You've looked around in there.") : TEXT("You don't know anything about it yet."));
			if (Note && Note->ClosedUntil > GetEconomy()->GetGameHours())
			{
				Row.Refusal = TEXT("Closed since the last robbery");
			}
		}
		return;
	}

	const FBCPlaceNote* Note = State->FindNote(Bank->Id);
	const uint8 Known = Note ? Note->Facts : 0;
	const FBCTakeProfile* Profile = BCEconomyTables::FindProfile(this, *Bank);
	const int32 Payday = Profile ? Profile->Payday : -1;
	const float TimeLock = Profile ? Profile->TimeLock : -1.f;
	Out.Title = Bank->Name;
	Out.Line = (Known & BCHeistFact::Wary) ? TEXT("Somebody in there remembers your face.") : FString::Printf(TEXT("You have time for %d %s."), Plan.Slots, Plan.Slots == 1 ? TEXT("preparation") : TEXT("preparations"));

	for (const FFactText& Fact : Facts)
	{
		const bool bKnown = (Known & Fact.Bit) != 0;
		FString Text = bKnown ? Fact.Known : Fact.Unknown;
		if (bKnown && Fact.Bit == BCHeistFact::Hours)
		{
			Text = Payday >= 0 ? FString::Printf(TEXT("Open from %s to %s, with the most money on %ss."), *HourText(Bank->OpenHour), *HourText(Bank->CloseHour), DayName(Payday)) : FString::Printf(TEXT("Open from %s to %s, but it never has much money."), *HourText(Bank->OpenHour), *HourText(Bank->CloseHour));
		}
		if (bKnown && Fact.Bit == BCHeistFact::Safe && TimeLock >= 0.f)
		{
			Text = FString::Printf(TEXT("It has a time lock. It opens at %s and at %s, for an hour each time."), *HourText(TimeLock), *HourText(TimeLock + 5.f));
		}
		PlanRow(Out, FString(TEXT("fact:")) + Fact.Id, TEXT("What we know"), Fact.Name, Text).Refusal = bKnown ? TEXT("Known") : TEXT("Go and look");
	}

	int32 Chosen = 0;
	for (const FSetupText& Setup : Setups)
	{
		Chosen += (Plan.Chosen & Setup.Bit) ? 1 : 0;
	}
	for (const FSetupText& Setup : Setups)
	{
		const bool bOn = (Plan.Chosen & Setup.Bit) != 0;
		FBCCounterRow& Row = PlanRow(Out, FString(TEXT("setup:")) + Setup.Id, TEXT("Prepare"), FString::Printf(TEXT("%s%s"), Setup.Name, !bOn ? TEXT("") : (Plan.Done & Setup.Bit) ? TEXT(" - ready") : TEXT(" - to do")), Setup.Text);
		Row.Owned = bOn ? 1 : 0;
		if (!bOn && Chosen >= Plan.Slots)
		{
			Row.Refusal = TEXT("There's no time for more. Take something else off the list first");
		}
	}

	const FBCHeistMember* Mine = Plan.Crew.FindByPredicate([Me](const FBCHeistMember& M) { return M.CastId == Me->CastId; });
	for (const FBCHeistMember& Member : Plan.Crew)
	{
		const FRoleText* Role = nullptr;
		for (const FRoleText& Entry : Roles)
		{
			Role = Entry.Role == Member.Role ? &Entry : Role;
		}
		PlanRow(Out, FString(TEXT("member:")) + Member.CastId.ToString(), TEXT("Crew"), Member.Player ? Member.Player->GetPlayerName() : Member.CastId.ToString(), FString::Printf(TEXT("%s, %d%% of the money."), Role ? Role->Name : TEXT("No job yet"), static_cast<int32>(Member.Share))).Refusal = Member.bAgreed ? TEXT("Agreed") : TEXT("Thinking");
	}
	if (!Mine)
	{
		PlanRow(Out, TEXT("me:join"), TEXT("Crew"), TEXT("Count me in"), TEXT("Everybody gets the same share until you agree on something else."));
		return;
	}
	for (const FRoleText& Role : Roles)
	{
		FBCCounterRow& Row = PlanRow(Out, FString(TEXT("role:")) + Role.Id, TEXT("My job"), Role.Name, Role.Text);
		Row.Owned = Mine->Role == Role.Role ? 1 : 0;
	}
	if (Plan.Crew.Num() > 1)
	{
		PlanRow(Out, TEXT("share:more"), TEXT("Shares"), TEXT("Ask for five more"), TEXT("The others split the rest equally."));
		PlanRow(Out, TEXT("share:less"), TEXT("Shares"), TEXT("Take five less"), TEXT("The others split the rest equally."));
		PlanRow(Out, TEXT("share:even"), TEXT("Shares"), TEXT("The same for everybody"), TEXT("This is what happens if somebody doesn't agree."));
	}
	FBCCounterRow& Agree = PlanRow(Out, TEXT("me:agree"), TEXT("Crew"), TEXT("Agreed"), TEXT("If you change the jobs or the shares, everybody has to agree again."));
	if (Mine->bAgreed)
	{
		Agree.Refusal = TEXT("You have agreed");
	}
	PlanRow(Out, TEXT("me:leave"), TEXT("Crew"), TEXT("Count me out"), FString());
	PlanRow(Out, TEXT("drop:plan"), TEXT("Crew"), TEXT("Forget this bank"), TEXT("Cancels the plan. You keep what you know about the bank."));
}

bool UBCRobberySubsystem::RunPlanRow(UBCWalletComponent& Wallet, const FString& Verb, FName What, FString& OutText)
{
	UBCEconomyStateComponent* State = GetState();
	const UBCInteractionServiceBase* Things = GetThings();
	const ABCPlayerState* Me = Wallet.GetPlayer();
	if (!State || !Things || !Me || Me->CastId.IsNone())
	{
		return false;
	}
	FBCHeistPlan& Plan = State->Plan;
	const auto Refresh = [this]()
	{
		TickPlan();
		GetEconomy()->RefreshPlace(NAME_None);
	};
	const auto AddMe = [&Plan, &Wallet, Me, this]()
	{
		FBCHeistMember& Member = Plan.Crew.AddDefaulted_GetRef();
		Member.CastId = Me->CastId;
		Member.Player = Wallet.GetPlayer();
		EvenShares(INDEX_NONE, 0);
	};
	if (Verb == TEXT("pick"))
	{
		const FBCPlace* Bank = Things->FindPlace(What);
		if (!Plan.Place.IsNone() || !Bank || Bank->Use != TEXT("bank"))
		{
			return false; // somebody else was quicker
		}
		Plan = FBCHeistPlan();
		Plan.Place = Bank->Id;
		bBribed = false;
		AddMe();
		ChangePlan(TEXT("plan"));
		Refresh();
		OutText = FString::Printf(TEXT("%s, then"), *Bank->Name);
		return true;
	}
	if (Plan.Place.IsNone() || IsRobbing(Plan.Place))
	{
		OutText = TEXT("Too late for that");
		return false;
	}
	const int32 Mine = Plan.Crew.IndexOfByPredicate([Me](const FBCHeistMember& M) { return M.CastId == Me->CastId; });
	if (Verb == TEXT("me") && What == TEXT("join"))
	{
		if (Mine != INDEX_NONE)
		{
			return false;
		}
		AddMe();
		ChangePlan(TEXT("plan"));
		Refresh();
		return true;
	}
	if (Mine == INDEX_NONE)
	{
		OutText = TEXT("First choose Count me in");
		return false;
	}
	if (Verb == TEXT("me") && What == TEXT("agree"))
	{
		Plan.Crew[Mine].bAgreed = true;
		State->MarkPlan();
	}
	else if ((Verb == TEXT("me") && What == TEXT("leave")) || Verb == TEXT("drop"))
	{
		Plan.Crew.RemoveAt(Mine);
		if (Verb == TEXT("drop") || Plan.Crew.IsEmpty())
		{
			Plan = FBCHeistPlan();
		}
		else
		{
			EvenShares(INDEX_NONE, 0);
		}
		ChangePlan(TEXT("plan"));
	}
	else if (Verb == TEXT("setup"))
	{
		const FSetupText* Setup = nullptr;
		int32 Chosen = 0;
		for (const FSetupText& Entry : Setups)
		{
			Setup = What == Entry.Id ? &Entry : Setup;
			Chosen += (Plan.Chosen & Entry.Bit) ? 1 : 0;
		}
		if (!Setup || (!(Plan.Chosen & Setup->Bit) && Chosen >= Plan.Slots))
		{
			return false;
		}
		Plan.Chosen ^= Setup->Bit;
		State->MarkPlan();
	}
	else if (Verb == TEXT("role"))
	{
		for (const FRoleText& Entry : Roles)
		{
			if (What == Entry.Id)
			{
				Plan.Crew[Mine].Role = Plan.Crew[Mine].Role == Entry.Role ? EBCHeistRole::None : Entry.Role;
			}
		}
		ChangePlan(TEXT("plan"));
	}
	else if (Verb == TEXT("share"))
	{
		if (What == TEXT("even"))
		{
			EvenShares(INDEX_NONE, 0);
		}
		else
		{
			EvenShares(Mine, Plan.Crew[Mine].Share + (What == TEXT("more") ? 5 : -5));
		}
		ChangePlan(TEXT("plan"));
	}
	else
	{
		return false;
	}
	Refresh();
	return true;
}

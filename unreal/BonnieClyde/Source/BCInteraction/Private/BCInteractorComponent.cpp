#include "BCInteractorComponent.h"

#include "BCCarryActors.h"
#include "BCCollision.h"
#include "BCInputSubsystem.h"
#include "HAL/PlatformTime.h"
#include "BCInteractionSubsystem.h"
#include "BCTestMap.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCAudioInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "Interfaces/BCVehiclesInterface.h"

namespace
{
	/** Longer than this is a hold. */
	constexpr float TapSeconds = 0.22f;
	/** Centimetres of forgiveness on the server for where the client saw everybody. */
	constexpr float LagSlack = 130.f;
	constexpr float SearchRadius = 300.f;
}

UBCInteractorComponent::UBCInteractorComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

APlayerController* UBCInteractorComponent::GetController() const
{
	return Cast<APlayerController>(GetOwner());
}

APawn* UBCInteractorComponent::GetPerson() const
{
	return UBCInteractionSubsystem::GetPerson(GetController());
}

UBCInteractionSubsystem* UBCInteractorComponent::GetService() const
{
	return GetWorld() ? GetWorld()->GetSubsystem<UBCInteractionSubsystem>() : nullptr;
}

bool UBCInteractorComponent::IsOnChair() const
{
	const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(GetPerson());
	return Person && Cast<ABCSeatAnchor>(Person->GetSeat().Vehicle.Get()) != nullptr;
}

void UBCInteractorComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (HoldSerial != 0)
	{
		Finish(false, FText::GetEmpty());
	}
	APlayerController* Controller = GetController();
	if (Controller && Controller->IsLocalController())
	{
		SetListOpen(false);
		if (Controller->InputComponent)
		{
			Controller->InputComponent->ClearBindingsForObject(this);
		}
	}
	Super::EndPlay(Reason);
}

void UBCInteractorComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	APlayerController* Controller = GetController();
	if (!Controller)
	{
		return;
	}
	if (GetOwner()->HasAuthority())
	{
		ServerTick(DeltaTime);
	}
	if (!Controller->IsLocalController())
	{
		return;
	}

	BindInput();
	if ((ScanIn -= DeltaTime) <= 0.f)
	{
		ScanIn = 0.08f;
		Scan();
	}

	if (WhistleTrain.IsValid() && (WhistleTime -= DeltaTime) <= 0.f)
	{
		if (UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this))
		{
			Vehicles->RequestTrain(WhistleTrain.Get(), Regulator, false);
		}
		WhistleTrain = nullptr;
	}
	if (View.bListOpen && (ListTime += DeltaTime) > 0.4f)
	{
		// Closed with the page's own key.
		const UBCUIServiceBase* UI = UBCUIServiceBase::Get(Controller);
		if (!UI || UI->GetPage() != EBCUIPage::Choice)
		{
			View.bListOpen = false;
		}
	}
	if (Pending != 0)
	{
		// A lost answer must not block the key for ever.
		PendingTime += DeltaTime;
		const float Longest = View.Options.IsValidIndex(View.Holding) ? View.Options[View.Holding].Hold + 4.f : 4.f;
		if (PendingTime > Longest)
		{
			Pending = 0;
			View.Holding = INDEX_NONE;
			bLatched = false;
		}
	}
	if (View.Options.IsValidIndex(View.Holding))
	{
		const float Needed = FMath::Max(0.05f, View.Options[View.Holding].Hold);
		View.Progress = FMath::Min(1.f, View.Progress + DeltaTime / Needed);
	}
	else if (bKeyDown && !bKeySpent)
	{
		KeyTime += DeltaTime;
		if (KeyTime >= TapSeconds)
		{
			const int32 Index = FindOption(true);
			if (Index != INDEX_NONE)
			{
				bKeySpent = true;
				Begin(Index);
			}
			else if (HasList())
			{
				bKeySpent = true;
				SetListOpen(true);
			}
			else if (View.Options.IsEmpty() && KeyTime > 0.45f)
			{
				// Nothing in front of you: let go of what you carry. Looking up throws it.
				bKeySpent = true;
				TArray<AActor*> Carried;
				GetCarried(Carried);
				if (!Carried.IsEmpty() || (GetService() && GetService()->FindBodyOn(GetPerson())))
				{
					RequestDrop(FRotator::NormalizeAxis(Controller->GetControlRotation().Pitch) > 8.f);
				}
			}
		}
	}
}

// ---------------------------------------------------------------- local: input

void UBCInteractorComponent::BindInput()
{
	APlayerController* Controller = GetController();
	if (bBound || !Controller->InputComponent)
	{
		return;
	}
	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(Controller->InputComponent);
	const UBCInputSubsystem* Actions = UBCInputSubsystem::Get(this);
	if (!Input || !Actions)
	{
		return;
	}
	bBound = true;
	if (const UInputAction* Action = Actions->GetAction(BCInput::Interact))
	{
		Input->BindAction(Action, ETriggerEvent::Started, this, &UBCInteractorComponent::OnPress);
		Input->BindAction(Action, ETriggerEvent::Completed, this, &UBCInteractorComponent::OnRelease);
		Input->BindAction(Action, ETriggerEvent::Canceled, this, &UBCInteractorComponent::OnRelease);
	}
}

int32 UBCInteractorComponent::FindOption(bool bHold) const
{
	const int32 Count = View.Options.Num();
	if (Count == 1)
	{
		return (View.Options[0].Hold > 0.f) == bHold ? 0 : INDEX_NONE;
	}
	if (Count == 2 && (View.Options[0].Hold > 0.f) != (View.Options[1].Hold > 0.f))
	{
		return (View.Options[0].Hold > 0.f) == bHold ? 0 : 1;
	}
	// More than that: the key does the first thing in its own way, and the other way opens the list. A crime is never done by a mere tap; holding the key is no slip.
	if (Count > 1 && (!View.Options[0].bCrime || (bHold && View.Options[0].Hold > 0.f)) && View.Options[0].Refusal.IsEmpty())
	{
		return (View.Options[0].Hold > 0.f) == bHold ? 0 : INDEX_NONE;
	}
	return INDEX_NONE;
}

bool UBCInteractorComponent::HasList() const
{
	const int32 Count = View.Options.Num();
	return Count > 2 || (Count == 2 && (View.Options[0].Hold > 0.f) == (View.Options[1].Hold > 0.f));
}

bool UBCInteractorComponent::PressLate(bool bStillDown)
{
	if ((bKeyDown && !bKeyUnheard) || FPlatformTime::Seconds() - HeardAt < 0.3)
	{
		// It has been heard after all.
		return true;
	}
	if (View.Options.IsEmpty())
	{
		return false;
	}
	OnPress();
	if (!bStillDown)
	{
		OnRelease();
	}
	return true;
}

void UBCInteractorComponent::OnPress()
{
	bKeyUnheard = false;
	bKeyDown = true;
	bKeySpent = false;
	KeyTime = 0.f;
	const IBCPlayerInterface* Controls = Cast<IBCPlayerInterface>(GetController());
	if (View.bListOpen || (Controls && Controls->IsInputBlocked()))
	{
		bKeySpent = true; // the page, the scene or the game at the table has the word
		bKeyUnheard = !View.bListOpen;
		return;
	}
	HeardAt = FPlatformTime::Seconds();
	if (IsOnChair())
	{
		bKeySpent = true;
		ServerStandUp();
	}
	else if (bLatched && Pending != 0)
	{
		// The second tap lets go.
		bKeySpent = true;
		bLatched = false;
		ServerRelease(Pending);
		Pending = 0;
		View.Holding = INDEX_NONE;
		View.Progress = 0.f;
	}
	else if (const UBCUIServiceBase* UI = UBCUIServiceBase::Get(GetController()); UI && !View.Options.IsEmpty() && UI->GetSetting(TEXT("input.interact_tap"), 0.f) > 0.5f)
	{
		// For hands that cannot hold a key: one tap starts, and the bar fills by itself.
		bKeySpent = true;
		if (View.Options.Num() > 1)
		{
			SetListOpen(true);
		}
		else
		{
			bLatched = View.Options[0].Hold > 0.f;
			Begin(0);
		}
	}
	else if (View.Options.Num() == 1 && View.Options[0].Hold > 0.f && View.Options[0].Refusal.IsEmpty() && View.Options[0].Action != TEXT("force_door"))
	{
		// Only one thing to do here: one press starts it, the key fills by itself, another press lets go. Not at a closed door: whoever only tries it must not kick it in.
		bKeySpent = true;
		bLatched = true;
		Begin(0);
	}
	else if (const int32 Tap = FindOption(false); Tap != INDEX_NONE && FindOption(true) == INDEX_NONE && !HasList())
	{
		// Only a tap is possible, so there is nothing to wait for.
		bKeySpent = true;
		Begin(Tap);
	}
}

void UBCInteractorComponent::OnRelease()
{
	const bool bTap = bKeyDown && !bKeySpent && KeyTime < TapSeconds;
	bKeyDown = false;
	if (View.Holding != INDEX_NONE && !bLatched)
	{
		// A full bar waits for the server, which is half a round trip behind.
		if (View.Progress < 1.f && Pending != 0)
		{
			ServerRelease(Pending);
			StopClip(ShownClip);
			ShownClip = NAME_None;
			Pending = 0;
			View.Holding = INDEX_NONE;
			View.Progress = 0.f;
		}
		return;
	}
	if (!bTap)
	{
		return;
	}
	const int32 Index = FindOption(false);
	if (Index != INDEX_NONE)
	{
		Begin(Index);
	}
	else if (View.Options.Num() > 1)
	{
		SetListOpen(true);
	}
	else if (View.Options.Num() == 1)
	{
		// Tapped where only holding does something.
		Tell(View.Options[0].Refusal.IsEmpty() ? FText::Format(NSLOCTEXT("BCInteraction", "HoldIt", "Hold the key down: {0}"), View.Options[0].Label) : View.Options[0].Refusal, true);
	}
}

void UBCInteractorComponent::SetListOpen(bool bOpen)
{
	if (View.bListOpen == bOpen)
	{
		return;
	}
	UBCUIServiceBase* UI = UBCUIServiceBase::Get(GetController());
	if (bOpen && !UI)
	{
		// Nobody can show a list: do the first thing on it.
		const int32 First = View.Options.IndexOfByPredicate([](const FBCInteractOption& Option) { return Option.Refusal.IsEmpty(); });
		if (First != INDEX_NONE)
		{
			bLatched = View.Options[First].Hold > 0.f;
			Begin(First);
		}
		return;
	}
	View.bListOpen = bOpen;
	View.Selected = 0;
	ListTime = 0.f;
	++Revision;
	if (UI && bOpen)
	{
		UI->OpenPage(EBCUIPage::Choice);
	}
	else if (UI && UI->GetPage() == EBCUIPage::Choice)
	{
		UI->ClosePage(EBCUIPage::Choice);
	}
}

void UBCInteractorComponent::Tell(const FText& Text, bool bBad)
{
	Notice.Broadcast(Text, bBad);
	if (UBCUIServiceBase* UI = UBCUIServiceBase::Get(GetController()))
	{
		UI->ShowToast(Text.ToString(), bBad ? EBCUITone::Bad : EBCUITone::Plain, NAME_None, TEXT("interaction"));
	}
}

void UBCInteractorComponent::GetUIPrompts(const APlayerController* Player, TArray<FBCUIPrompt>& Out) const
{
	if (Player != GetController())
	{
		return;
	}
	if (IsOnChair())
	{
		FBCUIPrompt& Stand = Out.AddDefaulted_GetRef();
		Stand.Text = TEXT("Stand up");
		return;
	}
	if (View.bListOpen)
	{
		return;
	}
	const auto Show = [&](const FBCInteractOption& Option, bool bHoldingThis)
	{
		FBCUIPrompt& Prompt = Out.AddDefaulted_GetRef();
		Prompt.Text = Option.Label.ToString();
		Prompt.Detail = Option.Refusal.IsEmpty() ? View.Name.ToString() : Option.Refusal.ToString();
		Prompt.bHold = Option.Hold > 0.f;
		Prompt.bEnabled = Option.Refusal.IsEmpty();
		Prompt.bCrime = Option.bCrime;
		Prompt.Priority = 10 - Out.Num();
		Prompt.Progress = bHoldingThis ? View.Progress : -1.f;
	};
	if (View.Options.IsValidIndex(View.Holding))
	{
		Show(View.Options[View.Holding], true);
	}
	else if (HasList() && (FindOption(false) == 0 || FindOption(true) == 0))
	{
		Show(View.Options[0], false);
		FBCUIPrompt& More = Out.AddDefaulted_GetRef();
		More.Text = FString::Printf(TEXT("%d more"), View.Options.Num() - 1);
		More.bHold = View.Options[0].Hold <= 0.f;
		More.Priority = 9;
	}
	else if (View.Options.Num() == 1 || !HasList())
	{
		for (const FBCInteractOption& Option : View.Options)
		{
			Show(Option, false);
		}
	}
	else if (!View.Options.IsEmpty())
	{
		FBCUIPrompt& More = Out.AddDefaulted_GetRef();
		More.Text = View.Name.IsEmpty() ? View.Options[0].Label.ToString() + TEXT(" ...") : View.Name.ToString();
		More.Detail = FString::JoinBy(View.Options, TEXT(", "), [](const FBCInteractOption& Option) { return Option.Label.ToString(); });
		More.Priority = 10;
	}
	else
	{
		TArray<AActor*> Carried;
		GetCarried(Carried);
		if (!Carried.IsEmpty() || (GetService() && GetService()->FindBodyOn(GetPerson())))
		{
			FBCUIPrompt& Drop = Out.AddDefaulted_GetRef();
			Drop.Text = TEXT("Put down");
			Drop.Detail = TEXT("Look up to throw");
			Drop.bHold = true;
			Drop.Priority = -10;
		}
	}
}

bool UBCInteractorComponent::GetUIChoice(const APlayerController* Player, FBCUIChoice& Out) const
{
	if (!View.bListOpen || Player != GetController())
	{
		return false;
	}
	Out.Id = TEXT("interact");
	Out.Question = View.Name.ToString();
	for (const FBCInteractOption& Option : View.Options)
	{
		Out.Options.Add(Option.Refusal.IsEmpty() ? Option.Label.ToString() : FString::Printf(TEXT("%s (%s)"), *Option.Label.ToString(), *Option.Refusal.ToString()));
	}
	Out.Revision = Revision;
	return true;
}

bool UBCInteractorComponent::RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount)
{
	if ((Action != TEXT("choice.pick") && Action != TEXT("choice.leave")) || Id != TEXT("interact") || Player != GetController())
	{
		return false;
	}
	if (Action == TEXT("choice.leave"))
	{
		// The page closes itself. The key is free again at once.
		View.bListOpen = false;
		return true;
	}
	if (View.bListOpen)
	{
		ChooseOption(Amount);
	}
	return true;
}

void UBCInteractorComponent::ChooseOption(int32 Index)
{
	if (!View.Options.IsValidIndex(Index))
	{
		return;
	}
	SetListOpen(false);
	bLatched = View.Options[Index].Hold > 0.f;
	Begin(Index);
}

void UBCInteractorComponent::ShowOtherCar()
{
	const APawn* Person = GetPerson();
	const UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this);
	TArray<APawn*> Cars;
	if (Vehicles)
	{
		Vehicles->GetVehicles(Cars);
	}
	const APawn* Best = nullptr;
	double Nearest = FMath::Square(20000.0);
	for (const APawn* Item : Cars)
	{
		const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Item);
		FBCVehicleReadout Readout;
		if (!Car || !Person || Item == View.Target.Actor || Car->GetNumSeats() < 2 || Car->GetOccupant(0) || Car->GetSeatPhase(0) != EBCSeatPhase::Free)
		{
			continue;
		}
		Car->GetReadout(Readout);
		const double Away = FVector::DistSquared(Item->GetActorLocation(), Person->GetActorLocation());
		if (!Readout.bWrecked && Away < Nearest)
		{
			Nearest = Away;
			Best = Item;
		}
	}
	UBCUIServiceBase* Screen = Best ? UBCUIServiceBase::Get(GetController()) : nullptr;
	if (Screen)
	{
		Screen->SetWaypoint(Best->GetActorLocation());
		Tell(FText::FromString(FString::Printf(TEXT("The nearest empty car is %.0f yards away. The flag on the map shows where it is. It may belong to somebody."), FMath::Sqrt(Nearest) / 91.44)), false);
	}
	else
	{
		Tell(FText::FromString(TEXT("There's no empty car near here.")), true);
	}
}

void UBCInteractorComponent::Begin(int32 Index)
{
	if (!View.Options.IsValidIndex(Index) || Pending != 0)
	{
		return;
	}
	const FBCInteractOption& Option = View.Options[Index];
	if (!Option.Refusal.IsEmpty())
	{
		bLatched = false;
		Tell(Option.Refusal, true);
		return;
	}
	if (Option.Action == TEXT("enter_vehicle"))
	{
		// The vehicle module has its own request, with its own checks.
		if (UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this))
		{
			Vehicles->RequestEnter(Cast<APawn>(View.Target.Actor.Get()), Option.Payload);
		}
		return;
	}
	if (Option.Action == TEXT("other_car"))
	{
		bLatched = false;
		ShowOtherCar();
		return;
	}
	if (Option.Action == TEXT("knock"))
	{
		if (UBCAudioServiceBase* Audio = UBCAudioServiceBase::Get(this))
		{
			Audio->PlayAt(TEXT("wood_door_close"), View.Location, 0.35f, 1.7f);
		}
	}
	if (Option.Action == TEXT("open_door") || Option.Action == TEXT("close_door"))
	{
		if (const UBCInteractionSubsystem* Service = GetService())
		{
			Service->PredictDoor(View.Target.Fixture, GetPerson());
		}
	}
	if (Option.Action == TEXT("train") || Option.Action == TEXT("train_whistle"))
	{
		if (UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this))
		{
			const bool bWhistle = Option.Action == TEXT("train_whistle");
			Regulator = bWhistle ? Regulator : static_cast<float>(Option.Payload);
			Vehicles->RequestTrain(View.Target.Actor, Regulator, bWhistle);
			WhistleTrain = bWhistle ? View.Target.Actor.Get() : nullptr;
			WhistleTime = 1.4f;
		}
		bLatched = false;
		return;
	}
	Pending = ++NextSerial;
	PendingTime = 0.f;
	View.Progress = 0.f;
	View.Holding = Option.Hold > 0.f ? Index : INDEX_NONE;
	if (!GetOwner()->HasAuthority())
	{
		ShownClip = Option.Clip;
		StartClip(View.Target, Option);
	}
	ServerUse(View.Target, Option.Action, Option.Payload, Pending);
}

void UBCInteractorComponent::ClientDone_Implementation(uint32 Serial, bool bWorked, const FText& Message)
{
	if (!Message.IsEmpty())
	{
		Tell(Message, !bWorked);
	}
	else if (!bWorked && Serial == Pending && GetService() && GetService()->CanUse(GetPerson()))
	{
		// Nobody has said why. A key that does nothing and says nothing looks broken. Whoever let go too early has no Pending any more.
		Tell(NSLOCTEXT("BCInteraction", "NotNow", "That didn't work. Try again."), true);
	}
	if (Serial == Pending)
	{
		if (!bWorked)
		{
			StopClip(ShownClip);
		}
		ShownClip = NAME_None;
		Pending = 0;
		View.Holding = INDEX_NONE;
		View.Progress = 0.f;
		bLatched = false;
		ScanIn = 0.f;
	}
}

void UBCInteractorComponent::ClientNotice_Implementation(const FText& Text, bool bBad)
{
	Tell(Text, bBad);
}

void UBCInteractorComponent::GetCarried(TArray<AActor*>& Out) const
{
	Out.Reset();
	if (const UBCInteractionSubsystem* Service = GetService())
	{
		Service->GetCarried(GetPerson(), Out);
	}
}

void UBCInteractorComponent::RequestDrop(bool bThrow)
{
	if (const APlayerController* Controller = GetController())
	{
		ServerDrop(bThrow, FVector_NetQuantizeNormal(Controller->GetControlRotation().Vector()));
	}
}

// ---------------------------------------------------------------- local: what is in front of me

void UBCInteractorComponent::FindThings(double Radius, TArray<FBCThingView>& Out) const
{
	Out.Reset();
	const APawn* Person = GetPerson();
	const UBCInteractionSubsystem* Service = GetService();
	const APlayerController* Controller = GetController();
	const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person);
	if (!Person || !Service || !Controller || (Character && Character->GetSeat().Vehicle) || !Service->CanUse(Person))
	{
		return;
	}
	FVector ViewLocation;
	FRotator ViewRotation;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector Look = ViewRotation.Vector();
	const FVector Body = Person->GetActorLocation();

	struct FNear
	{
		FBCInteractTarget Target;
		FVector Location = FVector::ZeroVector;
		FText Name;
		double Distance = 0.0;
		double Score = 0.0;
	};
	TArray<FNear> Near;
	const auto Consider = [&](const FBCInteractTarget& Target)
	{
		FNear One;
		One.Target = Target;
		if (!Service->DescribeTarget(Target, Person, One.Location, One.Name))
		{
			return;
		}
		One.Distance = FVector::Dist2D(One.Location, Body);
		const double Facing = FVector::DotProduct((One.Location - ViewLocation).GetSafeNormal(), Look);
		if (One.Distance > Radius || Facing < 0.6)
		{
			return;
		}
		One.Score = One.Distance / 250.0 + (1.0 - Facing) * 4.0;
		Near.Add(One);
	};
	TArray<FOverlapResult> Overlaps;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(BCThings), false, Person);
	GetWorld()->OverlapMultiByChannel(Overlaps, Body, FQuat::Identity, BCCollision::Interaction, FCollisionShape::MakeSphere(static_cast<float>(Radius)), Params);
	TSet<const AActor*> Seen;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Actor = Overlap.GetActor();
		bool bKnown = false;
		Seen.Add(Actor, &bKnown);
		if (Actor && !bKnown && Actor != Person)
		{
			FBCInteractTarget Target;
			Target.Actor = Actor;
			Consider(Target);
		}
	}
	TArray<uint32> Fixtures;
	Service->GetFixturesNear(Body, static_cast<float>(Radius), Fixtures);
	for (const uint32 Fixture : Fixtures)
	{
		FBCInteractTarget Target;
		Target.Fixture = Fixture;
		Consider(Target);
	}
	Near.Sort([](const FNear& A, const FNear& B) { return A.Score < B.Score; });

	// A street full of people has more than anybody can read, and each costs a look through all modules.
	constexpr int32 Most = 16;
	for (const FNear& One : Near)
	{
		if (Out.Num() >= Most)
		{
			break;
		}
		TArray<FBCInteractOption> Options;
		Service->BuildOptions(One.Target, Person, Options);
		// A chair, and handing something to a friend, are no news from afar.
		if (Options.IsEmpty() || (One.Distance > SearchRadius && Options[0].Order >= 9) || !Service->CanReach(One.Target, Person, static_cast<float>(Radius), 0.f))
		{
			continue;
		}
		FBCThingView& Thing = Out.AddDefaulted_GetRef();
		Thing.Actor = One.Target.Actor.Get();
		Thing.Fixture = One.Target.Fixture;
		Thing.Location = One.Target.Actor ? One.Location - One.Target.Actor->GetActorLocation() : One.Location;
		Thing.Name = One.Name;
		Thing.First = Options[0];
		Thing.Distance = One.Distance;
		Thing.bInReach = Service->CanReach(One.Target, Person, Options[0].Range, 0.f);
	}
}

namespace BCInteractorLocal
{
	/** Inside a place that this player is robbing right now. */
	bool IsRobbing(const UWorld* World, const APlayerState* Player, const APawn* Person)
	{
		const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World);
		const FBCPlace* Here = Things && Person ? Things->FindPlaceAt(Person->GetActorLocation(), 0.f) : nullptr;
		const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(World);
		return Economy && Player && Here && Economy->GetRobberies().ContainsByPredicate([Player, Here](const FBCRobberyView& View)
		{
			return View.Place == Here->Id && View.Phase == EBCRobberyPhase::Inside && View.Crew.ContainsByPredicate([Player](const FBCHeistMember& Member) { return Member.Player == Player; });
		});
	}

	/** To talk to somebody (the first in the list of BCInteractionSubsystem), or to give them something. */
	bool IsSmallTalk(const FBCInteractOption& Option)
	{
		return Option.Action == TEXT("person") && (Option.Payload == 0 || Option.Clip == TEXT("give"));
	}

	/** What has nothing to do with the money or the way out: during a hold-up it has no button. */
	bool IsAsideOfRobbery(const FBCInteractOption& Option)
	{
		static const TSet<FName> Aside = { TEXT("take_weapon"), TEXT("eco_shop"), TEXT("eco_give"), TEXT("eco_news"), TEXT("eco_sleep"), TEXT("eco_house"), TEXT("sit"), TEXT("use_mark"), TEXT("minigame.sit"), TEXT("film_look"), TEXT("film_off") };
		return Aside.Contains(Option.Action) || IsSmallTalk(Option);
	}

	/** With the police after them, or a gun in the hand, nobody answers calmly. What a job has to say is another action and stays. */
	bool IsFrightening(const UWorld* World, const APlayerState* Player, const APawn* Person)
	{
		const IBCLawInterface* Law = IBCLawInterface::Get(World);
		const IBCCombatantInterface* Hands = IBCCombatantInterface::Get(Person);
		return (Law && Player && Law->GetHeat(Player) >= 1.f) || (Hands && !Hands->IsHolstered() && !Hands->GetEquipped().IsNone() && Hands->GetEquipped() != TEXT("fists"));
	}

	/** Until the first job has begun there is one thing to do: go to whoever has it. */
	bool IsBeforeFirstJob(const UWorld* World, const APlayerState* Player)
	{
		const IBCMissionsInterface* Work = IBCMissionsInterface::Get(World);
		FBCMissionView Now;
		return Work && Player && !Work->IsMissionDone(BCTestMap::GetSliceMission(World)) && !Work->GetMissionView(Player, Now);
	}
}

void UBCInteractorComponent::Scan()
{
	const APawn* Person = GetPerson();
	const UBCInteractionSubsystem* Service = GetService();
	const APlayerController* Controller = GetController();
	const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person);
	const FBCInteractTarget Before = View.Target;

	FBCInteractTarget Best;
	TArray<FBCInteractOption> BestOptions;
	FVector BestLocation = FVector::ZeroVector;
	FText BestName;

	if (Person && Service && !(Character && Character->GetSeat().Vehicle) && Service->CanUse(Person))
	{
		FVector ViewLocation;
		FRotator ViewRotation;
		Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
		const FVector Look = ViewRotation.Vector();
		const FVector Body = Person->GetActorLocation();

		struct FCandidate
		{
			FBCInteractTarget Target;
			double Score = 0.0;
		};
		TArray<FCandidate> Candidates;
		const auto Consider = [&](const FBCInteractTarget& Target)
		{
			FVector Location;
			FText Name;
			if (!Service->DescribeTarget(Target, Person, Location, Name))
			{
				return;
			}
			const double Distance = FVector::Dist2D(Location, Body);
			const double Facing = FVector::DotProduct((Location - ViewLocation).GetSafeNormal(), Look);
			// Beside your feet is fine without looking; everything else must be in view.
			if (Facing < (Distance < 80.0 ? 0.2 : 0.6))
			{
				return;
			}
			FCandidate& Candidate = Candidates.AddDefaulted_GetRef();
			Candidate.Target = Target;
			// What was chosen before stays chosen when two are equally good.
			Candidate.Score = Distance / 250.0 + (1.0 - Facing) * 4.0 - (Target == Before ? 0.12 : 0.0);
		};

		TArray<FOverlapResult> Overlaps;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BCInteractScan), false, Person);
		GetWorld()->OverlapMultiByChannel(Overlaps, Body, FQuat::Identity, BCCollision::Interaction, FCollisionShape::MakeSphere(SearchRadius), Params);
		TSet<const AActor*> Seen;
		for (const FOverlapResult& Overlap : Overlaps)
		{
			AActor* Actor = Overlap.GetActor();
			bool bKnown = false;
			Seen.Add(Actor, &bKnown);
			if (Actor && !bKnown && Actor != Person)
			{
				FBCInteractTarget Target;
				Target.Actor = Actor;
				Consider(Target);
			}
		}
		TArray<uint32> Fixtures;
		Service->GetFixturesNear(Body, SearchRadius, Fixtures);
		for (const uint32 Fixture : Fixtures)
		{
			FBCInteractTarget Target;
			Target.Fixture = Fixture;
			Consider(Target);
		}
		Candidates.Sort([](const FCandidate& A, const FCandidate& B) { return A.Score < B.Score; });

		const bool bOneAction = BCTestMap::IsTownGame(GetWorld());
		const bool bRobs = bOneAction && BCInteractorLocal::IsRobbing(GetWorld(), Controller->PlayerState, Person);
		const bool bFrightens = bOneAction && BCInteractorLocal::IsFrightening(GetWorld(), Controller->PlayerState, Person);
		const bool bFirstSteps = bOneAction && BCInteractorLocal::IsBeforeFirstJob(GetWorld(), Controller->PlayerState);
		double BestScore = 0.0;
		for (const FCandidate& Candidate : Candidates)
		{
			// Behind a door, a car or a counter only a job of the mission is looked for, and only when it is nearly as near.
			const bool bThing = !BestOptions.IsEmpty() && BestOptions[0].Order < 9 && !(Cast<APawn>(Best.Actor.Get()) && !Cast<IBCVehicleInterface>(Best.Actor.Get()));
			if (bThing && Candidate.Score > BestScore + 0.6)
			{
				break;
			}
			TArray<FBCInteractOption> Options;
			Service->BuildOptions(Candidate.Target, Person, Options);
			Options.RemoveAll([&](const FBCInteractOption& Option) { return !Service->CanReach(Candidate.Target, Person, Option.Range, 0.f); });
			if (Options.IsEmpty())
			{
				continue;
			}
			if (bRobs)
			{
				Options.RemoveAll([](const FBCInteractOption& Option) { return BCInteractorLocal::IsAsideOfRobbery(Option); });
				if (Options.IsEmpty())
				{
					continue;
				}
			}
			bool bNoTalk = bFrightens;
			if (bFirstSteps && !bNoTalk && Candidate.Target.Actor)
			{
				// Then a stranger has the button only for whoever stands before them and looks straight at them.
				const FVector There = Candidate.Target.Actor->GetActorLocation();
				bNoTalk = FVector::Dist2D(There, Body) > 200.0 || FVector::DotProduct((There - ViewLocation).GetSafeNormal2D(), Look.GetSafeNormal2D()) < 0.98;
			}
			if (bNoTalk)
			{
				Options.RemoveAll([](const FBCInteractOption& Option) { return BCInteractorLocal::IsSmallTalk(Option); });
				if (Options.IsEmpty())
				{
					continue;
				}
			}
			if (bOneAction)
			{
				// In the small game one thing offers one action: the first. No list, and nothing hidden behind holding the key (docs/unreal/INTUITIVE.md).
				Options.SetNum(1);
			}
			// Handing something to a friend who stands close (order 9) steps back when something the job needs (below 0) is in view as well.
			// Nor does any offer of a person (talk, search, give) win against an action of the job (-10 and below) that can be done from here,
			// and handing something over (9) not against a door, a car or anything else either.
			const bool bFirst = BestOptions.IsEmpty();
			const bool bJob = Options[0].Order <= -10 && Options[0].Refusal.IsEmpty();
			if (bFirst || bJob || (BestOptions[0].Order >= 9 && Options[0].Order < 9))
			{
				Best = Candidate.Target;
				BestScore = Candidate.Score;
				BestOptions = MoveTemp(Options);
				Service->DescribeTarget(Best, Person, BestLocation, BestName);
			}
			if (bJob || BestOptions[0].Order <= -10)
			{
				break;
			}
		}
	}

	if (Pending != 0 && View.Holding != INDEX_NONE)
	{
		// The server decides whether a hold goes on; the prompt stays with it meanwhile.
		if (Service)
		{
			Service->DescribeTarget(View.Target, Person, View.Location, View.Name);
		}
		return;
	}
	if (Best != Before && View.bListOpen)
	{
		SetListOpen(false);
	}
	if (View.bListOpen && Best == Before)
	{
		return; // the lines must not move under the finger; the server checks the choice anyway
	}
	View.Target = Best;
	View.Options = MoveTemp(BestOptions);
	View.Location = BestLocation;
	View.Name = BestName;
	View.Holding = INDEX_NONE;
	View.Progress = 0.f;
	View.Selected = FMath::Clamp(View.Selected, 0, FMath::Max(0, View.Options.Num() - 1));
	if (View.Options.IsEmpty() && View.bListOpen)
	{
		SetListOpen(false);
	}
}

// ---------------------------------------------------------------- server

bool UBCInteractorComponent::FindValid(const FBCInteractTarget& Target, FName Action, int32 Payload, float Slack, FBCInteractOption& Out, FText& OutRefusal) const
{
	const APawn* Person = GetPerson();
	const UBCInteractionSubsystem* Service = GetService();
	const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person);
	if (!Person || !Service || !Target.IsValidTarget() || (Character && Character->GetSeat().Vehicle))
	{
		return false;
	}
	TArray<FBCInteractOption> Options;
	Service->BuildOptions(Target, Person, Options);
	const FBCInteractOption* Found = Options.FindByPredicate([Action, Payload](const FBCInteractOption& Option) { return Option.Action == Action && Option.Payload == Payload; });
	if (!Found || !Service->CanReach(Target, Person, Found->Range, Slack))
	{
		return false;
	}
	if (!Found->Refusal.IsEmpty())
	{
		// The server can know a reason that the client did not.
		OutRefusal = Found->Refusal;
		return false;
	}
	Out = *Found;
	return true;
}

bool UBCInteractorComponent::FindHandPoint(const FBCInteractTarget& Target, FVector& Out) const
{
	const UBCInteractionSubsystem* Service = GetService();
	const APawn* Person = GetPerson();
	if (!Service || !Person)
	{
		return false;
	}
	if (const FBCMark* Mark = Target.Fixture != 0 ? Service->FindMark(Target.Fixture) : nullptr)
	{
		// The mark is the spot on the floor in front of the thing.
		const FName Kind = Mark->Kind;
		const double Height = Kind == TEXT("phone") || Kind == TEXT("alarm") ? 135.0 : Kind == TEXT("register") ? 106.0 : Kind == TEXT("stash") || Kind == TEXT("bed") ? 62.0 : Kind == TEXT("wardrobe") ? 112.0 : 94.0;
		Out = Mark->Location + FRotator(0.0, Mark->Yaw, 0.0).Vector() * 48.0 + FVector(0.0, 0.0, Height);
		return true;
	}
	if (Target.Fixture != 0)
	{
		return Service->FindHandle(Target.Fixture, Person->GetActorLocation(), Out);
	}
	const AActor* Thing = Target.Actor;
	if (!Thing)
	{
		return false;
	}
	if (Thing->IsA<APawn>() && !Cast<IBCVehicleInterface>(Thing))
	{
		// Before their chest, not in it; somebody on the ground is reached there.
		const FVector Towards = (Person->GetActorLocation() - Thing->GetActorLocation()).GetSafeNormal2D();
		Out = Thing->GetActorLocation() + Towards * 28.0 + FVector(0.0, 0.0, 18.0);
		return true;
	}
	FText Unused;
	return Service->DescribeTarget(Target, Person, Out, Unused);
}

void UBCInteractorComponent::StartClip(const FBCInteractTarget& Target, const FBCInteractOption& Option) const
{
	IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(GetPerson());
	if (!Person)
	{
		return;
	}
	if (Target.Fixture == 0 && Target.Actor && Cast<IBCAIPerson>(Target.Actor.Get()))
	{
		// Face to face
		Person->TurnTowards(Target.Actor->GetActorLocation(), Target.Actor);
	}
	const bool bDoor = Option.Action == TEXT("open_door") || Option.Action == TEXT("close_door");
	const FName Clip = bDoor && Option.Clip.IsNone() ? FName(TEXT("reach")) : Option.Clip;
	FVector At;
	if (Target.Fixture != 0 && FindHandPoint(Target, At))
	{
		// Tills, counters, safes, doors: at arm's length and face to it, also when only a page opens.
		const UBCInteractionSubsystem* Service = GetService();
		const FBCMark* Mark = Service ? Service->FindMark(Target.Fixture) : nullptr;
		Person->TurnTowards(At);
		Person->StepBefore(At, Mark ? -FRotator(0.0, Mark->Yaw, 0.0).Vector() : FVector::ZeroVector);
	}
	if (Clip.IsNone())
	{
		return;
	}
	if (FindHandPoint(Target, At))
	{
		if (Target.Fixture == 0 && (Clip == TEXT("pickup") || Clip == TEXT("search")))
		{
			Person->TurnTowards(At);
			Person->StepBefore(At, FVector::ZeroVector);
		}
		Person->PlayReach(Clip, Option.Hold > 0.f, At);
	}
	else if (!bDoor)
	{
		Person->PlayClip(Clip, true, Option.Hold > 0.f, 1.f);
	}
}

void UBCInteractorComponent::StopClip(FName Clip) const
{
	if (IBCCharacterInterface* Person = Clip.IsNone() ? nullptr : Cast<IBCCharacterInterface>(GetPerson()))
	{
		Person->StopClip(Clip);
	}
}

void UBCInteractorComponent::ServerUse_Implementation(FBCInteractTarget Target, FName Action, int32 Payload, uint32 Serial)
{
	// Ten a second is more than anybody can press.
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now - RateWindow > 1.0)
	{
		RateWindow = Now;
		RateCount = 0;
	}
	if (Serial <= LastSerial || ++RateCount > 10)
	{
		ClientDone(Serial, false, FText::GetEmpty());
		return;
	}
	LastSerial = Serial;
	if (HoldSerial != 0)
	{
		Finish(false, FText::GetEmpty());
	}
	if (Target.Fixture != 0)
	{
		Target.Actor = nullptr;
	}
	UBCInteractionSubsystem* Service = GetService();
	FBCInteractOption Option;
	FText Message;
	if (!Service || !FindValid(Target, Action, Payload, LagSlack, Option, Message))
	{
		ClientDone(Serial, false, Message);
		return;
	}
	bHoldByItself = false;
	if (Option.Hold <= 0.f && Option.Clip == TEXT("pickup"))
	{
		// The thing goes when the hand is there, not with the press. Whoever stands further off takes a step first.
		FVector Lies;
		const double Far = FindHandPoint(Target, Lies) && GetPerson() ? FVector::Dist2D(GetPerson()->GetActorLocation(), Lies) - 62.0 : 0.0;
		Option.Hold = 0.42f + static_cast<float>(FMath::Clamp(Far, 0.0, 110.0)) / 230.f;
		bHoldByItself = true;
	}
	if (Option.Hold > 0.f)
	{
		HoldTarget = Target;
		HoldPerson = GetPerson();
		HoldOption = Option;
		HoldSerial = Serial;
		HoldTime = 0.f;
		HoldCheck = 0.f;
		StartClip(Target, Option);
		Service->HoldChanged(Target, GetPerson(), Action, true);
		return;
	}
	StartClip(Target, Option);
	const bool bWorked = Service->Run(Target, GetPerson(), Option, Message);
	ClientDone(Serial, bWorked, Message);
}

void UBCInteractorComponent::ServerRelease_Implementation(uint32 Serial)
{
	if (HoldSerial != 0 && HoldSerial == Serial && !bHoldByItself)
	{
		Finish(false, FText::GetEmpty());
	}
}

void UBCInteractorComponent::Finish(bool bWorked, const FText& Message)
{
	const uint32 Serial = HoldSerial;
	HoldSerial = 0;
	// Of the one who began it: whoever has changed to another character leaves nobody behind on one knee.
	APawn* Began = HoldPerson.Get();
	if (IBCCharacterInterface* Person = HoldOption.Clip.IsNone() ? nullptr : Cast<IBCCharacterInterface>(Began))
	{
		Person->StopClip(HoldOption.Clip);
	}
	if (UBCInteractionSubsystem* Service = GetService())
	{
		Service->HoldChanged(HoldTarget, Began, HoldOption.Action, false);
	}
	HoldPerson = nullptr;
	HoldTarget = FBCInteractTarget();
	ClientDone(Serial, bWorked, Message);
}

void UBCInteractorComponent::ServerTick(float DeltaTime)
{
	if (HoldSerial == 0)
	{
		return;
	}
	if (GetPerson() != HoldPerson.Get())
	{
		// Another character now: what the last one began is over.
		Finish(false, FText::GetEmpty());
		return;
	}
	HoldTime += DeltaTime;
	// Whoever keeps running grabs it on the way, as long as it is in reach: a press never does nothing.
	const bool bInPassing = bHoldByItself && HoldTime > 0.1f && GetPerson() && GetPerson()->GetVelocity().SizeSquared2D() > FMath::Square(180.0);
	const bool bDone = bInPassing || HoldTime >= HoldOption.Hold;
	if (!bDone && (HoldCheck -= DeltaTime) > 0.f)
	{
		return;
	}
	HoldCheck = 0.1f;
	FBCInteractOption Now;
	FText Refusal;
	if (!FindValid(HoldTarget, HoldOption.Action, HoldOption.Payload, LagSlack, Now, Refusal))
	{
		Finish(false, Refusal);
		return;
	}
	if (bDone)
	{
		const FBCInteractTarget Target = HoldTarget;
		FText Message;
		UBCInteractionSubsystem* Service = GetService();
		const bool bWorked = Service && Service->Run(Target, GetPerson(), Now, Message);
		Finish(bWorked, Message);
	}
}

void UBCInteractorComponent::ServerDrop_Implementation(bool bThrow, FVector_NetQuantizeNormal Direction)
{
	APawn* Person = GetPerson();
	UBCInteractionSubsystem* Service = GetService();
	if (!Person || !Service)
	{
		return;
	}
	if (Service->FindBodyOn(Person))
	{
		Service->CarryPerson(Person, nullptr);
		return;
	}
	TArray<AActor*> Carried;
	Service->GetCarried(Person, Carried);
	ABCBag* Last = nullptr;
	for (AActor* Thing : Carried)
	{
		ABCBag* Bag = Cast<ABCBag>(Thing);
		if (Bag && (!Last || Bag->GetSlot() > Last->GetSlot()))
		{
			Last = Bag;
		}
	}
	if (Last)
	{
		const FVector Way = FVector(Direction.X, Direction.Y, 0.f).GetSafeNormal();
		Last->DropBag(Way * (bThrow ? 900.f : 130.f));
	}
}

void UBCInteractorComponent::ServerStandUp_Implementation()
{
	APawn* Person = GetPerson();
	IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person);
	const ABCSeatAnchor* Anchor = Character ? Cast<ABCSeatAnchor>(Character->GetSeat().Vehicle.Get()) : nullptr;
	if (Anchor)
	{
		Character->LeaveSeat(Anchor->GetActorLocation() + Anchor->GetActorForwardVector() * 55.f + FVector(0.f, 0.f, 50.f), Anchor->GetActorRotation());
	}
}

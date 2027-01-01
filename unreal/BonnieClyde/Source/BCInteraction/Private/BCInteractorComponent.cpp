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
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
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
	constexpr float TapSeconds = 0.3f;
	/** All round, and where one looks: what is so near can be done from where one stands, cm. The hands walk the last step by themselves. */
	constexpr double ReachAround = 200.0;
	constexpr float ReachAhead = 250.f;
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
			if (bPressed && PressedRest == 1)
			{
				bKeySpent = true;
				Do(RestThing, RestOption);
			}
			else if (bPressed && PressedRest > 1)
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
	if (const UInputAction* Other = Actions->GetAction(BCInput::EnterVehicle))
	{
		Input->BindAction(Other, ETriggerEvent::Started, this, &UBCInteractorComponent::OnSecond);
	}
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
	bPressed = false;
	KeyTime = 0.f;
	const IBCPlayerInterface* Controls = Cast<IBCPlayerInterface>(GetController());
	if (View.bListOpen || (Controls && Controls->IsInputBlocked()))
	{
		bKeySpent = true; // the page, the scene or the game at the table has the word
		bKeyUnheard = !View.bListOpen;
		return;
	}
	HeardAt = FPlatformTime::Seconds();
	if (IsGettingIn())
	{
		// The key breaks it off (UBCVehicleUserComponent) and does nothing else.
		bKeySpent = true;
	}
	else if (IsOnChair())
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
	else if (!View.Options.IsEmpty())
	{
		// Whoever was about to do something harmless does not commit a crime because the lines changed under the finger.
		const bool bCalm = FPlatformTime::Seconds() - RiskyAt < 0.35;
		bPressed = true;
		PressedThing = bCalm ? CalmThing : View.Things[0];
		PressedOption = bCalm ? CalmOption : View.Options[0];
		PressedRest = View.GetRest();
		if (PressedRest == 1)
		{
			RestThing = View.Things.Last();
			RestOption = View.Options.Last();
		}
		const UBCUIServiceBase* UI = UBCUIServiceBase::Get(GetController());
		if (PressedRest == 0)
		{
			// Nothing to wait for.
			bKeySpent = true;
			Do(PressedThing, PressedOption);
		}
		else if (UI && UI->GetSetting(TEXT("input.interact_tap"), 0.f) > 0.5f)
		{
			// For hands that cannot hold a key.
			bKeySpent = true;
			SetListOpen(true);
		}
	}
}

void UBCInteractorComponent::OnSecond()
{
	const IBCPlayerInterface* Controls = Cast<IBCPlayerInterface>(GetController());
	// Cars belong to UBCVehicleUserComponent, which hears the same key.
	if (!View.bSecondKey || !View.Options.IsValidIndex(1) || View.Options[1].Action == TEXT("enter_vehicle") || Pending != 0 || View.bListOpen || (Controls && Controls->IsInputBlocked()))
	{
		return;
	}
	// The vehicles hear the same press, perhaps after this line has gone.
	View.SecondAt = FPlatformTime::Seconds();
	Do(FBCPromptThing(View.Things[1]), FBCInteractOption(View.Options[1]));
}

void UBCInteractorComponent::Do(const FBCPromptThing& Thing, const FBCInteractOption& Option)
{
	if (Pending != 0)
	{
		return;
	}
	int32 Index = INDEX_NONE;
	for (int32 Line = 0; Line < View.Options.Num() && Index == INDEX_NONE; ++Line)
	{
		Index = View.Things[Line].Target == Thing.Target && View.Options[Line].Action == Option.Action && View.Options[Line].Payload == Option.Payload ? Line : INDEX_NONE;
	}
	if (Index == INDEX_NONE)
	{
		Index = 0;
		View.Things.Insert(Thing, 0);
		View.Options.Insert(Option, 0);
		View.Target = Thing.Target;
		View.bSecondKey = false;
	}
	// The bar fills by itself. Another press lets go.
	bLatched = View.Options[Index].Hold > 0.f;
	Begin(Index);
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
	if (bPressed)
	{
		Do(PressedThing, PressedOption);
	}
	else if (!View.Options.IsEmpty() && !View.Options[0].bCrime)
	{
		// It came within reach while the key was down.
		Do(FBCPromptThing(View.Things[0]), FBCInteractOption(View.Options[0]));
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
	// What can be done is painted from GetPrompt(). Here is only what is left when there is nothing.
	TArray<AActor*> Carried;
	GetCarried(Carried);
	if (View.Options.IsEmpty() && !View.bListOpen && (!Carried.IsEmpty() || (GetService() && GetService()->FindBodyOn(GetPerson()))) && !IsGettingIn())
	{
		FBCUIPrompt& Drop = Out.AddDefaulted_GetRef();
		Drop.Text = TEXT("Put down");
		Drop.Detail = TEXT("Look up to throw");
		Drop.bHold = true;
		Drop.Priority = -10;
	}
}

bool UBCInteractorComponent::GetUIChoice(const APlayerController* Player, FBCUIChoice& Out) const
{
	if (!View.bListOpen || Player != GetController())
	{
		return false;
	}
	Out.Id = TEXT("interact");
	for (int32 Index = 0; Index < View.Options.Num(); ++Index)
	{
		// Away from the door itself the one word on its button says too little.
		Out.Options.Add(View.Options[Index].Action == TEXT("open_door") ? FString(TEXT("Open the door")) : View.GetWords(Index));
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
	const FBCInteractTarget Target = View.Things[Index].Target;
	if (Option.Action == TEXT("put_down"))
	{
		bLatched = false;
		RequestDrop(false);
		return;
	}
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
			Vehicles->RequestEnter(Cast<APawn>(Target.Actor.Get()), Option.Payload);
		}
		bLatched = false;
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
			Audio->PlayAt(TEXT("wood_door_close"), View.Things[Index].Location, 0.35f, 1.7f);
		}
	}
	if (Option.Action == TEXT("open_door") || Option.Action == TEXT("close_door"))
	{
		if (const UBCInteractionSubsystem* Service = GetService())
		{
			Service->PredictDoor(Target.Fixture, GetPerson());
		}
	}
	if (Option.Action == TEXT("train") || Option.Action == TEXT("train_whistle"))
	{
		if (UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this))
		{
			const bool bWhistle = Option.Action == TEXT("train_whistle");
			Regulator = bWhistle ? Regulator : static_cast<float>(Option.Payload);
			Vehicles->RequestTrain(Target.Actor, Regulator, bWhistle);
			WhistleTrain = bWhistle ? Target.Actor.Get() : nullptr;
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
		StartClip(Target, Option);
	}
	ServerUse(Target, Option.Action, Option.Payload, Pending);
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

bool UBCInteractorComponent::IsGettingIn() const
{
	const APawn* Person = GetPerson();
	const IBCCharacterInterface* Walker = Cast<IBCCharacterInterface>(Person);
	if (!Walker || Walker->GetSeat().Vehicle)
	{
		return false;
	}
	if (Walker->GetCarAhead())
	{
		return true;
	}
	// At the door: the seat is theirs already, and they do not sit yet.
	const UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this);
	TArray<APawn*> Cars;
	if (Vehicles)
	{
		Vehicles->GetVehicles(Cars);
	}
	return Cars.ContainsByPredicate([Person](const APawn* One)
	{
		const IBCVehicleInterface* Car = One && FVector::DistSquared2D(One->GetActorLocation(), Person->GetActorLocation()) < FMath::Square(600.0) ? Cast<IBCVehicleInterface>(One) : nullptr;
		for (int32 Seat = 0; Car && Seat < Car->GetNumSeats(); ++Seat)
		{
			if (Car->GetOccupant(Seat) == Person)
			{
				return true;
			}
		}
		return false;
	});
}

void UBCInteractorComponent::Scan()
{
	const APawn* Person = GetPerson();
	const UBCInteractionSubsystem* Service = GetService();
	const APlayerController* Controller = GetController();
	const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person);
	if (Pending != 0 && View.Things.IsValidIndex(View.Holding))
	{
		// The server decides whether a hold goes on; the prompt stays with it meanwhile.
		FBCPromptThing& Held = View.Things[View.Holding];
		if (Service)
		{
			Service->DescribeTarget(Held.Target, Person, Held.Location, Held.Name);
		}
		return;
	}

	struct FLine
	{
		FBCPromptThing Thing;
		FBCInteractOption Option;
		double Score = 0.0;
	};
	TArray<FLine> Lines;
	if (Person && Service && !(Character && Character->GetSeat().Vehicle) && Service->CanUse(Person) && !IsGettingIn())
	{
		FVector ViewLocation;
		FRotator ViewRotation;
		Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
		const FVector Look = ViewRotation.Vector().GetSafeNormal2D();
		const FVector Body = Person->GetActorLocation();
		// Whoever stands still and looks the same way, or has a finger on the key, keeps the order they have been shown.
		const bool bSteady = (bKeyDown && !bKeySpent) || (Person->GetVelocity().SizeSquared2D() < 400.0 && FMath::Abs(FRotator::NormalizeAxis(ViewRotation.Yaw - SteadyYaw)) < 10.0);
		SteadyYaw = bSteady ? SteadyYaw : ViewRotation.Yaw;

		const APlayerState* Player = Controller->PlayerState;
		const IBCLawInterface* Law = IBCLawInterface::Get(GetWorld());
		const bool bRobs = BCInteractorLocal::IsRobbing(GetWorld(), Player, Person);
		const bool bHunted = Law && Player && Law->GetHeat(Player) >= 1.f;
		const bool bFrightens = BCInteractorLocal::IsFrightening(GetWorld(), Player, Person);
		const bool bFirstSteps = BCTestMap::IsTownGame(GetWorld()) && BCInteractorLocal::IsBeforeFirstJob(GetWorld(), Player);

		// Somebody stands there whom one looks at, and who has nothing to say now.
		bool bSomebody = false;
		const auto Consider = [&](const FBCInteractTarget& Target)
		{
			FBCPromptThing Thing;
			Thing.Target = Target;
			if (!Service->DescribeTarget(Target, Person, Thing.Location, Thing.Name))
			{
				return;
			}
			double Distance = FVector::Dist2D(Thing.Location, Body);
			if (Target.Actor && Cast<IBCVehicleInterface>(Target.Actor.Get()))
			{
				// A car is long: near its body counts too.
				Distance = FMath::Min(Distance, FMath::Sqrt(Target.Actor->GetComponentsBoundingBox().ComputeSquaredDistanceToPoint(Body)));
			}
			// From above, because one looks over what lies on the ground. What lies at the feet is in no direction.
			const double Turned = Distance < 50.0 ? 1.0 : FVector::DotProduct((Thing.Location - ViewLocation).GetSafeNormal2D(), Look);
			const bool bLooked = Turned > 0.8;
			if (Distance > (bLooked ? SearchRadius : ReachAround))
			{
				return;
			}
			TArray<FBCInteractOption> Options;
			Service->BuildOptions(Target, Person, Options);
			int32 Place = 0;
			for (FBCInteractOption& Option : Options)
			{
				const double Reach = bLooked ? FMath::Max(ReachAhead, Option.Range) : ReachAround;
				const bool bTalk = BCInteractorLocal::IsSmallTalk(Option);
				// A street full of people: only whom one looks at. Before the first job nobody but the one who has it asks for anything.
				const bool bNoTalk = bTalk && (bFrightens || Turned < (bFirstSteps ? 0.98 : 0.85));
				bSomebody |= bNoTalk && bLooked && !bFrightens && Service->CanReach(Target, Person, SearchRadius, 0.f);
				// A door is kicked in, and somebody robbed, only by whoever looks there. What lies behind one's back is never meant.
				const bool bRough = Option.Action == TEXT("force_door") || (Option.Action == TEXT("person") && Option.bCrime && Option.Hold <= 0.f);
				if (Distance > Reach || bNoTalk || (bRough && Turned < 0.85) || ((bRobs || bHunted) && BCInteractorLocal::IsAsideOfRobbery(Option)) || !Service->CanReach(Target, Person, static_cast<float>(Reach), 0.f))
				{
					continue;
				}
				FLine& Line = Lines.AddDefaulted_GetRef();
				Line.Thing = Thing;
				Line.Option = Option;
				// What one looks at, then what the job wants, then what is nearest. What cannot be done now comes last.
				Line.Score = (1.0 - Turned) * 6.0 + Distance / 1000.0 + 0.15 * Place++ - (Option.Order <= -10 ? 0.8 : 0.0) + (Option.Order >= 9 ? 0.5 : 0.0) + (Option.Refusal.IsEmpty() ? 0.0 : 5.0);
				for (int32 Old = 0; Old < View.Options.Num(); ++Old)
				{
					if (View.Things[Old].Target == Target && View.Options[Old].Action == Option.Action && View.Options[Old].Payload == Option.Payload)
					{
						Line.Score = bSteady && Option.Refusal.IsEmpty() ? Old - 1000.0 : Line.Score - (Old == 0 ? 0.15 : 0.0);
						break;
					}
				}
			}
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
		if (bSomebody)
		{
			// The press would be meant for them, and not for the locked door behind them.
			Lines.RemoveAll([](const FLine& Line) { return Line.Option.Action == TEXT("force_door"); });
		}
		Lines.StableSort([](const FLine& A, const FLine& B) { return A.Score < B.Score; });

		// Why something cannot be done is only worth a line when there is nothing else.
		const bool bAny = Lines.ContainsByPredicate([](const FLine& Line) { return Line.Option.Refusal.IsEmpty(); });
		for (int32 Index = Lines.Num() - 1; Index > 0; --Index)
		{
			// Of two things that nobody can tell apart in a list the nearer one is enough.
			const FLine& Line = Lines[Index];
			bool bSame = false;
			for (int32 Other = 0; Other < Index && !bSame; ++Other)
			{
				bSame = Lines[Other].Option.Label.EqualTo(Line.Option.Label) && Lines[Other].Thing.Name.EqualTo(Line.Thing.Name);
			}
			if (bSame || !Line.Option.Refusal.IsEmpty())
			{
				Lines.RemoveAt(Index);
			}
		}
		if (bAny && !Lines[0].Option.Refusal.IsEmpty())
		{
			Lines.RemoveAt(0);
		}
		if (Lines.Num() > 7)
		{
			Lines.SetNum(7);
		}
		TArray<AActor*> Carried;
		Service->GetCarried(Person, Carried);
		if (bAny && !Carried.IsEmpty() && !bRobs && !bHunted)
		{
			// Without anything else in reach the key does it by itself.
			FLine& Down = Lines.AddDefaulted_GetRef();
			Down.Option.Action = TEXT("put_down");
			Down.Option.Label = NSLOCTEXT("BCInteraction", "PutDown", "Put the sack down");
			Down.Thing.Target.Actor = Carried[0];
			Down.Thing.Location = Body;
		}
	}

	if (View.bListOpen)
	{
		if (Lines.IsEmpty())
		{
			SetListOpen(false);
		}
		else
		{
			// The lines must not move under the finger; the server checks the choice anyway.
			return;
		}
	}

	const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(this);
	const UBCUIServiceBase* UI = UBCUIServiceBase::Get(Controller);
	const bool bTwoKeys = Keys && Keys->GetKey(BCInput::EnterVehicle, UI && UI->IsOnGamepad()).IsValid();
	const int32 Car = Lines.IndexOfByPredicate([](const FLine& Line) { return Line.Option.Action == TEXT("enter_vehicle"); });
	if (Car > 1 && bTwoKeys)
	{
		const FLine Moved = Lines[Car];
		Lines.RemoveAt(Car);
		Lines.Insert(Moved, 1);
	}
	// That key gets into the car, whatever stands first. So beside a car that is the first it cannot do anything else.
	const bool bSecondKey = bTwoKeys && Lines.Num() > 1 && Car != 0 && Lines[1].Option.Action != TEXT("put_down");

	if (!Lines.IsEmpty() && !View.Options.IsEmpty() && Lines[0].Option.bCrime && !View.Options[0].bCrime && View.Options[0].Refusal.IsEmpty())
	{
		RiskyAt = FPlatformTime::Seconds();
		CalmThing = View.Things[0];
		CalmOption = View.Options[0];
	}
	View.Things.Reset();
	View.Options.Reset();
	for (const FLine& Line : Lines)
	{
		View.Things.Add(Line.Thing);
		View.Options.Add(Line.Option);
	}
	View.bSecondKey = bSecondKey;
	View.Target = Lines.IsEmpty() ? FBCInteractTarget() : Lines[0].Thing.Target;
	View.Location = Lines.IsEmpty() ? FVector::ZeroVector : Lines[0].Thing.Location;
	View.Name = Lines.IsEmpty() ? FText::GetEmpty() : Lines[0].Thing.Name;
	View.Holding = INDEX_NONE;
	View.Progress = 0.f;
	View.Selected = 0;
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
	if (!Found || !Service->CanReach(Target, Person, FMath::Max(Found->Range, ReachAhead), Slack))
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
		const IBCCombatantInterface* Fighter = IBCCombatantInterface::Get(Thing);
		const EBCCondition State = Fighter ? Fighter->GetCondition() : EBCCondition::Able;
		const ACharacter* Lying = State == EBCCondition::Dead || State == EBCCondition::KnockedOut || State == EBCCondition::Down ? Cast<ACharacter>(Thing) : nullptr;
		if (Lying && Lying->GetMesh() && Lying->GetMesh()->GetBoneIndex(TEXT("hips")) != INDEX_NONE)
		{
			// At the pockets, where the body really lies: low, so they get down on one knee for it.
			Out = Lying->GetMesh()->GetBoneLocation(TEXT("hips")) + Towards * 12.0 + FVector(0.0, 0.0, 6.0);
			return true;
		}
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
		if (Option.Hold > 0.f)
		{
			// To search somebody one goes up to them.
			Person->StepBefore(Target.Actor->GetActorLocation(), FVector::ZeroVector);
		}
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
		Option.Hold = 0.42f + static_cast<float>(FMath::Clamp(Far, 0.0, 200.0)) / 230.f;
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

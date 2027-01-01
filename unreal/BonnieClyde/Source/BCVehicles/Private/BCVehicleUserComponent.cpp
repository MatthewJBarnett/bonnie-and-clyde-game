#include "BCVehicleUserComponent.h"

#include "BCTestMap.h"
#include "BCInputSubsystem.h"
#include "BCTrain.h"
#include "BCVehicleSubsystem.h"
#include "Engine/World.h"
#include "EnhancedPlayerInput.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCMissionsInterface.h"

UBCVehicleUserComponent::UBCVehicleUserComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Before the vehicles, which use the input in the same frame.
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
	SetIsReplicatedByDefault(true);
}

UBCVehicleUserComponent* UBCVehicleUserComponent::GetLocal(const UWorld* World)
{
	const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	return Player && Player->IsLocalController() ? Player->FindComponentByClass<UBCVehicleUserComponent>() : nullptr;
}

APlayerController* UBCVehicleUserComponent::GetPlayer() const
{
	return Cast<APlayerController>(GetOwner());
}

APawn* UBCVehicleUserComponent::GetPerson() const
{
	const APlayerController* Player = GetPlayer();
	const IBCPlayerInterface* Interface = Cast<IBCPlayerInterface>(Player);
	APawn* Person = Interface ? Interface->GetPlayerCharacter() : nullptr;
	return Person ? Person : Player ? ToRawPtr(Player->GetPawn()) : nullptr;
}

ABCVehicle* UBCVehicleUserComponent::GetDriven() const
{
	const APawn* Person = GetPerson();
	ABCVehicle* Vehicle = UBCVehicleSubsystem::FindVehicleOf(Person);
	return Vehicle && Vehicle->GetOccupant(0) == Person && Vehicle->GetSeatPhase(0) == EBCSeatPhase::Seated ? Vehicle : nullptr;
}

void UBCVehicleUserComponent::Override(const FBCDriveInput& Input)
{
	Overridden = Input;
	OverrideFrame = GFrameCounter;
}

float UBCVehicleUserComponent::Read(FName Action) const
{
	const UBCInputSubsystem* Inputs = UBCInputSubsystem::Get(this);
	const UInputAction* Item = Inputs ? Inputs->GetAction(Action) : nullptr;
	const APlayerController* Player = GetPlayer();
	const UEnhancedPlayerInput* PlayerInput = Player ? Cast<UEnhancedPlayerInput>(Player->PlayerInput) : nullptr;
	if (!Item || !PlayerInput)
	{
		return 0.f;
	}
	const FInputActionValue Value = PlayerInput->GetActionValue(Item);
	return Value.GetValueType() == EInputActionValueType::Boolean ? (Value.Get<bool>() ? 1.f : 0.f) : static_cast<float>(Value.Get<FInputActionValue::Axis1D>());
}

bool UBCVehicleUserComponent::Pressed(FName Action)
{
	const bool bNow = Read(Action) > 0.5f;
	bool& bBefore = Held.FindOrAdd(Action);
	const bool bPressed = bNow && !bBefore;
	bBefore = bNow;
	return bPressed;
}

void UBCVehicleUserComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	APlayerController* Player = GetPlayer();
	if (Player && Player->HasAuthority() && !bToldCar)
	{
		TellCar();
	}
	if (!Player || !Player->IsLocalController())
	{
		return;
	}
	const APawn* Person = GetPerson();
	ABCVehicle* Vehicle = UBCVehicleSubsystem::FindVehicleOf(Person);
	if (Vehicle && !bWasInVehicle)
	{
		// The key that got us in may still be down.
		Held.Add(BCInput::ExitVehicle, true);
	}
	bWasInVehicle = Vehicle != nullptr;
	if (Vehicle)
	{
		LeftCar = Vehicle;
		LeftAt = Vehicle->GetActorLocation();
		bLeftCar = true;
	}
	else if (bLeftCar && Person)
	{
		if (const ABCVehicle* Car = LeftCar.Get())
		{
			LeftAt = Car->GetActorLocation();
			bLeftCar = !Car->IsWrecked();
		}
		else if (FVector::Dist2D(Person->GetActorLocation(), LeftAt) < 2500.0)
		{
			// They stand where it was. After loading it may be there without having been met yet; otherwise it is gone.
			const UBCVehicleServiceBase* Service = UBCVehicleServiceBase::Get(this);
			LeftCar = Cast<ABCVehicle>(Service ? Service->FindVehicle(LeftAt, 300.f) : nullptr);
			bLeftCar = LeftCar.IsValid();
		}
	}
	// With the gun up the same key may shoot: nobody bandages a friend and aims.
	const IBCCombatantInterface* Arms = IBCCombatantInterface::Get(Person);
	const bool bCare = Vehicle && !BCTestMap::IsLeftOut(GetWorld(), TEXT("car_care")) && Vehicle->FindSeatOf(Person) > 0 && Read(BCInput::Handbrake) > 0.5f && !(Arms && Arms->IsAimingWeapon());
	if (bCare != bCareHeld)
	{
		bCareHeld = bCare;
		ServerCare(bCare);
	}
	const IBCCharacterInterface* Walker = Cast<IBCCharacterInterface>(Person);
	const bool bComes = (Walker && Walker->GetCarAhead()) || (Vehicle && Vehicle->GetSeatPhase(Vehicle->FindSeatOf(Person)) == EBCSeatPhase::Entering);
	if (bComes && !bCame)
	{
		// The key that began it is still down.
		Held.Add(BCInput::EnterVehicle, true);
		Held.Add(BCInput::Interact, true);
	}
	bCame = bComes;
	if (bComes)
	{
		// Both are looked at, or the second would count as pressed later.
		const bool bKey = Pressed(BCInput::EnterVehicle);
		UBCVehicleServiceBase* Cars = Pressed(BCInput::Interact) || bKey ? UBCVehicleServiceBase::Get(this) : nullptr;
		if (Cars)
		{
			Cars->RequestBreakOff();
		}
		return;
	}
	if (!Vehicle)
	{
		bHornHeld = false;
		const IBCPlayerInterface* Hands = Cast<IBCPlayerInterface>(Player);
		UBCVehicleServiceBase* Service = Pressed(BCInput::EnterVehicle) && Person && !(Hands && Hands->IsInputBlocked()) ? UBCVehicleServiceBase::Get(this) : nullptr;
		const IBCPromptInterface* Prompt = Service ? BCInteract::Find<IBCPromptInterface>(Player) : nullptr;
		const FBCPromptView* Shown = Prompt ? &Prompt->GetPrompt() : nullptr;
		const int32 Line = Shown ? Shown->Options.IndexOfByPredicate([](const FBCInteractOption& Option) { return Option.Action == TEXT("enter_vehicle"); }) : INDEX_NONE;
		// The car that has the button, else the nearest. When the key stands beside something else, it is for that.
		const bool bElse = Shown && ((Shown->bSecondKey && Line == INDEX_NONE) || FPlatformTime::Seconds() - Shown->SecondAt < 0.3);
		APawn* Near = !Service || bElse ? nullptr : Line != INDEX_NONE ? Cast<APawn>(Shown->Things[Line].Target.Actor.Get()) : Service->FindVehicle(Person->GetActorLocation(), 600.f);
		const IBCVehicleInterface* Door = Cast<IBCVehicleInterface>(Near);
		if (const int32 Free = Door ? Door->FindSeatNear(Person->GetActorLocation(), true) : INDEX_NONE; Free != INDEX_NONE)
		{
			Service->RequestEnter(Near, Free);
		}
		return;
	}
	// The key that gets out may still be down on the street.
	Held.Add(BCInput::EnterVehicle, true);

	const IBCMissionsInterface* Story = IBCMissionsInterface::Get(this);
	FBCMissionView Watching;
	if (Story && Story->GetMissionView(Player->PlayerState, Watching) && Watching.bInCutscene)
	{
		// Whoever watches a scene neither gets out nor drives on blind. The weapon wheel and the pages do not stop a car.
		Held.Add(BCInput::ExitVehicle, true);
		if (bHornHeld)
		{
			bHornHeld = false;
			ServerHorn(false);
		}
		if (Vehicle->FindSeatOf(Person) == 0)
		{
			Vehicle->SetDriverInput(FBCDriveInput());
		}
		return;
	}
	const int32 Seat = Vehicle->FindSeatOf(Person);
	if (Pressed(BCInput::ExitVehicle))
	{
		ServerExit();
		return;
	}
	// Not for whoever steers: on foot the same key crouches, and a car that nobody drives any more is no answer to that.
	if (Pressed(BCInput::ChangeSeat) && Seat != 0)
	{
		ServerSeat(255);
	}
	if (Seat != 0)
	{
		return;
	}

	if (Pressed(BCInput::Headlights))
	{
		ServerLights(!Vehicle->GetCondition().Has(BCVehicleFlag::Lights));
	}
	if (Pressed(BCInput::Engine))
	{
		ServerEngine(!Vehicle->GetCondition().Has(BCVehicleFlag::Engine));
	}
	// A click of the mouse, while no gun is in the hand. On a gamepad the trigger is the gas, so there the horn has its own button.
	const UBCInputSubsystem* Inputs = UBCInputSubsystem::Get(this);
	const auto IsDown = [Player, Inputs](const TCHAR* Binding)
	{
		const FKey Key = Inputs ? Inputs->GetKey(Binding, false) : FKey();
		return Key.IsValid() && Player->IsInputKeyDown(Key);
	};
	const IBCPlayerInterface* Controls = Cast<IBCPlayerInterface>(Player);
	const bool bClick = (!Arms || Arms->IsHolstered()) && !(Controls && Controls->IsInputBlocked()) && !IsDown(TEXT("Aim")) && (IsDown(TEXT("Fire")) || IsDown(TEXT("Fire.Key")));
	const bool bHorn = bClick || Read(BCInput::Horn) > 0.5f;
	if (bHorn != bHornHeld)
	{
		bHornHeld = bHorn;
		ServerHorn(bHorn);
	}

	FBCDriveInput Input;
	if (GFrameCounter - OverrideFrame <= 1)
	{
		Input = Overridden;
	}
	else
	{
		Input.Throttle = FMath::Clamp(Read(BCInput::Throttle) - Read(BCInput::Brake), -1.f, 1.f);
		// Fine in the middle of the stick. A key is all or nothing and stays so.
		const float Steer = FMath::Clamp(Read(BCInput::Steer), -1.f, 1.f);
		Input.Steer = FMath::Sign(Steer) * FMath::Pow(FMath::Abs(Steer), 1.4f);
		Input.bHandbrake = Read(BCInput::Handbrake) > 0.5f;
	}
	Vehicle->SetDriverInput(Input);
	// Whoever steps on the pedal wants to drive. An engine that boiled, ran dry or was switched off would else be a dead car without a word.
	const bool bPedal = FMath::Abs(Input.Throttle) > 0.5f && Vehicle->GetSeatPhase(0) == EBCSeatPhase::Seated && !Vehicle->GetCondition().Has(BCVehicleFlag::Engine | BCVehicleFlag::Cranking);
	const bool bTurned = FMath::Abs(Input.Throttle) > 0.5f && Vehicle->GetActorUpVector().Z < 0.5 && Vehicle->GetVelocity().SizeSquared() < FMath::Square(150.0);
	WantsEngine = bPedal || bTurned ? WantsEngine + DeltaTime : 0.f;
	// A car on its side stands up by itself after a second (RightItself). Only if it does not, there is something to read.
	if (WantsEngine > (bTurned ? 2.5f : 0.4f))
	{
		WantsEngine = -4.f;
		if (bTurned)
		{
			ClientRefused_Implementation(TEXT("Get out, and get in again to turn the car over."));
			return;
		}
		ServerEngine(true);
	}
}

// ---------------------------------------------------------------------------------------------------------------- server

bool UBCVehicleUserComponent::Allow()
{
	const double Now = GetWorld()->GetTimeSeconds();
	RequestTokens = FMath::Min(12.f, RequestTokens + static_cast<float>(Now - RequestTime) * 8.f);
	RequestTime = Now;
	if (RequestTokens < 1.f)
	{
		return false;
	}
	RequestTokens -= 1.f;
	return true;
}

void UBCVehicleUserComponent::ServerMove_Implementation(ABCVehicle* Vehicle, const FBCVehicleMove& Move)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now - MoveSecond > 1.0)
	{
		MoveSecond = Now;
		MovesThisSecond = 0;
	}
	if (++MovesThisSecond > 75 || !IsValid(Vehicle))
	{
		return;
	}
	Vehicle->ReceiveMove(GetPerson(), Move);
}

void UBCVehicleUserComponent::ServerEnter_Implementation(ABCVehicle* Vehicle, uint8 Seat)
{
	APawn* Person = GetPerson();
	if (!Allow() || !IsValid(Vehicle) || !Person)
	{
		return;
	}
	const int32 Chosen = Seat == 255 ? Vehicle->FindSeatNear(Person->GetActorLocation(), true) : Seat;
	// Two friends reached for the same door: the second one gets the next seat.
	if (!Vehicle->TryEnter(Person, Chosen) && (Seat == 255 || !Vehicle->TryEnter(Person, Vehicle->FindSeatNear(Person->GetActorLocation(), false))))
	{
		const FString Why = Vehicle->WhyShut(Person);
		if (!Why.IsEmpty())
		{
			ClientRefused(Why);
		}
	}
}

void UBCVehicleUserComponent::ClientNoKey_Implementation(float Seconds, bool bStolen)
{
	// It starts by itself in less than a second: nothing to read about that.
	UBCUIServiceBase* Screen = bStolen ? UBCUIServiceBase::Get(GetPlayer()) : nullptr;
	if (Screen)
	{
		Screen->ShowToast(TEXT("Stolen car"), EBCUITone::Plain, NAME_None, TEXT("interaction"));
	}
}

void UBCVehicleUserComponent::ClientRefused_Implementation(const FString& Why)
{
	if (UBCUIServiceBase* Screen = UBCUIServiceBase::Get(GetPlayer()))
	{
		Screen->ShowToast(Why, EBCUITone::Bad, NAME_None, TEXT("interaction"));
	}
}

void UBCVehicleUserComponent::ServerExit_Implementation()
{
	APawn* Person = GetPerson();
	ABCVehicle* Vehicle = Allow() ? UBCVehicleSubsystem::FindVehicleOf(Person) : nullptr;
	if (Vehicle && Vehicle->GetSeatPhase(Vehicle->FindSeatOf(Person)) == EBCSeatPhase::Entering)
	{
		Vehicle->BreakOff(Person);
	}
	else if (Vehicle)
	{
		Vehicle->TryExit(Person, false);
	}
}

void UBCVehicleUserComponent::ServerBreakOff_Implementation()
{
	APawn* Person = GetPerson();
	const IBCCharacterInterface* Walker = Cast<IBCCharacterInterface>(Person);
	if (!Walker || !Allow())
	{
		return;
	}
	ABCVehicle* Vehicle = UBCVehicleSubsystem::FindVehicleOf(Person);
	if (!Vehicle)
	{
		Vehicle = const_cast<ABCVehicle*>(Cast<ABCVehicle>(Walker->GetCarAhead()));
	}
	if (Vehicle)
	{
		Vehicle->BreakOff(Person);
	}
}

void UBCVehicleUserComponent::ServerSeat_Implementation(uint8 Seat)
{
	APawn* Person = GetPerson();
	ABCVehicle* Vehicle = Allow() ? UBCVehicleSubsystem::FindVehicleOf(Person) : nullptr;
	if (!Vehicle)
	{
		return;
	}
	if (Seat != 255)
	{
		Vehicle->TrySwitchSeat(Person, Seat);
		return;
	}
	const int32 From = Vehicle->FindSeatOf(Person);
	const IBCCombatantInterface* Driver = From > 0 ? IBCCombatantInterface::Get(Vehicle->GetOccupant(0)) : nullptr;
	if (Driver && Driver->GetCondition() != EBCCondition::Able && Vehicle->TrySwitchSeat(Person, 0))
	{
		// The wheel first: nobody else is going to steer.
		return;
	}
	// From outside: in, wherever there is room.
	for (int32 i = 0; From > 0 && Vehicle->GetSeatRole(From) == EBCSeatRole::RunningBoard && i < Vehicle->GetNumSeats(); ++i)
	{
		if (Vehicle->GetSeatRole(i) != EBCSeatRole::RunningBoard && Vehicle->TrySwitchSeat(Person, i))
		{
			return;
		}
	}
	for (int32 i = 1; i < Vehicle->GetNumSeats(); ++i)
	{
		if (Vehicle->TrySwitchSeat(Person, (From + i) % Vehicle->GetNumSeats()))
		{
			return;
		}
	}
}

APawn* UBCVehicleUserComponent::FindPatient(const ABCVehicle& Vehicle, const APawn* Person, bool& bOutDown) const
{
	bOutDown = false;
	APawn* Worst = nullptr;
	float Least = 0.7f;
	for (int32 Seat = 0; Seat < Vehicle.GetNumSeats(); ++Seat)
	{
		APawn* Mate = Vehicle.GetOccupant(Seat);
		const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Mate);
		const IBCCombatantInterface* Fighter = IBCCombatantInterface::Get(Mate);
		if (!Body || !Fighter || !Body->IsPlayerSide() || Vehicle.GetSeatPhase(Seat) != EBCSeatPhase::Seated)
		{
			continue;
		}
		if (Fighter->GetCondition() == EBCCondition::Down && Mate != Person && FVector::DistSquared(Mate->GetActorLocation(), Person->GetActorLocation()) < FMath::Square(200.0))
		{
			bOutDown = true;
			return Mate;
		}
		const float Share = Fighter->GetHealth() / FMath::Max(1.f, Fighter->GetMaxHealth());
		if (Fighter->GetCondition() == EBCCondition::Able && Share < Least)
		{
			Least = Share;
			Worst = Mate;
		}
	}
	return Worst;
}

FName UBCVehicleUserComponent::FindBandage() const
{
	const APlayerController* Player = GetPlayer();
	const IBCWalletInterface* Wallet = Player ? IBCWalletInterface::Get(Player->PlayerState) : nullptr;
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this);
	if (Wallet && Economy)
	{
		for (const FBCItemStack& Stack : Wallet->GetItems())
		{
			FBCItemInfo Info;
			if (Stack.Count > 0 && Economy->GetItemInfo(Stack.Item, Info) && Info.Kind == EBCItemKind::Medical)
			{
				return Stack.Item;
			}
		}
	}
	return NAME_None;
}

void UBCVehicleUserComponent::TellCar()
{
	const double Now = GetWorld()->GetTimeSeconds();
	const APawn* Person = GetPerson();
	if (Now < NextCarLook || !Person)
	{
		return;
	}
	NextCarLook = Now + 2.0;
	if (UBCVehicleSubsystem::FindVehicleOf(Person))
	{
		bToldCar = true;
		return;
	}
	const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person);
	const FName Me = Body ? Body->GetCastId() : FName();
	const UBCVehicleServiceBase* Service = Me.IsNone() ? nullptr : UBCVehicleServiceBase::Get(this);
	if (!Service)
	{
		return;
	}
	TArray<APawn*> Cars;
	Service->GetVehicles(Cars);
	const APawn* Best = nullptr;
	for (const APawn* Car : Cars)
	{
		const IBCVehicleInterface* Seats = Cast<IBCVehicleInterface>(Car);
		// Which of two was the last one is not written down: the nearer one is the better guess.
		if (Seats && Seats->GetLastDriver() == Me && (!Best || FVector::DistSquared(Car->GetActorLocation(), Person->GetActorLocation()) < FVector::DistSquared(Best->GetActorLocation(), Person->GetActorLocation())))
		{
			Best = Car;
		}
	}
	if (Best)
	{
		bToldCar = true;
		ClientLeftCar(Best->GetActorLocation());
	}
}

void UBCVehicleUserComponent::ClientLeftCar_Implementation(FVector_NetQuantize Where)
{
	if (!bLeftCar && !bWasInVehicle)
	{
		LeftAt = Where;
		bLeftCar = true;
	}
}

void UBCVehicleUserComponent::GetUIMarkers(const APlayerController* Player, TArray<FBCUIMarker>& Out) const
{
	const APawn* Person = GetPerson();
	if (!Player || Player != GetPlayer() || !Person || !bLeftCar || bWasInVehicle || FVector::Dist2D(Person->GetActorLocation(), LeftAt) < 1500.0)
	{
		return;
	}
	FBCUIMarker& Marker = Out.AddDefaulted_GetRef();
	Marker.Id = TEXT("left_car");
	Marker.Kind = TEXT("car");
	Marker.Position = LeftAt;
	Marker.Label = TEXT("The car you used last");
	Marker.bEdge = true;
}

void UBCVehicleUserComponent::GetUIPrompts(const APlayerController* Player, TArray<FBCUIPrompt>& Out) const
{
	const APawn* Person = GetPerson();
	const ABCVehicle* Vehicle = Player && Player == GetPlayer() ? UBCVehicleSubsystem::FindVehicleOf(Person) : nullptr;
	if (!Vehicle || Vehicle->FindSeatOf(Person) <= 0)
	{
		return;
	}
	const IBCCombatantInterface* Driver = IBCCombatantInterface::Get(Vehicle->GetOccupant(0));
	if (Driver && Driver->GetCondition() != EBCCondition::Able)
	{
		FBCUIPrompt& Wheel = Out.AddDefaulted_GetRef();
		Wheel.InputAction = BCInput::ChangeSeat;
		Wheel.Text = TEXT("Take the wheel");
		Wheel.Priority = 5;
	}
	else if (Vehicle->GetSeatRole(Vehicle->FindSeatOf(Person)) == EBCSeatRole::RunningBoard && Vehicle->GetVelocity().SizeSquared() < FMath::Square(1800.0))
	{
		for (int32 Seat = 0; Seat < Vehicle->GetNumSeats(); ++Seat)
		{
			if (Vehicle->GetSeatRole(Seat) != EBCSeatRole::RunningBoard && Vehicle->GetSeatPhase(Seat) == EBCSeatPhase::Free)
			{
				FBCUIPrompt& Inside = Out.AddDefaulted_GetRef();
				Inside.InputAction = BCInput::ChangeSeat;
				Inside.Text = Seat == 0 ? TEXT("Climb in and take the wheel") : TEXT("Climb into the car");
				Inside.Priority = 3;
				break;
			}
		}
	}
	bool bDown = false;
	const APawn* Patient = FindPatient(*Vehicle, Person, bDown);
	if (!Patient || (!bDown && FindBandage().IsNone()) || BCTestMap::IsLeftOut(GetWorld(), TEXT("car_care")))
	{
		return;
	}
	const APlayerState* Friend = Patient->GetPlayerState();
	const FString Name = Patient == Person ? FString(TEXT("yourself")) : Friend ? Friend->GetPlayerName() : FString(TEXT("your friend"));
	FBCUIPrompt& Care = Out.AddDefaulted_GetRef();
	Care.InputAction = BCInput::Handbrake;
	Care.Text = (bDown ? TEXT("Help ") : TEXT("Put a bandage on ")) + Name;
	Care.bHold = bDown;
	Care.Priority = 4;
	const IBCCharacterInterface* Body = bDown ? Cast<IBCCharacterInterface>(Patient) : nullptr;
	const float Done = Body ? Body->GetReviveFraction() : 0.f;
	Care.Progress = Done > 0.f ? Done : -1.f;
}

void UBCVehicleUserComponent::ServerCare_Implementation(bool bOn)
{
	APawn* Person = GetPerson();
	if (!bOn)
	{
		if (IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Caring.Get()))
		{
			Body->SetRevivedBy(Person, false);
		}
		Caring.Reset();
		return;
	}
	const ABCVehicle* Vehicle = Allow() ? UBCVehicleSubsystem::FindVehicleOf(Person) : nullptr;
	const IBCCombatantInterface* Mine = IBCCombatantInterface::Get(Person);
	if (!Vehicle || Vehicle->FindSeatOf(Person) <= 0 || !Mine || Mine->GetCondition() != EBCCondition::Able)
	{
		return;
	}
	bool bDown = false;
	APawn* Patient = FindPatient(*Vehicle, Person, bDown);
	IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Patient);
	if (!Body)
	{
		return;
	}
	if (bDown)
	{
		Caring = Patient;
		Body->SetRevivedBy(Person, true);
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const FName Bandage = Now >= NextBandage ? FindBandage() : FName();
	IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this);
	IBCCombatantInterface* Hurt = IBCCombatantInterface::Get(Patient);
	if (!Bandage.IsNone() && Economy && Hurt && Economy->TakeItem(GetPlayer()->PlayerState, Bandage, 1))
	{
		NextBandage = Now + 2.5;
		Hurt->Heal(45.f);
		if (IBCCharacterInterface* Hands = Cast<IBCCharacterInterface>(Person))
		{
			Hands->PlayClip(TEXT("bandage"), true, false, 1.f);
		}
	}
}

void UBCVehicleUserComponent::ServerHorn_Implementation(bool bOn)
{
	ABCVehicle* Vehicle = Allow() || !bOn ? GetDriven() : nullptr;
	if (Vehicle)
	{
		Vehicle->SetHorn(bOn);
	}
}

void UBCVehicleUserComponent::ServerLights_Implementation(bool bOn)
{
	ABCVehicle* Vehicle = Allow() ? GetDriven() : nullptr;
	if (Vehicle)
	{
		Vehicle->ChooseLights(bOn);
	}
}

void UBCVehicleUserComponent::ServerEngine_Implementation(bool bOn)
{
	ABCVehicle* Vehicle = Allow() ? GetDriven() : nullptr;
	const bool bMayStart = Vehicle && (Vehicle->GetCondition().Has(BCVehicleFlag::Keys) || Vehicle->GetCondition().Has(BCVehicleFlag::HotWired) || Vehicle->GetSpec().bHandCrank);
	if (Vehicle && (!bOn || bMayStart))
	{
		Vehicle->SetEngineOn(bOn);
		const FBCVehicleCondition& State = Vehicle->GetCondition();
		if (bOn && !State.Has(BCVehicleFlag::Engine | BCVehicleFlag::Cranking))
		{
			ClientRefused(Vehicle->IsWrecked() ? TEXT("This car is wrecked. Get out and take another one.") : State.Fuel == 0 ? TEXT("The tank is empty. Get out and take another car.") : TEXT("The engine is dead. Get out and take another car."));
		}
	}
}

void UBCVehicleUserComponent::ServerTrain_Implementation(ABCTrain* Train, int8 Regulator, bool bWhistle)
{
	APawn* Person = GetPerson();
	if (!Allow() || !IsValid(Train) || !Person || Train->FindCarOf(Person) != 0)
	{
		return;
	}
	Train->SetRegulator(Person, FMath::Clamp(Regulator / 100.f, -1.f, 1.f));
	Train->SetWhistle(bWhistle);
}

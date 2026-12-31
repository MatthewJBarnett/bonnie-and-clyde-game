#include "BCVehicleUserComponent.h"

#include "BCInputSubsystem.h"
#include "BCTrain.h"
#include "BCVehicleSubsystem.h"
#include "Engine/World.h"
#include "EnhancedPlayerInput.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "Interfaces/BCCharacterInterface.h"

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
	if (!Vehicle)
	{
		bHornHeld = false;
		return;
	}

	const int32 Seat = Vehicle->FindSeatOf(Person);
	if (Pressed(BCInput::ExitVehicle))
	{
		ServerExit();
		return;
	}
	if (Pressed(BCInput::ChangeSeat))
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
	const bool bHorn = Read(BCInput::Horn) > 0.5f;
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
	if (!Vehicle->TryEnter(Person, Chosen) && Seat != 255)
	{
		// Two friends reached for the same door: the second one gets the next seat.
		Vehicle->TryEnter(Person, Vehicle->FindSeatNear(Person->GetActorLocation(), false));
	}
}

void UBCVehicleUserComponent::ServerExit_Implementation()
{
	APawn* Person = GetPerson();
	ABCVehicle* Vehicle = Allow() ? UBCVehicleSubsystem::FindVehicleOf(Person) : nullptr;
	if (Vehicle)
	{
		Vehicle->TryExit(Person, false);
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
	for (int32 i = 1; i < Vehicle->GetNumSeats(); ++i)
	{
		if (Vehicle->TrySwitchSeat(Person, (From + i) % Vehicle->GetNumSeats()))
		{
			return;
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
		Vehicle->SetLights(bOn);
	}
}

void UBCVehicleUserComponent::ServerEngine_Implementation(bool bOn)
{
	ABCVehicle* Vehicle = Allow() ? GetDriven() : nullptr;
	const bool bMayStart = Vehicle && (Vehicle->GetCondition().Has(BCVehicleFlag::Keys) || Vehicle->GetCondition().Has(BCVehicleFlag::HotWired) || Vehicle->GetSpec().bHandCrank);
	if (Vehicle && (!bOn || bMayStart))
	{
		Vehicle->SetEngineOn(bOn);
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

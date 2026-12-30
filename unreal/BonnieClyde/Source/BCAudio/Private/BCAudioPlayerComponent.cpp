#include "BCAudioPlayerComponent.h"

#include "BCAudioSettings.h"
#include "BCInputSubsystem.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "Interfaces/BCAudioInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCOnlineInterface.h"
#include "Interfaces/BCVehiclesInterface.h"

UBCAudioPlayerComponent::UBCAudioPlayerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.5f;
	SetIsReplicatedByDefault(true);
}

APawn* UBCAudioPlayerComponent::GetPerson(const APlayerController* Player)
{
	if (const IBCPlayerInterface* Interface = Cast<IBCPlayerInterface>(Player))
	{
		if (APawn* Person = Interface->GetPlayerCharacter())
		{
			return Person;
		}
	}
	return Player ? Player->GetPawn() : nullptr;
}

AActor* UBCAudioPlayerComponent::GetVehicle(const APlayerController* Player)
{
	APawn* Person = GetPerson(Player);
	if (const IBCCharacterInterface* Interface = Cast<IBCCharacterInterface>(Person))
	{
		return Interface->GetSeat().Vehicle;
	}
	return Cast<IBCVehicleInterface>(Person) ? Person : nullptr;
}

void UBCAudioPlayerComponent::ServerNextStation_Implementation()
{
	const double Now = GetWorld()->GetTimeSeconds();
	const APlayerController* Player = Cast<APlayerController>(GetOwner());
	AActor* Vehicle = GetVehicle(Player);
	const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Vehicle);
	IBCAudioWorldInterface* World = IBCAudioWorldInterface::Get(this);
	if (Now - LastTurn < 0.25 || !Car || !World)
	{
		return;
	}
	LastTurn = Now;
	// The dial is on the dashboard: the front seats reach it
	const int32 Seat = Car->FindSeatOf(GetPerson(Player));
	if (Seat < 0 || Seat > 1 || Car->GetSeatPhase(Seat) != EBCSeatPhase::Seated)
	{
		return;
	}
	FBCVehicleReadout Readout;
	Car->GetReadout(Readout);
	if (Readout.bWrecked || Readout.Engine == TEXT("twin") || Readout.Engine == TEXT("tractor") || Readout.Engine == TEXT("tee"))
	{
		return;
	}
	const TArray<FName>& Dial = UBCAudioSettings::Get().Dial;
	const int32 At = Dial.IndexOfByKey(World->GetVehicleStation(Vehicle));
	World->SetVehicleStation(Vehicle, Dial.IsValidIndex(At + 1) ? Dial[At + 1] : NAME_None);
}

void UBCAudioPlayerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	BindKeys();
}

void UBCAudioPlayerComponent::BindKeys()
{
	const APlayerController* Player = Cast<APlayerController>(GetOwner());
	if (!Player || !Player->IsLocalController() || !Player->InputComponent || BoundTo.Get() == Player->InputComponent.Get())
	{
		return;
	}
	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(Player->InputComponent);
	const UBCInputSubsystem* Shared = UBCInputSubsystem::Get(this);
	if (!Input || !Shared)
	{
		return;
	}
	BoundTo = Player->InputComponent.Get();
	if (const UInputAction* Next = Shared->GetAction(BCInput::RadioNext))
	{
		Input->BindAction(Next, ETriggerEvent::Started, this, &UBCAudioPlayerComponent::OnRadioNext);
	}
	if (const UInputAction* PushToTalk = Shared->GetAction(BCInput::PushToTalk))
	{
		Input->BindAction(PushToTalk, ETriggerEvent::Started, this, &UBCAudioPlayerComponent::OnTalkStart);
		Input->BindAction(PushToTalk, ETriggerEvent::Completed, this, &UBCAudioPlayerComponent::OnTalkEnd);
		Input->BindAction(PushToTalk, ETriggerEvent::Canceled, this, &UBCAudioPlayerComponent::OnTalkEnd);
	}
}

void UBCAudioPlayerComponent::OnRadioNext()
{
	if (GetVehicle(Cast<APlayerController>(GetOwner())))
	{
		if (UBCAudioServiceBase* Audio = UBCAudioServiceBase::Get(this))
		{
			Audio->PlayFlat(TEXT("radio_tune"));
		}
		ServerNextStation();
	}
}

void UBCAudioPlayerComponent::OnTalkStart()
{
	Talk(true);
}

void UBCAudioPlayerComponent::OnTalkEnd()
{
	Talk(false);
}

void UBCAudioPlayerComponent::Talk(bool bOn)
{
	UBCOnlineServiceBase* Online = UBCOnlineServiceBase::Get(this);
	if (Online && bTalking != bOn)
	{
		bTalking = bOn;
		Online->SetTalking(bOn);
	}
}

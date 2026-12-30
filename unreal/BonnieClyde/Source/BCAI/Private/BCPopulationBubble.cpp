#include "BCPopulationBubble.h"

#include "BCGangSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"

ABCPopulationBubble::ABCPopulationBubble()
{
	bReplicates = true;
	bOnlyRelevantToOwner = true;
	bAlwaysRelevant = false;
	SetReplicatingMovement(false);
	SetNetUpdateFrequency(12.f);
	NetPriority = 2.f;
}

ABCPopulationBubble* ABCPopulationBubble::GetLocal(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (World)
	{
		for (TActorIterator<ABCPopulationBubble> It(World); It; ++It)
		{
			const APlayerController* Player = Cast<APlayerController>(It->GetOwner());
			if (Player && Player->IsLocalController())
			{
				return *It;
			}
		}
	}
	return nullptr;
}

void ABCPopulationBubble::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCPopulationBubble, Cars, Params);
}

void ABCPopulationBubble::CarsChanged()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCPopulationBubble, Cars, this);
}

void ABCPopulationBubble::OrderGang(EBCAIOrder Order, AActor* Target, FVector Position)
{
	ServerOrderGang(Order, Target, Position);
}

void ABCPopulationBubble::ActOnPerson(AActor* Person, FName Action)
{
	ServerActOnPerson(Person, Action);
}

APawn* ABCPopulationBubble::GetPlayerCharacter() const
{
	const IBCPlayerInterface* Player = Cast<IBCPlayerInterface>(GetOwner());
	const AController* Controller = Cast<AController>(GetOwner());
	return Player ? Player->GetPlayerCharacter() : Controller ? ToRawPtr(Controller->GetPawn()) : nullptr;
}

bool ABCPopulationBubble::TakeTurn()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now > NextTurn)
	{
		NextTurn = Now + 1.0;
		Burst = 0;
	}
	return ++Burst <= 6;
}

void ABCPopulationBubble::ServerOrderGang_Implementation(EBCAIOrder Order, AActor* Target, FVector_NetQuantize Position)
{
	APawn* Character = GetPlayerCharacter();
	UBCGangSubsystem* Gang = GetWorld()->GetSubsystem<UBCGangSubsystem>();
	if (!Character || !Gang || !TakeTurn() || Position.ContainsNaN())
	{
		return;
	}
	// Orders reach as far as a shout and a pointing finger.
	const FVector From = Character->GetActorLocation();
	const bool bFar = (!Position.IsNearlyZero() && FVector::Dist(From, Position) > 12000.0) || (Target && FVector::Dist(From, Target->GetActorLocation()) > 15000.0);
	if (!bFar)
	{
		Gang->GiveOrder(Character, Order, Target, Position);
	}
}

void ABCPopulationBubble::ServerActOnPerson_Implementation(AActor* Person, FName Action)
{
	APawn* Character = GetPlayerCharacter();
	IBCAIPerson* Someone = Cast<IBCAIPerson>(Person);
	if (Character && Someone && TakeTurn())
	{
		// The person checks distance and state.
		Someone->DoAction(Action, Character);
	}
}

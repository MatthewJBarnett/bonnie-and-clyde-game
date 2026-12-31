#include "BCCrewComponent.h"

#include "BCGameFramework.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"

UBCCrewComponent::UBCCrewComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

UBCCrewComponent* UBCCrewComponent::Get(const APlayerState* Player)
{
	return Player ? Player->FindComponentByClass<UBCCrewComponent>() : nullptr;
}

const TArray<FString>& UBCCrewComponent::Lines()
{
	// The order is part of the network protocol: add new ones at the end.
	static const TArray<FString> Table = {
		TEXT("Come to me."), TEXT("Wait here."), TEXT("Bring the car here."), TEXT("Get in."), TEXT("The police are coming!"),
		TEXT("Cover me."), TEXT("I need help."), TEXT("Take the money."), TEXT("Let's go."), TEXT("Thank you."),
		// From 10 on: what somebody beside the driver says.
		TEXT("Drive straight on."), TEXT("Turn right."), TEXT("Turn left."), TEXT("Stop the car."), TEXT("The police are behind us."), TEXT("Drive faster!"), TEXT("We need a different car."),
		TEXT("Yes."), TEXT("No."),
		// From 19 on: from one car to the other.
		TEXT("Follow me."), TEXT("Let's split up."), TEXT("I'll draw the police away."), TEXT("Meet me at my flag.") };
	return Table;
}

void UBCCrewComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCrewComponent, Slot, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCrewComponent, PlaceYaw, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCrewComponent, bPlaced, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCrewComponent, bWaypoint, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCrewComponent, Place, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCrewComponent, Waypoint, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCrewComponent, Person, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCrewComponent, Ping, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCrewComponent, Shout, Params);
}

float UBCCrewComponent::GetServerTime() const
{
	const AGameStateBase* State = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	return State ? static_cast<float>(State->GetServerWorldTimeSeconds()) : 0.f;
}

bool UBCCrewComponent::GetWaypoint(FVector& Out) const
{
	Out = Waypoint;
	return bWaypoint;
}

bool UBCCrewComponent::IsInWorld(const FVector& Position)
{
	return !Position.ContainsNaN() && FMath::Abs(Position.X) < 260000.0 && FMath::Abs(Position.Y) < 260000.0 && FMath::Abs(Position.Z) < 100000.0;
}

bool UBCCrewComponent::Allow()
{
	const float Now = GetServerTime();
	Tokens = FMath::Min(4.f, Tokens + (Now - TokenTime) * 1.33f);
	TokenTime = Now;
	if (Tokens < 1.f)
	{
		return false;
	}
	Tokens -= 1.f;
	return true;
}

void UBCCrewComponent::RequestWaypoint(bool bSet, const FVector& Position)
{
	if (!bSet && !bWaypoint)
	{
		return;
	}
	if (!GetOwner()->HasAuthority())
	{
		// Shown at once; the server's own replaces it.
		bWaypoint = bSet;
		Waypoint = Position;
	}
	ServerWaypoint(bSet, Position);
}

void UBCCrewComponent::RequestPing(EBCPing Kind, const FVector& Position)
{
	if (!GetOwner()->HasAuthority() && Kind <= EBCPing::Car)
	{
		Ping.Position = Position;
		Ping.Kind = Kind;
		Ping.Time = FMath::Max(0.01f, GetServerTime());
	}
	ServerPing(Kind, Position);
}

void UBCCrewComponent::RequestShout(uint8 Line)
{
	ServerShout(Line);
}

void UBCCrewComponent::ServerWaypoint_Implementation(bool bSet, FVector_NetQuantize Position)
{
	// Taking a waypoint away is never refused: it would stay on everybody's map.
	if ((!bSet || Allow()) && IsInWorld(Position))
	{
		bWaypoint = bSet;
		Waypoint = Position;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCCrewComponent, bWaypoint, this);
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCCrewComponent, Waypoint, this);
		GetOwner()->ForceNetUpdate();
	}
}

void UBCCrewComponent::ServerPing_Implementation(EBCPing Kind, FVector_NetQuantize Position)
{
	if (Allow() && IsInWorld(Position) && Kind <= EBCPing::Car)
	{
		Ping.Position = Position;
		Ping.Kind = Kind;
		Ping.Time = FMath::Max(0.01f, GetServerTime());
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCCrewComponent, Ping, this);
		GetOwner()->ForceNetUpdate();
	}
}

void UBCCrewComponent::ServerShout_Implementation(uint8 Line)
{
	if (Allow() && Lines().IsValidIndex(Line))
	{
		Shout.Line = Line;
		Shout.Time = FMath::Max(0.01f, GetServerTime());
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCCrewComponent, Shout, this);
		GetOwner()->ForceNetUpdate();
		// Companions hear it as well. The numbers are those of Lines().
		IBCAIService* People = IBCAIService::Get(this);
		if (People && Person)
		{
			switch (Line)
			{
			case 0:
			case 8: People->OrderGang(Person, EBCAIOrder::Follow, nullptr, FVector::ZeroVector); break;
			case 1: People->OrderGang(Person, EBCAIOrder::Hold, nullptr, FVector::ZeroVector); break;
			case 3: People->OrderGang(Person, EBCAIOrder::GetIn, nullptr, FVector::ZeroVector); break;
			case 5: People->OrderGang(Person, EBCAIOrder::CoverMe, nullptr, FVector::ZeroVector); break;
			default: break;
			}
		}
	}
}

void UBCCrewComponent::ServerSetSlot(uint8 NewSlot)
{
	Slot = NewSlot;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCCrewComponent, Slot, this);
}

void UBCCrewComponent::ServerRestoreWaypoint(const FVector& Position)
{
	bWaypoint = true;
	Waypoint = Position;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCCrewComponent, bWaypoint, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCCrewComponent, Waypoint, this);
}

void UBCCrewComponent::ServerRefresh()
{
	const APlayerState* Player = Cast<APlayerState>(GetOwner());
	const APlayerController* Controller = Player ? Cast<APlayerController>(Player->GetOwner()) : nullptr;
	APawn* Now = nullptr;
	if (const IBCPlayerInterface* Interface = Cast<IBCPlayerInterface>(Controller))
	{
		Now = Interface->GetPlayerCharacter();
	}
	if (!Now && Player)
	{
		Now = Player->GetPawn();
	}
	if (Now != Person)
	{
		Person = Now;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCCrewComponent, Person, this);
	}
	if (bPlaced != (Now != nullptr))
	{
		bPlaced = Now != nullptr;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCCrewComponent, bPlaced, this);
	}
	if (Now)
	{
		const FVector Location = Now->GetActorLocation();
		if (FVector::DistSquared(Location, Place) > FMath::Square(50.0))
		{
			Place = Location;
			MARK_PROPERTY_DIRTY_FROM_NAME(UBCCrewComponent, Place, this);
		}
		const uint8 Yaw = static_cast<uint8>(FMath::RoundToInt32(FRotator::ClampAxis(Now->GetActorRotation().Yaw) * (256.0 / 360.0)) & 255);
		if (FMath::Abs(static_cast<int32>(Yaw) - static_cast<int32>(PlaceYaw)) > 5)
		{
			PlaceYaw = Yaw;
			MARK_PROPERTY_DIRTY_FROM_NAME(UBCCrewComponent, PlaceYaw, this);
		}
	}
}

bool UBCCrewSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBCCrewSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCCrewSubsystem, STATGROUP_Tickables);
}

void UBCCrewSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Wait -= DeltaTime;
	const UWorld* World = GetWorld();
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	if (Wait > 0.f || !State || World->GetNetMode() == NM_Client)
	{
		return;
	}
	Wait = 0.5f;

	TArray<UBCCrewComponent*> New;
	uint32 Taken = 0;
	for (APlayerState* Player : State->PlayerArray)
	{
		if (!Player)
		{
			continue;
		}
		if (UBCCrewComponent* Crew = UBCCrewComponent::Get(Player))
		{
			Taken |= 1u << Crew->GetSlot();
			Crew->ServerRefresh();
			const ABCPlayerState* Member = Cast<ABCPlayerState>(Player);
			if (Member && !Member->CastId.IsNone())
			{
				FMemory& Mine = Memory.FindOrAdd(Member->CastId);
				Mine.Slot = Crew->GetSlot();
				Mine.bWaypoint = Crew->GetWaypoint(Mine.Waypoint);
			}
		}
		else
		{
			Crew = NewObject<UBCCrewComponent>(Player, TEXT("Crew"));
			Crew->RegisterComponent();
			New.Add(Crew);
		}
	}
	for (UBCCrewComponent* Crew : New)
	{
		// Somebody who comes back after a lost line has a new player state, but keeps colour and waypoint.
		const ABCPlayerState* Member = Cast<ABCPlayerState>(Crew->GetOwner());
		const FMemory* Before = Member ? Memory.Find(Member->CastId) : nullptr;
		if (Before && Before->bWaypoint)
		{
			Crew->ServerRestoreWaypoint(Before->Waypoint);
		}
		uint8 Slot = Before && !(Taken & (1u << Before->Slot)) ? Before->Slot : 0;
		while (Slot < 5 && (Taken & (1u << Slot)))
		{
			++Slot;
		}
		Taken |= 1u << Slot;
		Crew->ServerSetSlot(Slot);
		Crew->ServerRefresh();
	}
}

#include "BCLawPlayerComponent.h"

#include "BCLawCustody.h"
#include "BCLawDirector.h"
#include "BCLawOfficer.h"
#include "BCLawProps.h"
#include "BCLawSubsystem.h"
#include "BCLawWitnesses.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "WorldPartition/WorldPartitionSubsystem.h"

UBCLawPlayerComponent::UBCLawPlayerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.1f;
	SetIsReplicatedByDefault(true);
}

void UBCLawPlayerComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Everyone;
	Everyone.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, Heat10, Everyone);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, CrewHeat10, Everyone);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, CrewId, Everyone);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, bSeen, Everyone);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, bShootOnSight, Everyone);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, Zone, Everyone);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, Custody, Everyone);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, Bounty, Everyone);

	FDoRepLifetimeParams Owner;
	Owner.bIsPushBased = true;
	Owner.Condition = COND_OwnerOnly;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, Bulletin, Owner);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, Memory, Owner);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, Region, Owner);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, Recognition, Owner);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, ArrestProgress, Owner);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, Prompt, Owner);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, Jail, Owner);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, LawNear5, Owner);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, LawBearing, Owner);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, BribePrice, Owner);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, bInTransit, Owner);
}

UBCLawSubsystem* UBCLawPlayerComponent::GetLaw() const
{
	UBCLawSubsystem* Law = GetWorld() ? GetWorld()->GetSubsystem<UBCLawSubsystem>() : nullptr;
	return Law && Law->IsAuthority() && Law->IsReady() ? Law : nullptr;
}

FBCOutlaw* UBCLawPlayerComponent::GetMe() const
{
	UBCLawSubsystem* Law = GetLaw();
	return Law ? Law->OutlawOfPlayer(Cast<APlayerState>(GetOwner())) : nullptr;
}

bool UBCLawPlayerComponent::IsLocal() const
{
	const APlayerState* Player = Cast<APlayerState>(GetOwner());
	const APlayerController* Controller = Player ? Cast<APlayerController>(Player->GetOwner()) : nullptr;
	return Controller && Controller->IsLocalController();
}

bool UBCLawPlayerComponent::Allow()
{
	const double Time = GetWorld()->GetTimeSeconds();
	if (Time - AllowWindow > 1.0)
	{
		AllowWindow = Time;
		AllowCount = 0;
	}
	return ++AllowCount <= 8;
}

void UBCLawPlayerComponent::OnRep_Any()
{
	OnChanged.Broadcast();
}

void UBCLawPlayerComponent::OnRep_Custody()
{
	bAskedDone = false;
	ApplyFreeze();
	OnChanged.Broadcast();
}

void UBCLawPlayerComponent::ApplyFreeze()
{
	// The server decides; the owner does the same at once so that nothing is predicted and then taken back.
	const APlayerState* Player = Cast<APlayerState>(GetOwner());
	ACharacter* Character = Player ? Cast<ACharacter>(Player->GetPawn()) : nullptr;
	if (!Character || !(IsLocal() || Character->HasAuthority()))
	{
		return;
	}
	const bool bFreeze = bInTransit || Custody == EBCCustody::Held;
	UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
	if (bFreeze)
	{
		bFrozen = true;
		if (Movement->MovementMode != MOVE_None)
		{
			Movement->StopMovementImmediately();
			Movement->DisableMovement();
		}
	}
	else if (bFrozen)
	{
		bFrozen = false;
		if (Movement->MovementMode == MOVE_None)
		{
			Movement->SetMovementMode(MOVE_Falling);
		}
	}
}

void UBCLawPlayerComponent::BeginTransit()
{
	bInTransit = true;
	TransitFor = 0.f;
	bAskedDone = false;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCLawPlayerComponent, bInTransit, this);
	GetOwner()->ForceNetUpdate();
	OnRep_Custody();
}

void UBCLawPlayerComponent::EndTransit()
{
	if (bInTransit)
	{
		bInTransit = false;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLawPlayerComponent, bInTransit, this);
		GetOwner()->ForceNetUpdate();
		OnRep_Custody();
	}
}

void UBCLawPlayerComponent::ServerTransitDone_Implementation()
{
	// Half a second at least: the owner may have asked before the move reached them.
	TransitFor = FMath::Max(TransitFor, 9.5f);
}

void UBCLawPlayerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bInTransit || Custody == EBCCustody::Held || bFrozen)
	{
		// Repeated, because the pawn may arrive after the state does.
		ApplyFreeze();
	}
	if (bInTransit && IsLocal() && !bAskedDone && (PollIn -= DeltaTime) <= 0.f)
	{
		PollIn = 0.3f;
		const UWorldPartitionSubsystem* Streaming = GetWorld()->GetSubsystem<UWorldPartitionSubsystem>();
		if (!Streaming || Streaming->IsStreamingCompleted())
		{
			bAskedDone = true;
			ServerTransitDone();
		}
	}
	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	if (bInTransit && (TransitFor += DeltaTime) > 10.f)
	{
		EndTransit();
	}
	if (ABCLawPhoneBox* Box = CuttingBox.Get())
	{
		FBCOutlaw* Me = GetMe();
		const APawn* Pawn = Me ? Me->GetPawn() : nullptr;
		if (!Pawn || Me->Custody != EBCCustody::Free || FVector::Dist2D(Pawn->GetActorLocation(), Box->GetActorLocation()) > 260.0 || Pawn->GetVelocity().Size2D() > 120.0)
		{
			CuttingBox = nullptr;
			CuttingFor = 0.f;
		}
		else if ((CuttingFor += DeltaTime) >= CutSeconds)
		{
			CuttingBox = nullptr;
			CuttingFor = 0.f;
			GetLaw()->Witnesses().Cut(Me, Box->Key);
		}
	}
}

// ---- Requests

void UBCLawPlayerComponent::ServerSurrender_Implementation()
{
	FBCOutlaw* Me = GetMe();
	if (Me && Allow())
	{
		GetLaw()->Custody().Surrender(*Me);
	}
}

void UBCLawPlayerComponent::ServerArrestChoice_Implementation(EBCArrestChoice Choice)
{
	FBCOutlaw* Me = GetMe();
	if (Me && Allow())
	{
		GetLaw()->Custody().Choose(*Me, Choice);
	}
}

void UBCLawPlayerComponent::ServerJailChoice_Implementation(EBCJailChoice Choice)
{
	FBCOutlaw* Me = GetMe();
	if (Me && Allow())
	{
		GetLaw()->Custody().JailChoice(*Me, Choice);
	}
}

void UBCLawPlayerComponent::ServerBribe_Implementation(ABCLawOfficer* Officer)
{
	FBCOutlaw* Me = GetMe();
	if (Me && Officer && Allow())
	{
		GetLaw()->Custody().Bribe(*Me, Officer);
	}
}

void UBCLawPlayerComponent::ServerGreaseDesk_Implementation(FName StationId)
{
	FBCOutlaw* Me = GetMe();
	if (Me && Allow())
	{
		GetLaw()->Custody().GreaseDesk(*Me, StationId);
	}
}

void UBCLawPlayerComponent::ServerSetCutting_Implementation(ABCLawPhoneBox* Box)
{
	if (Allow())
	{
		CuttingBox = Box && !Box->bCut ? Box : nullptr;
		CuttingFor = 0.f;
	}
}

void UBCLawPlayerComponent::ServerSetFreeing_Implementation(APlayerState* Prisoner)
{
	FBCOutlaw* Me = GetMe();
	if (Me && Allow())
	{
		GetLaw()->Custody().SetFreeing(*Me, Prisoner ? GetLaw()->OutlawOfPlayer(Prisoner) : nullptr);
	}
}

// ---- Publishing

#define BCLAW_PUBLISH(Property, Value) \
	{ \
		const auto NewValue = Value; \
		if (Property != NewValue) \
		{ \
			Property = NewValue; \
			MARK_PROPERTY_DIRTY_FROM_NAME(UBCLawPlayerComponent, Property, this); \
			bAny = true; \
		} \
	}

void UBCLawPlayerComponent::Publish(UBCLawSubsystem& Law, const FBCOutlaw& Outlaw)
{
	bool bAny = false;
	const FBCCrewFile* Crew = Law.CrewOf(Outlaw);
	BCLAW_PUBLISH(Heat10, static_cast<uint8>(FMath::RoundToInt32(Outlaw.Shown * 10.f)));
	BCLAW_PUBLISH(CrewHeat10, static_cast<uint8>(Crew ? FMath::RoundToInt32(Crew->Heat * 10.f) : 0));
	BCLAW_PUBLISH(CrewId, Outlaw.CrewId);
	BCLAW_PUBLISH(bSeen, Outlaw.bSeen && Outlaw.Shown >= 1.f);
	BCLAW_PUBLISH(bShootOnSight, Outlaw.bLethal && Outlaw.Shown >= 1.f);
	BCLAW_PUBLISH(Bounty, FMath::RoundToInt32(Outlaw.Bounty));
	FBCLawZone NewZone;
	if (Outlaw.bSearching && Outlaw.Shown >= 1.f)
	{
		// A metre and a percent are fine enough, and keep it from changing on every update.
		NewZone.Centre = FVector(FMath::GridSnap(Outlaw.ZoneCentre.X, 100.0), FMath::GridSnap(Outlaw.ZoneCentre.Y, 100.0), FMath::GridSnap(Outlaw.ZoneCentre.Z, 100.0));
		NewZone.Radius5 = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Outlaw.ZoneRadius / 5.f), 1, 255));
		NewZone.Progress = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(100.f * Outlaw.SearchTime / FMath::Max(1.f, Outlaw.SearchNeed)), 0, 100));
		NewZone.bInside = Outlaw.bInsideZone;
	}
	BCLAW_PUBLISH(Zone, NewZone);
	BCLAW_PUBLISH(Region, Outlaw.Region);
	BCLAW_PUBLISH(Recognition, static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Outlaw.Recognition * 20.f) * 5, 0, 100)));
	BCLAW_PUBLISH(ArrestProgress, static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Outlaw.ArrestProgress * 100.f), 0, 100)));
	BCLAW_PUBLISH(BribePrice, Law.Custody().BribePrice(Outlaw));

	// How near the law is, by ear.
	uint8 NewNear = 0;
	uint8 NewBearing = 0;
	const APawn* Pawn = Outlaw.Pawn.Get();
	if (Pawn && Outlaw.Shown >= 1.f)
	{
		double Best = 90.0 * Law.Mod(Outlaw, TEXT("policeWarning"));
		for (const TSharedPtr<FBCLawUnit>& Unit : Law.Director().GetUnits())
		{
			if (Unit->State == EBCUnitState::EnRoute || Unit->State == EBCUnitState::Leave || Unit->bQuiet)
			{
				continue;
			}
			const FVector To = Law.Director().PlaceOf(*Unit) - Pawn->GetActorLocation();
			const double Metres = To.Size2D() / 100.0;
			if (Metres < Best)
			{
				Best = Metres;
				NewNear = static_cast<uint8>(FMath::Clamp(FMath::CeilToInt32(Metres / 5.0), 1, 255));
				const double Turn = FMath::Atan2(To.Y, To.X) / (2.0 * UE_DOUBLE_PI);
				NewBearing = static_cast<uint8>(FMath::RoundToInt32((Turn < 0.0 ? Turn + 1.0 : Turn) * 32.0) * 8 % 256);
			}
		}
	}
	BCLAW_PUBLISH(LawNear5, NewNear);
	BCLAW_PUBLISH(LawBearing, NewBearing);

	const bool bBulletinSame = Bulletin.bFace == Outlaw.Bulletin.bFace && Bulletin.Outfit == Outlaw.Bulletin.Outfit && Bulletin.bMasked == Outlaw.Bulletin.bMasked
		&& Bulletin.Cars.Num() == Outlaw.Bulletin.Cars.Num() && (Bulletin.Cars.IsEmpty() || Bulletin.Cars[0].Plate == Outlaw.Bulletin.Cars[0].Plate);
	if (!bBulletinSame)
	{
		Bulletin = Outlaw.Bulletin;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLawPlayerComponent, Bulletin, this);
		bAny = true;
	}
	TArray<FBCLawRegionMemory> NewMemory;
	for (const TPair<FName, FVector2D>& Pair : Outlaw.Memory)
	{
		FBCLawRegionMemory& Entry = NewMemory.AddDefaulted_GetRef();
		Entry.Region = Pair.Key;
		Entry.Heat10 = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Pair.Value.X * 10.0), 0, 50));
	}
	bool bMemorySame = NewMemory.Num() == Memory.Num();
	for (int32 Index = 0; bMemorySame && Index < Memory.Num(); ++Index)
	{
		bMemorySame = Memory[Index].Region == NewMemory[Index].Region && Memory[Index].Heat10 == NewMemory[Index].Heat10;
	}
	if (!bMemorySame)
	{
		Memory = NewMemory;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLawPlayerComponent, Memory, this);
		bAny = true;
	}

	FBCArrestPrompt NewPrompt;
	Law.Custody().FillPrompt(Outlaw, NewPrompt);
	if (NewPrompt.bActive != Prompt.bActive || NewPrompt.BribePrice != Prompt.BribePrice || NewPrompt.Officer != Prompt.Officer)
	{
		Prompt = NewPrompt;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLawPlayerComponent, Prompt, this);
		bAny = true;
	}
	FBCJailState NewJail;
	Law.Custody().FillJail(Outlaw, NewJail);
	const bool bJailSame = NewJail.JailId == Jail.JailId && NewJail.Fine == Jail.Fine && NewJail.TurnkeyPrice == Jail.TurnkeyPrice && NewJail.PinsSet == Jail.PinsSet && NewJail.PinProgress == Jail.PinProgress
		&& NewJail.bPicking == Jail.bPicking && FMath::Abs(NewJail.ReleaseTime - Jail.ReleaseTime) < 0.5f && FMath::Abs(NewJail.NextRound - Jail.NextRound) < 0.5f;
	if (!bJailSame)
	{
		Jail = NewJail;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLawPlayerComponent, Jail, this);
		bAny = true;
	}
	if (Custody != Outlaw.Custody)
	{
		Custody = Outlaw.Custody;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLawPlayerComponent, Custody, this);
		OnRep_Custody();
		bAny = true;
	}
	if (bAny)
	{
		// Player states are sent once a second by themselves.
		GetOwner()->ForceNetUpdate();
		OnChanged.Broadcast();
	}
}

#undef BCLAW_PUBLISH

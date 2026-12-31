#include "BCLawPlayerComponent.h"

#include "BCLawCustody.h"
#include "BCLawDirector.h"
#include "BCLawSubsystem.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"

UBCLawPlayerComponent::UBCLawPlayerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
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
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, CellDoor, Everyone);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, Bail, Everyone);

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
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, GreasePrice, Owner);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawPlayerComponent, Kept, Owner);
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

void UBCLawPlayerComponent::ShowWindow()
{
	const APlayerState* Mine = Cast<APlayerState>(GetOwner());
	APlayerController* Player = Mine ? Mine->GetPlayerController() : nullptr;
	if (!Player || !Player->IsLocalController())
	{
		return;
	}
	IBCPlayerInterface* View = Cast<IBCPlayerInterface>(Player);
	const bool bWanted = Custody == EBCCustody::Jailed && Jail.bWindow;
	if (!View || bWanted == (WindowView != nullptr))
	{
		return;
	}
	if (bWanted)
	{
		// On this machine only: nobody else has to know where somebody looks.
		FActorSpawnParameters Spawn;
		Spawn.ObjectFlags |= RF_Transient;
		Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		WindowView = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform(FRotator(4.0, Jail.WindowYaw, 0.0), FVector(Jail.WindowAt)), Spawn);
		if (WindowView)
		{
			WindowView->GetCameraComponent()->SetFieldOfView(70.f);
			View->SetCameraOverride(WindowView, 0.35f);
		}
	}
	else
	{
		View->SetCameraOverride(nullptr, 0.25f);
		WindowView->SetLifeSpan(1.f);
		WindowView = nullptr;
	}
}

void UBCLawPlayerComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (WindowView)
	{
		WindowView->Destroy();
		WindowView = nullptr;
	}
	Super::EndPlay(Reason);
}

void UBCLawPlayerComponent::OnRep_Any()
{
	ShowWindow();
	OnChanged.Broadcast();
}

bool UBCLawPlayerComponent::GetLawWarning(float& OutMetres, float& OutBearing) const
{
	OutMetres = LawNear5 * 5.f;
	OutBearing = LawBearing * 360.f / 256.f;
	return LawNear5 > 0;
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
	BCLAW_PUBLISH(GreasePrice, Law.Custody().GreasePrice(Outlaw));
	BCLAW_PUBLISH(CellDoor, Outlaw.CellDoor);
	BCLAW_PUBLISH(Bail, Outlaw.Custody == EBCCustody::Jailed ? Outlaw.Fine : 0);
	const IBCBagInterface* Sack = Cast<IBCBagInterface>(Outlaw.Evidence.Get());
	const FVector SackAt = Sack && !Sack->GetBagHolder() ? Outlaw.Evidence->GetActorLocation().GridSnap(10.0) : FVector::ZeroVector;
	BCLAW_PUBLISH(Kept, FVector_NetQuantize(SackAt));
	BCLAW_PUBLISH(Custody, Outlaw.Custody);
	if (Custody != EBCCustody::Jailed)
	{
		ShowWindow();
	}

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
		&& NewJail.Step == Jail.Step && NewJail.Words == Jail.Words && NewJail.Truth == Jail.Truth && NewJail.Lie == Jail.Lie && NewJail.Friend == Jail.Friend && NewJail.bOffer == Jail.bOffer && NewJail.bWindow == Jail.bWindow
		&& NewJail.bWatched == Jail.bWatched && NewJail.bCar == Jail.bCar && NewJail.Helper == Jail.Helper && NewJail.bPicking == Jail.bPicking && FMath::Abs(NewJail.ReleaseTime - Jail.ReleaseTime) < 0.5f && FMath::Abs(NewJail.NextRound - Jail.NextRound) < 0.5f;
	if (!bJailSame)
	{
		Jail = NewJail;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLawPlayerComponent, Jail, this);
		bAny = true;
		ShowWindow();
	}
	if (bAny)
	{
		// Player states are sent once a second by themselves.
		GetOwner()->ForceNetUpdate();
		OnChanged.Broadcast();
	}
}

#undef BCLAW_PUBLISH

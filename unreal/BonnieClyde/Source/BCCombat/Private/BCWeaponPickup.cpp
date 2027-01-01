#include "BCWeaponPickup.h"

#include "BCCollision.h"
#include "BCSight.h"
#include "BCCombatComponent.h"
#include "BCCombatFXSubsystem.h"
#include "BCCombatVisuals.h"
#include "BCWeaponTypes.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCAudioInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCRippleInterface.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

namespace
{
	/** Guns on the ground in the whole world. After a long shootout the one that would go first goes at once. */
	constexpr int32 GMostGuns = 60;

	void MakeRoomForGun(UWorld& World)
	{
		int32 Count = 0;
		ABCWeaponPickup* First = nullptr;
		for (TActorIterator<ABCWeaponPickup> It(&World); It; ++It)
		{
			++Count;
			// 0: one that is meant to stay.
			const float Left = It->GetLifeSpan();
			First = Left > 0.f && (!First || Left < First->GetLifeSpan()) && !BCSight::IsSeen(&World, It->GetActorLocation()) ? *It : First;
		}
		if (Count >= GMostGuns && First)
		{
			First->Destroy();
		}
	}
}

ABCWeaponPickup::ABCWeaponPickup()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetNetUpdateFrequency(5.f);
	SetMinNetUpdateFrequency(1.f);
	SetNetCullDistanceSquared(FMath::Square(9000.f));
	NetDormancy = DORM_DormantAll;

	Touch = CreateDefaultSubobject<USphereComponent>(TEXT("Touch"));
	Touch->InitSphereRadius(70.f);
	Touch->SetCollisionProfileName(FName(BCCollision::PickupProfile));
	Touch->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Touch->SetCollisionResponseToAllChannels(ECR_Ignore);
	Touch->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Touch->SetCollisionResponseToChannel(BCCollision::Interaction, ECR_Block);
	Touch->SetGenerateOverlapEvents(true);
	SetRootComponent(Touch);
	Model = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Model"));
	Model->SetupAttachment(Touch);
	Model->SetCollisionProfileName(FName(BCCollision::PickupProfile));
	Model->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	// Lying on its side.
	Model->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
}

void ABCWeaponPickup::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(ABCWeaponPickup, Weapon, COND_InitialOnly);
}

ABCWeaponPickup* ABCWeaponPickup::Drop(UWorld* World, uint8 InWeapon, uint8 InMods, int32 InClip, int32 InLoose, const FVector& Location, float Yaw)
{
	if (!World || World->GetNetMode() == NM_Client || InWeapon == FBCWeapons::Fists)
	{
		return nullptr;
	}
	MakeRoomForGun(*World);
	FVector Ground = Location;
	FHitResult Hit;
	if (World->LineTraceSingleByChannel(Hit, Location + FVector(0.0, 0.0, 40.0), Location - FVector(0.0, 0.0, 1000.0), ECC_Visibility, FCollisionQueryParams(FName(TEXT("BCDrop")), false)))
	{
		Ground = Hit.ImpactPoint + FVector(0.0, 0.0, 2.5);
	}
	const FTransform At(FRotator(0.f, Yaw + FMath::FRandRange(-70.f, 70.f), 0.f), Ground);
	ABCWeaponPickup* Made = World->SpawnActorDeferred<ABCWeaponPickup>(StaticClass(), At, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Made)
	{
		Made->Weapon = InWeapon;
		Made->Mods = InMods;
		Made->Clip = InClip;
		Made->Loose = InLoose;
		Made->FinishSpawning(At);
		Made->SetLifeSpan(300.f);
	}
	return Made;
}

void ABCWeaponPickup::MarkLeftBehind(AActor* By)
{
	Leaver = By;
	bLeftBehind = true;
	SetLifeSpan(600.f);
}

void ABCWeaponPickup::LifeSpanExpired()
{
	if (HasAuthority() && BCSight::IsSeen(GetWorld(), GetActorLocation()))
	{
		// Not before the eyes of a player.
		SetLifeSpan(5.f);
		return;
	}
	IBCRippleInterface* Ripples = bLeftBehind && HasAuthority() && FBCWeapons::Get(Weapon).IsGun() ? IBCRippleInterface::Get(this) : nullptr;
	if (Ripples)
	{
		FBCRippleReport Report;
		Report.Kind = TEXT("sold");
		Report.Item = TEXT("gun");
		Report.Position = GetActorLocation();
		Ripples->ReportRipple(Report);
	}
	Super::LifeSpanExpired();
}

bool ABCWeaponPickup::TakeNearest(UBCCombatComponent* Taker)
{
	const AActor* Person = Taker ? Taker->GetOwner() : nullptr;
	if (!Person || !Person->HasAuthority())
	{
		return false;
	}
	ABCWeaponPickup* Best = nullptr;
	double BestDistance = FMath::Square(230.0);
	for (TActorIterator<ABCWeaponPickup> It(Person->GetWorld()); It; ++It)
	{
		const double Distance = FVector::DistSquared(It->GetActorLocation(), Taker->GetFeet());
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = *It;
		}
	}
	return Best && Best->GiveTo(Taker, false);
}

bool ABCWeaponPickup::GiveTo(UBCCombatComponent* Taker, bool bOnlyAmmo)
{
	// Two people may reach for it in one frame: the second finds nothing.
	if (!HasAuthority() || IsActorBeingDestroyed() || !Taker || !Taker->CanAct() || !Taker->PickUp(Weapon, Mods, Clip, Loose, bOnlyAmmo))
	{
		return false;
	}
	Destroy();
	return true;
}

void ABCWeaponPickup::GetInteractOptions(const APawn* By, TArray<FBCInteractOption>& Out) const
{
	FBCInteractOption& Option = Out.AddDefaulted_GetRef();
	Option.Action = FName(TEXT("take_weapon"));
	Option.Label = FText::Format(NSLOCTEXT("BCCombat", "TakeWeapon", "Take {0}"), Weapon == FBCWeapons::Find(TEXT("shotgun")) ? FText::FromString(TEXT("shotgun")) : GetInteractName());
	Option.Range = 230.f;
}

FText ABCWeaponPickup::GetInteractName() const
{
	return FText::FromString(FBCWeapons::Get(Weapon).Name);
}

bool ABCWeaponPickup::OnInteract(APawn* By, FName Action, int32 Payload, FText& OutMessage)
{
	if (Action != FName(TEXT("take_weapon")) || !By)
	{
		return false;
	}
	return GiveTo(By->FindComponentByClass<UBCCombatComponent>(), false);
}

FName ABCWeaponPickup::GetWeaponId() const
{
	return FBCWeapons::Get(Weapon).Id;
}

void ABCWeaponPickup::BeginPlay()
{
	Super::BeginPlay();
	ShowModel();
	if (UBCAudioServiceBase* Audio = GetWorld()->GetTimeSeconds() > 5.0 ? UBCAudioServiceBase::Get(this) : nullptr)
	{
		Audio->PlayAt(TEXT("gun_drop"), GetActorLocation());
	}
	if (HasAuthority())
	{
		// Half a second on the ground first, so that one sees it fall.
		GetWorldTimerManager().SetTimer(FeetTimer, this, &ABCWeaponPickup::LookForFeet, 0.2f, true, 0.5f);
	}
}

void ABCWeaponPickup::EndPlay(const EEndPlayReason::Type Reason)
{
	const APlayerController* Local = Reason == EEndPlayReason::Destroyed ? GetWorld()->GetFirstPlayerController() : nullptr;
	const APawn* Person = Local && Local->IsLocalController() ? Local->GetPawn() : nullptr;
	UBCAudioServiceBase* Audio = Person && FVector::DistSquared(Person->GetActorLocation(), GetActorLocation()) < FMath::Square(250.0) ? UBCAudioServiceBase::Get(this) : nullptr;
	if (Audio)
	{
		// On every machine: somebody here has just taken it.
		Audio->PlayAt(TEXT("pickup"), GetActorLocation());
	}
	Super::EndPlay(Reason);
}

void ABCWeaponPickup::OnRep_Weapon()
{
	ShowModel();
}

void ABCWeaponPickup::ShowModel()
{
	const UBCCombatFXSubsystem* FX = UBCCombatFXSubsystem::Get(this);
	const UBCCombatVisuals* Visuals = FX ? FX->GetVisuals() : nullptr;
	const TObjectPtr<UStaticMesh>* Found = Visuals ? Visuals->WeaponMeshes.Find(GetWeaponId()) : nullptr;
	if (Found && *Found)
	{
		Model->SetStaticMesh(*Found);
		Pieces.Show(Model, Visuals, GetWeaponId());
	}
}

void ABCWeaponPickup::LookForFeet()
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Player = It->Get();
		APawn* Person = Player ? Player->GetPawn() : nullptr;
		const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person);
		UBCCombatComponent* Taker = Character && !Character->GetSeat().Vehicle ? Person->FindComponentByClass<UBCCombatComponent>() : nullptr;
		if (!Taker)
		{
			continue;
		}
		const FVector Way = Taker->GetFeet() - GetActorLocation();
		if (Person == Leaver.Get())
		{
			Leaver = Way.SizeSquared2D() > FMath::Square(200.0) ? nullptr : Leaver;
			continue;
		}
		if (Way.SizeSquared2D() < FMath::Square(90.0) && FMath::Abs(Way.Z) < 130.0 && GiveTo(Taker, false))
		{
			return;
		}
	}
}

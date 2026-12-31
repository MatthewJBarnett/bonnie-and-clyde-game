#include "BCBuildingDoor.h"

#include "BCBuildingSubsystem.h"
#include "BCCollision.h"
#include "BCEventSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameplayTagContainer.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

namespace
{
	TAutoConsoleVariable<float> CVarCardReach(TEXT("bc.NoPop.Cards"), 90.f, TEXT("Metres to which the cards Open and Closed on doors are drawn, read when a door appears. At 90 a card is four points wide. 40: as before."), ECVF_Default);
	/** From closed to open. */
	constexpr float GSwingSeconds = 0.45f;
	constexpr float GVaultSeconds = 2.8f;
	constexpr float GOpenDegrees = 98.f;
	/** Further than any reach the interaction module allows, plus the lag of a runner. */
	constexpr float GMaxReach = 450.f;

	float BCDoorHealth(int32 LockLevel)
	{
		return LockLevel >= 3 ? 2400.f : LockLevel == 2 ? 700.f : 260.f;
	}
}

ABCBuildingDoor::ABCBuildingDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	// It is in everybody's map as it was on the first day. Nothing needs sending until it changes.
	NetDormancy = DORM_Initial;
	SetNetUpdateFrequency(10.f);
	SetMinNetUpdateFrequency(1.f);
	SetNetCullDistanceSquared(FMath::Square(15000.f));

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	Sensor = CreateDefaultSubobject<UBoxComponent>(TEXT("Sensor"));
	Sensor->SetupAttachment(Root);
	Sensor->SetBoxExtent(FVector(110.f, 60.f, 100.f));
	Sensor->SetRelativeLocation(FVector(0.f, 0.f, 100.f));
	Sensor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sensor->SetCollisionObjectType(ECC_WorldDynamic);
	Sensor->SetCollisionResponseToAllChannels(ECR_Ignore);
	Sensor->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Sensor->SetGenerateOverlapEvents(true);
	Sensor->SetCanEverAffectNavigation(false);
}

void ABCBuildingDoor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCBuildingDoor, State, Params);
}

void ABCBuildingDoor::SetupDoor(const FBCDoorSetup& NewSetup)
{
	Modify();
	Setup = NewSetup;
	State.bLocked = NewSetup.bLocked;
	Sensor->SetBoxExtent(FVector(110.f, NewSetup.Width * 0.5f + 25.f, 100.f));
}

void ABCBuildingDoor::AddLeaf(UStaticMesh* Mesh, const FTransform& ClosedAt, FVector Hinge, float HingeSide, const TArray<UMaterialInterface*>& Materials)
{
	if (!Mesh)
	{
		return;
	}
	Modify();
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transactional);
	Component->SetMobility(EComponentMobility::Movable);
	Component->SetupAttachment(GetRootComponent());
	Component->SetStaticMesh(Mesh);
	Component->SetRelativeTransform(ClosedAt);
	for (int32 Slot = 0; Slot < Materials.Num(); ++Slot)
	{
		if (Materials[Slot])
		{
			Component->SetMaterial(Slot, Materials[Slot]);
		}
	}
	Component->SetCollisionProfileName(FName(BCCollision::Building));
	// People open doors by walking up to them, so paths go through closed ones.
	Component->SetCanEverAffectNavigation(false);
	// A door in the street is seen from the other end of it, one between two rooms is not.
	Component->SetCullDistance(Setup.bOutside ? 30000.f : 9000.f);
	AddInstanceComponent(Component);
	Component->RegisterComponent();

	FBCDoorLeaf& Leaf = Leaves.AddDefaulted_GetRef();
	Leaf.Mesh = Component;
	Leaf.Closed = ClosedAt;
	Leaf.Hinge = Hinge;
	Leaf.Side = HingeSide >= 0.f ? 1.f : -1.f;
}

void ABCBuildingDoor::BeginPlay()
{
	Super::BeginPlay();
	Health = BCDoorHealth(Setup.LockLevel);
	if (UBCBuildingSubsystem* Buildings = GetWorld()->GetSubsystem<UBCBuildingSubsystem>())
	{
		Buildings->AddDoor(this);
		FBCDoorState Kept;
		if (HasAuthority() && Buildings->RecallDoor(Setup.Building, Setup.Index, Setup.bOutside, Kept) && !(Kept == State))
		{
			// This cell was unloaded, or a save was loaded: the door is as it was left.
			FlushNetDormancy();
			State = Kept;
			MARK_PROPERTY_DIRTY_FROM_NAME(ABCBuildingDoor, State, this);
		}
	}
	if (HasAuthority())
	{
		Sensor->OnComponentBeginOverlap.AddDynamic(this, &ABCBuildingDoor::OnSensorBegin);
		Sensor->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
	MoveTo(State.Pose, true);
	MakeCard();
}

void ABCBuildingDoor::MakeCard()
{
	const UBCBuildingSubsystem* Buildings = GetWorld()->GetSubsystem<UBCBuildingSubsystem>();
	const FBCBuildingInfo* House = Buildings ? Buildings->FindBuilding(Setup.Building) : nullptr;
	// Shops only: a house, a station that never closes and a back door have nothing to announce.
	const bool bFront = Setup.Kind == TEXT("front") || Setup.Kind == TEXT("double");
	if (GetNetMode() == NM_DedicatedServer || !House || !Setup.bOutside || !bFront || !House->bEnterable || House->bDerelict || House->OpenHour < 0.f || House->OpenHour == House->CloseHour
		|| (House->OpenHour <= 0.f && House->CloseHour >= 24.f) || Leaves.IsEmpty() || !Leaves[0].Mesh || !Leaves[0].Mesh->GetStaticMesh())
	{
		return;
	}
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Plain = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!Cube || !Plain)
	{
		return;
	}
	const FBCDoorLeaf& Leaf = Leaves[0];
	const FBox Body = Leaf.Mesh->GetStaticMesh()->GetBoundingBox().TransformBy(Leaf.Closed);
	// The street is on the side that has no room.
	const double Out = Setup.RoomA.IsNone() || Setup.RoomA == TEXT("out") ? -1.0 : 1.0;
	// On the leaf itself, at the height of the eyes. A handle that sticks out must not carry it away from the wood.
	const double Face = FMath::Clamp(Out > 0.0 ? Body.Max.X : -Body.Min.X, 1.0, 4.0);
	const double Along = Setup.Width > 150.f ? -Leaf.Side * Setup.Width * 0.25 : 0.0;
	const FTransform Closed(FRotator(0.0, Out > 0.0 ? 0.0 : 180.0, 0.0), FVector(Out * (Face + 0.6), Along, 152.0));
	USceneComponent* Holder = NewObject<USceneComponent>(this, NAME_None, RF_Transient);
	Holder->SetMobility(EComponentMobility::Movable);
	Holder->SetupAttachment(Leaf.Mesh);
	Holder->SetRelativeTransform(Closed.GetRelativeTransform(Leaf.Closed));
	Holder->RegisterComponent();

	UStaticMeshComponent* Card = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
	Card->SetMobility(EComponentMobility::Movable);
	Card->SetupAttachment(Holder);
	Card->SetStaticMesh(Cube);
	Card->SetRelativeScale3D(FVector(0.006, 0.30, 0.15));
	Card->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Card->SetCanEverAffectNavigation(false);
	Card->SetCastShadow(false);
	Card->SetCullDistance(CVarCardReach.GetValueOnGameThread() * 100.f);
	CardPaint = UMaterialInstanceDynamic::Create(Plain, this);
	Card->SetMaterial(0, CardPaint);
	Card->RegisterComponent();

	CardText = NewObject<UTextRenderComponent>(this, NAME_None, RF_Transient);
	CardText->SetMobility(EComponentMobility::Movable);
	CardText->SetupAttachment(Holder);
	CardText->SetRelativeLocation(FVector(0.45, 0.0, 0.0));
	CardText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CardText->SetHorizontalAlignment(EHTA_Center);
	CardText->SetVerticalAlignment(EVRTA_TextCenter);
	CardText->SetWorldSize(8.5f);
	CardText->SetTextRenderColor(FColor(240, 230, 200));
	CardText->SetCastShadow(false);
	CardText->SetCullDistance(CVarCardReach.GetValueOnGameThread() * 100.f);
	CardText->RegisterComponent();

	TurnCard();
	// Not all of a street in the same frame.
	GetWorldTimerManager().SetTimer(CardTimer, this, &ABCBuildingDoor::TurnCard, 4.f, true, FMath::FRandRange(0.5f, 4.f));
}

void ABCBuildingDoor::TurnCard()
{
	const UBCBuildingSubsystem* Buildings = GetWorld() ? GetWorld()->GetSubsystem<UBCBuildingSubsystem>() : nullptr;
	if (!Buildings || !CardText || !CardPaint)
	{
		return;
	}
	const bool bOpen = !State.bLocked && !Buildings->IsShutForCustomers(Setup.Building);
	if (CardSays == (bOpen ? 1 : 0))
	{
		return;
	}
	CardSays = bOpen ? 1 : 0;
	CardText->SetText(FText::FromString(bOpen ? TEXT("OPEN") : TEXT("CLOSED")));
	CardPaint->SetVectorParameterValue(TEXT("Color"), bOpen ? FLinearColor(0.03f, 0.16f, 0.05f) : FLinearColor(0.30f, 0.03f, 0.02f));
}

void ABCBuildingDoor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	const bool bWouldClose = HasAuthority() && State.Pose != EBCDoorPose::Broken && State.Pose != EBCDoorPose::Closed && GetWorldTimerManager().IsTimerActive(CloseTimer);
	GetWorldTimerManager().ClearTimer(PredictionTimer);
	GetWorldTimerManager().ClearTimer(CloseTimer);
	GetWorldTimerManager().ClearTimer(CardTimer);
	GetWorldTimerManager().ClearTimer(WaitTimer);
	GetWorldTimerManager().ClearTimer(BlockTimer);
	if (UBCBuildingSubsystem* Buildings = GetWorld() ? GetWorld()->GetSubsystem<UBCBuildingSubsystem>() : nullptr)
	{
		if (bWouldClose)
		{
			// Somebody has just walked through and the street is unloaded: it must not stand open for ever after.
			FBCDoorState Shut = State;
			Shut.Pose = EBCDoorPose::Closed;
			Buildings->KeepDoor(Setup.Building, Setup.Index, Setup.bOutside, Shut, Shut.bLocked == Setup.bLocked);
		}
		Buildings->RemoveDoor(this);
	}
	Super::EndPlay(EndPlayReason);
}

// ---------------------------------------------------------------- questions
bool ABCBuildingDoor::IsDoorOpen() const
{
	return ShownPose != EBCDoorPose::Closed;
}

bool ABCBuildingDoor::IsDoorLocked() const
{
	if (State.Pose != EBCDoorPose::Closed)
	{
		return false;
	}
	if (State.bLocked)
	{
		return true;
	}
	const UBCBuildingSubsystem* Buildings = GetWorld() ? GetWorld()->GetSubsystem<UBCBuildingSubsystem>() : nullptr;
	return Setup.bOutside && Buildings && Buildings->IsShutForCustomers(Setup.Building);
}

FName ABCBuildingDoor::GetRoomBehind(const FVector& From) const
{
	return FVector::DotProduct(From - GetActorLocation(), GetActorForwardVector()) > 0.f ? Setup.RoomA : Setup.RoomB;
}

FVector ABCBuildingDoor::GetHandlePosition(const FVector& From) const
{
	const float Side = Leaves.Num() > 0 ? Leaves[0].Side : 1.f;
	const float Near = FVector::DotProduct(From - GetActorLocation(), GetActorForwardVector()) > 0.f ? 6.f : -6.f;
	// The handle is opposite the hinge; the middle for a pair of leaves.
	const float Along = Setup.Width > 150.f ? 0.f : Side * (Setup.Width * 0.5f - 8.f);
	return GetActorTransform().TransformPosition(FVector(Near, Along, 98.f));
}

bool ABCBuildingDoor::CanOpen(const AActor* By) const
{
	if (!IsDoorLocked())
	{
		return true;
	}
	// A shop that has closed for the day still lets people out: only a real lock holds them in.
	return !State.bLocked && By && GetRoomBehind(By->GetActorLocation()).IsNone();
}

EBCDoorPose ABCBuildingDoor::OpenAwayFrom(const AActor* By) const
{
	const bool bFromB = By && FVector::DotProduct(By->GetActorLocation() - GetActorLocation(), GetActorForwardVector()) > 0.f;
	const EBCDoorPose Away = bFromB ? EBCDoorPose::OpenA : EBCDoorPose::OpenB;
	const EBCDoorPose Towards = bFromB ? EBCDoorPose::OpenB : EBCDoorPose::OpenA;
	if (Setup.bSlides || HasRoom(Away) || !HasRoom(Towards))
	{
		return Away;
	}
	// A counter or a wall stands behind it. Towards them only when it does not hit them.
	return By && FVector::DistSquared2D(By->GetActorLocation(), GetActorLocation()) < FMath::Square(Setup.Width * 0.6 + 35.0) ? Away : Towards;
}

bool ABCBuildingDoor::HasRoom(EBCDoorPose Pose) const
{
	const float Sign = Pose == EBCDoorPose::OpenA ? -1.f : 1.f;
	const float Long = Setup.Width / FMath::Max(1.f, Setup.Width > 150.f ? 2.f : 1.f);
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(BCDoorRoom), false, this);
	for (const FBCDoorLeaf& Leaf : Leaves)
	{
		if (!Leaf.Mesh)
		{
			continue;
		}
		for (const float Degrees : { 50.f, 85.f })
		{
			// From near the hinge to the edge of the leaf, at the height of a table and of a shelf. The frame itself does not count.
			const FVector Along = FRotator(0.f, -Leaf.Side * Degrees * Sign, 0.f).RotateVector(FVector(0.0, Leaf.Side, 0.0));
			for (const double Height : { 55.0, 125.0 })
			{
				const FVector Hinge(Leaf.Hinge.X, Leaf.Hinge.Y, Height);
				FHitResult Hit;
				if (GetWorld()->LineTraceSingleByObjectType(Hit, GetActorTransform().TransformPosition(Hinge + Along * 25.0), GetActorTransform().TransformPosition(Hinge + Along * (Long - 4.0)), FCollisionObjectQueryParams(ECC_WorldStatic), Params))
				{
					return false;
				}
			}
		}
	}
	return true;
}

// ---------------------------------------------------------------- server
void ABCBuildingDoor::ChangeState(const FBCDoorState& NewState, AActor* By, FName What)
{
	if (!HasAuthority() || State == NewState)
	{
		return;
	}
	// Wakes the sleeping channel for one update, then sleeps on.
	FlushNetDormancy();
	State = NewState;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCBuildingDoor, State, this);
	ForceNetUpdate();
	if (UBCBuildingSubsystem* Buildings = GetWorld()->GetSubsystem<UBCBuildingSubsystem>())
	{
		Buildings->KeepDoor(Setup.Building, Setup.Index, Setup.bOutside, State, State.Pose == EBCDoorPose::Closed && State.bLocked == Setup.bLocked);
	}
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		static const FGameplayTag Changed = FGameplayTag::RequestGameplayTag(FName(TEXT("BC.Event.Building.DoorUsed")), false);
		Events->Broadcast(Changed, By, this, GetActorLocation(), What, static_cast<float>(Setup.Index));
	}
	OnRep_State();
}

bool ABCBuildingDoor::UseDoor(AActor* By)
{
	if (!HasAuthority() || State.Pose == EBCDoorPose::Broken)
	{
		return false;
	}
	if (By && FVector::DistSquared(By->GetActorLocation(), GetActorLocation()) > FMath::Square(GMaxReach))
	{
		return false;
	}
	FBCDoorState Next = State;
	if (State.Pose == EBCDoorPose::Closed)
	{
		if (!CanOpen(By))
		{
			return false;
		}
		Next.Pose = OpenAwayFrom(By);
	}
	else
	{
		// It has just opened by itself for whoever was about to press the key: that press does not shut it in their face.
		if (By && GetWorld()->GetTimeSeconds() < KeepOpenUntil)
		{
			return true;
		}
		Next.Pose = EBCDoorPose::Closed;
	}
	GetWorldTimerManager().ClearTimer(CloseTimer);
	ChangeState(Next, By, Next.Pose == EBCDoorPose::Closed ? FName(TEXT("close")) : FName(TEXT("open")));
	if (Next.Pose == EBCDoorPose::Closed)
	{
		// Somebody may be on their way through it.
		WatchWaiting();
	}
	else if (By && !IsStrong())
	{
		// Shuts behind them, as it does behind everybody else.
		GetWorldTimerManager().SetTimer(CloseTimer, this, &ABCBuildingDoor::CloseAfterPeople, 2.5f, true);
	}
	return true;
}

void ABCBuildingDoor::RestoreDoor(const FBCDoorState& Saved)
{
	Health = BCDoorHealth(Setup.LockLevel);
	ChangeState(Saved, nullptr, FName(TEXT("load")));
}

void ABCBuildingDoor::SetDoorLocked(bool bLocked)
{
	if (!HasAuthority() || State.Pose == EBCDoorPose::Broken)
	{
		return;
	}
	FBCDoorState Next = State;
	Next.bLocked = bLocked;
	if (bLocked)
	{
		Next.Pose = EBCDoorPose::Closed;
	}
	ChangeState(Next, nullptr, bLocked ? FName(TEXT("lock")) : FName(TEXT("unlock")));
}

void ABCBuildingDoor::UnlockDoor(AActor* By, bool bOpen)
{
	if (!HasAuthority() || State.Pose == EBCDoorPose::Broken)
	{
		return;
	}
	FBCDoorState Next = State;
	Next.bLocked = false;
	if (bOpen && Next.Pose == EBCDoorPose::Closed)
	{
		Next.Pose = OpenAwayFrom(By);
	}
	ChangeState(Next, By, FName(TEXT("unlock")));
}

bool ABCBuildingDoor::KickDoor(AActor* By, float Strength)
{
	if (!HasAuthority() || State.Pose != EBCDoorPose::Closed || IsStrong() || Setup.bSlides)
	{
		return false;
	}
	if (By && FVector::DistSquared(By->GetActorLocation(), GetActorLocation()) > FMath::Square(GMaxReach))
	{
		return false;
	}
	// An ordinary lock gives at the first kick, a stout one at the second. It used to take up to six, and nothing told of the ones between.
	Health -= BCDoorHealth(Setup.LockLevel) * (Setup.LockLevel > 1 && Strength < 0.9f ? 0.4f : 0.7f);
	FBCDoorState Next = State;
	if (!IsDoorLocked())
	{
		Next.Pose = OpenAwayFrom(By);
	}
	else if (Health <= BCDoorHealth(Setup.LockLevel) * 0.35f)
	{
		Next.Pose = EBCDoorPose::Broken;
		Next.bLocked = false;
	}
	else
	{
		// It holds, but everybody hears the blow.
		if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
		{
			static const FGameplayTag Struck = FGameplayTag::RequestGameplayTag(FName(TEXT("BC.Event.Building.DoorUsed")), false);
			Events->Broadcast(Struck, By, this, GetActorLocation(), FName(TEXT("kick")), static_cast<float>(Setup.Index));
		}
		return false;
	}
	ChangeState(Next, By, FName(TEXT("kick")));
	return true;
}

float ABCBuildingDoor::ReceiveCombatDamage(const FBCDamageInfo& Info)
{
	if (!HasAuthority() || Info.Amount <= 0.f || State.Pose == EBCDoorPose::Broken)
	{
		return 0.f;
	}
	// Steel shrugs off everything but dynamite.
	const bool bBlast = Info.Kind == EBCDamageKind::Explosion;
	const float Amount = IsStrong() ? (bBlast ? Info.Amount * 6.f : 0.f) : Info.Amount;
	Health -= Amount;
	if (Health > 0.f)
	{
		return Amount;
	}
	FBCDoorState Next = State;
	Next.bLocked = false;
	Next.Pose = IsStrong() ? OpenAwayFrom(Info.Instigator) : EBCDoorPose::Broken;
	Health = BCDoorHealth(Setup.LockLevel);
	ChangeState(Next, Info.Instigator, FName(TEXT("break")));
	return Amount;
}

void ABCBuildingDoor::OnSensorBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	const APawn* Person = Cast<APawn>(OtherActor);
	if (Person && Person->IsPlayerControlled() && Setup.bOutside && !GetWorldTimerManager().IsTimerActive(BlockTimer))
	{
		BlockedFor = 0;
		GetWorldTimerManager().SetTimer(BlockTimer, this, &ABCBuildingDoor::WatchCar, 1.f, true);
	}
	if (!Person || State.Pose != EBCDoorPose::Closed)
	{
		return;
	}
	// A player is looked at until they walk against it: they may only want to stand here.
	if (Person->IsPlayerControlled() || !LetThrough(Person))
	{
		// Without a mind yet, or it is locked just now: looked at again as long as they stand there.
		WatchWaiting();
	}
}

void ABCBuildingDoor::WatchCar()
{
	TArray<AActor*> People;
	Sensor->GetOverlappingActors(People, APawn::StaticClass());
	if (!People.ContainsByPredicate([](const AActor* One) { const APawn* Person = Cast<APawn>(One); return Person && Person->IsPlayerControlled(); }))
	{
		GetWorldTimerManager().ClearTimer(BlockTimer);
		return;
	}
	// The street is on the side that has no room.
	const FVector Out = GetActorForwardVector() * (Setup.RoomA.IsNone() || Setup.RoomA == TEXT("out") ? -1.0 : 1.0);
	TArray<FOverlapResult> Found;
	GetWorld()->OverlapMultiByObjectType(Found, GetActorLocation() + Out * 90.0 + FVector(0.0, 0.0, 90.0), GetActorQuat(), FCollisionObjectQueryParams(ECC_Vehicle), FCollisionShape::MakeBox(FVector(70.0, Setup.Width * 0.5, 60.0)));
	IBCVehicleInterface* Car = nullptr;
	for (const FOverlapResult& One : Found)
	{
		Car = Car ? Car : Cast<IBCVehicleInterface>(One.GetActor());
	}
	BlockedFor = Car ? BlockedFor + 1 : 0;
	if (BlockedFor >= 5)
	{
		// Nobody is shut in by a car. Each second another push, about a metre, until there is room.
		Car->PushAside(Out * 350.0);
	}
}

bool ABCBuildingDoor::LetThrough(const APawn* Person)
{
	// A lock that is always there keeps strangers out; the people of the house have the key. What was locked in the game stays shut for everybody.
	const bool bKey = !State.bLocked || (Setup.bLocked && Setup.LockLevel <= 1);
	if (!Person->GetController() || State.Pose != EBCDoorPose::Closed || !bKey || Setup.LockLevel >= 3)
	{
		return false;
	}
	FBCDoorState Next = State;
	Next.Pose = OpenAwayFrom(Person);
	ChangeState(Next, const_cast<APawn*>(Person), FName(TEXT("open")));
	GetWorldTimerManager().SetTimer(CloseTimer, this, &ABCBuildingDoor::CloseAfterPeople, 2.5f, true);
	return true;
}

void ABCBuildingDoor::WatchWaiting()
{
	if (HasAuthority() && !IsStrong())
	{
		GetWorldTimerManager().SetTimer(WaitTimer, this, &ABCBuildingDoor::LookForWaiting, 0.12f, true);
	}
}

void ABCBuildingDoor::LookForWaiting()
{
	TArray<AActor*> People;
	Sensor->GetOverlappingActors(People, APawn::StaticClass());
	bool bAnybody = false;
	for (AActor* One : People)
	{
		const ACharacter* Person = Cast<ACharacter>(One);
		if (!Person || State.Pose != EBCDoorPose::Closed)
		{
			continue;
		}
		bAnybody = true;
		// Only for those who want to walk: whoever stands beside a door does not open it all day.
		const UCharacterMovementComponent* Legs = Person->GetCharacterMovement();
		if (Person->IsPlayerControlled())
		{
			// An unlocked door opens for whoever walks into it. Not for somebody who sneaks: they use the key and choose the moment.
			const FVector Way = (GetActorLocation() - Person->GetActorLocation()).GetSafeNormal2D();
			const bool bWants = Legs && !Person->IsCrouched() && FVector::DotProduct(Legs->GetCurrentAcceleration().GetSafeNormal2D(), Way) > 0.6 && FVector::DistSquared2D(Person->GetActorLocation(), GetActorLocation()) < FMath::Square(110.0);
			if (bWants && !IsStrong() && CanOpen(Person) && UseDoor(One))
			{
				KeepOpenUntil = GetWorld()->GetTimeSeconds() + 0.8;
				bAnybody = false;
				break;
			}
			continue;
		}
		if (Legs && !Legs->GetCurrentAcceleration().IsNearlyZero(1.0) && LetThrough(Person))
		{
			bAnybody = false;
			break;
		}
	}
	if (!bAnybody)
	{
		GetWorldTimerManager().ClearTimer(WaitTimer);
	}
}

void ABCBuildingDoor::CloseAfterPeople()
{
	if (State.Pose == EBCDoorPose::Broken || State.Pose == EBCDoorPose::Closed)
	{
		GetWorldTimerManager().ClearTimer(CloseTimer);
		return;
	}
	TArray<AActor*> People;
	Sensor->GetOverlappingActors(People, APawn::StaticClass());
	if (People.Num() == 0)
	{
		GetWorldTimerManager().ClearTimer(CloseTimer);
		FBCDoorState Next = State;
		Next.Pose = EBCDoorPose::Closed;
		ChangeState(Next, nullptr, FName(TEXT("close")));
	}
}

// ---------------------------------------------------------------- every machine
void ABCBuildingDoor::OnRep_State()
{
	const bool bWasPredicting = bPredicting;
	bPredicting = false;
	if (!HasActorBegunPlay())
	{
		return; // BeginPlay shows the state at once: for a late joiner nothing swings.
	}
	GetWorldTimerManager().ClearTimer(PredictionTimer);
	if (ShownPose != State.Pose)
	{
		MoveTo(State.Pose, false);
		Announce(State.Pose == EBCDoorPose::Closed ? FName(TEXT("close")) : State.Pose == EBCDoorPose::Broken ? FName(TEXT("break")) : FName(TEXT("open")), nullptr);
	}
	else if (!bWasPredicting)
	{
		Announce(FName(TEXT("lock")), nullptr);
	}
}

void ABCBuildingDoor::PredictUse(const AActor* By)
{
	if (HasAuthority() || State.Pose == EBCDoorPose::Broken || bPredicting)
	{
		return;
	}
	if (State.Pose == EBCDoorPose::Closed && !CanOpen(By))
	{
		Announce(FName(TEXT("rattle")), nullptr);
		return;
	}
	bPredicting = true;
	const EBCDoorPose Pose = State.Pose == EBCDoorPose::Closed ? OpenAwayFrom(By) : EBCDoorPose::Closed;
	MoveTo(Pose, false);
	Announce(Pose == EBCDoorPose::Closed ? FName(TEXT("close")) : FName(TEXT("open")), nullptr);
	GetWorldTimerManager().SetTimer(PredictionTimer, this, &ABCBuildingDoor::EndPrediction, 1.f, false);
}

void ABCBuildingDoor::EndPrediction()
{
	bPredicting = false;
	if (ShownPose != State.Pose)
	{
		MoveTo(State.Pose, false);
	}
}

void ABCBuildingDoor::MoveTo(EBCDoorPose Pose, bool bInstant)
{
	ShownPose = Pose;
	Target = Pose == EBCDoorPose::Closed ? 0.f : Pose == EBCDoorPose::OpenA && !Setup.bSlides ? -1.f : 1.f;
	if (bInstant)
	{
		Swing = Target;
		PlaceLeaves();
		SetPawnsBlocked(Pose != EBCDoorPose::Broken);
		return;
	}
	// A moving door pushes nobody: people walk through it until it stands still.
	SetPawnsBlocked(false);
	SetActorTickEnabled(true);
}

void ABCBuildingDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Swing != Target)
	{
		Swing = FMath::FInterpConstantTo(Swing, Target, DeltaSeconds, 1.f / (IsStrong() ? GVaultSeconds : GSwingSeconds));
		PlaceLeaves();
		return;
	}
	if (ShownPose == EBCDoorPose::Broken)
	{
		SetActorTickEnabled(false);
	}
	else if (!IsAnyoneInTheWay())
	{
		SetPawnsBlocked(true);
		SetActorTickEnabled(false);
	}
}

void ABCBuildingDoor::PlaceLeaves()
{
	const float Eased = FMath::Sign(Swing) * FMath::InterpEaseInOut(0.f, 1.f, FMath::Abs(Swing), 1.8f);
	for (const FBCDoorLeaf& Leaf : Leaves)
	{
		if (!Leaf.Mesh)
		{
			continue;
		}
		FTransform At = Leaf.Closed;
		if (Setup.bSlides)
		{
			At.AddToTranslation(FVector(0.0, -Leaf.Side * Setup.Width * 0.95f * FMath::Abs(Eased), 0.0));
		}
		else
		{
			// Leaf at low Y with its panel towards +Y: a negative yaw brings the panel to +X, room B.
			FRotator Turn(0.f, -Leaf.Side * GOpenDegrees * Eased, 0.f);
			if (ShownPose == EBCDoorPose::Broken)
			{
				Turn.Roll = Leaf.Side * 7.f * FMath::Abs(Eased);
			}
			const FQuat Swung = Turn.Quaternion();
			At.SetRotation(Swung * Leaf.Closed.GetRotation());
			At.SetLocation(Leaf.Hinge + Swung.RotateVector(Leaf.Closed.GetLocation() - Leaf.Hinge));
		}
		Leaf.Mesh->SetRelativeTransform(At);
	}
}

void ABCBuildingDoor::SetPawnsBlocked(bool bBlocked)
{
	if (bPawnsBlocked == bBlocked)
	{
		return;
	}
	bPawnsBlocked = bBlocked;
	for (const FBCDoorLeaf& Leaf : Leaves)
	{
		if (Leaf.Mesh)
		{
			Leaf.Mesh->SetCollisionResponseToChannel(ECC_Pawn, bBlocked ? ECR_Block : ECR_Ignore);
		}
	}
}

bool ABCBuildingDoor::IsAnyoneInTheWay() const
{
	FCollisionObjectQueryParams Pawns;
	Pawns.AddObjectTypesToQuery(ECC_Pawn);
	FCollisionQueryParams Params(FName(TEXT("BCDoor")), false, this);
	for (const FBCDoorLeaf& Leaf : Leaves)
	{
		if (!Leaf.Mesh)
		{
			continue;
		}
		const FBox Box = Leaf.Mesh->CalcBounds(FTransform::Identity).GetBox();
		const FTransform At = Leaf.Mesh->GetComponentTransform();
		if (GetWorld()->OverlapAnyTestByObjectType(At.TransformPosition(Box.GetCenter()), At.GetRotation(), Pawns, FCollisionShape::MakeBox(Box.GetExtent() * At.GetScale3D().GetAbs()), Params))
		{
			return true;
		}
	}
	return false;
}

void ABCBuildingDoor::Announce(FName What, AActor* By) const
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		static const FGameplayTag Sound = FGameplayTag::RequestGameplayTag(FName(TEXT("BC.Event.BuildingFX.Door")), false);
		Events->Broadcast(Sound, By, const_cast<ABCBuildingDoor*>(this), GetActorLocation(), What, static_cast<float>(Setup.LockLevel));
	}
}

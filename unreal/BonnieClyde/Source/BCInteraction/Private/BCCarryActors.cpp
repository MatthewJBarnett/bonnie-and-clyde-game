#include "BCCarryActors.h"

#include "BCCollision.h"
#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCInteractionSettings.h"
#include "BCInteractionSubsystem.h"
#include "BCInteractionTags.h"
#include "BCSight.h"
#include "AnimationRuntime.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCAudioInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

namespace
{
	constexpr float ArcSeconds = 0.55f;

	float ServerTime(const AActor* Actor)
	{
		const AGameStateBase* State = Actor->GetWorld() ? Actor->GetWorld()->GetGameState() : nullptr;
		return State ? static_cast<float>(State->GetServerWorldTimeSeconds()) : 0.f;
	}

	UBCInteractionSubsystem* Service(const AActor* Actor)
	{
		return Actor->GetWorld() ? Actor->GetWorld()->GetSubsystem<UBCInteractionSubsystem>() : nullptr;
	}

	void Raise(const AActor* From, const FGameplayTag& Tag, AActor* Instigator, AActor* Target, const FVector& Where, FName Name, float Amount)
	{
		if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(From))
		{
			Events->Broadcast(Tag, Instigator, Target, Where, Name, Amount);
		}
	}

	void SetupTouch(USphereComponent* Touch, float Radius)
	{
		Touch->InitSphereRadius(Radius);
		Touch->SetCollisionProfileName(BCCollision::PickupProfile);
		// Only the prompt looks for it; it is moved by hand and never by physics.
		Touch->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Touch->SetCanEverAffectNavigation(false);
	}

	bool IsHelpless(const APawn* Pawn)
	{
		const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Pawn);
		const EBCCondition Condition = Combatant ? Combatant->GetCondition() : EBCCondition::Able;
		return Condition == EBCCondition::Dead || Condition == EBCCondition::Down || Condition == EBCCondition::KnockedOut;
	}
}

// ---------------------------------------------------------------- sack

ABCBag::ABCBag()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = true;
	SetNetUpdateFrequency(10.f);
	SetMinNetUpdateFrequency(1.f);
	SetNetCullDistanceSquared(FMath::Square(15000.f));

	Touch = CreateDefaultSubobject<USphereComponent>(TEXT("Touch"));
	SetupTouch(Touch, 28.f);
	RootComponent = Touch;
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Touch);
	Body->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
}

void ABCBag::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABCBag, Contents);
	DOREPLIFETIME(ABCBag, Holder);
	DOREPLIFETIME(ABCBag, Slot);
	DOREPLIFETIME(ABCBag, bHeld);
	DOREPLIFETIME(ABCBag, Drop);
}

void ABCBag::Setup(const FBCBagContents& InContents, AActor* InHolder)
{
	Contents = InContents;
	Holder = InHolder;
	// The crew sees where its money lies, wherever they are.
	bAlwaysRelevant = Contents.Job != 0;
	Drop.From = GetActorLocation();
	Drop.To = GetActorLocation();
	Drop.Start = ServerTime(this) - ArcSeconds;
}

void ABCBag::BeginPlay()
{
	Super::BeginPlay();
	if (UBCInteractionSubsystem* Interaction = Service(this))
	{
		Interaction->AddBag(this);
		Interaction->ApplyArt(Body, Contents.Cents > 0 ? FName(TEXT("money")) : FName(TEXT("crate")), FVector(46.f, 30.f, 34.f));
	}
	LastPlace = GetActorLocation();
	if (HasAuthority())
	{
		AActor* First = Holder;
		Holder = nullptr;
		if (First)
		{
			SetHolder(First);
		}
		else
		{
			Land(FVector::ZeroVector, nullptr);
		}
	}
	ApplyHolder();
}

void ABCBag::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UBCInteractionSubsystem* Interaction = Service(this))
	{
		Interaction->RemoveBag(this);
		if (HasAuthority() && Reason == EEndPlayReason::Destroyed && Holder)
		{
			AActor* Before = Holder;
			Holder = nullptr;
			Interaction->RefreshLoad(Before);
		}
	}
	Super::EndPlay(Reason);
}

void ABCBag::SetHolder(AActor* NewHolder)
{
	if (!HasAuthority() || bSpent || Holder == NewHolder)
	{
		return;
	}
	UBCInteractionSubsystem* Interaction = Service(this);
	AActor* Before = Holder;
	Holder = NewHolder;
	bHeld = NewHolder != nullptr;
	if (NewHolder && Interaction)
	{
		TArray<AActor*> Others;
		Interaction->GetCarried(NewHolder, Others);
		uint8 Free = 0;
		for (bool bSearching = true; bSearching;)
		{
			bSearching = false;
			for (const AActor* Other : Others)
			{
				const ABCBag* Bag = Cast<ABCBag>(Other);
				if (Bag && Bag != this && Bag->Slot == Free)
				{
					++Free;
					bSearching = true;
				}
			}
		}
		Slot = Free;
	}
	ApplyHolder();
	if (Interaction)
	{
		if (Before)
		{
			Interaction->RefreshLoad(Before);
		}
		if (NewHolder)
		{
			Interaction->RefreshLoad(NewHolder);
		}
	}
	ForceNetUpdate();
}

void ABCBag::AddToBag(const FBCBagContents& More)
{
	if (!HasAuthority() || bSpent)
	{
		return;
	}
	Contents.Cents += FMath::Max<int64>(0, More.Cents);
	for (const FBCItemStack& Stack : More.Items)
	{
		if (Stack.Count <= 0)
		{
			continue;
		}
		if (FBCItemStack* Have = Contents.Items.FindByPredicate([&Stack](const FBCItemStack& S) { return S.Item == Stack.Item; }))
		{
			Have->Count += Stack.Count;
		}
		else
		{
			Contents.Items.Add(Stack);
		}
	}
	Contents.Weight += FMath::Max(0.f, More.Weight);
	if (Contents.Job == 0)
	{
		Contents.Job = More.Job;
		Contents.Source = More.Source;
	}
	bAlwaysRelevant = Contents.Job != 0;
	if (UBCInteractionSubsystem* Interaction = Service(this))
	{
		Interaction->RefreshLoad(Holder);
	}
	ForceNetUpdate();
}

bool ABCBag::TakeBag(FBCBagContents& Out)
{
	if (!HasAuthority() || bSpent || IsActorBeingDestroyed())
	{
		return false;
	}
	bSpent = true;
	Out = Contents;
	Destroy();
	return true;
}

void ABCBag::DropBag(const FVector& Velocity)
{
	if (!HasAuthority() || bSpent)
	{
		return;
	}
	AActor* Before = Holder;
	const FVector From = IsValid(Before) ? Before->GetActorLocation() + FVector(0.f, 0.f, 20.f) : LastPlace;
	SetActorLocation(From, false, nullptr, ETeleportType::TeleportPhysics);
	Holder = nullptr;
	bHeld = false;
	Leaver = Before;
	Land(Velocity, Before);
	ApplyHolder();
	if (UBCInteractionSubsystem* Interaction = Service(this))
	{
		Interaction->RefreshLoad(Before);
	}
	Raise(this, BCInteractionTags::BagDropped, IsValid(Before) ? Before : nullptr, this, Drop.To, Contents.Source, static_cast<float>(Contents.Cents));
	ForceNetUpdate();
}

void ABCBag::Land(const FVector& Velocity, const AActor* Ignore)
{
	const FVector From = GetActorLocation();
	const UWorld* World = GetWorld();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCBagDrop), false, this);
	if (IsValid(Ignore))
	{
		Params.AddIgnoredActor(Ignore);
	}
	if (UBCInteractionSubsystem* Interaction = Service(this))
	{
		Interaction->IgnorePeople(Params, From, 1200.f);
	}
	// Along the throw to the first wall, then down.
	FVector Reach = From + FVector(Velocity.X, Velocity.Y, 0.f) * ArcSeconds;
	FHitResult Hit;
	if (!Reach.Equals(From, 1.f) && World->SweepSingleByChannel(Hit, From, Reach, FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(20.f), Params))
	{
		Reach = Hit.Location;
	}
	FVector To = Reach;
	if (World->LineTraceSingleByChannel(Hit, Reach + FVector(0.f, 0.f, 30.f), Reach - FVector(0.f, 0.f, 6000.f), ECC_WorldStatic, Params))
	{
		To = Hit.ImpactPoint + FVector(0.f, 0.f, 16.f);
	}
	else if (const UBCWorldMapBase* Map = UBCWorldMapBase::Get(this); Map && Map->IsReady())
	{
		// The ground here is not loaded on the server.
		To.Z = Map->GetGroundHeight(Reach.X, Reach.Y) + 16.f;
	}
	Drop.From = From;
	Drop.To = To;
	Drop.Start = ServerTime(this);
	Drop.Yaw = static_cast<uint8>(FMath::RandRange(0, 255));
}

void ABCBag::OnRep_Contents()
{
	bAlwaysRelevant = Contents.Job != 0;
}

void ABCBag::OnRep_Holder()
{
	ApplyHolder();
}

void ABCBag::ApplyHolder()
{
	if (!HasActorBegunPlay() && !IsActorBeginningPlay())
	{
		return;
	}
	if (IsValid(Holder))
	{
		Touch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		USceneComponent* Parent = Holder->GetRootComponent();
		FName Socket;
		// Behind the shoulders, then in front of the chest. In a car, on the floor behind the front seats.
		FTransform Offset(FRotator(0.f, 90.f, 0.f), FVector(-30.f, 0.f, 25.f));
		if (Cast<IBCVehicleInterface>(Holder.Get()))
		{
			Offset = FTransform(FRotator(0.f, Slot * 70.f, 0.f), FVector(-55.f - 34.f * (Slot / 3), -38.f + 38.f * (Slot % 3), 70.f));
		}
		else if (const ACharacter* Character = Cast<ACharacter>(Holder.Get()))
		{
			static const FName Back(TEXT("carry_back"));
			static const FName Arms(TEXT("carry_arms"));
			const FName Wanted = Slot == 0 ? Back : Arms;
			if (Character->GetMesh() && Character->GetMesh()->DoesSocketExist(Wanted))
			{
				Parent = Character->GetMesh();
				Socket = Wanted;
				Offset = FTransform(FVector(0.f, 0.f, 26.f * FMath::Max(0, Slot - 1)));
			}
			else
			{
				if (Slot > 0)
				{
					Offset = FTransform(FRotator(0.f, 90.f, 0.f), FVector(38.f, 0.f, 5.f + 26.f * (Slot - 1)));
				}
				// On the body, not on the capsule: it goes along with the back when they run and bend.
				const USkeletalMeshComponent* Skin = Character->GetMesh();
				const USkeletalMesh* Asset = Skin ? Skin->GetSkeletalMeshAsset() : nullptr;
				static const FName ChestBone(TEXT("chest"));
				const int32 Bone = Asset ? Asset->GetRefSkeleton().FindBoneIndex(ChestBone) : INDEX_NONE;
				if (Bone != INDEX_NONE)
				{
					const FTransform Stands(Character->GetBaseRotationOffset(), Character->GetBaseTranslationOffset());
					Offset = Offset.GetRelativeTransform(Stands).GetRelativeTransform(FAnimationRuntime::GetComponentSpaceTransformRefPose(Asset->GetRefSkeleton(), Bone));
					Parent = Character->GetMesh();
					Socket = ChestBone;
				}
			}
		}
		if (Parent)
		{
			AttachToComponent(Parent, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Socket);
			SetActorRelativeTransform(Offset);
		}
		if (!bWasHeld)
		{
			bWasHeld = true;
			Raise(this, BCInteractionTags::FXBag, Holder, this, GetActorLocation(), Contents.Source, 1.f);
		}
		bLanded = false;
		SetActorTickEnabled(true);
		return;
	}

	if (GetAttachParentActor())
	{
		DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	}
	// Held by somebody too far away for this machine to know.
	SetActorHiddenInGame(bHeld);
	Touch->SetCollisionEnabled(bHeld ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
	bLanded = false;
	SetActorTickEnabled(true);
}

void ABCBag::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Holder)
	{
		// Under the seat while its bearer sits in a car.
		const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Holder.Get());
		const bool bHide = Person && Person->GetSeat().Vehicle != nullptr;
		if (bHide != IsHidden())
		{
			SetActorHiddenInGame(bHide);
		}
	}
	else if (!bLanded && !bHeld)
	{
		const float Alpha = FMath::Clamp((ServerTime(this) - Drop.Start) / ArcSeconds, 0.f, 1.f);
		FVector Place = FMath::Lerp(FVector(Drop.From), FVector(Drop.To), Alpha);
		Place.Z = FMath::Lerp(Drop.From.Z, Drop.To.Z, FMath::Square(Alpha));
		SetActorLocationAndRotation(Place, FRotator(0.f, Drop.Yaw * 360.f / 256.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
		if (Alpha >= 1.f)
		{
			bLanded = true;
			if (bWasHeld)
			{
				bWasHeld = false;
				Raise(this, BCInteractionTags::FXBag, nullptr, this, Place, Contents.Source, 0.f);
			}
			if (!HasAuthority())
			{
				SetActorTickEnabled(false);
			}
		}
	}

	if (HasAuthority() && (CheckIn -= DeltaSeconds) <= 0.f)
	{
		CheckIn = 0.2f;
		ServerCheck();
	}
}

void ABCBag::ServerCheck()
{
	if (!bHeld)
	{
		if (bLanded)
		{
			LookForFeet();
		}
		return;
	}
	// The bearer left the game, or the car blew up: the money stays where it was last seen.
	if (!IsValid(Holder) || Holder->IsActorBeingDestroyed())
	{
		DropBag(FVector::ZeroVector);
		return;
	}
	LastPlace = Holder->GetActorLocation();
	const APawn* Pawn = Cast<APawn>(Holder.Get());
	if (Pawn && IsHelpless(Pawn))
	{
		DropBag(FVector::ZeroVector);
		return;
	}
	FBCVehicleReadout Readout;
	if (const IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Holder.Get()))
	{
		Vehicle->GetReadout(Readout);
		if (Readout.bWrecked)
		{
			// Paper burns.
			if (Readout.bBurning)
			{
				Contents.Cents = Contents.Cents * 7 / 10;
			}
			DropBag(Holder->GetActorRightVector() * 450.f);
		}
	}
}

void ABCBag::OnInteractHold(APawn* By, FName Action, bool bHolding)
{
	Reacher = bHolding ? By : nullptr;
}

void ABCBag::LookForFeet()
{
	const UBCInteractionSubsystem* Hands = Service(this);
	if (!Hands)
	{
		return;
	}
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APawn* Person = It->Get() ? It->Get()->GetPawn() : nullptr;
		const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person);
		if (!Character || Character->GetSeat().Vehicle)
		{
			continue;
		}
		const FVector Way = Person->GetActorLocation() - GetActorLocation();
		if (Person == Leaver.Get())
		{
			Leaver = Way.SizeSquared2D() > FMath::Square(200.0) ? nullptr : Leaver;
			continue;
		}
		if (Person == Reacher.Get() || Way.SizeSquared2D() > FMath::Square(90.0) || FMath::Abs(Way.Z) > 160.0)
		{
			continue;
		}
		// Only when the sack itself is what the button would give: money that can be shared out here is shared out.
		FBCInteractTarget Target;
		Target.Actor = this;
		TArray<FBCInteractOption> Options;
		Hands->BuildOptions(Target, Person, Options);
		FText Unused;
		if (!Options.IsEmpty() && Options[0].Action == TEXT("take_bag") && Options[0].Refusal.IsEmpty() && OnInteract(Person, TEXT("take_bag"), 0, Unused))
		{
			return;
		}
	}
}

FText ABCBag::GetInteractName() const
{
	if (Contents.Cents <= 0)
	{
		return FText::FromString(TEXT("Sack"));
	}
	return FText::FromString(FString::Printf(TEXT("Sack, $%lld"), Contents.Cents / 100));
}

void ABCBag::GetInteractOptions(const APawn* By, TArray<FBCInteractOption>& Out) const
{
	if (bHeld || !By)
	{
		return;
	}
	FBCInteractOption& Take = Out.AddDefaulted_GetRef();
	Take.Action = TEXT("take_bag");
	Take.Label = FText::FromString(TEXT("Take sack"));
	Take.Clip = TEXT("pickup");
	Take.Range = 190.f;
	const UBCInteractionSubsystem* Interaction = Service(this);
	if (Interaction && !Interaction->CanTakeBag(By, Contents.Weight))
	{
		Take.Refusal = FText::FromString(TEXT("You can't carry any more"));
	}
}

bool ABCBag::OnInteract(APawn* By, FName Action, int32 Payload, FText& OutMessage)
{
	const UBCInteractionSubsystem* Interaction = Service(this);
	if (bHeld || bSpent || !Interaction || !Interaction->CanTakeBag(By, Contents.Weight))
	{
		return false;
	}
	SetHolder(By);
	Raise(this, BCInteractionTags::BagTaken, By, this, GetActorLocation(), Contents.Source, static_cast<float>(Contents.Cents));
	return true;
}

// ---------------------------------------------------------------- pickup

ABCPickup::ABCPickup()
{
	bReplicates = true;
	// Only while it flies.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	SetNetUpdateFrequency(2.f);
	SetNetCullDistanceSquared(FMath::Square(6000.f));
	NetDormancy = DORM_DormantAll;

	Touch = CreateDefaultSubobject<USphereComponent>(TEXT("Touch"));
	SetupTouch(Touch, 18.f);
	RootComponent = Touch;
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Touch);
	Body->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
}

void ABCPickup::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABCPickup, PickupId);
	DOREPLIFETIME(ABCPickup, Item);
	DOREPLIFETIME(ABCPickup, Count);
	DOREPLIFETIME(ABCPickup, Label);
	DOREPLIFETIME(ABCPickup, ThrownAt);
	DOREPLIFETIME(ABCPickup, Thrower);
}

namespace BCThrown
{
	/** Seconds of the clips throw_wallet and throw_purse from the thing in the hand (0.55) to the open hand (0.92), and of the flight. */
	constexpr float InHand = 0.37f;
	constexpr float Flight = 0.33f;
	/** Then it lies there for a moment before anybody can have it. */
	constexpr float Lies = 0.15f;
}

void ABCPickup::LifeSpanExpired()
{
	if (HasAuthority() && BCSight::IsSeen(GetWorld(), GetActorLocation()))
	{
		// Not before the eyes of a player.
		SetLifeSpan(5.f);
		return;
	}
	Super::LifeSpanExpired();
}

void ABCPickup::ThrowFrom(AActor* InThrower)
{
	Thrower = InThrower;
	ThrownAt = ServerTime(InThrower);
}

bool ABCPickup::IsInTheAir() const
{
	return ServerTime(this) - ThrownAt < BCThrown::InHand + BCThrown::Flight;
}

void ABCPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Age = ServerTime(this) - ThrownAt;
	if (Age >= BCThrown::InHand + BCThrown::Flight)
	{
		Body->SetRelativeLocation(BodyRest);
		SetActorTickEnabled(false);
		if (UBCAudioServiceBase* Audio = UBCAudioServiceBase::Get(this))
		{
			Audio->PlayAt(TEXT("wallet_drop"), GetActorLocation());
		}
		return;
	}
	if (Age < BCThrown::InHand || HandPlace.IsZero())
	{
		const ACharacter* Person = Cast<ACharacter>(Thrower.Get());
		const USkeletalMeshComponent* Mesh = Person ? Person->GetMesh() : nullptr;
		if (Mesh && Mesh->DoesSocketExist(TEXT("hand_r")))
		{
			// In the palm: half the way to the middle finger.
			const FVector Hand = Mesh->GetSocketLocation(TEXT("hand_r"));
			HandPlace = Mesh->DoesSocketExist(TEXT("finger2_r")) ? (Hand + Mesh->GetSocketLocation(TEXT("finger2_r"))) * 0.5 : Hand;
		}
		else if (HandPlace.IsZero())
		{
			HandPlace = Person ? Person->GetActorLocation() + Person->GetActorForwardVector() * 45.0 : GetActorLocation();
		}
	}
	const double Share = FMath::Clamp((Age - BCThrown::InHand) / BCThrown::Flight, 0.f, 1.f);
	const FVector Place = FMath::Lerp(HandPlace, GetActorLocation(), Share) + FVector(0.0, 0.0, FMath::Sin(Share * UE_DOUBLE_PI) * 22.0);
	Body->SetWorldLocation(Place + BodyRest);
}

void ABCPickup::Setup(FName InId, FName InItem, int32 InCount, const FText& InLabel)
{
	PickupId = InId;
	Item = InItem;
	Count = FMath::Max(1, InCount);
	Label = InLabel;
}

void ABCPickup::BeginPlay()
{
	Super::BeginPlay();
	OnRep_Item();
	const bool bFlies = IsInTheAir();
	if (bFlies)
	{
		BodyRest = Body->GetRelativeLocation();
		SetActorTickEnabled(true);
		Tick(0.f);
	}
	if (UBCAudioServiceBase* Audio = !bFlies && Item.IsNone() && PickupId.IsNone() && GetWorld()->GetTimeSeconds() > 5.0 ? UBCAudioServiceBase::Get(this) : nullptr)
	{
		// Somebody has thrown it down. What lies there since before is too far away to be heard when it appears.
		Audio->PlayAt(TEXT("wallet_drop"), GetActorLocation());
	}
	if (HasAuthority() && PickupId.IsNone())
	{
		// A moment on the ground first, so that one sees it fall.
		GetWorldTimerManager().SetTimer(TouchTimer, this, &ABCPickup::LetTouch, bFlies ? BCThrown::InHand + BCThrown::Flight + BCThrown::Lies : 0.5f, false);
	}
}

void ABCPickup::LetTouch()
{
	// The capsules of people do not feel the channel "Pickup".
	Touch->SetCollisionObjectType(ECC_WorldDynamic);
	Touch->OnComponentBeginOverlap.AddDynamic(this, &ABCPickup::OnTouched);
	Touch->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Touch->SetGenerateOverlapEvents(true);
	// Last: whoever stands there already is found by this.
	Touch->SetSphereRadius(60.f, true);
}

void ABCPickup::OnTouched(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	APawn* Person = Cast<APawn>(OtherActor);
	if (Person && Person->GetPlayerState() && !IsHelpless(Person))
	{
		FText Unused;
		OnInteract(Person, TEXT("take"), 0, Unused);
	}
}

void ABCPickup::OnRep_Item()
{
	if (const UBCInteractionSubsystem* Interaction = Service(this))
	{
		Interaction->ApplyArt(Body, Item.IsNone() ? FName(TEXT("bills")) : Item, FVector(18.f, 12.f, 8.f));
	}
}

void ABCPickup::GetInteractOptions(const APawn* By, TArray<FBCInteractOption>& Out) const
{
	if (IsInTheAir() || (Item.IsNone() && PickupId.IsNone()))
	{
		// Money is taken by walking over it.
		return;
	}
	FBCInteractOption& Take = Out.AddDefaulted_GetRef();
	Take.Action = TEXT("take");
	Take.Label = FText::FromString(TEXT("Take"));
	Take.Clip = TEXT("pickup");
	Take.Range = 180.f;
}

bool ABCPickup::OnInteract(APawn* By, FName Action, int32 Payload, FText& OutMessage)
{
	if (bTaken || !By || IsInTheAir())
	{
		return false;
	}
	ABCPlayerState* Player = By->GetPlayerState<ABCPlayerState>();
	IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this);
	const bool bGiven = Item.IsNone() ? Player && Player->AddMoney(Count) : Economy && Economy->GiveItem(Player, Item, Count);
	if (!bGiven)
	{
		OutMessage = FText::FromString(TEXT("You can't carry that"));
		return false;
	}
	bTaken = true;
	Raise(this, BCInteractionTags::Pickup, By, this, GetActorLocation(), PickupId.IsNone() ? Item : PickupId, static_cast<float>(Count));
	Destroy();
	return true;
}

// ---------------------------------------------------------------- prompt without a thing

ABCPromptPoint::ABCPromptPoint()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = false;
	SetNetUpdateFrequency(2.f);
	SetNetCullDistanceSquared(FMath::Square(8000.f));
	Touch = CreateDefaultSubobject<USphereComponent>(TEXT("Touch"));
	SetupTouch(Touch, 40.f);
	RootComponent = Touch;
}

void ABCPromptPoint::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABCPromptPoint, PromptId);
	DOREPLIFETIME(ABCPromptPoint, Label);
	DOREPLIFETIME(ABCPromptPoint, Hold);
	DOREPLIFETIME(ABCPromptPoint, Range);
}

void ABCPromptPoint::Setup(FName InId, const FText& InLabel, float InHold, float InRange)
{
	PromptId = InId;
	Label = InLabel;
	Hold = FMath::Max(0.f, InHold);
	Range = InRange > 0.f ? InRange : 220.f;
}

void ABCPromptPoint::GetInteractOptions(const APawn* By, TArray<FBCInteractOption>& Out) const
{
	FBCInteractOption& Use = Out.AddDefaulted_GetRef();
	Use.Action = TEXT("use_prompt");
	Use.Label = Label;
	Use.Hold = Hold;
	Use.Range = Range;
	Use.Clip = TEXT("use");
	Use.Order = -10;
}

bool ABCPromptPoint::OnInteract(APawn* By, FName Action, int32 Payload, FText& OutMessage)
{
	Raise(this, BCInteractionTags::Used, By, this, GetActorLocation(), PromptId, 0.f);
	return true;
}

// ---------------------------------------------------------------- carrying somebody

ABCBodyCarry::ABCBodyCarry()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	PrimaryActorTick.bCanEverTick = true;
	SetNetUpdateFrequency(5.f);
}

void ABCBodyCarry::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABCBodyCarry, Carrier);
	DOREPLIFETIME(ABCBodyCarry, Person);
}

void ABCBodyCarry::Setup(APawn* InCarrier, APawn* InPerson)
{
	Carrier = InCarrier;
	Person = InPerson;
}

void ABCBodyCarry::BeginPlay()
{
	Super::BeginPlay();
	if (UBCInteractionSubsystem* Interaction = Service(this))
	{
		Interaction->AddBody(this);
	}
	Lift();
}

void ABCBodyCarry::OnRep_People()
{
	Lift();
}

void ABCBodyCarry::Lift()
{
	if (bLifted || !IsValid(Carrier) || !IsValid(Person) || (!HasActorBegunPlay() && !IsActorBeginningPlay()))
	{
		return;
	}
	bLifted = true;
	LastPlace = Carrier->GetActorLocation();
	if (IBCCharacterInterface* Member = Cast<IBCCharacterInterface>(Person.Get()))
	{
		// Players and partners know how to be attached to something, and replicate it themselves.
		if (HasAuthority())
		{
			FBCSeat Seat;
			Seat.Vehicle = Carrier;
			Seat.Offset = FVector(28.f, 18.f, 45.f);
			Seat.Pose = EBCSeatPose::Chair;
			Member->EnterSeat(Seat);
		}
		return;
	}
	ACharacter* Body = Cast<ACharacter>(Person.Get());
	if (!Body)
	{
		return;
	}
	USkeletalMeshComponent* Mesh = Body->GetMesh();
	Mesh->SetAllBodiesSimulatePhysics(false);
	Mesh->SetSimulatePhysics(false);
	Mesh->SetPhysicsBlendWeight(0.f);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->AttachToComponent(Body->GetCapsuleComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	Mesh->SetRelativeLocationAndRotation(Body->GetBaseTranslationOffset(), Body->GetBaseRotationOffset());
	Body->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->GetCharacterMovement()->StopMovementImmediately();
	Body->GetCharacterMovement()->DisableMovement();
	Body->AttachToComponent(Carrier->GetRootComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	// Face down across the right shoulder.
	Body->SetActorRelativeLocation(FVector(10.f, 26.f, 62.f));
	Body->SetActorRelativeRotation(FRotator(-80.f, 0.f, 0.f));
}

void ABCBodyCarry::PutDown()
{
	if (!bLifted)
	{
		return;
	}
	bLifted = false;
	if (!IsValid(Person) || Person->IsActorBeingDestroyed())
	{
		return;
	}
	const FVector Forward = IsValid(Carrier) ? Carrier->GetActorForwardVector() : FVector::ForwardVector;
	const FVector Place = LastPlace + Forward * 75.f;
	const FRotator Facing(0.f, Forward.Rotation().Yaw, 0.f);
	if (IBCCharacterInterface* Member = Cast<IBCCharacterInterface>(Person.Get()))
	{
		if (HasAuthority() && Member->GetSeat().Vehicle == Carrier)
		{
			Member->LeaveSeat(Place, Facing);
		}
		return;
	}
	ACharacter* Body = Cast<ACharacter>(Person.Get());
	if (!Body)
	{
		return;
	}
	Body->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Body->SetActorLocationAndRotation(Place, Facing, false, nullptr, ETeleportType::TeleportPhysics);
	Body->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	USkeletalMeshComponent* Mesh = Body->GetMesh();
	if (IsHelpless(Body))
	{
		Mesh->SetCollisionProfileName(TEXT("Ragdoll"));
		Mesh->SetAllBodiesSimulatePhysics(true);
		Mesh->SetSimulatePhysics(true);
		Mesh->SetPhysicsBlendWeight(1.f);
		Mesh->WakeAllRigidBodies();
	}
	else
	{
		Mesh->SetCollisionProfileName(BCCollision::CharacterMesh);
		Body->GetCapsuleComponent()->SetCollisionProfileName(BCCollision::CharacterCapsule);
		Body->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	}
}

void ABCBodyCarry::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Lift();
	if (IsValid(Carrier))
	{
		LastPlace = Carrier->GetActorLocation();
	}
	if (!HasAuthority() || (CheckIn -= DeltaSeconds) > 0.f)
	{
		return;
	}
	CheckIn = 0.15f;
	const IBCCharacterInterface* Bearer = Cast<IBCCharacterInterface>(Carrier.Get());
	// Back on their feet, or the bearer cannot go on.
	if (!IsValid(Carrier) || !IsValid(Person) || !IsHelpless(Person) || IsHelpless(Carrier) || (Bearer && Bearer->GetSeat().Vehicle))
	{
		Destroy();
	}
}

void ABCBodyCarry::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Reason == EEndPlayReason::Destroyed)
	{
		PutDown();
	}
	if (UBCInteractionSubsystem* Interaction = Service(this))
	{
		Interaction->RemoveBody(this);
		if (HasAuthority() && Reason == EEndPlayReason::Destroyed)
		{
			Interaction->RefreshLoad(Carrier);
			Raise(this, BCInteractionTags::BodyLifted, IsValid(Carrier) ? Carrier.Get() : nullptr, IsValid(Person) ? Person.Get() : nullptr, LastPlace, NAME_None, 0.f);
		}
	}
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------- chair

ABCSeatAnchor::ABCSeatAnchor()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.2f;
	SetNetUpdateFrequency(1.f);
	SetReplicatingMovement(true);
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
}

void ABCSeatAnchor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority())
	{
		return;
	}
	Age += DeltaSeconds;
	const APawn* Pawn = Sitter.Get();
	const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn);
	if (Age > 1.f && (!Person || Person->GetSeat().Vehicle != this))
	{
		Destroy();
	}
}

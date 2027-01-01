#include "BCCharacter.h"

#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/PoseSnapshot.h"
#include "BCAnimInstance.h"
#include "BCAppearanceComponent.h"
#include "BCCharacterSettings.h"
#include "BCCharacterTags.h"
#include "BCCharacterTools.h"
#include "BCCollision.h"
#include "BCDataSubsystem.h"
#include "BCEventSubsystem.h"
#include "BCFaceComponent.h"
#include "BCGameUserSettings.h"
#include "BCGroundRescue.h"
#include "BCWholeWorld.h"
#include "BCLog.h"
#include "BCPair.h"
#include "BCPartyComponent.h"
#include "BCPlayerCameraManager.h"
#include "BCPlayerController.h"
#include "BCTestMap.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCAudioInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "MotionWarpingComponent.h"
#include "BCCarClips.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "PhysicsEngine/PhysicalAnimationComponent.h"
#include "PhysicsEngine/PhysicsAsset.h"

namespace
{
	/** One scene for two, assets-src/people/acts.py. */
	const FName HelpUp(TEXT("help_up"));
	const FName HelpedUp(TEXT("helped_up"));

	const FName HipsBone(TEXT("hips"));
	const FName SpineBone(TEXT("spine"));
	const FName ChestBone(TEXT("chest"));
	const FName NeckBone(TEXT("neck"));
	const FName FullBodySlot(TEXT("DefaultSlot"));
	const FName UpperBodySlot(TEXT("UpperBody"));
	const FName WarpTarget(TEXT("Target"));
	/** The last hand's breadth to the door point, and the turn to the car. */
	constexpr float DoorSeconds = 0.25f;
	/** From one place to another without a clip, as onto the bed of a truck. */
	constexpr float SlipSeconds = 0.4f;

	uint8 AngleToByte(double Degrees)
	{
		return static_cast<uint8>(FMath::RoundToInt32(FRotator::ClampAxis(Degrees) * 256.0 / 360.0) & 255);
	}

	float ByteToAngle(uint8 Value)
	{
		return FRotator3f::NormalizeAxis(Value * 360.f / 256.f);
	}

	const TCHAR* TraverseName(EBCTraverse Kind)
	{
		switch (Kind)
		{
		case EBCTraverse::Vault: return TEXT("vault");
		case EBCTraverse::Step: return TEXT("step");
		case EBCTraverse::Climb: return TEXT("climb");
		case EBCTraverse::Slide: return TEXT("slide");
		default: return TEXT("none");
		}
	}
}

ABCCharacter::ABCCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UBCCharacterMovement>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetNetUpdateFrequency(30.f);
	SetMinNetUpdateFrequency(5.f);
	SetNetCullDistanceSquared(FMath::Square(18000.f));
	NetPriority = 2.5f;

	BCMovement = Cast<UBCCharacterMovement>(GetCharacterMovement());

	GetCapsuleComponent()->InitCapsuleSize(33.f, 89.f);
	bUseControllerRotationYaw = false;
	JumpMaxHoldTime = 0.f;
	BaseEyeHeight = 72.f;
	CrouchedEyeHeight = 42.f;

	USkeletalMeshComponent* Body = GetMesh();
	Body->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -90.f), FRotator(0.f, UBCCharacterSettings::Get().MeshYaw, 0.f));
	Body->SetAnimInstanceClass(UBCAnimInstance::StaticClass());
	Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickMontagesWhenNotRendered;
	Body->bEnableUpdateRateOptimizations = true;
	Body->SetCollisionProfileName(BCCollision::CharacterMesh);
	GetCapsuleComponent()->SetCollisionProfileName(BCCollision::CharacterCapsule);
	// Friends can be helped up and handed things also while their body is only a stand-in.
	GetCapsuleComponent()->SetCollisionResponseToChannel(BCCollision::Interaction, ECR_Block);

	Appearance = CreateDefaultSubobject<UBCAppearanceComponent>(TEXT("Appearance"));
	Face = CreateDefaultSubobject<UBCFaceComponent>(TEXT("Face"));
	MotionWarping = CreateDefaultSubobject<UMotionWarpingComponent>(TEXT("MotionWarping"));
	PhysicalAnimation = CreateDefaultSubobject<UPhysicalAnimationComponent>(TEXT("PhysicalAnimation"));
}

void ABCCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCCharacter, Look, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCCharacter, Seat, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCCharacter, SeatExit, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCCharacter, ClipRep, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCCharacter, Knock, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCCharacter, Down, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCCharacter, GazeTarget, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCCharacter, Emotion, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCCharacter, HoldStance, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCCharacter, SpeedScaleRep, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCCharacter, bLocked, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCCharacter, CarWalk, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCCharacter, Helpless, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCCharacter, Dragging, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCCharacter, bPlayerSide, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCCharacter, bFreeVault, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCCharacter, bLimps, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCCharacter, bHoldForGround, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCCharacter, bHoldNear, Params);

	Params.Condition = COND_SkipOwner;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCCharacter, PoseRep, Params);
}

void ABCCharacter::PreInitializeComponents()
{
	Super::PreInitializeComponents();
	BCMovement = Cast<UBCCharacterMovement>(GetCharacterMovement());
}

void ABCCharacter::BeginPlay()
{
	Super::BeginPlay();
	PhysicalAnimation->SetSkeletalMeshComponent(GetMesh());
	if (UBCGameUserSettings* Settings = HasAuthority() && GetNetMode() != NM_DedicatedServer ? UBCGameUserSettings::Get() : nullptr)
	{
		Settings->OnGraphicsChanged.AddUObject(this, &ABCCharacter::OnGraphicsChanged);
	}
	if (!Look.CastId.IsNone())
	{
		OnRep_Look();
	}
	// Properties that arrived before BeginPlay
	if (Seat.Vehicle)
	{
		ApplySeat();
	}
	if (bHoldForGround)
	{
		OnRep_HoldForGround();
	}
}

const FBCPlayStyle& ABCCharacter::GetStyle() const
{
	static const FBCPlayStyle Ordinary;
	UBCPlayStyleSubsystem* Styles = UBCPlayStyleSubsystem::Get(this);
	return Styles && !Look.CastId.IsNone() ? Styles->GetStyle(Look.CastId) : Ordinary;
}

IBCCombatantInterface* ABCCharacter::GetCombatant() const
{
	if (!CombatComponent.IsValid())
	{
		CombatComponent = FindComponentByInterface(UBCCombatantInterface::StaticClass());
	}
	return Cast<IBCCombatantInterface>(CombatComponent.Get());
}

UBCAnimInstance* ABCCharacter::GetBCAnim() const
{
	return GetMesh() ? Cast<UBCAnimInstance>(GetMesh()->GetAnimInstance()) : nullptr;
}

float ABCCharacter::GetServerTime() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	return State ? static_cast<float>(State->GetServerWorldTimeSeconds()) : (World ? static_cast<float>(World->GetTimeSeconds()) : 0.f);
}

void ABCCharacter::RaiseEvent(const FGameplayTag& Tag, AActor* EventInstigator, AActor* Target, FName Name, float Amount) const
{
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		Events->Broadcast(Tag, EventInstigator, Target, GetActorLocation(), Name, Amount);
	}
}

// ---------------------------------------------------------------- every frame

void ABCCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ResolveSeat();
	WatchCondition();
	TickBoard(DeltaSeconds);
	TickHelpless(DeltaSeconds);
	LetFriendsPass(DeltaSeconds);

	if (HasAuthority())
	{
		ServerTick(DeltaSeconds);
	}
	TickGroundHold();
	TickStep();
	TickCarWalk();

	const bool bWantRagdoll = !ActiveSeat.Vehicle && GetMesh()->GetSkeletalMeshAsset()
		&& (Condition == EBCCondition::Dead || Condition == EBCCondition::KnockedOut || GetServerTime() < Knock.Until || GetWorld()->GetTimeSeconds() < LimpUntil);
	if (bWantRagdoll && !bRagdoll)
	{
		const bool bBlow = GetWorld()->GetTimeSeconds() - LastBlowTime < 0.6;
		// The way they ran, and the way the last blow went.
		StartRagdoll(GetVelocity(), bBlow ? LastBlow * 120.0 : FVector::ZeroVector, BCFall::PlaceOf(*GetMesh(), bBlow ? LastPart : EBCBodyPart::Torso, LastBlow), EBCFallHow::Bullet);
	}
	else if (!bWantRagdoll && bRagdoll)
	{
		StopRagdoll();
	}
	if (bRagdoll)
	{
		TickRagdoll(DeltaSeconds);
	}
	TickHitPhysics(DeltaSeconds);
	LiftOntoLand();
	WatchFooting(DeltaSeconds);

	if (IsLocallyControlled() && BCMovement->IsBCMode(EBCMoveMode::Cover))
	{
		// Low cover needs a low body; stand to shoot over it.
		const bool bLow = BCMovement->State.bLowCover && !BCMovement->bWantsAim;
		if (bLow != BCMovement->bWantsToCrouch)
		{
			BCMovement->bWantsToCrouch = bLow;
		}
	}
}

void ABCCharacter::LetFriendsPass(float DeltaSeconds)
{
	PassWait -= DeltaSeconds;
	if (PassWait > 0.f || !IsPlayerSide())
	{
		return;
	}
	// Six people and one door: nobody of the crew is a wall for the others. Every machine does the same, so that no step is corrected.
	PassWait = 1.f;
	for (TActorIterator<ABCCharacter> It(GetWorld()); It; ++It)
	{
		if (*It != this && It->IsPlayerSide())
		{
			GetCapsuleComponent()->IgnoreActorWhenMoving(*It, true);
		}
	}
}

void ABCCharacter::ServerTick(float DeltaSeconds)
{
	WritePoseRep();
	TickDown();
	if (CarWalk.Vehicle && (!IsValid(CarWalk.Vehicle) || GetServerTime() - CarWalkSince > 14.f || Condition != EBCCondition::Able))
	{
		StopWalkToCar();
	}
	if (WarpUntil > 0.f && !Seat.Vehicle && (!ClipRep.bWarp || ClipRep.Clip.IsNone() || GetServerTime() > WarpUntil))
	{
		WarpUntil = 0.f;
		BCMovement->bIgnoreClientMovementErrorChecksAndCorrection = false;
	}
	if ((ClipRep.Clip == HelpUp || ClipRep.Clip == HelpedUp) && !IsStandingUpWith() && GetVelocity().SizeSquared2D() > FMath::Square(40.0))
	{
		// On their feet and off: the rest of the clip is for people who stay.
		StopClip(ClipRep.Clip);
	}
	if (Board.bActive && !Board.bLeaving && !bLocked && !Seat.Vehicle)
	{
		// The car no longer holds them at the door and they do not sit either: called off.
		StopClip(ClipRep.Clip);
	}

	IBCCombatantInterface* Combatant = GetCombatant();
	if (!Combatant)
	{
		return;
	}

	if (SpecialEnds > 0.0 && (GetWorld()->GetTimeSeconds() > SpecialEnds || Condition != EBCCondition::Able))
	{
		EndSpecial();
	}

	if (!bArmedOnce && bPlayerSide)
	{
		bArmedOnce = true;
		TArray<FBCLoadoutEntry> Carried;
		Combatant->GetLoadout(Carried);
		if (Carried.IsEmpty())
		{
			for (const TPair<FName, int32>& Weapon : UBCCharacterSettings::Get().StartWeapons)
			{
				Combatant->GiveWeapon(Weapon.Key, Weapon.Value, true);
			}
			Combatant->SetHolstered(true);
		}
	}

	if (!bCarrying)
	{
		const EBCHoldStance Stance = StanceForWeapon();
		if (Stance != HoldStance)
		{
			HoldStance = Stance;
			MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, HoldStance, this);
		}
	}

	// A minute without trouble gets the breath back, not the blood: only up to 60.
	const float Health = Combatant->GetHealth();
	SinceHurt = Health < LastHealth - 0.01f ? 0.f : SinceHurt + DeltaSeconds;
	if (bPlayerSide && Condition == EBCCondition::Able && SinceHurt > 7.f && Health < 60.f && BCMovement->State.Breath > 10.f)
	{
		Combatant->Heal(FMath::Min(4.f * GetStyleMod(TEXT("healing")) * DeltaSeconds, 60.f - Health));
	}
	LastHealth = Combatant->GetHealth();

	if (BCMovement->IsBCMode(EBCMoveMode::Swim) && BCMovement->State.Breath <= 0.f)
	{
		DrownTimer += DeltaSeconds;
		if (DrownTimer > 1.f)
		{
			DrownTimer = 0.f;
			FBCDamageInfo Info;
			Info.Amount = 9.f;
			Info.Kind = EBCDamageKind::Gas;
			Info.Weapon = TEXT("water");
			Info.Location = GetActorLocation();
			Combatant->ReceiveDamage(Info);
		}
	}
}

EBCHoldStance ABCCharacter::StanceForWeapon() const
{
	const IBCCombatantInterface* Combatant = GetCombatant();
	if (!Combatant || Combatant->IsHolstered())
	{
		return EBCHoldStance::None;
	}
	return StanceOf(Combatant->GetEquipped());
}

EBCHoldStance ABCCharacter::StanceOf(FName Weapon)
{
	static const FName Fists(TEXT("fists")), Knife(TEXT("knife")), Bat(TEXT("bat")), Revolver(TEXT("revolver")), Colt(TEXT("colt45"));
	static const FName Dynamite(TEXT("dynamite")), Molotov(TEXT("molotov")), Gas(TEXT("tear_gas"));
	if (Weapon.IsNone() || Weapon == Fists)
	{
		return EBCHoldStance::None;
	}
	if (Weapon == Knife || Weapon == Bat)
	{
		return EBCHoldStance::Melee;
	}
	if (Weapon == Revolver || Weapon == Colt)
	{
		return EBCHoldStance::Pistol;
	}
	if (Weapon == Dynamite || Weapon == Molotov || Weapon == Gas)
	{
		return EBCHoldStance::Thrown;
	}
	return EBCHoldStance::LongGun;
}

void ABCCharacter::WritePoseRep()
{
	const FBCMoveState& State = BCMovement->State;
	FBCPoseRep New = PoseRep;
	New.Flags = (State.bSprinting ? 1 : 0) | (IsAimingNow() ? 2 : 0) | (State.bLowCover ? 4 : 0) | (State.CoverSide > 0 ? 8 : 0) | (State.Pop > 0.5f ? 16 : 0)
		| (BCMovement->IsBCMode(EBCMoveMode::Swim) && BCMovement->bWantsSprint ? 32 : 0);
	New.WallYaw = BCMovement->IsBCMode(EBCMoveMode::Cover) || BCMovement->IsBCMode(EBCMoveMode::Ladder) ? AngleToByte(State.Normal.Rotation().Yaw) : 0;
	const bool bTraverse = BCMovement->IsBCMode(EBCMoveMode::Traverse);
	New.Traverse = bTraverse ? State.Traverse : EBCTraverse::None;
	New.TraverseTime = bTraverse ? static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(State.Duration * 100.f), 1, 255)) : 0;
	if (New != PoseRep)
	{
		PoseRep = New;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, PoseRep, this);
	}
}

void ABCCharacter::SetSeatView(uint8 Yaw, uint8 Pitch)
{
	if (HasAuthority() && (PoseRep.ViewYaw != Yaw || PoseRep.ViewPitch != Pitch))
	{
		PoseRep.ViewYaw = Yaw;
		PoseRep.ViewPitch = Pitch;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, PoseRep, this);
	}
}

void ABCCharacter::OnRep_PoseRep()
{
	if (GetLocalRole() != ROLE_SimulatedProxy || !BCMovement)
	{
		return;
	}
	FBCMoveState& State = BCMovement->State;
	State.bSprinting = (PoseRep.Flags & 1) != 0;
	BCMovement->bWantsAim = (PoseRep.Flags & 2) != 0;
	State.bLowCover = (PoseRep.Flags & 4) != 0;
	State.CoverSide = (PoseRep.Flags & 8) != 0 ? 1 : -1;
	State.Pop = (PoseRep.Flags & 16) != 0 ? 1.f : 0.f;
	BCMovement->bWantsSprint = (PoseRep.Flags & 32) != 0 || State.bSprinting;
	State.Normal = FRotator(0.f, ByteToAngle(PoseRep.WallYaw), 0.f).Vector();
	if (PoseRep.Traverse != EBCTraverse::None && State.Traverse == EBCTraverse::None)
	{
		TraverseStart = GetWorld()->GetTimeSeconds();
		State.Duration = FMath::Max(0.1f, PoseRep.TraverseTime * 0.01f);
	}
	State.Traverse = PoseRep.Traverse;
}

// ---------------------------------------------------------------- condition: down, dead and back

void ABCCharacter::WatchCondition()
{
	IBCCombatantInterface* Combatant = GetCombatant();
	if (!Combatant)
	{
		return;
	}
	if (!bCombatBound)
	{
		bCombatBound = true;
		Combatant->OnCombatAction().AddUObject(this, &ABCCharacter::OnCombatAction);
		Combatant->OnHurt().AddWeakLambda(this, [this](FVector From, float)
		{
			LastBlow = (GetActorLocation() - From).GetSafeNormal2D();
			LastBlowTime = GetWorld()->GetTimeSeconds();
		});
	}

	const EBCCondition New = Combatant->GetCondition();
	if (bConditionKnown && New == Condition)
	{
		return;
	}
	// Somebody who joins late sees people as they are, without the fall that led to it.
	const bool bFresh = bConditionKnown;
	const EBCCondition Old = Condition;
	bConditionKnown = true;
	Condition = New;

	if (New != EBCCondition::Able && IsLocallyControlled())
	{
		BCMovement->bWantsCover = false;
		BCMovement->bWantsAim = false;
		BCMovement->bWantsSprint = false;
	}
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, New == EBCCondition::Dead || New == EBCCondition::KnockedOut ? ECR_Ignore : ECR_Block);
	if (New == EBCCondition::Down && bFresh)
	{
		LimpUntil = GetWorld()->GetTimeSeconds() + 1.3f;
	}

	if (!HasAuthority())
	{
		return;
	}
	const float Now = GetServerTime();
	if (New == EBCCondition::Down)
	{
		Down = FBCDownRep();
		Down.Start = Now;
		// Alone nobody can come and help: then it is a short wait.
		const bool bTown = BCTestMap::IsTownGame(GetWorld());
		int32 Helpers = 0;
		for (TActorIterator<ABCCharacter> It(GetWorld()); It; ++It)
		{
			const bool bCanCome = !bTown || (It->IsPlayerControlled() && FVector::DistSquared(It->GetActorLocation(), GetActorLocation()) < FMath::Square(6000.0));
			Helpers += *It != this && bCanCome && It->IsPlayerSide() && !It->IsHidden() && It->GetCondition() == EBCCondition::Able ? 1 : 0;
		}
		// In Grapevine nobody lies there waiting: with a friend close by 20 s, alone it is over at once, and three seconds later they stand at the doctor's.
		Down.End = Now + (bTown ? (Helpers > 0 ? 20.f : 0.f) : Helpers > 0 ? UBCCharacterSettings::Get().BleedOutSeconds : FMath::Min(10.f, UBCCharacterSettings::Get().BleedOutSeconds));
		if (bTown && !IsPlayerControlled())
		{
			// The partner of somebody who plays alone: eight seconds, or a hand.
			Down.End = Now + 8.f;
		}
		SetEmotion(EBCEmotion::Pain);
		ResetHelpless();
		UBCInteractionServiceBase* Things = IsPlayerControlled() ? UBCInteractionServiceBase::Get(this) : nullptr;
		// In Grapevine the ring and one line on the screen say it.
		if (Things && !bTown)
		{
			Things->Notify(this, NSLOCTEXT("BCCharacter", "DownHelp", "You are badly hurt. You can still crawl, and shoot with a pistol"), false);
		}
	}
	else if (Old == EBCCondition::Down || New == EBCCondition::Dead)
	{
		Down = FBCDownRep();
		ResetHelpless();
		SetEmotion(EBCEmotion::Neutral);
	}
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Down, this);

	if (New == EBCCondition::Surrendered)
	{
		PlayClip(TEXT("hands_up"), true, true, 1.f);
	}
	else if (Old == EBCCondition::Surrendered)
	{
		StopClip(TEXT("hands_up"));
	}
	DeadTime = 0.f;
	bRespawnAsked = false;
}

void ABCCharacter::TickDown()
{
	const float Now = GetServerTime();
	if (Condition == EBCCondition::Dead && bPlayerSide && !bRespawnAsked)
	{
		DeadTime += GetWorld()->GetDeltaSeconds();
		// Dark after a second and a half, and half a second later than a job has said that it went wrong (ABCMissionRun::CheckFailures).
		if (DeadTime > (BCTestMap::IsTownGame(GetWorld()) ? 3.f : 5.f))
		{
			bRespawnAsked = true;
			if (UBCPartyComponent* Party = UBCPartyComponent::Get(this))
			{
				Party->Respawn(this, false);
			}
		}
		return;
	}
	if (Condition != EBCCondition::Down)
	{
		return;
	}

	if (!Down.Reviver && Down.ReviveEnd > 0.f)
	{
		// The helper is gone from the game. The time spent does not count.
		Down.End += Now - Down.ReviveStart;
		Down.ReviveStart = Down.ReviveEnd = 0.f;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Down, this);
	}
	if (Down.Reviver)
	{
		const ABCCharacter* Helper = Cast<ABCCharacter>(Down.Reviver);
		const bool bStillThere = FVector::DistSquared(Down.Reviver->GetActorLocation(), GetActorLocation()) < FMath::Square(230.f) && (!Helper || Helper->GetCondition() == EBCCondition::Able);
		if (!bStillThere)
		{
			SetRevivedBy(Down.Reviver, false);
		}
		else if (Now >= Down.ReviveEnd)
		{
			APawn* By = Down.Reviver;
			SetRevivedBy(By, false);
			if (IBCCombatantInterface* Combatant = GetCombatant())
			{
				Combatant->Revive(FMath::Min(80.f, 45.f * (Helper ? Helper->GetStyleMod(TEXT("healing")) : 1.f)));
			}
			BCPair::StandUp(this, By);
			RaiseEvent(BCCharacterTags::Revived, By, this, Look.CastId, 0.f);
		}
	}
	else if (bPlayerSide && Now >= Down.End && !IsPlayerControlled() && BCTestMap::IsTownGame(GetWorld()))
	{
		// Never dead, and nobody waits for them: they get up and come after.
		if (IBCCombatantInterface* Combatant = GetCombatant())
		{
			Combatant->Revive(Combatant->GetMaxHealth() * 0.5f);
		}
	}
	else if (bPlayerSide && Now >= Down.End)
	{
		GiveUp();
	}
}

void ABCCharacter::GiveUp()
{
	if (!HasAuthority() || Condition != EBCCondition::Down)
	{
		return;
	}
	if (IBCLawInterface* Law = IBCLawInterface::Get(GetWorld()); Law && bPlayerSide && Law->CarryToCell(this))
	{
		// A cell to break out of, instead of a death and the same thing once more.
		return;
	}
	RaiseEvent(BCCharacterTags::BledOut, nullptr, this, Look.CastId, 0.f);
	if (IBCCombatantInterface* Combatant = GetCombatant())
	{
		Combatant->Kill(nullptr);
	}
}

void ABCCharacter::SetRevivedBy(APawn* By, bool bReviving)
{
	if (!HasAuthority() || !By)
	{
		return;
	}
	const float Now = GetServerTime();
	if (bReviving)
	{
		if (Condition != EBCCondition::Down || Down.Reviver || By == this || FVector::DistSquared(By->GetActorLocation(), GetActorLocation()) > FMath::Square(200.f))
		{
			return;
		}
		ABCCharacter* Helper = Cast<ABCCharacter>(By);
		// From the next seat as well: a chase does not stop for a wound.
		const bool bSameCar = Helper && Helper->ActiveSeat.Vehicle && Helper->ActiveSeat.Vehicle == ActiveSeat.Vehicle && Helper->Condition == EBCCondition::Able;
		if (Helper && !Helper->CanAct() && !bSameCar)
		{
			return;
		}
		Down.Reviver = By;
		Down.ReviveStart = Now;
		Down.ReviveEnd = Now + UBCCharacterSettings::Get().ReviveSeconds / FMath::Max(0.25f, Helper ? Helper->GetStyleMod(TEXT("reviveSpeed")) : 1.f);
		if (Helper)
		{
			Helper->PlayClip(bSameCar ? TEXT("bandage") : TEXT("revive"), bSameCar, true, 1.f);
		}
	}
	else
	{
		if (Down.Reviver != By)
		{
			return;
		}
		// The blood that would have been lost meanwhile stays in.
		Down.End += Now - Down.ReviveStart;
		Down.Reviver = nullptr;
		Down.ReviveStart = Down.ReviveEnd = 0.f;
		if (ABCCharacter* Helper = Cast<ABCCharacter>(By))
		{
			Helper->StopClip(TEXT("revive"));
			Helper->StopClip(TEXT("bandage"));
		}
	}
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Down, this);
}

bool ABCCharacter::PlayPairClip(FName Clip, float Yaw, bool bPlay)
{
	const UBCAnimSet* Set = Appearance->GetAnimSet();
	const IBCCombatantInterface* Combatant = GetCombatant();
	if (!HasAuthority() || !Set || !Set->Find(Clip) || !Combatant || (Combatant->GetCondition() != EBCCondition::Able && !(Clip == TEXT("arrested") && Combatant->GetCondition() == EBCCondition::Surrendered)) || Seat.Vehicle || (Clip == HelpUp && !CanAct()))
	{
		return false;
	}
	if (bPlay)
	{
		PlayTurned(Clip, Yaw);
	}
	return true;
}

void ABCCharacter::PlayTurned(FName Clip, float Yaw)
{
	ClipRep.Clip = Clip;
	++ClipRep.Serial;
	ClipRep.Serial = ClipRep.Serial == 0 ? 1 : ClipRep.Serial;
	ClipRep.bUpperBody = false;
	ClipRep.bLoop = false;
	ClipRep.bWarp = false;
	ClipRep.bReach = false;
	ClipRep.Vehicle = nullptr;
	ClipRep.WarpRotation = FRotator(0.f, Yaw, 0.f);
	ClipRep.Rate = 1.f;
	ClipRep.StartTime = GetServerTime();
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, ClipRep, this);
	PlayClipLocal(true);
}

void ABCCharacter::RestoreForRespawn()
{
	if (!HasAuthority())
	{
		return;
	}
	if (Seat.Vehicle)
	{
		LeaveSeat(GetActorLocation(), GetActorRotation());
	}
	if (IBCCombatantInterface* Combatant = GetCombatant())
	{
		if (Combatant->GetCondition() != EBCCondition::Able)
		{
			Combatant->Revive(Combatant->GetMaxHealth());
		}
		Combatant->Heal(Combatant->GetMaxHealth());
	}
	Knock.Until = 0.f;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Knock, this);
	BCMovement->ResetState();
	SpeedScales.Reset();
	Locks.Reset();
	RefreshSpeedScale();
	bLocked = false;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, bLocked, this);
	if (!ClipRep.Clip.IsNone())
	{
		StopClip(ClipRep.Clip);
	}
	SetEmotion(EBCEmotion::Neutral);
	SetGazeTarget(nullptr);
}

float ABCCharacter::GetBleedOutFraction() const
{
	if (Condition != EBCCondition::Down || Down.End <= Down.Start)
	{
		return 1.f;
	}
	const float Now = Down.Reviver ? Down.ReviveStart : GetServerTime();
	return FMath::Clamp((Down.End - Now) / FMath::Max(1.f, Down.End - Down.Start), 0.f, 1.f);
}

float ABCCharacter::GetReviveFraction() const
{
	return Down.Reviver && Down.ReviveEnd > Down.ReviveStart ? FMath::Clamp((GetServerTime() - Down.ReviveStart) / (Down.ReviveEnd - Down.ReviveStart), 0.f, 1.f) : 0.f;
}

// ---------------------------------------------------------------- specials

void ABCCharacter::UseSpecial()
{
	const double Now = GetWorld()->GetTimeSeconds();
	UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	const TSharedPtr<FJsonObject> Person = Data && !Look.CastId.IsNone() ? Data->FindEntry(TEXT("cast"), Look.CastId) : nullptr;
	const TSharedPtr<FJsonObject>* Special = nullptr;
	if (!HasAuthority() || Condition != EBCCondition::Able || Now < SpecialReady || !Person.IsValid() || !Person->TryGetObjectField(TEXT("special"), Special) || !Special)
	{
		return;
	}
	double Seconds = 8.0;
	double Cooldown = 60.0;
	(*Special)->TryGetNumberField(TEXT("duration"), Seconds);
	(*Special)->TryGetNumberField(TEXT("cooldown"), Cooldown);
	if (!bSpecialElsewhere)
	{
		if (Look.CastId == TEXT("clyde"))
		{
			// Floor It: only at the wheel, and not used up on foot.
			IBCVehicleInterface* Car = IsDrivingVehicle() ? Cast<IBCVehicleInterface>(ActiveSeat.Vehicle.Get()) : nullptr;
			if (!Car)
			{
				return;
			}
			Car->Boost(1.45f, 1.25f, static_cast<float>(Seconds));
		}
		else if (Look.CastId == TEXT("buck"))
		{
			// Stand Fast
			if (IBCCombatantInterface* Combatant = GetCombatant())
			{
				Combatant->SetDamageTakenScale(TEXT("special"), 0.5f);
			}
		}
		else if (Look.CastId == TEXT("dillinger"))
		{
			// Over the Counter
			SetFreeVault(true);
		}
	}
	SpecialReady = Now + FMath::Max(Cooldown, Seconds);
	SpecialEnds = Now + FMath::Max(0.1, Seconds);
	RaiseEvent(BCCharacterTags::Special, this, ActiveSeat.Vehicle, Look.CastId, static_cast<float>(Seconds));
}

void ABCCharacter::EndSpecial()
{
	SpecialEnds = 0.0;
	if (!bSpecialElsewhere && Look.CastId == TEXT("buck"))
	{
		if (IBCCombatantInterface* Combatant = GetCombatant())
		{
			Combatant->SetDamageTakenScale(TEXT("special"), 1.f);
		}
	}
	else if (!bSpecialElsewhere && Look.CastId == TEXT("dillinger"))
	{
		SetFreeVault(false);
	}
}

// ---------------------------------------------------------------- limits on moving

bool ABCCharacter::CanAct() const
{
	return Condition == EBCCondition::Able && !ActiveSeat.Vehicle && !bRagdoll && !bLocked && !bHoldForGround && !IsClimbingOut();
}

float ABCCharacter::GetSpeedScale() const
{
	if (bLocked || IsClimbingOut() || IsStandingUpWith() || Condition == EBCCondition::Surrendered || Condition == EBCCondition::KnockedOut || Condition == EBCCondition::Dead)
	{
		return 0.f;
	}
	const IBCCombatantInterface* Combatant = GetCombatant();
	return SpeedScaleRep * (Combatant ? FMath::Clamp(Combatant->GetMoveScale(), 0.f, 1.5f) : 1.f);
}

void ABCCharacter::RefreshSpeedScale()
{
	float Product = 1.f;
	for (const TPair<FName, float>& Pair : SpeedScales)
	{
		Product *= Pair.Value;
	}
	if (!FMath::IsNearlyEqual(Product, SpeedScaleRep))
	{
		SpeedScaleRep = Product;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, SpeedScaleRep, this);
	}
}

void ABCCharacter::SetSpeedScale(FName Source, float Scale)
{
	if (!HasAuthority())
	{
		return;
	}
	if (FMath::IsNearlyEqual(Scale, 1.f))
	{
		SpeedScales.Remove(Source);
	}
	else
	{
		SpeedScales.Add(Source, FMath::Clamp(Scale, 0.f, 2.f));
	}
	RefreshSpeedScale();
}

void ABCCharacter::SetMovementLocked(FName Source, bool bNewLocked)
{
	if (!HasAuthority())
	{
		return;
	}
	if (bNewLocked)
	{
		Locks.Add(Source);
	}
	else
	{
		Locks.Remove(Source);
	}
	const bool bNow = Locks.Num() > 0;
	if (bNow != bLocked)
	{
		bLocked = bNow;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, bLocked, this);
	}
}

bool ABCCharacter::CanJumpInternal_Implementation() const
{
	return Super::CanJumpInternal_Implementation() && CanAct();
}

void ABCCharacter::TraverseOrJump()
{
	if (!IsLocallyControlled() || !CanAct())
	{
		return;
	}
	if (BCMovement->IsBCMode(EBCMoveMode::Ladder) || BCMovement->CanTraverse())
	{
		BCMovement->bWantsTraverse = true;
	}
	else if (BCMovement->IsBCMode(EBCMoveMode::Cover))
	{
		BCMovement->bWantsCover = false;
	}
	else if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		Jump();
	}
}

void ABCCharacter::SetWantsCover(bool bWants)
{
	if (IsLocallyControlled())
	{
		const bool bNew = bWants && CanAct();
		if (!bNew && BCMovement->bWantsCover)
		{
			BCMovement->bWantsToCrouch = false;
		}
		BCMovement->bWantsCover = bNew;
	}
}

void ABCCharacter::OnTraverseStarted(EBCTraverse Kind)
{
	if (bClientUpdating)
	{
		return;
	}
	TraverseStart = GetWorld()->GetTimeSeconds();
	if (UBCAudioServiceBase* Audio = Kind == EBCTraverse::Vault || Kind == EBCTraverse::Climb ? UBCAudioServiceBase::Get(this) : nullptr)
	{
		// Hands and coat on the fence.
		Audio->PlayAt(TEXT("cloth"), GetActorLocation(), 1.6f);
		Audio->PlayAt(TEXT("scuff"), GetActorLocation(), 2.f, 0.9f);
	}
	if (HasAuthority())
	{
		RaiseEvent(BCCharacterTags::Traverse, nullptr, this, FName(TraverseName(Kind)), 0.f);
	}
}

float ABCCharacter::GetTraverseAlpha() const
{
	const FBCMoveState& State = BCMovement->State;
	if (State.Traverse == EBCTraverse::None)
	{
		return 0.f;
	}
	const float Elapsed = GetLocalRole() == ROLE_SimulatedProxy ? static_cast<float>(GetWorld()->GetTimeSeconds()) - TraverseStart : State.Elapsed;
	return FMath::Clamp(Elapsed / FMath::Max(0.1f, State.Duration), 0.f, 1.f);
}

EBCTraverse ABCCharacter::GetTraverseKind() const
{
	return BCMovement->State.Traverse;
}

// ---------------------------------------------------------------- falling and landing

void ABCCharacter::Landed(const FHitResult& Hit)
{
	const float Fall = static_cast<float>(-GetVelocity().Z);
	Super::Landed(Hit);
	if (Fall > 200.f && !bClientUpdating)
	{
		RaiseEvent(BCCharacterTags::Land, this, nullptr, NAME_None, Fall * 0.01f);
		if (UBCAnimInstance* Anim = GetBCAnim())
		{
			Anim->NotifyLanded(Fall);
		}
	}
	// Four metres hurt, eight and a half break a man.
	if (HasAuthority() && Fall > 940.f)
	{
		if (IBCCombatantInterface* Combatant = GetCombatant())
		{
			FBCDamageInfo Info;
			Info.Amount = FMath::Square((Fall - 940.f) / 550.f) * 100.f + 8.f;
			Info.Kind = EBCDamageKind::Fall;
			Info.Part = EBCBodyPart::Leg;
			Info.Weapon = TEXT("fall");
			Info.Location = Hit.ImpactPoint;
			Info.Normal = Hit.ImpactNormal;
			Info.Direction = -FVector::UpVector;
			Combatant->ReceiveDamage(Info);
		}
		if (Fall > 1250.f)
		{
			KnockDown(GetVelocity() * BCMovement->Mass * 0.01f, 2.5f);
		}
	}
}

void ABCCharacter::OnMovementModeChanged(EMovementMode PreviousMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PreviousMode, PreviousCustomMode);
	if (bClientUpdating || !BCMovement || !HasActorBegunPlay())
	{
		return;
	}
	if (BCMovement->IsBCMode(EBCMoveMode::Swim))
	{
		RaiseEvent(BCCharacterTags::Splash, this, nullptr, NAME_None, FMath::Clamp(static_cast<float>(GetVelocity().Size()) / 900.f, 0.2f, 1.f));
	}
	if (PreviousMode == MOVE_Custom && PreviousCustomMode == static_cast<uint8>(EBCMoveMode::Cover) && IsLocallyControlled())
	{
		BCMovement->bWantsToCrouch = false;
	}
}

// ---------------------------------------------------------------- ragdoll and hits

void ABCCharacter::OnBodyReady()
{
	// A body made of two hands cannot fall over: it would turn the person upside down for good.
	bPhysicsReady = BCFall::Prepare(*GetMesh());
	if (GetMesh()->GetSkeletalMeshAsset() && !bPhysicsReady)
	{
		UE_LOG(LogBC, Warning, TEXT("%s has physics for a part of the body only, and does not fall over: its bones have other names, BCFall.cpp."), *Look.CastId.ToString());
	}
	if (ClipRep.Serial != 0 && !ClipRep.Clip.IsNone())
	{
		PlayClipLocal(false);
	}
}

void ABCCharacter::KnockDown(const FVector& ImpulseNs, float Seconds)
{
	KnockDownAt(ImpulseNs, Seconds, FVector::ZeroVector, EBCFallHow::Plain);
}

void ABCCharacter::KnockDownAt(const FVector& ImpulseNs, float Seconds, const FVector& At, EBCFallHow How)
{
	if (!HasAuthority() || ActiveSeat.Vehicle)
	{
		return;
	}
	Knock.Until = GetServerTime() + FMath::Clamp(Seconds, 0.5f, 10.f);
	Knock.Impulse = ImpulseNs;
	Knock.At = At;
	Knock.How = static_cast<uint8>(How);
	++Knock.Serial;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Knock, this);
	OnRep_Knock();
}

void ABCCharacter::OnRep_Knock()
{
	if (GetServerTime() > Knock.Until || ActiveSeat.Vehicle)
	{
		return;
	}
	// Newton seconds to cm/s of the whole person.
	const FVector Speed = FVector(Knock.Impulse) * 100.0 / FMath::Max(BCMovement->Mass, 1.f);
	if (!bRagdoll)
	{
		StartRagdoll(GetVelocity(), Speed, Knock.At, static_cast<EBCFallHow>(Knock.How));
	}
	else
	{
		BCFall::Strike(*GetMesh(), FallState, Speed, Knock.At, static_cast<EBCFallHow>(Knock.How));
	}
}

void ABCCharacter::StartRagdoll(const FVector& Going, const FVector& Speed, const FVector& At, EBCFallHow How)
{
	USkeletalMeshComponent* Body = GetMesh();
	// Asked again here, not only when they were dressed: nobody stays on their feet because of a file.
	bPhysicsReady = bPhysicsReady || (Body && BCFall::Prepare(*Body));
	if (bRagdoll || !bPhysicsReady || !Body)
	{
		return;
	}
	bRagdoll = true;
	HitPhysicsTime = 0.f;
	BCMovement->StopMovementImmediately();
	BCMovement->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	LiftIn = 0.15f;
	BCFall::Begin(*Body, FallState, How == EBCFallHow::Plain ? FVector::ZeroVector : Going);
	BCFall::Strike(*Body, FallState, Speed, At, How);
}

void ABCCharacter::LiftOutOfGround(float DeltaSeconds)
{
	LiftIn -= DeltaSeconds;
	if (LiftIn > 0.f)
	{
		return;
	}
	LiftIn = 0.25f;
	USkeletalMeshComponent* Body = GetMesh();
	const FVector Hips = Body->GetBoneLocation(HipsBone);
	const FVector Neck = Body->GetBoneLocation(NeckBone);
	double Deep = 0.0;
	for (const FVector& Part : { Hips, Neck })
	{
		// From above the body, but below a ceiling. A floor that is higher than the part itself has swallowed it.
		FHitResult Floor;
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(BCRagdollFloor), false, this);
		if (GetWorld()->LineTraceSingleByChannel(Floor, Part + FVector(0.0, 0.0, 70.0), Part, ECC_WorldStatic, Params) && !Floor.bStartPenetrating && Floor.ImpactNormal.Z > 0.6)
		{
			Deep = FMath::Max(Deep, Floor.ImpactPoint.Z - Part.Z);
		}
	}
	if (Deep > 3.0)
	{
		// The hips are the root body; the others go along.
		Body->SetAllPhysicsPosition(Hips + FVector(0.0, 0.0, Deep + 9.0));
	}
}

void ABCCharacter::TickRagdoll(float DeltaSeconds)
{
	LiftOutOfGround(DeltaSeconds);
	USkeletalMeshComponent* Body = GetMesh();
	BCFall::Tick(*Body, FallState, DeltaSeconds, Condition != EBCCondition::Dead && Condition != EBCCondition::KnockedOut);
	const FVector Hips = Body->GetBoneLocation(HipsBone);
	const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	if (HasAuthority())
	{
		// The capsule follows the body, so that everyone agrees where the person is.
		FHitResult Ground;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BCRagdoll), false, this);
		const bool bGround = GetWorld()->LineTraceSingleByChannel(Ground, Hips + FVector(0.f, 0.f, 30.f), Hips - FVector(0.f, 0.f, 150.f), ECC_WorldStatic, Params);
		const FVector Goal = bGround ? FVector(Hips.X, Hips.Y, Ground.ImpactPoint.Z + Half + 2.f) : Hips;
		// No teleport: that would carry the falling body along, which is still attached to the capsule.
		SetActorLocation(FMath::VInterpTo(GetActorLocation(), Goal, DeltaSeconds, 10.f), false, nullptr, ETeleportType::None);
	}
	else
	{
		// Bodies fall differently on each machine; lead this one back to where the server has it.
		const FVector Error = GetActorLocation() - FVector(0.f, 0.f, Half - 15.f) - Hips;
		const float Distance = static_cast<float>(FVector2D(Error).Size());
		// The height counts only when it is hopeless: the server has lifted them out of the ground.
		if (Distance > 400.f || FMath::Abs(Error.Z) > 250.0)
		{
			Body->SetAllPhysicsPosition(Hips + Error);
		}
		else if (Distance > 35.f)
		{
			Body->AddForce(FVector(Error.X, Error.Y, 0.f) * 14.f, HipsBone, true);
		}
	}
}

void ABCCharacter::StopRagdoll()
{
	if (!bRagdoll)
	{
		return;
	}
	bRagdoll = false;
	USkeletalMeshComponent* Body = GetMesh();

	const FVector Hips = Body->GetBoneLocation(HipsBone);
	const FVector Neck = Body->GetBoneLocation(NeckBone);
	if (UBCAnimInstance* Anim = GetBCAnim())
	{
		// Remember the pose on the floor and blend out of it.
		Body->SnapshotPose(Anim->EditRagdollPose());
		Anim->NotifyGotUp();
	}
	if (HasAuthority())
	{
		const FVector Along = (Neck - Hips).GetSafeNormal2D();
		if (!Along.IsNearlyZero())
		{
			SetActorRotation(FRotator(0.f, Along.Rotation().Yaw, 0.f));
		}
	}

	PutBodyBack();

	if (!ActiveSeat.Vehicle)
	{
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		if (!bHoldForGround && GetLocalRole() != ROLE_SimulatedProxy)
		{
			BCMovement->SetMovementMode(MOVE_Falling);
		}
	}
}

void ABCCharacter::PutBodyBack()
{
	USkeletalMeshComponent* Body = GetMesh();
	const ABCCharacter* Default = GetDefault<ABCCharacter>(GetClass());
	HitPhysicsTime = 0.f;
	BCFall::End(*Body, FallState);
	Body->SetSimulatePhysics(false);
	Body->SetAllBodiesSimulatePhysics(false);
	Body->SetPhysicsBlendWeight(0.f);
	Body->SetCollisionProfileName(BCCollision::CharacterMesh);
	Body->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	FVector Home = Default->GetMesh()->GetRelativeLocation();
	if (bIsCrouched)
	{
		Home.Z += Default->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() - GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
	}
	Body->SetRelativeLocationAndRotation(Home, Default->GetMesh()->GetRelativeRotation());
}

bool ABCCharacter::IsUnderGround(const FVector& Point) const
{
	// Nothing solid within reach below, and something solid above: that is the world seen from underneath.
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCFooting), false, this);
	return !GetWorld()->LineTraceSingleByChannel(Hit, Point + FVector(0.0, 0.0, 20.0), Point - FVector(0.0, 0.0, 3000.0), ECC_WorldStatic, Params)
		&& GetWorld()->LineTraceSingleByChannel(Hit, Point + FVector(0.0, 0.0, 30000.0), Point + FVector(0.0, 0.0, 10.0), ECC_WorldStatic, Params);
}

void ABCCharacter::LiftOntoLand()
{
	if (!HasAuthority() || ActiveSeat.Vehicle || GetAttachParentActor() || bHoldForGround || BCMovement->IsBCMode(EBCMoveMode::Swim) || BCMovement->IsBCMode(EBCMoveMode::Ladder)
		|| BCMovement->IsBCMode(EBCMoveMode::Traverse) || Board.bActive || IsStandingUpWith() || GetWorld()->GetTimeSeconds() < NoRescueUntil)
	{
		// Whoever gets into a car, climbs or is helped up is moved on purpose.
		return;
	}
	USkeletalMeshComponent* Body = GetMesh();
	const double Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const bool bLimp = bRagdoll && Body->GetBoneIndex(HipsBone) != INDEX_NONE;
	const FVector From = GetActorLocation();
	const FVector Feet = bLimp ? Body->GetBoneLocation(HipsBone) - FVector(0.0, 0.0, 10.0) : From - FVector(0.0, 0.0, Half);
	FVector Floor;
	if (!BCGroundRescue::FindLandAbove(GetWorld(), Feet, this, Floor))
	{
		return;
	}
	// What pressed them down may still stand there: then beside it.
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(GetCapsuleComponent()->GetScaledCapsuleRadius(), Half - 4.0);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCLiftOntoLand), false, this);
	FVector Spot = Floor;
	for (int32 Try = 0; Try < 17; ++Try)
	{
		const FVector Beside = Try == 0 ? Floor : Floor + FRotator(0.0, 45.0 * Try, 0.0).Vector() * (Try <= 8 ? 130.0 : 280.0);
		FVector There = Floor;
		if ((Try == 0 || BCGroundRescue::IsSolid(GetWorld(), Beside, 100.0, 100.0, this, &There))
			&& !GetWorld()->OverlapBlockingTestByChannel(There + FVector(0.0, 0.0, Half + 4.0), FQuat::Identity, ECC_Pawn, Shape, Params))
		{
			Spot = There;
			break;
		}
	}
	const FVector Place = Spot + FVector(0.0, 0.0, Half + 4.0);
	BCGroundRescue::Report(GetWorld(), FString::Printf(TEXT("%s (movement %d, limp %d, left a car: %s)"), *Look.CastId.ToString(), static_cast<int32>(BCMovement->MovementMode), bRagdoll ? 1 : 0, *GetNameSafe(LeftVehicle.Get())),
		From, Place, TEXT("straight up"), GoodGround);
	SetActorLocation(Place, false, nullptr, ETeleportType::TeleportPhysics);
	if (bLimp)
	{
		Body->SetAllPhysicsPosition(Spot + FVector(0.0, 0.0, 35.0));
		Body->SetAllPhysicsLinearVelocity(FVector::ZeroVector);
	}
	else
	{
		BCMovement->StopMovementImmediately();
		if (!bRagdoll)
		{
			BCMovement->SetMovementMode(MOVE_Falling);
		}
	}
	LostTime = 0.f;
}

void ABCCharacter::WatchFooting(float DeltaSeconds)
{
	FootingTime += DeltaSeconds;
	GoodGround.Watch(DeltaSeconds);
	// Somebody who falls is ten metres down after a second and a half, so they are looked at more often.
	if (FootingTime < (BCMovement->IsFalling() || bRagdoll ? 0.15f : 0.4f))
	{
		return;
	}
	const float Passed = FootingTime;
	FootingTime = 0.f;
	if (ActiveSeat.Vehicle || GetAttachParentActor() || bHoldForGround)
	{
		LostTime = 0.f;
		return;
	}

	USkeletalMeshComponent* Body = GetMesh();
	const bool bHasHips = Body->GetBoneIndex(HipsBone) != INDEX_NONE;
	if (bRagdoll)
	{
		// Fell through the floor: lift the body onto it again. The capsule was above it a moment ago.
		const FVector Hips = bHasHips ? Body->GetBoneLocation(HipsBone) : GetActorLocation();
		const double Top = FMath::Max(GetActorLocation().Z, Hips.Z + 60.0);
		FHitResult Floor;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BCFooting), false, this);
		if (bHasHips && GetWorld()->LineTraceSingleByChannel(Floor, FVector(Hips.X, Hips.Y, Top), Hips, ECC_WorldStatic, Params) && !Floor.bStartPenetrating && Floor.ImpactPoint.Z > Hips.Z + 25.0)
		{
			Body->SetAllPhysicsPosition(Floor.ImpactPoint + FVector(0.0, 0.0, 30.0));
			Body->SetAllPhysicsLinearVelocity(FVector::ZeroVector);
		}
	}
	else if (bHasHips && HitPhysicsTime <= 0.f && !Board.bActive && GetWorld()->GetTimeSeconds() - Board.Ended > 1.0)
	{
		// Nobody simulates now, so the hips are near the capsule and the mesh hangs where the class puts it.
		const double Off = FVector::Dist(Body->GetBoneLocation(HipsBone), GetActorLocation());
		const FVector Up = Body->GetUpVector();
		if (Off > 160.0 || Up.Z < 0.7 || Body->IsSimulatingPhysics(HipsBone))
		{
			PutBodyBack();
		}
	}

	if (!HasAuthority())
	{
		return;
	}
	// Lost: well below the land by the map, whatever lies further down (a test map has a floor there, and one can even stand on it); without a map,
	// falling with nothing below and the world above.
	const FVector Here = GetActorLocation();
	const bool bLost = GetWorld()->GetTimeSeconds() >= NoRescueUntil && !BCMovement->IsBCMode(EBCMoveMode::Swim) && !BCMovement->IsBCMode(EBCMoveMode::Ladder)
		&& (BCGroundRescue::IsLost(GetWorld(), Here) || ((BCMovement->IsFalling() || bRagdoll) && IsUnderGround(Here)));
	LostTime = bLost ? LostTime + Passed : 0.f;
	const APlayerController* Guest = Cast<APlayerController>(GetController());
	if (Guest && !Guest->IsLocalController() && !bRagdoll && !FBCWholeWorld::Ask(GetWorld(), Here, EBCWhole::Here, 0.0, this, false).IsEmpty())
	{
		// A guest whose ground this server does not have would fall here and nowhere else. The player of this computer is looked after by FBCWholeWorld::Watch.
		HoldForGround(true);
		bHoldHere = true;
		return;
	}
	if (LostTime > 0.2f)
	{
		LostTime = 0.f;
		RescueFromBelow();
	}
	else if (!bLost && BCMovement->IsMovingOnGround() && Condition == EBCCondition::Able)
	{
		GoodGround.Note(GetActorTransform(), GetWorld()->GetTimeSeconds());
	}
}

bool ABCCharacter::RescueFromBelow()
{
	const FVector From = GetActorLocation();
	const double Time = GetWorld()->GetTimeSeconds();
	const double Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	FTransform Found;
	FVector Place;
	float Yaw = static_cast<float>(GetActorRotation().Yaw);
	const TCHAR* Where = TEXT("on the ground above");
	if (BCGroundRescue::FindPlace(GetWorld(), From, GoodGround, 3000.0, false, Found, Where))
	{
		Place = Found.GetLocation() + FVector(0.0, 0.0, Half + 5.0);
		Yaw = static_cast<float>(Found.Rotator().Yaw);
	}
	else if (!IsUnderGround(From) || !FindGround(From + FVector(0.0, 0.0, 30000.0), Place))
	{
		// A test yard of its own height, or a town that is not there yet.
		NoRescueUntil = Time + 5.0;
		return false;
	}
	if (Helpless.Dragger)
	{
		SetDraggedBy(Helpless.Dragger, false);
	}
	BCGroundRescue::Report(GetWorld(), FString::Printf(TEXT("%s (movement %d, limp %d, left a car: %s)"), *Look.CastId.ToString(), static_cast<int32>(BCMovement->MovementMode), bRagdoll ? 1 : 0, *GetNameSafe(LeftVehicle.Get())),
		From, Place, Where, GoodGround);
	TeleportCharacter(Place, FRotator(0.f, Yaw, 0.f));
	return true;
}

void ABCCharacter::FellOutOfWorld(const UDamageType& DamageType)
{
	// The engine would remove the body, and the player with it.
	if (HasAuthority() && (ActiveSeat.Vehicle || RescueFromBelow()))
	{
		return;
	}
	Super::FellOutOfWorld(DamageType);
}

void ABCCharacter::ReactToHit(const FVector& From, float Amount, EBCBodyPart Part)
{
	Face->Wince(0.5f + 0.7f * FMath::Clamp(Amount, 0.f, 1.f));
	LastBlow = From.GetSafeNormal2D();
	LastBlowTime = GetWorld()->GetTimeSeconds();
	LastPart = Part;
	if (bRagdoll || !bPhysicsReady)
	{
		return;
	}
	if (UBCAnimInstance* Anim = GetBCAnim())
	{
		Anim->NotifyHit(GetActorTransform().InverseTransformVectorNoScale(From), Amount, Part);
	}
	const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
	if (GetNetMode() == NM_DedicatedServer || !Viewer || !Viewer->PlayerCameraManager || FVector::DistSquared(Viewer->PlayerCameraManager->GetCameraLocation(), GetActorLocation()) > FMath::Square(3000.f))
	{
		return;
	}
	// Muscles pull the upper body back to the animation while the blow goes through it.
	USkeletalMeshComponent* Body = GetMesh();
	if (HitPhysicsTime <= 0.f)
	{
		FPhysicalAnimationData Muscles;
		Muscles.bIsLocalSimulation = true;
		Muscles.OrientationStrength = 1000.f;
		Muscles.AngularVelocityStrength = 100.f;
		Muscles.PositionStrength = 1000.f;
		Muscles.VelocityStrength = 100.f;
		Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Body->SetAllBodiesBelowSimulatePhysics(SpineBone, true, false);
		PhysicalAnimation->ApplyPhysicalAnimationSettingsBelow(SpineBone, Muscles, false);
	}
	HitPhysicsTime = 0.5f;
	Body->AddImpulse(From.GetSafeNormal() * (400.f + 1400.f * FMath::Clamp(Amount, 0.f, 1.f)), ChestBone);
}

void ABCCharacter::TickHitPhysics(float DeltaSeconds)
{
	if (HitPhysicsTime <= 0.f || bRagdoll)
	{
		return;
	}
	HitPhysicsTime -= DeltaSeconds;
	USkeletalMeshComponent* Body = GetMesh();
	if (HitPhysicsTime > 0.f)
	{
		Body->SetAllBodiesBelowPhysicsBlendWeight(SpineBone, FMath::Clamp(HitPhysicsTime / 0.5f, 0.f, 1.f) * 0.6f, false, false);
	}
	else
	{
		Body->SetAllBodiesBelowPhysicsBlendWeight(SpineBone, 0.f, false, false);
		Body->SetAllBodiesBelowSimulatePhysics(SpineBone, false, false);
		Body->SetCollisionProfileName(BCCollision::CharacterMesh);
	}
}

// ---------------------------------------------------------------- clips

void ABCCharacter::OnCombatAction(EBCCombatAction Action, FName Weapon, float Seconds, int32 Variant)
{
	const bool bMoving = GetVelocity().SizeSquared2D() > FMath::Square(120.f) || ActiveSeat.Vehicle || bIsCrouched;
	const FString WeaponName = Weapon.ToString();
	const auto Try = [this, Seconds](const FString& Name, const TCHAR* Fallback, bool bUpper)
	{
		if (!PlayLocal(FName(*Name), bUpper, false, 1.f, 0.f, Seconds))
		{
			PlayLocal(FName(Fallback), bUpper, false, 1.f, 0.f, Seconds);
		}
	};

	switch (Action)
	{
	case EBCCombatAction::Fire:
	{
		// How hard each of them kicks the one who holds it. A burst adds up, a single round of the Thompson hardly moves a man.
		struct FKick
		{
			const TCHAR* Gun;
			float Strength;
		};
		static const FKick Kicks[] = { { TEXT("revolver"), 0.7f }, { TEXT("colt45"), 0.65f }, { TEXT("sawed_off"), 1.4f }, { TEXT("shotgun"), 1.35f }, { TEXT("rifle"), 1.2f }, { TEXT("lever_rifle"), 0.95f }, { TEXT("bar"), 0.6f }, { TEXT("thompson"), 0.3f } };
		float Strength = 0.7f;
		for (const FKick& Entry : Kicks)
		{
			Strength = Weapon == Entry.Gun ? Entry.Strength : Strength;
		}
		AddRecoilPose(Strength);
	}
		LastShotDown = Condition == EBCCondition::Down ? GetWorld()->GetTimeSeconds() : LastShotDown;
		break;
	case EBCCombatAction::None:
		// Running, a jump or a car door has stopped the reload.
		if (UAnimInstance* Playing = ReloadMontage.IsValid() ? GetMesh()->GetAnimInstance() : nullptr)
		{
			Playing->Montage_Stop(0.15f, ReloadMontage.Get());
			ReloadMontage = nullptr;
		}
		break;
	case EBCCombatAction::Reload: Try(TEXT("reload_") + WeaponName, TEXT("reload"), true); break;
	case EBCCombatAction::ReloadRound: Try(TEXT("reload_round_") + WeaponName, TEXT("reload_round"), true); break;
	case EBCCombatAction::Equip:
	{
		// Variant 1 puts it away: the way back, not the same movement once more with an empty hand.
		const TCHAR* Way = Variant == 1 ? TEXT("holster") : TEXT("equip");
		const bool bLong = StanceOf(Weapon) == EBCHoldStance::LongGun;
		if (!PlayLocal(FName(FString::Printf(TEXT("%s_%s"), Way, *WeaponName)), true, false, 1.f, 0.f, Seconds) && !(bLong && PlayLocal(FName(FString(Way) + TEXT("_long")), true, false, 1.f, 0.f, Seconds)) && !PlayLocal(FName(Way), true, false, 1.f, 0.f, Seconds) && Variant != 1)
		{
			PlayLocal(TEXT("equip"), true, false, 1.f, 0.f, Seconds);
		}
		break;
	}
	case EBCCombatAction::MeleeSwing: Try(FString::Printf(TEXT("melee_%d"), Variant), TEXT("melee"), bMoving); break;
	case EBCCombatAction::MeleeHeavy: Try(TEXT("melee_heavy"), TEXT("melee"), bMoving); break;
	case EBCCombatAction::Takedown: Try(TEXT("takedown"), TEXT("melee"), false); break;
	case EBCCombatAction::Block: Try(TEXT("block"), TEXT("block"), true); break;
	case EBCCombatAction::Parry: Try(TEXT("parry"), TEXT("block"), true); break;
	case EBCCombatAction::Throw: Try(TEXT("throw_") + WeaponName, TEXT("throw"), true); break;
	case EBCCombatAction::GrappleStart: Try(TEXT("grapple"), TEXT("grapple"), true); break;
	case EBCCombatAction::GrappleChoke: Try(TEXT("choke"), TEXT("grapple"), true); break;
	case EBCCombatAction::GrappleShove: Try(TEXT("shove"), TEXT("melee"), true); break;
	case EBCCombatAction::Held: Try(TEXT("held"), TEXT("hands_up"), true); break;
	case EBCCombatAction::HitReact:
	{
		FBCHitCode Hit = FBCHitCode::Read(Variant, *this);
		if (!Hit.bWay && GetWorld()->GetTimeSeconds() - LastBlowTime < 0.2)
		{
			// The owner hears of it by OnHurt, which comes first and knows the place.
			Hit.Way = LastBlow;
		}
		ReactToHit(Hit.Way, 0.5f, Hit.Part);
		break;
	}
	case EBCCombatAction::Stagger: ReactToHit(GetWorld()->GetTimeSeconds() - LastBlowTime < 0.3 ? LastBlow : -GetActorForwardVector(), 1.f); Try(TEXT("stagger"), TEXT("hit"), false); break;
	default: break;
	}
}

bool ABCCharacter::PlayLocal(FName Clip, bool bUpperBody, bool bLoop, float Rate, float StartAt, float Seconds)
{
	const UBCAnimSet* Set = Appearance->GetAnimSet();
	const FBCClip* Found = Set ? Set->Find(Clip) : nullptr;
	if (!Found && Set)
	{
		// The game asks for more than has been made. The nearest one we have; the hands go where they belong by themselves, see PlayReach.
		struct FStandIn
		{
			const TCHAR* Asked;
			const TCHAR* Has;
			bool bWholeBody;
		};
		static const FStandIn StandIns[] = {
			{ TEXT("fix_wheel"), TEXT("repair"), false }, { TEXT("kick_door"), TEXT("kick"), true }, { TEXT("grab_money"), TEXT("search"), false }, { TEXT("crack_safe"), TEXT("use"), false }, { TEXT("pick_lock"), TEXT("use"), false },
			{ TEXT("pry"), TEXT("repair"), false }, { TEXT("work"), TEXT("repair"), false }, { TEXT("plant"), TEXT("pickup"), false }, { TEXT("shout"), TEXT("talk_2"), false }, { TEXT("give"), TEXT("serve"), false }
		};
		for (const FStandIn& Entry : StandIns)
		{
			if (Clip == Entry.Asked)
			{
				Found = Set->Find(Entry.Has);
				bUpperBody = bUpperBody && !Entry.bWholeBody;
				break;
			}
		}
	}
	if (Reach.bActive && Reach.Clip == Clip && (Clip == TEXT("pickup") || Clip == TEXT("search")) && Reach.At.Z - GetMesh()->GetComponentLocation().Z < 66.0 && !IsCrouched() && Set && Set->Find(TEXT("kneel")))
	{
		// They get down on one knee, and the hands go where it lies: UBCAnimInstance::FindReach.
		return true;
	}
	// On one knee: that is no matter of the arms alone.
	bUpperBody = bUpperBody && !(Clip == TEXT("fix_wheel") && Set && Set->Find(Clip));
	UAnimInstance* Anim = GetMesh()->GetAnimInstance();
	if (!Found || !Anim)
	{
		return false;
	}
	UAnimSequenceBase* Asset = Found->Animation;
	const float Length = Asset->GetPlayLength();
	const float PlayRate = Seconds > 0.05f && Length > 0.05f ? FMath::Clamp(Length / Seconds, 0.4f, 3.f) : FMath::Max(0.05f, Rate);
	float Start = FMath::Max(0.f, StartAt * PlayRate);
	if (bLoop && Length > 0.05f)
	{
		Start = FMath::Fmod(Start, Length);
	}
	else if (Start >= Length - 0.05f)
	{
		return true;
	}
	if (UAnimMontage* Montage = Cast<UAnimMontage>(Asset))
	{
		Anim->Montage_Play(Montage, PlayRate, EMontagePlayReturnType::MontageLength, Start);
	}
	else
	{
		UAnimMontage* Begun = Anim->PlaySlotAnimationAsDynamicMontage(Asset, bUpperBody ? UpperBodySlot : FullBodySlot, Clip == TEXT("hands_up") ? 0.4f : 0.18f, Clip == TEXT("hands_up") ? 0.45f : 0.25f, PlayRate, bLoop ? 10000 : 1, -1.f, Start);
		PlainTalk = Clip == TEXT("talk") ? Begun : nullptr;
		if (Clip.ToString().StartsWith(TEXT("reload")))
		{
			ReloadMontage = Begun;
		}
	}
	return true;
}

bool ABCCharacter::HasFreeHands() const
{
	UAnimInstance* Anim = GetMesh()->GetAnimInstance();
	if (!Anim || Condition != EBCCondition::Able || bRagdoll || Seat.Vehicle || bCarrying || Dragging || LeftGrip.IsValid() || Reach.bActive || IsCrouched() || IsGunOut() || IsAimingNow() || GetVelocity().SizeSquared() > FMath::Square(60.0))
	{
		return false;
	}
	const UAnimMontage* Active = Anim->GetCurrentActiveMontage();
	return !Active || Active == TalkMontage.Get() || Active == PlainTalk.Get();
}

void ABCCharacter::PlayGesture(FName Clip, float Seconds, bool bHold)
{
	const UBCAnimSet* Set = Appearance->GetAnimSet();
	const FBCClip* Found = Set ? Set->Find(Clip) : nullptr;
	UAnimInstance* Anim = GetMesh()->GetAnimInstance();
	const UAnimMontage* Active = Anim ? Anim->GetCurrentActiveMontage() : nullptr;
	if (!Found || !Found->Animation || Cast<UAnimMontage>(Found->Animation) || !Anim || (Active && Active != TalkMontage.Get() && Active != PlainTalk.Get()) || !GetMesh()->WasRecentlyRendered(0.5f))
	{
		return;
	}
	const float Soft = bHold ? 0.45f : 0.22f;
	TalkMontage = Anim->PlaySlotAnimationAsDynamicMontage(Found->Animation, UpperBodySlot, Soft, Soft, 1.f, bHold ? 100 : 1);
	TalkUntil = GetWorld()->GetTimeSeconds() + Seconds;
}

void ABCCharacter::EndGesture(bool bNow)
{
	UAnimMontage* Talking = TalkMontage.Get();
	UAnimInstance* Anim = Talking ? GetMesh()->GetAnimInstance() : nullptr;
	if (!Anim || !Anim->Montage_IsPlaying(Talking))
	{
		TalkMontage = nullptr;
		return;
	}
	const bool bNeeded = bNow || !HasFreeHands();
	if (bNeeded || GetWorld()->GetTimeSeconds() > TalkUntil)
	{
		Anim->Montage_Stop(bNeeded ? 0.15f : 0.45f, Talking);
		TalkMontage = nullptr;
	}
}

void ABCCharacter::PlayClip(FName Clip, bool bUpperBody, bool bLoop, float Rate)
{
	if (!HasAuthority())
	{
		if (IsLocallyControlled() && !Clip.IsNone())
		{
			// The hand moves at once; the server's own clip arrives a round trip later and is not started again.
			PredictedClip = Clip;
			PredictedAt = GetWorld()->GetTimeSeconds();
			if (PlayLocal(Clip, bUpperBody, bLoop, Rate, 0.f))
			{
				PlayingClip = Clip;
			}
		}
		return;
	}
	if (IsBoardClip(Clip))
	{
		// Only when they really stand at the door: behind the car or on its other side the way out of the seat would lead through the metal.
		const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(LeftVehicle.Get());
		if (!Car || FVector::DistSquared2D(Car->GetDoorTransform(LeftSeat).GetLocation(), GetActorLocation()) > FMath::Square(75.0))
		{
			return;
		}
	}
	ClipRep.Clip = Clip;
	++ClipRep.Serial;
	ClipRep.Serial = ClipRep.Serial == 0 ? 1 : ClipRep.Serial;
	ClipRep.bUpperBody = bUpperBody;
	ClipRep.bLoop = bLoop;
	ClipRep.bWarp = false;
	ClipRep.bReach = false;
	ClipRep.Vehicle = nullptr;
	if (IsBoardClip(Clip))
	{
		ClipRep.Vehicle = LeftVehicle.Get();
		ClipRep.VehicleSeat = static_cast<uint8>(LeftSeat);
	}
	ClipRep.Rate = FMath::Clamp(Rate, 0.1f, 5.f);
	ClipRep.StartTime = GetServerTime();
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, ClipRep, this);
	PlayClipLocal(true);
}

void ABCCharacter::PlayReach(FName Clip, bool bLoop, const FVector& At)
{
	if (!HasAuthority())
	{
		if (IsLocallyControlled())
		{
			StartReach(Clip, bLoop, At, 0.f);
			PlayClip(Clip, true, bLoop, 1.f);
		}
		return;
	}
	ClipRep.Clip = Clip;
	++ClipRep.Serial;
	ClipRep.Serial = ClipRep.Serial == 0 ? 1 : ClipRep.Serial;
	ClipRep.bUpperBody = true;
	ClipRep.bLoop = bLoop;
	ClipRep.bWarp = false;
	ClipRep.bReach = true;
	ClipRep.Vehicle = nullptr;
	ClipRep.WarpLocation = At;
	ClipRep.Rate = 1.f;
	ClipRep.StartTime = GetServerTime();
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, ClipRep, this);
	PlayClipLocal(true);
}

void ABCCharacter::TurnTowards(const FVector& At, AActor* Whom)
{
	if (!HasAuthority() && !IsLocallyControlled())
	{
		return;
	}
	BCMovement->TurnTo(At, 0.7f);
	const APlayerController* Mine = Whom && IsLocallyControlled() ? Cast<APlayerController>(GetController()) : nullptr;
	if (ABCPlayerCameraManager* Lens = Mine ? Cast<ABCPlayerCameraManager>(Mine->PlayerCameraManager) : nullptr)
	{
		Lens->TakeIn(Whom);
	}
}

void ABCCharacter::StepBefore(const FVector& Hand, const FVector& Front)
{
	StepUntil = 0.0;
	if (!IsLocallyControlled() || ActiveSeat.Vehicle || Dragging || !CanAct() || BCMovement->bWantsAim || BCMovement->MovementMode != MOVE_Walking || !BCMovement->IsBCMode(EBCMoveMode::None))
	{
		return;
	}
	const FVector From = GetActorLocation();
	const FVector Off = FVector(From.X - Hand.X, From.Y - Hand.Y, 0.0);
	FVector Side = Off.GetSafeNormal();
	// From the front one stands straight before it. Whoever reaches over the counter stays on their side of it.
	if (!Front.IsNearlyZero() && (Side.IsNearlyZero() || FVector::DotProduct(Side, Front) > 0.3))
	{
		Side = Front;
	}
	if (Side.IsNearlyZero())
	{
		return;
	}
	const double Arm = 62.0 * GetMesh()->GetRelativeScale3D().Z;
	FVector Place = FVector(Hand.X, Hand.Y, From.Z) + Side * Arm;
	const double Far = FVector::Dist2D(From, Place);
	if (Far < 10.0 || Far > 200.0)
	{
		return;
	}
	// Up to whatever stands in between, no further.
	const UCapsuleComponent& Capsule = *GetCapsuleComponent();
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(Capsule.GetScaledCapsuleRadius() * 0.9f, Capsule.GetScaledCapsuleHalfHeight() * 0.8f);
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(BCStep), false, this);
	FHitResult Hit;
	if (GetWorld()->SweepSingleByChannel(Hit, From, Place, FQuat::Identity, ECC_Pawn, Shape, Params))
	{
		if (Hit.bStartPenetrating || Hit.Time * Far < 10.0)
		{
			return;
		}
		Place = FMath::Lerp(From, Place, static_cast<double>(Hit.Time));
	}
	StepPlace = Place;
	StepUntil = GetWorld()->GetTimeSeconds() + FMath::Max(0.65, Far / 150.0);
}

void ABCCharacter::TickStep()
{
	if (StepUntil <= 0.0)
	{
		return;
	}
	const FVector To = FVector(StepPlace.X - GetActorLocation().X, StepPlace.Y - GetActorLocation().Y, 0.0);
	const double Far = To.Size();
	if (Far < 5.0 || GetWorld()->GetTimeSeconds() > StepUntil || !CanAct() || ActiveSeat.Vehicle || BCMovement->bWantsAim || BCMovement->MovementMode != MOVE_Walking)
	{
		StepUntil = 0.0;
		return;
	}
	// At a walk, slower at the end.
	AddMovementInput(To / Far, static_cast<float>(FMath::Clamp(Far / 80.0, 0.12, 0.34)));
}

void ABCCharacter::StartReach(FName Clip, bool bLoop, const FVector& At, float Age)
{
	if (Age < 0.3f)
	{
		// Nobody opens a door over their shoulder.
		TurnTowards(At);
	}
	const double Now = GetWorld()->GetTimeSeconds();
	if (Reach.bActive && Reach.Clip == Clip && Now - Reach.Start < 1.0 && IsLocallyControlled())
	{
		// Begun here before the server knew: the same one comes back now.
		Reach.At = At;
		return;
	}
	Reach.bActive = bLoop || Age < 1.f;
	Reach.bLoop = bLoop;
	Reach.Clip = Clip;
	Reach.At = At;
	Reach.Start = Now - Age;
}

void ABCCharacter::PlayWarpedClip(FName Clip, const FTransform& Target, float Rate)
{
	PlayCarClip(Clip, Target, Rate, 0.f);
}

void ABCCharacter::PlayCarClip(FName Clip, const FTransform& Target, float Rate, float Skip)
{
	if (!HasAuthority())
	{
		return;
	}
	ClipRep.Clip = Clip;
	++ClipRep.Serial;
	ClipRep.Serial = ClipRep.Serial == 0 ? 1 : ClipRep.Serial;
	ClipRep.bUpperBody = false;
	ClipRep.bLoop = false;
	ClipRep.bWarp = true;
	ClipRep.bReach = false;
	ClipRep.Vehicle = nullptr;
	if (IsBoardClip(Clip))
	{
		// The target is a seat; whose, the vehicle there knows.
		const UBCVehicleServiceBase* Service = UBCVehicleServiceBase::Get(this);
		APawn* Car = Service ? Service->FindVehicle(Target.GetLocation(), 600.f) : nullptr;
		const IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Car);
		const int32 Place = Vehicle ? Vehicle->FindSeatOf(this) : INDEX_NONE;
		if (Place != INDEX_NONE)
		{
			ClipRep.Vehicle = Car;
			ClipRep.VehicleSeat = static_cast<uint8>(Place);
		}
	}
	ClipRep.WarpLocation = Target.GetLocation();
	ClipRep.WarpRotation = Target.Rotator();
	ClipRep.Rate = FMath::Clamp(Rate, 0.1f, 5.f);
	ClipRep.Skip = Skip;
	ClipRep.StartTime = GetServerTime();
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, ClipRep, this);
	// The owner starts the clip half a round trip later, so all moves until the end differ. The end is decided here anyway.
	WarpUntil = GetServerTime() + 5.f;
	BCMovement->bIgnoreClientMovementErrorChecksAndCorrection = true;
	PlayClipLocal(true);
}

bool ABCCharacter::HasClip(FName Clip) const
{
	const UBCAnimSet* Set = Appearance ? Appearance->GetAnimSet() : nullptr;
	return Set && Set->Find(Clip);
}

float ABCCharacter::GetHaste() const
{
	return SinceHurt < 6.f ? BCCarClips::Haste : 1.f;
}

void ABCCharacter::StopClip(FName Clip)
{
	if (Reach.Clip == Clip)
	{
		Reach.bActive = false;
	}
	if (HasAuthority() && ClipRep.Clip == Clip)
	{
		ClipRep.Clip = NAME_None;
		++ClipRep.Serial;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, ClipRep, this);
		PlayClipLocal(true);
	}
	else if (!HasAuthority() && IsLocallyControlled() && PlayingClip == Clip && !Clip.IsNone())
	{
		PlayingClip = NAME_None;
		PredictedClip = NAME_None;
		if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
		{
			Anim->Montage_Stop(0.2f);
		}
	}
}

void ABCCharacter::OnRep_ClipRep()
{
	PlayClipLocal(false);
}

void ABCCharacter::PlayClipLocal(bool bFresh)
{
	if (ClipRep.bReach && !ClipRep.Clip.IsNone())
	{
		StartReach(ClipRep.Clip, ClipRep.bLoop, ClipRep.WarpLocation, bFresh ? 0.f : FMath::Max(0.f, GetServerTime() - ClipRep.StartTime));
	}
	else
	{
		Reach.bActive = false;
	}
	UAnimInstance* Anim = GetMesh()->GetAnimInstance();
	if (!Anim)
	{
		return;
	}
	if (!bFresh && !PredictedClip.IsNone())
	{
		const bool bSame = !ClipRep.bWarp && ClipRep.Clip == PredictedClip && PlayingClip == PredictedClip && GetWorld()->GetTimeSeconds() - PredictedAt < 1.0;
		PredictedClip = NAME_None;
		if (bSame)
		{
			return;
		}
	}
	if (!PlayingClip.IsNone() && PlayingClip != ClipRep.Clip)
	{
		Anim->Montage_Stop(0.25f);
	}
	PlayingClip = ClipRep.Clip;
	if (IsBoardClip(ClipRep.Clip))
	{
		StartBoard(bFresh ? 0.f : GetServerTime() - ClipRep.StartTime);
		return;
	}
	EndBoard();
	if (ClipRep.Clip.IsNone())
	{
		return;
	}
	const bool bPair = ClipRep.Clip == HelpUp || ClipRep.Clip == HelpedUp || IsBeingArrested();
	if (bPair && (bFresh || GetServerTime() - ClipRep.StartTime < 1.f))
	{
		// Every machine turns them, also that of the player who is turned.
		SetActorRotation(FRotator(0.0, ClipRep.WarpRotation.Yaw, 0.0));
		PairUntil = GetWorld()->GetTimeSeconds() + (IsBeingArrested() ? 3.0 : 1.45);
	}
	if (ClipRep.bWarp)
	{
		MotionWarping->AddOrUpdateWarpTargetFromLocationAndRotation(WarpTarget, ClipRep.WarpLocation, ClipRep.WarpRotation);
	}
	// The latency itself is not worth skipping frames for; a late joiner starts where the clip is now.
	const float Age = bFresh ? 0.f : GetServerTime() - ClipRep.StartTime;
	PlayLocal(ClipRep.Clip, ClipRep.bUpperBody, ClipRep.bLoop, ClipRep.Rate, Age > 0.5f ? Age : 0.f);
	const bool bGrip = ClipRep.Clip == TEXT("arrested");
	if (Age <= 0.5f && (bGrip || ClipRep.Clip == TEXT("cuffed")))
	{
		// With the officer's grip they click when both hands are behind the back.
		GetWorldTimerManager().SetTimer(CuffTimer, FTimerDelegate::CreateWeakLambda(this, [this, Clip = ClipRep.Clip]()
		{
			UBCAudioServiceBase* Audio = ClipRep.Clip == Clip ? UBCAudioServiceBase::Get(this) : nullptr;
			if (Audio)
			{
				Audio->PlayAt(TEXT("handcuffs"), GetActorLocation());
			}
		}), bGrip ? 2.35f : 0.25f, false);
	}
}

// ---------------------------------------------------------------- between door and seat

bool ABCCharacter::IsBoardClip(FName Clip)
{
	const FString Name = Clip.ToString();
	return Name.StartsWith(BCCarClips::OldIn.Name) || Name.StartsWith(BCCarClips::OldOut.Name) || Name.StartsWith(BCCarClips::GetIn.Name) || Name.StartsWith(BCCarClips::GetOut.Name) || Name.StartsWith(BCCarClips::Thief);
}

void ABCCharacter::StartBoard(float Age)
{
	const FString Name = ClipRep.Clip.ToString();
	const bool bNewOut = Name.StartsWith(BCCarClips::GetOut.Name);
	const bool bLeaving = bNewOut || Name.StartsWith(BCCarClips::OldOut.Name);
	const FBCCarClip& Times = bNewOut ? BCCarClips::GetOut : BCCarClips::OldOut;
	const IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(ClipRep.Vehicle.Get());
	// Somebody who joins later finds them seated or gone.
	if (!Vehicle || Age > 2.f || (!bLeaving && Seat.Vehicle) || Condition != EBCCondition::Able || bRagdoll)
	{
		EndBoard();
		return;
	}
	const AActor* Car = ClipRep.Vehicle.Get();
	const FTransform DoorAt = Vehicle->GetDoorTransform(ClipRep.VehicleSeat);
	const FVector SeatAt = Vehicle->GetSeatTransform(ClipRep.VehicleSeat).GetLocation();
	const EBCSeatRole Role = Vehicle->GetSeatRole(ClipRep.VehicleSeat);
	const double Way = FVector::Dist2D(DoorAt.GetLocation(), SeatAt);
	const double Height = SeatAt.Z - DoorAt.GetLocation().Z;
	const UBCAnimSet* Set = Appearance->GetAnimSet();
	const FName ClimbClip = Name.EndsWith(TEXT("_r")) ? FName(TEXT("climb_down_r")) : FName(TEXT("climb_down_l"));
	// From the bench of a wagon there is a clip of its own; up it goes without one.
	const bool bFromBench = bLeaving && Vehicle->IsTeam() && Set && Set->Find(ClimbClip) && Way > 70.0 && Way < 240.0 && Height < 230.0;
	if (!bFromBench && !BCCarClips::Fits(Role, DoorAt.GetLocation(), SeatAt))
	{
		// Saddles, truck beds and running boards are not reached through a car door.
		EndBoard();
		return;
	}
	Board.bActive = true;
	Board.bLeaving = bLeaving;
	Board.bLeftSide = !Name.EndsWith(TEXT("_r"));
	Board.Clip = bFromBench ? ClimbClip : ClipRep.Clip;
	const FName RearClip = BCCarClips::Rear(Board.Clip);
	Board.bRear = !bFromBench && Vehicle->IsRearHinged(ClipRep.VehicleSeat) && Set && Set->Find(RearClip);
	if (Board.bRear)
	{
		// The same clip at the same times, for a door that opens the other way.
		Board.Clip = RearClip;
	}
	Board.bFromBench = bFromBench;
	Board.Vehicle = ClipRep.Vehicle.Get();
	Board.Seat = ClipRep.VehicleSeat;
	Board.bStays = Name.StartsWith(BCCarClips::Thief);
	// Down from the bench of a wagon as before, whatever the times of the door.
	Board.Rate = bFromBench ? 1.f : FMath::Max(0.1f, ClipRep.Rate);
	Board.Free = bFromBench ? BCCarClips::OldOut.Free : Times.Free;
	Board.Length = bFromBench ? BCCarClips::OldOut.Length : Times.Length;
	// The latency itself is not worth skipping frames for.
	Board.Age = Age > 0.5f ? Age : 0.f;
	Board.Time = Board.Age * Board.Rate + (bLeaving ? 0.f : ClipRep.Skip);
	Board.From = GetActorLocation();
	Board.FromYaw = static_cast<float>(GetActorRotation().Yaw);
	if (bLeaving)
	{
		return;
	}
	const FTransform& CarAt = Car->GetActorTransform();
	float Yaw = 0.f;
	FVector Ground = CarAt.TransformPosition(DoorOf(*Car, Board.Seat, Board.bLeftSide, Yaw));
	Ground.Z = GetMesh()->GetComponentLocation().Z;
	const float MeshYaw = static_cast<float>(GetDefault<ABCCharacter>(GetClass())->GetMesh()->GetRelativeRotation().Yaw);
	Board.Door = FTransform(FRotator(0.f, Yaw + MeshYaw, 0.f), Ground).GetRelativeTransform(CarAt);
	// They have walked here, so it is a hand's breadth. When something was in the way it can be more: then slower, not in one leap.
	Board.Glide = FMath::Clamp(static_cast<float>(FVector::Dist2D(Ground, Board.From)) / 220.f, DoorSeconds, 0.8f);
}

FVector ABCCharacter::DoorOf(const AActor& Car, int32 Place, bool bLeftSide, float& OutYaw)
{
	// The vehicle knows the door of the seat. The other side means: in by the near door and across the bench.
	const IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(&Car);
	const FTransform DoorAt = Vehicle ? Vehicle->GetDoorTransform(Place) : Car.GetActorTransform();
	FVector Local = Car.GetActorTransform().InverseTransformPosition(DoorAt.GetLocation());
	OutYaw = static_cast<float>(DoorAt.Rotator().Yaw);
	if (FMath::Abs(Local.Y) > 20.0 && (Local.Y < 0.0) != bLeftSide)
	{
		Local.Y = -Local.Y;
		OutYaw += 180.f;
	}
	return Local;
}

// ---------------------------------------------------------------- on foot to the door

void ABCCharacter::WalkToCar(AActor* Vehicle, int32 Place, FName Clip)
{
	if (!HasAuthority() || !Vehicle)
	{
		return;
	}
	CarWalk.Vehicle = Vehicle;
	CarWalk.Seat = static_cast<uint8>(FMath::Clamp(Place, 0, 255));
	CarWalk.bLeftSide = !Clip.ToString().EndsWith(TEXT("_r"));
	CarWalk.bHaste = GetHaste() > 1.f;
	CarWalkSince = GetServerTime();
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, CarWalk, this);
	PlanCarWalk();
}

void ABCCharacter::StopWalkToCar()
{
	if (HasAuthority() && CarWalk.Vehicle)
	{
		CarWalk.Vehicle = nullptr;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, CarWalk, this);
	}
	CarWay.Reset();
}

void ABCCharacter::OnRep_CarWalk()
{
	PlanCarWalk();
}

void ABCCharacter::PlanCarWalk()
{
	CarWay.Reset();
	AwayLast = -1.0;
	const AActor* Car = CarWalk.Vehicle;
	if (!Car || !IsLocallyControlled())
	{
		return;
	}
	StepUntil = 0.0;
	float Yaw = 0.f;
	const FVector Goal = DoorOf(*Car, CarWalk.Seat, CarWalk.bLeftSide, Yaw);
	FVector From = Car->GetActorTransform().InverseTransformPosition(GetActorLocation());
	From.Z = Goal.Z;
	const IBCAIVehicle* Shape = Cast<IBCAIVehicle>(Car);
	const FBox Print = Shape ? Shape->GetFootprint() : FBox(FVector(-200.0, -82.0, 0.0), FVector(200.0, 82.0, 170.0));
	// Flat: the height of the car says nothing about the way round it.
	const FBox Body(FVector(Print.Min.X, Print.Min.Y, Goal.Z - 50.0), FVector(Print.Max.X, Print.Max.Y, Goal.Z + 50.0));
	const auto IsFree = [&Body](const FVector& A, const FVector& B)
	{
		return !FMath::LineBoxIntersection(Body, A, B, B - A);
	};
	if (!IsFree(From, Goal))
	{
		const double X = 48.0;
		const FVector Corners[4] = {
			FVector(Print.Max.X + X, Print.Min.Y - X, Goal.Z), FVector(Print.Max.X + X, Print.Max.Y + X, Goal.Z),
			FVector(Print.Min.X - X, Print.Max.Y + X, Goal.Z), FVector(Print.Min.X - X, Print.Min.Y - X, Goal.Z)
		};
		// Past one corner or past two that lie side by side, whichever is shorter.
		double Best = TNumericLimits<double>::Max();
		for (int32 First = 0; First < 4; ++First)
		{
			const double Begin = FVector::Dist2D(From, Corners[First]);
			if (!IsFree(From, Corners[First]))
			{
				continue;
			}
			if (IsFree(Corners[First], Goal) && Begin + FVector::Dist2D(Corners[First], Goal) < Best)
			{
				Best = Begin + FVector::Dist2D(Corners[First], Goal);
				CarWay = { Corners[First] };
			}
			for (const int32 Step : { 1, 3 })
			{
				const FVector& Second = Corners[(First + Step) % 4];
				const double Length = Begin + FVector::Dist2D(Corners[First], Second) + FVector::Dist2D(Second, Goal);
				if (Length < Best && IsFree(Second, Goal))
				{
					Best = Length;
					CarWay = { Corners[First], Second };
				}
			}
		}
	}
	CarWay.Add(Goal);
}

void ABCCharacter::TickCarWalk()
{
	const AActor* Car = GetCarAhead();
	if (!Car || CarWay.IsEmpty() || !IsLocallyControlled() || !CanAct() || BCMovement->MovementMode != MOVE_Walking)
	{
		return;
	}
	BCMovement->bWantsCover = false;
	BCMovement->bWantsToCrouch = false;
	const FTransform& CarAt = Car->GetActorTransform();
	FVector To = CarAt.TransformPosition(CarWay[0]) - GetActorLocation();
	To.Z = 0.0;
	if (CarWay.Num() > 1 && To.SizeSquared() < FMath::Square(35.0))
	{
		CarWay.RemoveAt(0);
		To = CarAt.TransformPosition(CarWay[0]) - GetActorLocation();
		To.Z = 0.0;
	}
	const double Far = To.Size();
	double Left = Far;
	for (int32 Index = 1; Index < CarWay.Num(); ++Index)
	{
		Left += FVector::Dist2D(CarWay[Index - 1], CarWay[Index]);
	}
	if (Left < 8.0)
	{
		return;
	}
	// A walk; round the whole car they hurry. The last steps are short.
	double Speed = FMath::Clamp(Left / 1.8, static_cast<double>(BCCarClips::WalkSpeed), 330.0) * (CarWalk.bHaste ? BCCarClips::Haste : 1.f);
	Speed *= Left < 60.0 ? FMath::Max(0.45, Left / 60.0) : 1.0;
	if (Left < 60.0)
	{
		BCMovement->TurnTo(Car->GetActorLocation() + CarAt.TransformVectorNoScale(FVector(CarWay.Last().X, 0.0, 0.0)), 0.3f);
	}
	AddMovementInput(To / Far, static_cast<float>(FMath::Clamp(Speed / FMath::Max(1.f, BCMovement->GetMaxSpeed()), 0.1, 1.0)));
}

bool ABCCharacter::IsLeavingCar(const FVector& Push)
{
	const AActor* Car = GetCarAhead() ? GetCarAhead() : Board.bActive && !Board.bLeaving ? Board.Vehicle.Get() : nullptr;
	const double Now = GetWorld()->GetTimeSeconds();
	const FVector To = Car ? (Car->GetActorLocation() - GetActorLocation()).GetSafeNormal2D() : FVector::ZeroVector;
	if (!Car || Push.SizeSquared2D() < 0.2 || FVector::DotProduct(Push.GetSafeNormal2D(), To) > -0.2)
	{
		return false;
	}
	if (Now - AwayLast > 0.2)
	{
		AwaySince = Now;
	}
	AwayLast = Now;
	return Now - AwaySince > 0.12;
}

void ABCCharacter::EndBoard()
{
	if (Board.bActive)
	{
		Board.bActive = false;
		Board.Ended = GetWorld()->GetTimeSeconds();
	}
}

void ABCCharacter::TickBoard(float DeltaSeconds)
{
	const float Step = FMath::Min(DeltaSeconds, BCCarClips::LongestStep);
	if (Board.bActive || GetWorld()->GetTimeSeconds() - Board.Ended < 1.0)
	{
		// A little further than it lasts: the picture still fades out.
		Board.Age += Step;
		Board.Time += Step * Board.Rate;
	}
	if (!Board.bActive)
	{
		return;
	}
	const AActor* Car = Board.Vehicle.Get();
	if (!Car || bRagdoll || Condition != EBCCondition::Able)
	{
		EndBoard();
		return;
	}
	if (Board.bLeaving)
	{
		// Any movement ends it once they stand.
		if (Board.Time > Board.Length || Seat.Vehicle || (Board.Time > Board.Free && GetVelocity().SizeSquared2D() > FMath::Square(30.0)))
		{
			EndBoard();
		}
		return;
	}
	if (Seat.Vehicle || Board.Age > 6.f)
	{
		EndBoard();
		return;
	}
	if (GetLocalRole() == ROLE_SimulatedProxy)
	{
		// The server moves them; the animation stands at the door in any case.
		return;
	}
	// The capsule follows to the door, also beside a car that rolls. Its height stays its own.
	const FTransform Door = Board.Door * Car->GetActorTransform();
	const float MeshYaw = static_cast<float>(GetDefault<ABCCharacter>(GetClass())->GetMesh()->GetRelativeRotation().Yaw);
	const float DoorYaw = static_cast<float>(Door.Rotator().Yaw) - MeshYaw;
	const float Share = Board.Share();
	const FVector Goal(Door.GetLocation().X, Door.GetLocation().Y, GetActorLocation().Z);
	const FVector Start(Board.From.X, Board.From.Y, Goal.Z);
	const float Yaw = Board.FromYaw + FMath::FindDeltaAngleDegrees(Board.FromYaw, DoorYaw) * Share;
	SetActorLocationAndRotation(FMath::Lerp(Start, Goal, Share), FRotator(0.f, Yaw, 0.f), false, nullptr, ETeleportType::None);
}

bool ABCCharacter::IsClimbingOut() const
{
	return Board.bActive && Board.bLeaving && Board.Time < Board.Free;
}

// ---------------------------------------------------------------- seats

void ABCCharacter::SetPersonCollision(bool bOn)
{
	GetCapsuleComponent()->SetCollisionEnabled(bOn ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
}

void ABCCharacter::EnterSeat(const FBCSeat& NewSeat)
{
	if (!HasAuthority() || !NewSeat.Vehicle || NewSeat == Seat)
	{
		return;
	}
	if (bIsCrouched)
	{
		UnCrouch();
	}
	Seat = NewSeat;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Seat, this);
	ApplySeat();
}

void ABCCharacter::LeaveSeat(const FVector& Location, const FRotator& Rotation)
{
	if (!HasAuthority() || !Seat.Vehicle)
	{
		return;
	}
	const FVector CarVelocity = Seat.Vehicle->GetVelocity();
	LeftVehicle = Seat.Vehicle.Get();
	LeftSeat = Seat.Index;
	Seat = FBCSeat();
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Seat, this);
	ApplySeat();

	const FRotator Upright(0.f, Rotation.Yaw, 0.f);
	FVector Spot = Location + FVector(0.f, 0.f, 4.f);
	const UWorld* World = GetWorld();
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(GetCapsuleComponent()->GetScaledCapsuleRadius(), GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 4.f);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCLeaveSeat), false, this);
	for (int32 Try = 0; Try < 25; ++Try)
	{
		// Asked spot first, then rings around it, then higher.
		const FVector Offset = Try == 0 ? FVector::ZeroVector : FRotator(0.f, Upright.Yaw + 45.f * Try, 0.f).Vector() * (70.f + 60.f * ((Try - 1) / 8)) + FVector(0.f, 0.f, 25.f * ((Try - 1) / 8));
		if (!World->OverlapBlockingTestByChannel(Spot + Offset, FQuat::Identity, ECC_Pawn, Shape, Params))
		{
			Spot += Offset;
			break;
		}
	}
	SetActorLocationAndRotation(Spot, Upright, false, nullptr, ETeleportType::TeleportPhysics);
	// Jumping from a moving car
	BCMovement->Velocity = CarVelocity;
	SeatExit.Location = Spot;
	SeatExit.Velocity = CarVelocity;
	SeatExit.Yaw = static_cast<float>(Upright.Yaw);
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, SeatExit, this);
	if (CarVelocity.SizeSquared() > FMath::Square(700.f))
	{
		KnockDown(CarVelocity * BCMovement->Mass * 0.01f, 1.5f + static_cast<float>(CarVelocity.Size()) * 0.0006f);
	}
	else if (!BCGroundRescue::IsLoaded(World, Spot))
	{
		HoldForGround();
	}
}

void ABCCharacter::OnRep_Seat()
{
	ApplySeat();
}

FVector ABCCharacter::GetSeatSlip() const
{
	const float Since = static_cast<float>(GetWorld()->GetTimeSeconds() - SeatSlipAt);
	const USceneComponent* Parent = Seat.Vehicle && Since < SlipSeconds ? GetRootComponent()->GetAttachParent() : nullptr;
	return Parent ? Parent->GetComponentTransform().TransformVector(SeatSlip) * (1.0 - FMath::SmoothStep(0.f, 1.f, Since / SlipSeconds)) : FVector::ZeroVector;
}

void ABCCharacter::ApplySeat()
{
	if (Seat.Vehicle)
	{
		if (bRagdoll)
		{
			StopRagdoll();
		}
		BCMovement->bWantsCover = false;
		BCMovement->bWantsAim = false;
		BCMovement->StopMovementImmediately();
		BCMovement->DisableMovement();
		BCMovement->SetComponentTickEnabled(false);
		BCMovement->bIgnoreClientMovementErrorChecksAndCorrection = true;
		SetPersonCollision(false);
		USceneComponent* Parent = Seat.Attach ? Seat.Attach.Get() : Seat.Vehicle->GetRootComponent();
		if (Parent)
		{
			// Where a clip has led to the seat nothing is left of this. Without one, or from another seat, the body comes after instead of being there at once.
			const FVector Hips = GetMesh()->GetBoneIndex(HipsBone) != INDEX_NONE ? GetMesh()->GetBoneLocation(HipsBone) : GetActorLocation();
			SeatSlip = Parent->GetComponentTransform().InverseTransformPosition(Hips) - FVector(Seat.Offset);
			const double Off = SeatSlip.Size();
			SeatSlipAt = Cast<IBCVehicleInterface>(Seat.Vehicle.Get()) && Off > 6.0 && Off < 280.0 ? GetWorld()->GetTimeSeconds() : -100.0;
			AttachToComponent(Parent, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Seat.Socket);
			SetActorRelativeLocation(Seat.Offset);
		}
		bSeatApplied = true;
	}
	else if (bSeatApplied)
	{
		bSeatApplied = false;
		DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		SetActorRotation(FRotator(0.f, GetActorRotation().Yaw, 0.f));
		if (GetLocalRole() == ROLE_AutonomousProxy)
		{
			// Or the owner would start inside the car and be squeezed out of it.
			SetActorLocationAndRotation(FVector(SeatExit.Location), FRotator(0.f, SeatExit.Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
		}
		SetPersonCollision(true);
		BCMovement->SetComponentTickEnabled(true);
		BCMovement->bIgnoreClientMovementErrorChecksAndCorrection = false;
		if (!bHoldForGround)
		{
			BCMovement->SetMovementMode(MOVE_Falling);
			if (GetLocalRole() == ROLE_AutonomousProxy)
			{
				BCMovement->Velocity = FVector(SeatExit.Velocity);
			}
		}
	}
	ActiveSeat = Seat;
}

FString ABCCharacter::WhatHolds() const
{
	FString Out;
	if (bLocked)
	{
		for (const FName Source : Locks)
		{
			Out += Source.ToString() + TEXT(" ");
		}
		Out += Locks.IsEmpty() ? TEXT("a lock of the host ") : TEXT("");
	}
	if (bHoldForGround)
	{
		Out += TEXT("waiting for the ground ");
	}
	else if (BCMovement->MovementMode == MOVE_None && !ActiveSeat.Vehicle && !bRagdoll && !GetAttachParentActor())
	{
		Out += TEXT("no way of moving ");
	}
	return Out;
}

void ABCCharacter::LetGo()
{
	if (HasAuthority())
	{
		Locks.Reset();
		bLocked = false;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, bLocked, this);
	}
	if (bHoldForGround)
	{
		// Any ground will do now, with or without the word of the owner. Without any, TickGroundHold puts them on the road.
		GroundHoldTime = FMath::Max(GroundHoldTime, LetGoSeconds + 1.f);
	}
	else if (BCMovement->MovementMode == MOVE_None && !ActiveSeat.Vehicle && !bRagdoll && !GetAttachParentActor())
	{
		BCMovement->SetMovementMode(MOVE_Falling);
	}
}

void ABCCharacter::ResolveSeat()
{
	if (HasAuthority() && bSeatApplied && !IsValid(Seat.Vehicle))
	{
		// The car, the chair or the friend's shoulder is gone, and nobody has set them down.
		UE_LOG(LogBC, Warning, TEXT("Stuck: %s sat in something that is gone. Let go."), *Look.CastId.ToString());
		Seat = FBCSeat();
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Seat, this);
		SeatExit.Location = GetActorLocation() + FVector(0.0, 0.0, 60.0);
		SeatExit.Velocity = FVector::ZeroVector;
		SeatExit.Yaw = static_cast<float>(GetActorRotation().Yaw);
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, SeatExit, this);
		ApplySeat();
		SetActorLocation(FVector(SeatExit.Location), false, nullptr, ETeleportType::TeleportPhysics);
		HoldForGround();
	}
	if (Seat.Vehicle)
	{
		ActiveSeat = Seat;
		return;
	}
	if (bSeatApplied && !HasAuthority() && Seat == FBCSeat())
	{
		// The car vanished here while they sat in it, and they got out before it came back: nothing changed that would have told us.
		ApplySeat();
	}
	AActor* Parent = GetAttachParentActor();
	const IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Parent);
	const int32 Index = Vehicle ? Vehicle->FindSeatOf(this) : INDEX_NONE;
	if (Index == INDEX_NONE)
	{
		ActiveSeat = FBCSeat();
		return;
	}
	ActiveSeat.Vehicle = Parent;
	ActiveSeat.Index = static_cast<uint8>(Index);
	const EBCSeatRole Role = Vehicle->GetSeatRole(Index);
	ActiveSeat.Pose = Role == EBCSeatRole::Driver ? EBCSeatPose::Drive : Role == EBCSeatRole::RunningBoard ? EBCSeatPose::Stand : IsAimingNow() ? EBCSeatPose::LeanOut : EBCSeatPose::Passenger;
}

// ---------------------------------------------------------------- look

void ABCCharacter::OnRep_Look()
{
	if (HasActorBegunPlay() || IsActorBeginningPlay())
	{
		Appearance->ApplyLook(Look);
	}
}

void ABCCharacter::SetCast(FName CastId)
{
	if (!HasAuthority() || Look.CastId == CastId)
	{
		return;
	}
	if (SpecialEnds > 0.0)
	{
		// While the old name still says which one it was.
		EndSpecial();
	}
	const bool bMaskOn = Look.bMaskOn;
	Look = FBCLook();
	Look.CastId = CastId;
	Look.bMaskOn = bMaskOn;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Look, this);
	OnRep_Look();
	RaiseEvent(BCCharacterTags::CastChanged, nullptr, this, CastId, 0.f);
}

void ABCCharacter::SetPlayerSide(bool bSide)
{
	if (HasAuthority() && bPlayerSide != bSide)
	{
		bPlayerSide = bSide;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, bPlayerSide, this);
	}
}

void ABCCharacter::SetFreeVault(bool bFree)
{
	if (HasAuthority() && bFreeVault != bFree)
	{
		bFreeVault = bFree;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, bFreeVault, this);
	}
}

void ABCCharacter::SetLimp(bool bOn)
{
	if (HasAuthority() && bLimps != bOn)
	{
		bLimps = bOn;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, bLimps, this);
	}
}

void ABCCharacter::SetOutfit(FName Outfit)
{
	if (HasAuthority() && Look.Outfit != Outfit)
	{
		Look.Outfit = Outfit;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Look, this);
		OnRep_Look();
	}
}

void ABCCharacter::SetHat(FName Hat)
{
	if (HasAuthority() && Look.Hat != Hat)
	{
		Look.Hat = Hat;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Look, this);
		OnRep_Look();
	}
}

void ABCCharacter::SetMask(FName Mask, bool bOn)
{
	if (!HasAuthority())
	{
		return;
	}
	const bool bToggled = Look.bMaskOn != bOn;
	if (!Mask.IsNone())
	{
		Look.Mask = Mask;
	}
	Look.bMaskOn = bOn;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Look, this);
	OnRep_Look();
	if (bToggled)
	{
		PlayClip(TEXT("mask"), true, false, 1.f);
		RaiseEvent(BCCharacterTags::Mask, nullptr, this, Look.Mask, bOn ? 1.f : 0.f);
	}
}

void ABCCharacter::RequestMask(bool bOn)
{
	if (HasAuthority())
	{
		SetMask(NAME_None, bOn);
	}
	else
	{
		ServerSetMask(bOn);
	}
}

void ABCCharacter::ServerSetMask_Implementation(bool bOn)
{
	if (Condition == EBCCondition::Able && Look.bMaskOn != bOn)
	{
		SetMask(NAME_None, bOn);
	}
}

void ABCCharacter::SetHoldStance(EBCHoldStance Stance)
{
	if (!HasAuthority())
	{
		return;
	}
	// Weapons set the stance by themselves; only carrying has to be told, and None gives it back.
	bCarrying = Stance != EBCHoldStance::None;
	const EBCHoldStance New = bCarrying ? Stance : StanceForWeapon();
	if (New != HoldStance)
	{
		HoldStance = New;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, HoldStance, this);
	}
}

void ABCCharacter::SetEmotion(EBCEmotion NewEmotion)
{
	if (HasAuthority() && Emotion != NewEmotion)
	{
		Emotion = NewEmotion;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Emotion, this);
	}
}

void ABCCharacter::SetGazeTarget(AActor* Target)
{
	if (HasAuthority() && GazeTarget != Target)
	{
		GazeTarget = Target;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, GazeTarget, this);
	}
}

void ABCCharacter::SetLeftHandGrip(USceneComponent* Grip, FName Socket)
{
	LeftGrip = Grip;
	LeftGripSocket = Socket;
}

void ABCCharacter::Speak(float Seconds)
{
	Face->Speak(Seconds);
}

void ABCCharacter::SpeakLine(const FString& Line, float Seconds)
{
	Face->SpeakLine(Line, Seconds);
}

void ABCCharacter::SetVoiceLevel(float Level)
{
	Face->SetVoiceLevel(Level);
}

void ABCCharacter::NoticeVoice(AActor* Speaker, float Seconds)
{
	if (UBCAnimInstance* Anim = GetBCAnim())
	{
		Anim->NotifyVoice(Speaker, Seconds);
	}
	Face->HearLine(Seconds);
}

void ABCCharacter::NoticeBang(const FVector& Where, float Strength)
{
	if (UBCAnimInstance* Anim = GetBCAnim())
	{
		Anim->NotifyBang(Where, Strength);
	}
}

// ---------------------------------------------------------------- moving across the map

void ABCCharacter::TeleportCharacter(const FVector& Location, const FRotator& Rotation)
{
	if (!HasAuthority())
	{
		return;
	}
	if (Seat.Vehicle)
	{
		LeaveSeat(GetActorLocation(), GetActorRotation());
	}
	// A scene turns people on the spot where they stand. That needs no waiting, and no black picture in the middle of the scene.
	const APlayerController* Hands = Cast<APlayerController>(Controller);
	const bool bTurnsOnly = (!Hands || Hands->IsLocalController()) && !bRagdoll && !bHoldForGround && !GetAttachParentActor() && GetGameTimeSinceCreation() > 5.f && BCMovement->IsMovingOnGround()
		&& FVector::DistSquared(Location, GetActorLocation()) < FMath::Square(5.0);
	Knock.Until = 0.f;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Knock, this);
	if (bRagdoll)
	{
		StopRagdoll();
	}
	BCMovement->StopMovementImmediately();
	BCMovement->State.Traverse = EBCTraverse::None;
	// Nobody is put where no floor answers. They stay where they stood, and the log says so.
	FVector Place = Location;
	if (!BCGroundRescue::HasFooting(GetWorld(), Place, GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), this))
	{
		UE_LOG(LogBC, Warning, TEXT("No floor: %s was to be put at %s and stays at %s."), *Look.CastId.ToString(), *Location.ToCompactString(), *GetActorLocation().ToCompactString());
		Place = GetActorLocation();
	}
	// Whoever has just been made has never seen this place, however short the way is.
	const bool bNear = FVector::DistSquared2D(Place, GetActorLocation()) < FMath::Square(3000.0) && GetGameTimeSinceCreation() > 5.f;
	SetActorLocationAndRotation(Place, FRotator(0.f, Rotation.Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
	if (Controller)
	{
		Controller->SetControlRotation(FRotator(0.f, Rotation.Yaw, 0.f));
		if (APlayerController* Player = Cast<APlayerController>(Controller))
		{
			Player->ClientSetRotation(FRotator(0.f, Rotation.Yaw, 0.f));
		}
	}
	if (!bTurnsOnly)
	{
		HoldForGround(bNear);
	}
}

void ABCCharacter::OnGraphicsChanged()
{
	if (!bHoldForGround && !ActiveSeat.Vehicle && !GetAttachParentActor() && !bRagdoll && !Board.bActive && !IsStandingUpWith() && BCMovement->IsMovingOnGround())
	{
		HoldForGround(true);
		bHoldHere = true;
	}
}

void ABCCharacter::HoldForGround(bool bNear)
{
	bHoldNear = bNear;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, bHoldNear, this);
	bHoldHere = false;
	bOwnerHasGround = false;
	GroundHoldTime = 0.f;
	bHoldForGround = true;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, bHoldForGround, this);
	OnRep_HoldForGround();
	ForceNetUpdate();
}

void ABCCharacter::OnRep_HoldForGround()
{
	if (bHoldForGround)
	{
		BCMovement->StopMovementImmediately();
		BCMovement->DisableMovement();
		const APlayerController* Mine = Cast<APlayerController>(GetController());
		if (Mine && Mine->IsLocalController() && Mine->PlayerCameraManager)
		{
			// Dark in this very picture, not a sixth of a second of a half town first. UBCUISubsystem::UpdateCurtain puts a photograph over it when it takes longer.
			Mine->PlayerCameraManager->StartCameraFade(1.f, 1.f, 0.1f, FLinearColor(0.012f, 0.009f, 0.006f), false, true);
		}
	}
	else if (!ActiveSeat.Vehicle && !bRagdoll && GetLocalRole() != ROLE_SimulatedProxy)
	{
		BCMovement->SetMovementMode(MOVE_Falling);
	}
	GroundHoldTime = 0.f;
	HoldLacks.Reset();
	SyncTime = 0.f;
}

bool ABCCharacter::FindGround(const FVector& Near, FVector& OutLocation) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCFindGround), false, this);
	const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	FHitResult Hit;
	// The floor right here first, so that rooms and cellars work; then the land, for places known only by their map position. Without a map from the sky.
	// Never further down than that: under Grapevine lies a net twelve metres below the lowest ground, and whoever is put on it sees the town from underneath.
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(this);
	const bool bMap = Map && Map->IsReady();
	const double Land = bMap ? Map->GetGroundHeight(Near.X, Near.Y) : 0.0;
	if ((GetWorld()->LineTraceSingleByChannel(Hit, Near + FVector(0.f, 0.f, 60.f), Near - FVector(0.f, 0.f, 400.f), ECC_Pawn, Params) && !BCGroundRescue::IsLost(GetWorld(), Hit.ImpactPoint + FVector(0.0, 0.0, Half)))
		|| GetWorld()->LineTraceSingleByChannel(Hit, FVector(Near.X, Near.Y, bMap ? Land + 250.0 : 60000.0), FVector(Near.X, Near.Y, bMap ? Land - 300.0 : -60000.0), ECC_Pawn, Params))
	{
		OutLocation = Hit.ImpactPoint + FVector(0.f, 0.f, Half + 3.f);
		return true;
	}
	return false;
}

void ABCCharacter::ConfirmGround(const FVector& At)
{
	// An answer that was sent before the jump speaks of the old place.
	if (bHoldForGround && FVector::DistSquaredXY(At, GetActorLocation()) < FMath::Square(1000.0))
	{
		bOwnerHasGround = true;
	}
}

void ABCCharacter::TickGroundHold()
{
	if (!bHoldForGround)
	{
		return;
	}
	const float DeltaSeconds = GetWorld()->GetDeltaSeconds();
	GroundHoldTime += DeltaSeconds;
	if (GroundHoldTime < 0.3f)
	{
		return;
	}
	FVector Ground;
	// What is found before the pieces are there may be the land under a room, or a roof. After eight seconds any ground will do.
	const bool bGround = (GroundHoldTime > 8.f || (BCGroundRescue::IsLoaded(GetWorld(), GetActorLocation()) && (!bHoldHere || BCGroundRescue::IsSolid(GetWorld(), GetActorLocation(), 60.0, 250.0, this))))
		&& FindGround(GetActorLocation(), Ground);
	ABCPlayerController* Player = Cast<ABCPlayerController>(GetController());
	FString Lacks;
	if (bGround)
	{
		const bool bPicture = Player && Player->IsLocalController();
		Lacks = FBCWholeWorld::Ask(GetWorld(), GetActorLocation(), bHoldHere ? EBCWhole::Here : bHoldNear ? EBCWhole::Near : EBCWhole::Arrive, GroundHoldTime, this, bPicture);
		if (bPicture && Lacks != HoldLacks)
		{
			// One line for each thing that is waited for, with the second in which it came to that.
			HoldLacks = Lacks;
			UE_CLOG(!Lacks.IsEmpty(), LogBC, Log, TEXT("World: held for %.1f s, now for %s"), GroundHoldTime, *Lacks);
		}
	}
	const bool bHere = bGround && Lacks.IsEmpty();
	if (!HasAuthority())
	{
		// Tell the server, again every second in case the answer crossed with something.
		SyncTime -= DeltaSeconds;
		if (bHere && Player && Player->IsLocalController() && SyncTime <= 0.f)
		{
			SyncTime = 1.f;
			Player->ServerGroundReady(GetActorLocation());
		}
		return;
	}

	const bool bRemoteOwner = Player && !Player->IsLocalController();
	if (bGround && !bHere)
	{
		return;
	}
	if (!bGround)
	{
		// Never let go over nothing. The height data at least brings the person to the right place, so that the streaming does.
		const UBCWorldMapBase* Map = UBCWorldMapBase::Get(this);
		if (GroundHoldTime > 8.f && Map && Map->IsReady())
		{
			const FVector Here = GetActorLocation();
			const double Height = Map->GetGroundHeight(Here.X, Here.Y) + GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 5.0;
			if (FMath::Abs(Here.Z - Height) > 50.0)
			{
				SetActorLocation(FVector(Here.X, Here.Y, Height), false, nullptr, ETeleportType::TeleportPhysics);
			}
		}
		if (GroundHoldTime > 12.f && GetWorld()->GetTimeSeconds() >= NoRescueUntil)
		{
			// It will not come: a hole.
			RescueFromBelow();
		}
		return;
	}
	if (!bRemoteOwner || bOwnerHasGround || GroundHoldTime > LetGoSeconds)
	{
		SetActorLocation(Ground, false, nullptr, ETeleportType::TeleportPhysics);
		bHoldForGround = false;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, bHoldForGround, this);
		OnRep_HoldForGround();
	}
}

void ABCCharacter::WriteRecord(FBCCharacterRecord& OutRecord) const
{
	OutRecord.CastId = Look.CastId;
	OutRecord.Outfit = Look.Outfit;
	OutRecord.Hat = Look.Hat;
	OutRecord.Mask = Look.Mask;
	OutRecord.Transform = GetActorTransform();
	const IBCCombatantInterface* Combatant = GetCombatant();
	OutRecord.Health = Combatant ? Combatant->GetHealth() : 100.f;
}

void ABCCharacter::ReadRecord(const FBCCharacterRecord& Record)
{
	if (!HasAuthority())
	{
		return;
	}
	Look.CastId = Record.CastId;
	Look.Outfit = Record.Outfit;
	Look.Hat = Record.Hat;
	Look.Mask = Record.Mask;
	Look.bMaskOn = false;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Look, this);
	OnRep_Look();
	if (IBCCombatantInterface* Combatant = GetCombatant())
	{
		// Wounds stay, or loading would be a doctor. But a record never starts anybody nearly dead.
		Combatant->RestoreHealth(FMath::Clamp(Record.Health, 25.f, Combatant->GetMaxHealth()));
	}
	TeleportCharacter(Record.Transform.GetLocation(), Record.Transform.Rotator());
}

void ABCCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	BCMovement->bWantsSprint = false;
	BCMovement->bWantsAim = false;
	BCMovement->bWantsCover = false;
	BCMovement->bWantsToCrouch = false;
	if (HasAuthority() && NewController && NewController->IsPlayerController())
	{
		// Whatever a mission did to this body while the computer had it, a player gets it whole: visible, solid and free to move.
		SetActorHiddenInGame(false);
		SetActorEnableCollision(true);
		const TSet<FName> Held = Locks;
		for (const FName Source : Held)
		{
			if (Source != TEXT("custody"))
			{
				SetMovementLocked(Source, false);
			}
		}
	}
	IBCCombatantInterface* Combatant = GetCombatant();
	if (Combatant && NewController && NewController->IsPlayerController())
	{
		// The new owner does not know whether the gun is out: put it away for both.
		Combatant->SetHolstered(true);
	}
}

// ---------------------------------------------------------------- questions

float ABCCharacter::GetStaminaFraction() const { return BCMovement->State.Stamina * 0.01f; }
float ABCCharacter::GetBreathFraction() const { return BCMovement->IsBCMode(EBCMoveMode::Swim) ? BCMovement->State.Breath * 0.01f : 1.f; }
bool ABCCharacter::IsInCover() const { return BCMovement->IsBCMode(EBCMoveMode::Cover); }
bool ABCCharacter::IsSprintingNow() const { return BCMovement->State.bSprinting; }

bool ABCCharacter::IsAimingNow() const
{
	if (BCMovement->bWantsAim)
	{
		return true;
	}
	const IBCCombatantInterface* Combatant = GetCombatant();
	return Combatant && Combatant->IsAimingWeapon();
}

bool ABCCharacter::IsGunOut() const
{
	return HoldStance == EBCHoldStance::Pistol || HoldStance == EBCHoldStance::LongGun;
}

bool ABCCharacter::GetCoverInfo(FBCCoverInfo& Out) const
{
	Out = FBCCoverInfo();
	if (IsInCover())
	{
		Out.bInCover = true;
		Out.bLow = BCMovement->State.bLowCover;
		Out.Normal = BCMovement->State.Normal;
		Out.bOpenLeft = BCMovement->State.bOpenLeft;
		Out.bOpenRight = BCMovement->State.bOpenRight;
	}
	return true;
}

FVector ABCCharacter::GetPawnViewLocation() const
{
	// Lying: a forearm above the ground
	return GetActorLocation() + FVector(0.f, 0.f, ActiveSeat.Vehicle ? 60.f : Condition == EBCCondition::Down ? 40.f - GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : BaseEyeHeight);
}

bool ABCCharacter::IsShootingDown() const
{
	return Condition == EBCCondition::Down && HoldStance == EBCHoldStance::Pistol && GetWorld()->GetTimeSeconds() - LastShotDown < 1.6;
}

FRotator ABCCharacter::GetViewDirection() const
{
	// Owner is the player's controller also while that controller possesses the car.
	const APlayerController* Player = Cast<APlayerController>(GetOwner());
	if (Player && Player->IsLocalController())
	{
		return Player->GetControlRotation();
	}
	// Seated people send no moves, so the control rotation the server has is old.
	if (ActiveSeat.Vehicle)
	{
		return FRotator(ByteToAngle(PoseRep.ViewPitch), ByteToAngle(PoseRep.ViewYaw), 0.f);
	}
	return GetBaseAimRotation();
}

void ABCCharacter::GetAimRay(FVector& OutOrigin, FVector& OutDirection) const
{
	const FVector Eyes = GetPawnViewLocation();
	const APlayerController* Player = Cast<APlayerController>(GetOwner());
	if (Player && Player->IsLocalController())
	{
		FRotator View;
		Player->GetPlayerViewPoint(OutOrigin, View);
		OutDirection = View.Vector();
		// Nothing between the camera and the shoulder may be hit.
		OutOrigin += OutDirection * FMath::Max(0.0, FVector::DotProduct(Eyes - OutOrigin, OutDirection));
		return;
	}
	OutOrigin = Eyes;
	OutDirection = GetViewDirection().Vector();
}

FBCLawLook ABCCharacter::GetLawLook() const
{
	FBCLawLook Out;
	Out.Outfit = Look.Outfit;
	Out.bMasked = Look.bMaskOn;
	return Out;
}

FBCLawBody ABCCharacter::GetLawBody() const
{
	FBCLawBody Out;
	Out.bAlive = Condition != EBCCondition::Dead;
	Out.bDown = Condition == EBCCondition::Down;
	Out.bCrouching = bIsCrouched;
	Out.bWeaponOut = IsGunOut();
	Out.Visibility = IsInCover() ? 0.45f : bIsCrouched ? 0.7f : 1.f;
	Out.Visibility = FMath::Clamp(Out.Visibility * GetStyleMod(TEXT("detection")), 0.f, 1.f);
	return Out;
}

void ABCCharacter::LeaveVehicleForLaw()
{
	if (!HasAuthority())
	{
		return;
	}
	if (Seat.Vehicle)
	{
		LeaveSeat(GetActorLocation() + GetActorRightVector() * 150.f, GetActorRotation());
	}
	else if (IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(ActiveSeat.Vehicle.Get()))
	{
		Vehicle->TryExit(this, true);
	}
}

void ABCCharacter::OnCustodyChanged(EBCCustody Custody)
{
	if (!HasAuthority())
	{
		return;
	}
	const bool bFree = Custody == EBCCustody::Free;
	if (IBCCombatantInterface* Combatant = GetCombatant())
	{
		Combatant->StopAttack();
		if (!bFree)
		{
			Combatant->SetHolstered(true);
		}
	}
	SetMovementLocked(TEXT("custody"), Custody == EBCCustody::Held);
	if (Custody == EBCCustody::Held)
	{
		PlayClip(TEXT("cuffed"), true, true, 1.f);
	}
	else
	{
		StopClip(TEXT("cuffed"));
		StopClip(TEXT("arrested"));
	}
}

float ABCCharacter::GetNoiseRadius() const
{
	if (ActiveSeat.Vehicle || Condition == EBCCondition::Dead)
	{
		return 0.f;
	}
	const float Speed = static_cast<float>(GetVelocity().Size2D());
	const float Radius = bIsCrouched ? Speed * 0.012f : Speed * 0.024f;
	return Radius * GetStyleMod(TEXT("noise"));
}

void ABCCharacter::OnFootstep(bool bLeft, const FVector& Location, float Loudness, FName Surface)
{
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		Events->Broadcast(BCCharacterTags::Footstep, this, nullptr, Location, Surface, Loudness * GetStyleMod(TEXT("noise")));
	}
}

// ---------------------------------------------------------------- players

ABCPlayerCharacter::ABCPlayerCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bAlwaysRelevant = true;
	NetPriority = 4.f;
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPose;
}

void ABCPlayerCharacter::PreInitializeComponents()
{
	// The same names on every machine make them net addressable, replicated or not.
	for (const FSoftClassPath& Path : UBCCharacterSettings::Get().ExtraComponents)
	{
		UClass* Class = Path.TryLoadClass<UActorComponent>();
		if (!Class || !GetWorld() || !GetWorld()->IsGameWorld())
		{
			continue;
		}
		UActorComponent* Component = NewObject<UActorComponent>(this, Class, FName(*(TEXT("Extra_") + Class->GetName())));
		Component->SetNetAddressable();
		Component->RegisterComponent();
	}
	Super::PreInitializeComponents();
}

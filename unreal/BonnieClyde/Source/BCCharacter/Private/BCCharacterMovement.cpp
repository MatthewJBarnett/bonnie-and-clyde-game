#include "BCCharacterMovement.h"

#include "BCCharacter.h"
#include "BCCharacterSettings.h"
#include "BCCollision.h"
#include "BCNetCount.h"
#include "BCPlayStyle.h"
#include "BCTestMap.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PhysicsVolume.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "Subsystems/WorldSubsystem.h"

namespace
{
	/** How far the capsule stays from a wall, on top of its radius. */
	constexpr float CoverGap = 6.f;
	/** The middle of a floating person is this far below the surface. */
	constexpr float FloatDepth = 45.f;
	const FName LadderTag(TEXT("Ladder"));
}

// ---------------------------------------------------------------- data that travels

void FBCMoveState::Serialize(FArchive& Ar)
{
	Ar << Stamina << Breath << RegenDelay << LandLag << LandLagStart;
	uint8 Bits = (bExhausted ? 1 : 0) | (bSprinting ? 2 : 0) | (bLowCover ? 4 : 0) | (bOpenLeft ? 8 : 0) | (bOpenRight ? 16 : 0);
	Ar << Bits;
	uint8 Kind = static_cast<uint8>(Traverse);
	Ar << Kind;
	Ar << CoverSide << Pop << PullTime;
	Ar << Normal << CoverOrigin << From << To;
	Ar << PeakZ << Elapsed << Duration << ExitSpeed;
	if (Ar.IsLoading())
	{
		bExhausted = (Bits & 1) != 0;
		bSprinting = (Bits & 2) != 0;
		bLowCover = (Bits & 4) != 0;
		bOpenLeft = (Bits & 8) != 0;
		bOpenRight = (Bits & 16) != 0;
		Traverse = static_cast<EBCTraverse>(FMath::Min<uint8>(Kind, static_cast<uint8>(EBCTraverse::Slide)));
	}
}

void FBCNetworkMoveData::ClientFillNetworkMoveData(const FSavedMove_Character& ClientMove, ENetworkMoveType MoveType)
{
	Super::ClientFillNetworkMoveData(ClientMove, MoveType);
	Stamina = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(static_cast<const FSavedMove_BC&>(ClientMove).StartState.Stamina), 0, 100));
}

bool FBCNetworkMoveData::Serialize(UCharacterMovementComponent& CharacterMovement, FArchive& Ar, UPackageMap* PackageMap, ENetworkMoveType MoveType)
{
	const bool bOk = Super::Serialize(CharacterMovement, Ar, PackageMap, MoveType);
	Ar << Stamina;
	return bOk && !Ar.IsError();
}

FBCNetworkMoveDataContainer::FBCNetworkMoveDataContainer()
{
	NewMoveData = &Moves[0];
	PendingMoveData = &Moves[1];
	OldMoveData = &Moves[2];
}

void FBCMoveResponseDataContainer::ServerFillResponseData(const UCharacterMovementComponent& CharacterMovement, const FClientAdjustment& PendingAdjustment)
{
	Super::ServerFillResponseData(CharacterMovement, PendingAdjustment);
	State = static_cast<const UBCCharacterMovement&>(CharacterMovement).State;
}

bool FBCMoveResponseDataContainer::Serialize(UCharacterMovementComponent& CharacterMovement, FArchive& Ar, UPackageMap* PackageMap)
{
	if (!Super::Serialize(CharacterMovement, Ar, PackageMap))
	{
		return false;
	}
	if (!IsGoodMove())
	{
		State.Serialize(Ar);
	}
	return !Ar.IsError();
}

// ---------------------------------------------------------------- saved moves

void FSavedMove_BC::Clear()
{
	Super::Clear();
	bWantsSprint = bWantsAim = bWantsCover = bWantsTraverse = false;
	StartState = FBCMoveState();
}

void FSavedMove_BC::SetMoveFor(ACharacter* C, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData)
{
	Super::SetMoveFor(C, InDeltaTime, NewAccel, ClientData);
	if (const UBCCharacterMovement* Movement = Cast<UBCCharacterMovement>(C->GetCharacterMovement()))
	{
		bWantsSprint = Movement->bWantsSprint;
		bWantsAim = Movement->bWantsAim;
		bWantsCover = Movement->bWantsCover;
		bWantsTraverse = Movement->bWantsTraverse;
	}
}

void FSavedMove_BC::SetInitialPosition(ACharacter* C)
{
	Super::SetInitialPosition(C);
	if (const UBCCharacterMovement* Movement = Cast<UBCCharacterMovement>(C->GetCharacterMovement()))
	{
		StartState = Movement->State;
	}
}

uint8 FSavedMove_BC::GetCompressedFlags() const
{
	uint8 Flags = Super::GetCompressedFlags();
	if (bWantsSprint) { Flags |= FLAG_Custom_0; }
	if (bWantsAim) { Flags |= FLAG_Custom_1; }
	if (bWantsCover) { Flags |= FLAG_Custom_2; }
	if (bWantsTraverse) { Flags |= FLAG_Custom_3; }
	return Flags;
}

bool FSavedMove_BC::CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* InCharacter, float MaxDelta) const
{
	const FSavedMove_BC* Other = static_cast<const FSavedMove_BC*>(NewMove.Get());
	if (bWantsSprint != Other->bWantsSprint || bWantsAim != Other->bWantsAim || bWantsCover != Other->bWantsCover || bWantsTraverse || Other->bWantsTraverse)
	{
		return false;
	}
	// The state changed between the two: one long step would start or stop sprinting at another moment than the two short ones did.
	if (StartState.bSprinting != Other->StartState.bSprinting || StartState.bExhausted != Other->StartState.bExhausted || StartState.LandLag > 0.f || Other->StartState.LandLag > 0.f)
	{
		return false;
	}
	// Cover, climbing and the rest keep their own clocks: send each step as it happened.
	const UCharacterMovementComponent* Movement = InCharacter ? InCharacter->GetCharacterMovement() : nullptr;
	if (Movement && Movement->MovementMode == MOVE_Custom)
	{
		return false;
	}
	return Super::CanCombineWith(NewMove, InCharacter, MaxDelta);
}

void FSavedMove_BC::CombineWith(const FSavedMove_Character* OldMove, ACharacter* InCharacter, APlayerController* PC, const FVector& OldStartLocation)
{
	Super::CombineWith(OldMove, InCharacter, PC, OldStartLocation);
	// The combined move runs again from the start of the older one, so stamina has to go back as well.
	if (UBCCharacterMovement* Movement = Cast<UBCCharacterMovement>(InCharacter->GetCharacterMovement()))
	{
		Movement->State = static_cast<const FSavedMove_BC*>(OldMove)->StartState;
		StartState = Movement->State;
	}
}

void FSavedMove_BC::PrepMoveFor(ACharacter* C)
{
	Super::PrepMoveFor(C);
	if (const UBCCharacterMovement* Movement = C ? Cast<UBCCharacterMovement>(C->GetCharacterMovement()) : nullptr)
	{
		// Replayed after a correction: from now on this move starts from the corrected state. Combining it with a later one would otherwise bring the old one back.
		StartState = Movement->State;
	}
}

FSavedMovePtr FNetworkPredictionData_Client_BC::AllocateNewMove()
{
	return FSavedMovePtr(new FSavedMove_BC());
}

FNetworkPredictionData_Client* UBCCharacterMovement::GetPredictionData_Client() const
{
	if (!ClientPredictionData)
	{
		UBCCharacterMovement* Mutable = const_cast<UBCCharacterMovement*>(this);
		Mutable->ClientPredictionData = new FNetworkPredictionData_Client_BC(*this);
	}
	return ClientPredictionData;
}

void UBCCharacterMovement::UpdateFromCompressedFlags(uint8 Flags)
{
	Super::UpdateFromCompressedFlags(Flags);
	bWantsSprint = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;
	bWantsAim = (Flags & FSavedMove_Character::FLAG_Custom_1) != 0;
	bWantsCover = (Flags & FSavedMove_Character::FLAG_Custom_2) != 0;
	bWantsTraverse = (Flags & FSavedMove_Character::FLAG_Custom_3) != 0;
}

void UBCCharacterMovement::ClientHandleMoveResponse(const FCharacterMoveResponseDataContainer& InResponse)
{
	bool bAskedForCover = false;
	if (!InResponse.IsGoodMove())
	{
		++BCNetCount::Corrections();
		if (const FNetworkPredictionData_Client_Character* Data = GetPredictionData_Client_Character())
		{
			// A move that is no longer kept has been dealt with: the engine ignores the answer, and so must we.
			const int32 Index = Data->GetSavedMoveIndex(InResponse.ClientAdjustment.TimeStamp);
			if (Index != INDEX_NONE)
			{
				State = static_cast<const FBCMoveResponseDataContainer&>(InResponse).State;
				bAskedForCover = static_cast<const FSavedMove_BC*>(Data->SavedMoves[Index].Get())->bWantsCover;
			}
		}
	}
	Super::ClientHandleMoveResponse(InResponse);
	if (bAskedForCover && !IsBCMode(EBCMoveMode::Cover))
	{
		// The server found no cover there: do not keep asking.
		bWantsCover = false;
	}
}

bool UBCCharacterMovement::ClientUpdatePositionAfterServerUpdate()
{
	// Replaying old moves overwrites the wishes with what they were then.
	const bool bSprint = bWantsSprint;
	const bool bAim = bWantsAim;
	const bool bCover = bWantsCover;
	const bool bTraverse = bWantsTraverse;
	const bool bResult = Super::ClientUpdatePositionAfterServerUpdate();
	bWantsSprint = bSprint;
	bWantsAim = bAim;
	bWantsCover = bCover;
	bWantsTraverse = bTraverse;
	return bResult;
}

bool UBCCharacterMovement::ServerCheckClientError(float ClientTimeStamp, float DeltaTime, const FVector& Accel, const FVector& ClientWorldLocation, const FVector& RelativeClientLocation, FMovementBaseInterfaceData* ClientMovementBase, FName ClientBaseBoneName, uint8 ClientMovementMode)
{
	if (Super::ServerCheckClientError(ClientTimeStamp, DeltaTime, Accel, ClientWorldLocation, RelativeClientLocation, ClientMovementBase, ClientBaseBoneName, ClientMovementMode))
	{
		return true;
	}
	const FCharacterNetworkMoveData* Data = GetCurrentNetworkMoveData();
	return Data && FMath::Abs(static_cast<float>(static_cast<const FBCNetworkMoveData*>(Data)->Stamina) - State.Stamina) > 12.f;
}

// ---------------------------------------------------------------- set-up and limits

UBCCharacterMovement::UBCCharacterMovement()
{
	SetNetworkMoveDataContainer(MoveData);
	SetMoveResponseDataContainer(MoveResponse);

	// A grown man in leather shoes, but the hand must feel him answer: at a run after 0.23 s and still again after 0.22. It was 0.39 and 0.35, which felt like a delay.
	MaxAcceleration = 1900.f;
	BrakingDecelerationWalking = 1400.f;
	GroundFriction = 8.f;
	bUseSeparateBrakingFriction = true;
	BrakingFriction = 2.f;
	BrakingFrictionFactor = 1.f;
	GravityScale = 1.25f;
	JumpZVelocity = 430.f;
	AirControl = 0.12f;
	AirControlBoostMultiplier = 1.f;
	FallingLateralFriction = 0.1f;
	MaxStepHeight = 42.f;
	SetWalkableFloorAngle(46.f);
	bCanWalkOffLedgesWhenCrouching = true;
	PerchRadiusThreshold = 12.f;
	SetCrouchedHalfHeight(58.f);
	GetNavAgentPropertiesRef().bCanCrouch = true;
	GetNavAgentPropertiesRef().bCanSwim = true;

	bOrientRotationToMovement = true;
	bUseControllerDesiredRotation = false;
	RotationRate = FRotator(0.f, 540.f, 0.f);

	bRunPhysicsWithNoController = true;
	Mass = 78.f;
	bEnablePhysicsInteraction = true;
	PushForceFactor = 90000.f;
	StandingDownwardForceScale = 1.f;
	bPushForceUsingZOffset = false;

	NetworkSmoothingMode = ENetworkSmoothingMode::Exponential;
	NetworkSimulatedSmoothLocationTime = 0.1f;
	NetworkSimulatedSmoothRotationTime = 0.06f;
	NetworkMaxSmoothUpdateDistance = 256.f;
	NetworkNoSmoothUpdateDistance = 384.f;
}

ABCCharacter* UBCCharacterMovement::GetPerson() const
{
	return Cast<ABCCharacter>(CharacterOwner);
}

FVector UBCCharacterMovement::GetFeet() const
{
	const FVector Centre = UpdatedComponent->GetComponentLocation();
	return Centre - FVector(0.f, 0.f, CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

void UBCCharacterMovement::TurnTo(const FVector& At, float Seconds)
{
	TurnAt = At;
	TurnUntil = GetWorld()->GetTimeSeconds() + Seconds;
}

void UBCCharacterMovement::ResetState()
{
	State = FBCMoveState();
}

float UBCCharacterMovement::GetMaxSpeed() const
{
	const ABCCharacter* Person = GetPerson();
	if (!Person)
	{
		return Super::GetMaxSpeed();
	}
	if (Person->IsDowned())
	{
		// A hand on the wound cannot pull, and whoever is dragged lets it happen.
		return Person->GetHelpless().bPressing || Person->GetHelpless().Dragger ? 0.f : CrawlSpeed;
	}

	const FBCPlayStyle& Style = Person->GetStyle();
	const float Scale = Person->GetSpeedScale();
	switch (GetBCMode())
	{
	case EBCMoveMode::Cover: return CoverSpeed * Scale;
	case EBCMoveMode::Traverse: return 600.f;
	case EBCMoveMode::Ladder: return LadderSpeed * Scale;
	case EBCMoveMode::Swim: return (bWantsSprint && !State.bExhausted ? SwimFastSpeed : SwimSpeed) * Scale;
	default: break;
	}
	if (MovementMode == MOVE_None)
	{
		return 0.f;
	}

	float Speed;
	if (bWantsAim)
	{
		Speed = IsCrouching() ? FMath::Min(AimSpeed, Style.Crouch) : AimSpeed;
	}
	else if (IsCrouching())
	{
		Speed = Style.Crouch;
	}
	else
	{
		Speed = State.bSprinting ? Style.Sprint : Style.Run;
	}

	if (bWantsAim && FVector::DotProduct(Acceleration, UpdatedComponent->GetForwardVector()) < -10.f)
	{
		Speed *= 0.8f;
	}
	// Uphill is slower, up to a third on the steepest ground that can be walked.
	if (MovementMode == MOVE_Walking && CurrentFloor.bBlockingHit && !Velocity.IsNearlyZero())
	{
		const float Climb = -FVector::DotProduct(CurrentFloor.HitResult.ImpactNormal, Velocity.GetSafeNormal2D());
		Speed *= 1.f - 0.45f * FMath::Clamp(Climb, 0.f, 0.72f);
	}
	if (State.LandLag > 0.f && State.LandLagStart > 0.f)
	{
		Speed *= FMath::Lerp(1.f, 0.15f, State.LandLag / State.LandLagStart);
	}
	return Speed * Scale;
}

float UBCCharacterMovement::GetMaxAcceleration() const
{
	if (IsBCMode(EBCMoveMode::Swim))
	{
		return 380.f;
	}
	// The last stretch to full speed takes longest.
	const float Speed = Velocity.Size2D();
	return MovementMode == MOVE_Walking ? MaxAcceleration * FMath::GetMappedRangeValueClamped(FVector2D(150.0, 600.0), FVector2D(1.0, 0.45), static_cast<double>(Speed)) : Super::GetMaxAcceleration();
}

float UBCCharacterMovement::GetMaxBrakingDeceleration() const
{
	return IsBCMode(EBCMoveMode::Swim) ? 120.f : Super::GetMaxBrakingDeceleration();
}

bool UBCCharacterMovement::CanAttemptJump() const
{
	const ABCCharacter* Person = GetPerson();
	return Super::CanAttemptJump() && State.Stamina > 5.f && State.LandLag <= 0.f && (!Person || Person->CanAct());
}

bool UBCCharacterMovement::CanCrouchInCurrentState() const
{
	if (IsBCMode(EBCMoveMode::Cover))
	{
		return CanEverCrouch();
	}
	return Super::CanCrouchInCurrentState();
}

void UBCCharacterMovement::PhysicsVolumeChanged(APhysicsVolume* NewVolume)
{
	// Water is found with GetWaterAt; the engine must not switch to its own swimming as well.
	if (NewVolume && !NewVolume->bWaterVolume)
	{
		Super::PhysicsVolumeChanged(NewVolume);
	}
}

bool UBCCharacterMovement::GetWaterAt(const FVector& Location, float& OutSurfaceZ, FVector& OutCurrent) const
{
	OutCurrent = FVector::ZeroVector;
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}
	if (const TSubclassOf<UWorldSubsystem> ProviderClass = UBCCharacterSettings::Get().WaterProviderClass.ResolveClass())
	{
		if (const IBCWaterProviderInterface* Provider = Cast<IBCWaterProviderInterface>(World->GetSubsystemBase(ProviderClass)))
		{
			return Provider->GetWaterAt(Location, OutSurfaceZ, OutCurrent);
		}
	}
	// Rivers and lakes from the map data: the same everywhere, whatever has streamed in.
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(this);
	FBCWaterSample Sample;
	if (Map && Map->IsReady() && Map->GetWater(Location, Sample))
	{
		OutSurfaceZ = Sample.SurfaceZ;
		OutCurrent = Sample.Flow;
		return true;
	}
	const APhysicsVolume* Volume = GetPhysicsVolume();
	if (Volume && Volume->bWaterVolume)
	{
		OutSurfaceZ = static_cast<float>(Volume->GetComponentsBoundingBox().Max.Z);
		return true;
	}
	return false;
}

bool UBCCharacterMovement::IsTireless() const
{
	if (TirelessHere < 0 && GetWorld())
	{
		TirelessHere = BCTestMap::IsTownGame(GetWorld()) ? 1 : 0;
	}
	return TirelessHere > 0;
}

void UBCCharacterMovement::SpendStamina(float Amount)
{
	if (IsTireless())
	{
		return;
	}
	State.Stamina = FMath::Max(0.f, State.Stamina - Amount);
	State.RegenDelay = 1.f;
	if (State.Stamina <= 0.f)
	{
		State.bExhausted = true;
	}
}

// ---------------------------------------------------------------- deciding what to do

void UBCCharacterMovement::UpdateCharacterStateBeforeMovement(float DeltaSeconds)
{
	Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);

	ABCCharacter* Person = GetPerson();
	if (!Person || Person->GetLocalRole() == ROLE_SimulatedProxy)
	{
		return;
	}

	const bool bAble = Person->CanAct();
	const FBCPlayStyle& Style = Person->GetStyle();

	// Sprint and stamina
	State.LandLag = FMath::Max(0.f, State.LandLag - DeltaSeconds);
	// By the way the person moves and not by the way the body faces: the facing is not part of a correction, so after a sharp turn with a lost packet
	// the two machines could disagree about sprinting for most of a second.
	const bool bForward = Velocity.Size2D() < 150.f || FVector::DotProduct(Acceleration.GetSafeNormal2D(), Velocity.GetSafeNormal2D()) > 0.2f;
	const bool bPushing = Acceleration.SizeSquared2D() > FMath::Square(GetMaxAcceleration() * 0.5f);
	if (IsTireless())
	{
		// Never lowered, so the two sides of the network cannot differ about it. A saved move may still carry less.
		State.Stamina = 100.f;
		State.bExhausted = false;
	}
	const bool bSwimFast = IsBCMode(EBCMoveMode::Swim) && bWantsSprint && bPushing && !State.bExhausted;
	State.bSprinting = bAble && bWantsSprint && !bWantsAim && !IsCrouching() && bPushing && bForward && !State.bExhausted && MovementMode == MOVE_Walking && Person->GetSpeedScale() > 0.75f;
	if ((State.bSprinting || bSwimFast) && !IsTireless())
	{
		State.RegenDelay = 1.f;
		State.Stamina = FMath::Max(0.f, State.Stamina - DeltaSeconds * 100.f / Style.StaminaSeconds);
		if (State.Stamina <= 0.f)
		{
			State.bExhausted = true;
		}
	}
	else
	{
		State.RegenDelay = FMath::Max(0.f, State.RegenDelay - DeltaSeconds);
		if (State.RegenDelay <= 0.f)
		{
			State.Stamina = FMath::Min(100.f, State.Stamina + DeltaSeconds * (Velocity.Size2D() < 50.f ? 20.f : 13.f));
		}
	}
	if (State.Stamina > 25.f)
	{
		State.bExhausted = false;
	}

	// Which way the body turns
	const bool bFaceView = bWantsAim && !Person->IsDowned();
	bOrientRotationToMovement = !bFaceView;
	bUseControllerDesiredRotation = bFaceView;
	const float TurnRate = FMath::RadiansToDegrees(Style.Turn);
	RotationRate.Yaw = bFaceView ? 720.f : TurnRate * FMath::GetMappedRangeValueClamped(FVector2D(100.0, 600.0), FVector2D(1.0, 0.5), Velocity.Size2D());
	if (!bFaceView && Velocity.Size2D() < 280.f && Acceleration.SizeSquared2D() > 1.f && FVector::DotProduct(Acceleration.GetSafeNormal2D(), UpdatedComponent->GetForwardVector()) < 0.4)
	{
		// They are at a run after a quarter of a second. Round on the heel as fast as that, or they would run the first metre backwards.
		RotationRate.Yaw = TurnRate * 1.7f;
	}

	if (!bAble)
	{
		if (IsBCMode(EBCMoveMode::Cover) || IsBCMode(EBCMoveMode::Ladder))
		{
			SetMovementMode(MOVE_Falling);
		}
		return;
	}

	// Water
	if (MovementMode == MOVE_Walking || MovementMode == MOVE_Falling)
	{
		float Surface = 0.f;
		FVector Current;
		if (GetWaterAt(UpdatedComponent->GetComponentLocation(), Surface, Current) && Surface - GetFeet().Z > 135.f)
		{
			Velocity *= 0.55f;
			State.Breath = 100.f;
			bWantsCover = false;
			SetMovementMode(MOVE_Custom, static_cast<uint8>(EBCMoveMode::Swim));
		}
	}

	// Over, onto, up
	if (bWantsTraverse && !IsBCMode(EBCMoveMode::Traverse))
	{
		if (IsBCMode(EBCMoveMode::Ladder))
		{
			Velocity = State.Normal * 230.f + FVector(0.f, 0.f, 120.f);
			SetMovementMode(MOVE_Falling);
		}
		else
		{
			FTraversePlan Plan;
			if (FindTraverse(Plan))
			{
				StartTraverse(Plan);
			}
		}
	}

	// Cover
	if (bWantsCover && MovementMode == MOVE_Walking)
	{
		FVector Normal, Position;
		if (FindCover(Normal, Position))
		{
			State.Normal = Normal;
			State.CoverOrigin = Position;
			State.Pop = 0.f;
			State.PullTime = 0.f;
			State.CoverSide = 1;
			SetMovementMode(MOVE_Custom, static_cast<uint8>(EBCMoveMode::Cover));
		}
		else if (CharacterOwner->IsLocallyControlled())
		{
			bWantsCover = false;
		}
	}
	else if (!bWantsCover && IsBCMode(EBCMoveMode::Cover))
	{
		SetMovementMode(MOVE_Walking);
	}
}

void UBCCharacterMovement::UpdateCharacterStateAfterMovement(float DeltaSeconds)
{
	Super::UpdateCharacterStateAfterMovement(DeltaSeconds);
	if (CharacterOwner && CharacterOwner->IsLocallyControlled())
	{
		// Already in the saved move, so the server gets it.
		bWantsTraverse = false;
	}
}

bool UBCCharacterMovement::TraceSolid(const FVector& Start, const FVector& End, FHitResult& OutHit, ECollisionChannel Channel) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCMovement), false, CharacterOwner);
	if (!GetWorld()->LineTraceSingleByChannel(OutHit, Start, End, Channel, Params))
	{
		return false;
	}
	return !Cast<ACharacter>(OutHit.GetActor());
}

bool UBCCharacterMovement::FitsAt(const FVector& Centre) const
{
	const UCapsuleComponent* Capsule = CharacterOwner->GetCapsuleComponent();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCMovementFits), false, CharacterOwner);
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius() * 0.92f, Capsule->GetScaledCapsuleHalfHeight() * 0.96f);
	return !GetWorld()->OverlapBlockingTestByChannel(Centre, FQuat::Identity, ECC_Pawn, Shape, Params);
}

bool UBCCharacterMovement::FindThinVault(const FVector& Forward, float Reach, FTraversePlan& Out) const
{
	// Barbed wire is thinner than a pencil: the lines of FindTraverse go between the strands, and people stood before a fence that they could not climb.
	const ABCCharacter* Person = GetPerson();
	const FVector Up(0.f, 0.f, 1.f);
	const FVector Feet = GetFeet();
	const float Half = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const float Radius = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleRadius();
	FCollisionQueryParams Params(FName(TEXT("BCThinVault")), false, CharacterOwner);
	const FCollisionShape Ball = FCollisionShape::MakeSphere(13.f);

	FHitResult Wire;
	bool bFound = false;
	float Highest = 0.f;
	for (const float Height : { 62.f, 86.f, 110.f })
	{
		FHitResult Hit;
		const FVector Start = Feet + Up * Height;
		if (GetWorld()->SweepSingleByChannel(Hit, Start, Start + Forward * Reach, FQuat::Identity, BCCollision::Climb, Ball, Params) && !Hit.bStartPenetrating && !Cast<APawn>(Hit.GetActor())
			&& !(Hit.GetActor() && Hit.GetActor()->GetVelocity().SizeSquared() > FMath::Square(100.f)))
		{
			Highest = Height + 13.f;
			if (!bFound || Hit.Distance < Wire.Distance)
			{
				Wire = Hit;
				bFound = true;
			}
		}
	}
	if (!bFound)
	{
		return false;
	}
	FHitResult Ignored;
	const FVector Sideways = FVector::CrossProduct(Up, Forward);
	const auto Hits = [this, &Feet, &Up, &Forward, &Ball, &Params, Reach](const FVector& Aside, float Height)
	{
		FHitResult Hit;
		const FVector Start = Feet + Up * Height + Aside;
		return GetWorld()->SweepSingleByChannel(Hit, Start, Start + Forward * (Reach + 20.f), FQuat::Identity, BCCollision::Climb, Ball, Params) && !Cast<APawn>(Hit.GetActor());
	};
	// A fence goes on to the left or to the right. A post, the back of a chair or the stem of a bush does not: one walks round those.
	const float Low = FMath::Min(Highest - 13.f, 86.f);
	if (!Hits(Sideways * 42.f, Low) && !Hits(Sideways * -42.f, Low))
	{
		return false;
	}
	if (Highest > 100.f)
	{
		// A top rail may be a little higher than the last ball. What goes up further, an iron fence or a grille, is no fence to climb.
		Highest = Hits(FVector::ZeroVector, 136.f) ? 133.f : Highest;
		if (Hits(FVector::ZeroVector, 149.f))
		{
			return false;
		}
	}
	// Whoever comes at an angle has further to go, or they would stand in the wire on the other side.
	const float Straight = FMath::Abs(static_cast<float>(FVector::DotProduct(Wire.ImpactNormal.GetSafeNormal2D(), Forward)));
	if (Straight > 0.f && Straight < 0.4f)
	{
		return false;
	}
	// Nothing over it, up to where the body goes across.
	const FVector Over = Feet + Up * (VaultHeight + 40.f);
	const float Across = Wire.Distance + 13.f + (Radius + 60.f) / (Straight > 0.f ? FMath::Max(Straight, 0.5f) : 1.f);
	if (TraceSolid(UpdatedComponent->GetComponentLocation(), Over, Ignored) || GetWorld()->SweepSingleByChannel(Ignored, Over, Over + Forward * Across, FQuat::Identity, BCCollision::Climb, Ball, Params))
	{
		return false;
	}
	const FVector Beyond = Feet + Forward * Across;
	FHitResult Ground;
	if (!TraceSolid(FVector(Beyond.X, Beyond.Y, Feet.Z + Highest), FVector(Beyond.X, Beyond.Y, Feet.Z - 300.f), Ground) || Ground.bStartPenetrating || Ground.ImpactPoint.Z > Feet.Z + Highest - 35.f)
	{
		return false;
	}
	const FVector To(Beyond.X, Beyond.Y, FMath::Max(Ground.ImpactPoint.Z, Feet.Z - 60.f) + Half + 2.f);
	if (!FitsAt(To))
	{
		return false;
	}
	const bool bFreeVault = Person && Person->HasFreeVault();
	Out.Kind = EBCTraverse::Vault;
	Out.Normal = -Forward;
	Out.To = To;
	Out.Over = Feet + Forward * (Wire.Distance + 13.f);
	Out.PeakZ = Feet.Z + Highest + Half * 0.55f + 10.f;
	// Slower than over a wall: one takes care of the barbs.
	Out.Duration = bFreeVault ? 0.6f : 1.1f;
	Out.ExitSpeed = Velocity.Size2D() * 0.5f;
	Out.Cost = bFreeVault ? 0.f : 5.f;
	return true;
}

bool UBCCharacterMovement::FindTraverse(FTraversePlan& Out) const
{
	const ABCCharacter* Person = GetPerson();
	if (!UpdatedComponent || !Person)
	{
		return false;
	}
	const FVector Up(0.f, 0.f, 1.f);
	const FVector Feet = GetFeet();
	const float Half = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const float Radius = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleRadius();
	const float Speed = Velocity.Size2D();

	FVector Forward = IsBCMode(EBCMoveMode::Cover) ? -State.Normal : Acceleration.GetSafeNormal2D();
	if (Forward.IsNearlyZero())
	{
		Forward = UpdatedComponent->GetForwardVector().GetSafeNormal2D();
	}

	// The nearest thing at knee, waist or chest height
	FHitResult Wall;
	bool bFound = false;
	const float Reach = Radius + 65.f + Speed * 0.08f;
	for (const float Height : { 50.f, 95.f, 150.f })
	{
		FHitResult Hit;
		const FVector Start = Feet + Up * Height;
		if (TraceSolid(Start, Start + Forward * Reach, Hit, BCCollision::Climb) && FMath::Abs(Hit.ImpactNormal.Z) < 0.45f && !Hit.bStartPenetrating && (!bFound || Hit.Distance < Wall.Distance))
		{
			Wall = Hit;
			bFound = true;
		}
	}
	if (!bFound)
	{
		return FindThinVault(Forward, Reach, Out);
	}

	const AActor* WallActor = Wall.GetActor();
	const UPrimitiveComponent* WallComponent = Wall.GetComponent();
	Out.Normal = Wall.ImpactNormal.GetSafeNormal2D();
	if ((WallActor && WallActor->ActorHasTag(LadderTag)) || (WallComponent && WallComponent->ComponentHasTag(LadderTag)))
	{
		Out.bLadder = true;
		Out.To = Wall.ImpactPoint + Out.Normal * (Radius + 8.f);
		Out.To.Z = UpdatedComponent->GetComponentLocation().Z;
		return true;
	}
	if (WallActor && WallActor->GetVelocity().SizeSquared() > FMath::Square(200.f))
	{
		return false;
	}

	// The top edge
	FHitResult Top;
	const FVector Lip = Wall.ImpactPoint + Forward * 26.f;
	const float Highest = IsBCMode(EBCMoveMode::Swim) ? 200.f : ClimbHeight;
	if (!TraceSolid(FVector(Lip.X, Lip.Y, Feet.Z + Highest + 12.f), FVector(Lip.X, Lip.Y, Feet.Z + 30.f), Top, BCCollision::Climb) || Top.bStartPenetrating || Top.ImpactNormal.Z < 0.6f)
	{
		// No top a hand's breadth further on: a post, a rail or a wire.
		return FindThinVault(Forward, Reach, Out);
	}
	const float Height = Top.ImpactPoint.Z - Feet.Z;
	if (Height < MaxStepHeight || Height > Highest)
	{
		return false;
	}
	// Room to go up, and nothing between here and the edge
	FHitResult Ignored;
	const FVector Chest(Feet.X, Feet.Y, FMath::Max(Feet.Z + 60.f, Top.ImpactPoint.Z + 40.f));
	if (TraceSolid(UpdatedComponent->GetComponentLocation(), Chest, Ignored) || TraceSolid(Chest, FVector(Lip.X, Lip.Y, Chest.Z), Ignored))
	{
		return false;
	}

	const bool bFreeVault = Person->HasFreeVault();
	if (Height <= VaultHeight)
	{
		// Something thin enough to land on the other side of?
		for (const float Width : { 60.f, 95.f, 150.f, 230.f })
		{
			const FVector Beyond = Wall.ImpactPoint + Forward * (Width + Radius);
			FHitResult Ground;
			if (!TraceSolid(FVector(Beyond.X, Beyond.Y, Top.ImpactPoint.Z + 30.f), FVector(Beyond.X, Beyond.Y, Top.ImpactPoint.Z - 420.f), Ground) || Ground.bStartPenetrating)
			{
				continue;
			}
			if (Ground.ImpactPoint.Z > Top.ImpactPoint.Z - 35.f)
			{
				continue;
			}
			// Do not fall down the far side: land at most 60 cm lower than the start and drop the rest.
			const float LandZ = FMath::Max(Ground.ImpactPoint.Z, Feet.Z - 60.f);
			const FVector To(Beyond.X, Beyond.Y, LandZ + Half + 2.f);
			if (!FitsAt(To) || TraceSolid(FVector(Lip.X, Lip.Y, Top.ImpactPoint.Z + 40.f), FVector(Beyond.X, Beyond.Y, Top.ImpactPoint.Z + 40.f), Ignored))
			{
				continue;
			}
			Out.Kind = Width > 150.f || bFreeVault ? EBCTraverse::Slide : EBCTraverse::Vault;
			Out.To = To;
			Out.PeakZ = Top.ImpactPoint.Z + Half * 0.55f + 10.f;
			Out.Duration = (Speed > 450.f || bFreeVault ? 0.55f : 0.75f) + (Width > 150.f ? 0.2f : 0.f);
			Out.ExitSpeed = bFreeVault ? FMath::Max(Speed, 400.f) : Speed * 0.75f;
			Out.Cost = bFreeVault ? 0.f : 4.f;
			return true;
		}
	}

	const FVector On = Wall.ImpactPoint + Forward * (Radius + 14.f);
	Out.To = FVector(On.X, On.Y, Top.ImpactPoint.Z + Half + 2.f);
	if (!FitsAt(Out.To) || State.Stamina < 6.f)
	{
		return false;
	}
	Out.Kind = Height <= VaultHeight ? EBCTraverse::Step : EBCTraverse::Climb;
	Out.PeakZ = Out.To.Z;
	Out.Duration = Out.Kind == EBCTraverse::Step ? 0.6f : 0.95f + (Height - VaultHeight) * 0.0045f;
	Out.ExitSpeed = Out.Kind == EBCTraverse::Step ? Speed * 0.5f : 0.f;
	Out.Cost = Out.Kind == EBCTraverse::Step ? 4.f : 12.f;
	return true;
}

bool UBCCharacterMovement::CanTraverse() const
{
	FTraversePlan Plan;
	return CharacterOwner && !IsBCMode(EBCMoveMode::Traverse) && FindTraverse(Plan);
}

bool UBCCharacterMovement::CanTakeCover() const
{
	FVector Normal, Position;
	return CharacterOwner && MovementMode == MOVE_Walking && FindCover(Normal, Position);
}

void UBCCharacterMovement::StartTraverse(const FTraversePlan& Plan)
{
	State.Normal = Plan.Normal;
	if (Plan.bLadder)
	{
		State.To = Plan.To;
		Velocity = FVector::ZeroVector;
		SetMovementMode(MOVE_Custom, static_cast<uint8>(EBCMoveMode::Ladder));
		return;
	}
	State.Traverse = Plan.Kind;
	// Not used for cover while they are in the air: where the wire is.
	State.CoverOrigin = Plan.Over;
	State.From = UpdatedComponent->GetComponentLocation();
	State.To = Plan.To;
	State.PeakZ = static_cast<float>(FMath::Max3(static_cast<double>(Plan.PeakZ), State.From.Z, State.To.Z));
	State.Elapsed = 0.f;
	State.Duration = FMath::Max(0.1f, Plan.Duration);
	State.ExitSpeed = Plan.ExitSpeed;
	SpendStamina(Plan.Cost);
	SetMovementMode(MOVE_Custom, static_cast<uint8>(EBCMoveMode::Traverse));
	if (ABCCharacter* Person = GetPerson())
	{
		Person->OnTraverseStarted(Plan.Kind);
	}
}

FVector UBCCharacterMovement::TraversePoint(float Alpha) const
{
	const float A = FMath::Clamp(Alpha, 0.f, 1.f);
	const double PeakZ = State.PeakZ;
	if (State.Traverse == EBCTraverse::Climb)
	{
		// Hands first: straight up, then over the edge.
		const float Rise = FMath::SmoothStep(0.12f, 0.72f, A);
		const float Over = FMath::SmoothStep(0.6f, 1.f, A);
		FVector Point = FMath::Lerp(State.From, State.To, Over);
		Point.Z = FMath::Lerp(State.From.Z, PeakZ, Rise);
		return Point;
	}
	if (State.Traverse == EBCTraverse::Vault && !State.CoverOrigin.IsZero())
	{
		// Over a wire: first up, across at the highest point, and down only when the legs are over as well.
		const FVector Way = State.To - State.From;
		const float There = FMath::Clamp(static_cast<float>(FVector::DotProduct(State.CoverOrigin - State.From, Way.GetSafeNormal2D()) / FMath::Max(1.0, Way.Size2D())), 0.15f, 0.85f);
		const float Share = A < 0.5f ? There * FMath::Pow(A * 2.f, 1.6f) : FMath::Lerp(There, 1.f, A * 2.f - 1.f);
		FVector Point = FMath::Lerp(State.From, State.To, Share);
		Point.Z = A < 0.62f ? FMath::Lerp(State.From.Z, PeakZ, FMath::SmoothStep(0.f, 0.3f, A)) : FMath::Lerp(PeakZ, State.To.Z, FMath::Square((A - 0.62f) / 0.38f));
		return Point;
	}
	FVector Point = FMath::Lerp(State.From, State.To, FMath::Lerp(A, FMath::SmoothStep(0.f, 1.f, A), 0.35f));
	Point.Z = A < 0.45f
		? FMath::Lerp(State.From.Z, PeakZ, FMath::SmoothStep(0.f, 0.45f, A))
		: FMath::Lerp(PeakZ, State.To.Z, FMath::Square((A - 0.45f) / 0.55f));
	return Point;
}

bool UBCCharacterMovement::FindCover(FVector& OutNormal, FVector& OutPosition) const
{
	const FVector Feet = GetFeet();
	const float Radius = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleRadius();
	FVector Want = Acceleration.GetSafeNormal2D();
	if (Want.IsNearlyZero())
	{
		Want = CharacterOwner->GetActorForwardVector().GetSafeNormal2D();
	}

	float Best = -MAX_flt;
	const FVector Start = Feet + FVector(0.f, 0.f, 50.f);
	for (int32 Index = 0; Index < 12; ++Index)
	{
		const FVector Direction = Want.RotateAngleAxis(Index * 30.f, FVector::UpVector);
		FHitResult Hit;
		if (!TraceSolid(Start, Start + Direction * (CoverReach + Radius), Hit, BCCollision::Climb) || Hit.bStartPenetrating || FMath::Abs(Hit.ImpactNormal.Z) > 0.35f)
		{
			continue;
		}
		if (Hit.GetActor() && Hit.GetActor()->GetVelocity().SizeSquared() > FMath::Square(150.f))
		{
			continue;
		}
		// High enough to hide a crouching person
		FHitResult Upper;
		const FVector UpperStart = Feet + FVector(0.f, 0.f, 82.f);
		if (!TraceSolid(UpperStart, UpperStart + Direction * (CoverReach + Radius), Upper, BCCollision::Climb))
		{
			continue;
		}
		const float Score = FVector::DotProduct(Direction, Want) * 0.9f - Hit.Distance * 0.006f;
		if (Score > Best)
		{
			Best = Score;
			OutNormal = Hit.ImpactNormal.GetSafeNormal2D();
			OutPosition = FVector(Hit.ImpactPoint.X, Hit.ImpactPoint.Y, UpdatedComponent->GetComponentLocation().Z) + OutNormal * (Radius + CoverGap);
		}
	}
	return Best > -MAX_flt;
}

// ---------------------------------------------------------------- moving

void UBCCharacterMovement::PhysCustom(float DeltaTime, int32 Iterations)
{
	if (DeltaTime < MIN_TICK_TIME)
	{
		return;
	}
	switch (GetBCMode())
	{
	case EBCMoveMode::Cover: PhysCover(DeltaTime); break;
	case EBCMoveMode::Traverse: PhysTraverse(DeltaTime); break;
	case EBCMoveMode::Ladder: PhysLadder(DeltaTime); break;
	case EBCMoveMode::Swim: PhysSwim(DeltaTime); break;
	default: SetMovementMode(MOVE_Falling); break;
	}
}

void UBCCharacterMovement::PhysCover(float DeltaTime)
{
	const FVector Normal = State.Normal;
	// Right-hand side of somebody facing the wall
	const FVector Right = FVector::CrossProduct(Normal, FVector::UpVector);
	const float Radius = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleRadius();
	const FVector Location = UpdatedComponent->GetComponentLocation();
	const float FeetZ = GetFeet().Z;
	const float MaxAccel = FMath::Max(1.f, GetMaxAcceleration());
	float Along = FMath::Clamp(static_cast<float>(FVector::DotProduct(Acceleration, Right)) / MaxAccel, -1.f, 1.f);
	const float Away = static_cast<float>(FVector::DotProduct(Acceleration, Normal)) / MaxAccel;

	State.PullTime = Away > 0.6f && !bWantsAim ? State.PullTime + DeltaTime : 0.f;
	// Whoever runs wants to be gone, also past the end of the wall.
	const bool bRuns = bWantsSprint && !bWantsAim && (Away > 0.2f || (Along > 0.6f && State.bOpenRight) || (Along < -0.6f && State.bOpenLeft));
	if (State.PullTime > 0.14f || bRuns)
	{
		if (CharacterOwner->IsLocallyControlled())
		{
			bWantsCover = false;
		}
		SetMovementMode(MOVE_Walking);
		return;
	}

	if (!bWantsAim && State.Pop <= 0.f)
	{
		State.CoverOrigin = Location;
	}
	const FVector Base(State.CoverOrigin.X, State.CoverOrigin.Y, FeetZ);
	const float Depth = Radius + 75.f;
	const auto Wall = [this, &Normal, Depth](const FVector& From, FHitResult& Hit)
	{
		return TraceSolid(From, From - Normal * Depth, Hit) && FMath::Abs(Hit.ImpactNormal.Z) < 0.45f;
	};

	FHitResult Hit;
	if (!Wall(Base + FVector(0.f, 0.f, 50.f), Hit))
	{
		// The wall is gone, or the car drove off.
		if (CharacterOwner->IsLocallyControlled())
		{
			bWantsCover = false;
		}
		SetMovementMode(MOVE_Walking);
		return;
	}
	const float Error = Hit.Distance - (Radius + CoverGap);
	const FVector NewNormal = Hit.ImpactNormal.GetSafeNormal2D();
	if (State.Pop <= 0.f && FVector::DotProduct(NewNormal, Normal) > 0.8f)
	{
		State.Normal = NewNormal;
	}

	FHitResult Unused;
	State.bLowCover = !Wall(Base + FVector(0.f, 0.f, 138.f), Unused);
	State.bOpenRight = !Wall(Base + Right * 38.f + FVector(0.f, 0.f, 60.f), Unused);
	State.bOpenLeft = !Wall(Base - Right * 38.f + FVector(0.f, 0.f, 60.f), Unused);

	FVector Delta;
	if (bWantsAim || State.Pop > 0.f)
	{
		const bool bOpen = State.CoverSide > 0 ? State.bOpenRight : State.bOpenLeft;
		if (bWantsAim && !State.bLowCover && !bOpen && State.Pop <= 0.f)
		{
			// Lean out on the side that is open
			State.CoverSide = State.bOpenLeft && !State.bOpenRight ? -1 : 1;
		}
		const bool bCanPop = bWantsAim && !State.bLowCover && (State.CoverSide > 0 ? State.bOpenRight : State.bOpenLeft);
		State.Pop = FMath::FInterpConstantTo(State.Pop, bCanPop ? 1.f : 0.f, DeltaTime, 6.f);
		const FVector Target = State.CoverOrigin + Right * (State.CoverSide * 62.f * FMath::SmoothStep(0.f, 1.f, State.Pop));
		Delta = FVector(Target.X - Location.X, Target.Y - Location.Y, 0.f).GetClampedToMaxSize(560.f * DeltaTime);
	}
	else
	{
		if (FMath::Abs(Along) > 0.15f)
		{
			State.CoverSide = Along > 0.f ? 1 : -1;
		}
		if ((Along > 0.f && State.bOpenRight) || (Along < 0.f && State.bOpenLeft))
		{
			Along = 0.f;
		}
		Delta = Right * (Along * GetMaxSpeed() * DeltaTime) - Normal * FMath::Clamp(Error, -320.f * DeltaTime, 320.f * DeltaTime);
	}

	FHitResult MoveHit(1.f);
	SafeMoveUpdatedComponent(Delta, UpdatedComponent->GetComponentQuat(), true, MoveHit);
	if (MoveHit.IsValidBlockingHit())
	{
		HandleImpact(MoveHit, DeltaTime, Delta);
		SlideAlongSurface(Delta, 1.f - MoveHit.Time, MoveHit.Normal, MoveHit, true);
	}
	Velocity = FVector(UpdatedComponent->GetComponentLocation() - Location) / DeltaTime;
	Velocity.Z = 0.f;

	FindFloor(UpdatedComponent->GetComponentLocation(), CurrentFloor, false);
	if (CurrentFloor.IsWalkableFloor())
	{
		AdjustFloorHeight();
		SetBaseFromFloor(CurrentFloor);
	}
	else
	{
		SetMovementMode(MOVE_Falling);
	}
}

void UBCCharacterMovement::PhysTraverse(float DeltaTime)
{
	State.Elapsed += DeltaTime;
	const float Alpha = State.Elapsed / FMath::Max(0.1f, State.Duration);
	const FVector Location = UpdatedComponent->GetComponentLocation();
	const FVector Next = TraversePoint(Alpha);
	const FVector Delta = Next - Location;
	// The way was checked before it started; sweeping would catch on the edge.
	MoveUpdatedComponent(Delta, UpdatedComponent->GetComponentQuat(), false);
	Velocity = (Delta / DeltaTime).GetClampedToMaxSize(700.f);

	if (Alpha >= 1.f)
	{
		Velocity = (State.To - State.From).GetSafeNormal2D() * State.ExitSpeed;
		State.Traverse = EBCTraverse::None;
		FindFloor(UpdatedComponent->GetComponentLocation(), CurrentFloor, false);
		SetMovementMode(CurrentFloor.IsWalkableFloor() ? MOVE_Walking : MOVE_Falling);
	}
}

void UBCCharacterMovement::PhysLadder(float DeltaTime)
{
	const float Input = FMath::Clamp(static_cast<float>(-FVector::DotProduct(Acceleration, State.Normal)) / FMath::Max(1.f, GetMaxAcceleration()), -1.f, 1.f);
	const float Speed = Input * GetMaxSpeed();
	const FVector Location = UpdatedComponent->GetComponentLocation();
	const FVector Feet = GetFeet();

	FHitResult Hit;
	const FVector Hands = Feet + FVector(0.f, 0.f, 150.f);
	if (Input > 0.f && !TraceSolid(Hands, Hands - State.Normal * 110.f, Hit))
	{
		// Top reached: onto the roof
		FTraversePlan Plan;
		if (FindTraverse(Plan) && !Plan.bLadder)
		{
			StartTraverse(Plan);
			return;
		}
	}
	const FVector Knees = Feet + FVector(0.f, 0.f, 40.f);
	if (!TraceSolid(Knees, Knees - State.Normal * 110.f, Hit))
	{
		SetMovementMode(MOVE_Falling);
		return;
	}

	FVector Delta(State.To.X - Location.X, State.To.Y - Location.Y, 0.f);
	Delta = Delta.GetClampedToMaxSize(200.f * DeltaTime);
	Delta.Z = Speed * DeltaTime;
	FHitResult MoveHit(1.f);
	SafeMoveUpdatedComponent(Delta, UpdatedComponent->GetComponentQuat(), true, MoveHit);
	Velocity = FVector(0.f, 0.f, MoveHit.bBlockingHit ? 0.f : Speed);

	if (Input < 0.f)
	{
		FindFloor(UpdatedComponent->GetComponentLocation(), CurrentFloor, false);
		if (CurrentFloor.IsWalkableFloor() && CurrentFloor.GetDistanceToFloor() < 8.f)
		{
			SetMovementMode(MOVE_Walking);
		}
	}
}

void UBCCharacterMovement::PhysSwim(float DeltaTime)
{
	const FVector Location = UpdatedComponent->GetComponentLocation();
	float Surface = 0.f;
	FVector Current = FVector::ZeroVector;
	if (!GetWaterAt(Location, Surface, Current))
	{
		SetMovementMode(MOVE_Falling);
		return;
	}

	const float SavedZ = Velocity.Z;
	Acceleration.Z = 0.f;
	Velocity.Z = 0.f;
	CalcVelocity(DeltaTime, 0.6f, true, GetMaxBrakingDeceleration());

	const float Gap = (Surface - FloatDepth) - Location.Z;
	const float WantZ = bWantsToCrouch ? -140.f : FMath::Clamp(Gap * 3.f, -160.f, 115.f);
	Velocity.Z = FMath::FInterpTo(SavedZ, WantZ, DeltaTime, 3.f);

	const FVector Delta = (Velocity + Current) * DeltaTime;
	FHitResult Hit(1.f);
	SafeMoveUpdatedComponent(Delta, UpdatedComponent->GetComponentQuat(), true, Hit);
	if (Hit.IsValidBlockingHit())
	{
		HandleImpact(Hit, DeltaTime, Delta);
		SlideAlongSurface(Delta, 1.f - Hit.Time, Hit.Normal, Hit, true);
	}

	const float HeadZ = UpdatedComponent->GetComponentLocation().Z + 72.f;
	State.Breath = HeadZ < Surface
		? FMath::Max(0.f, State.Breath - DeltaTime * 100.f / BreathSeconds)
		: FMath::Min(100.f, State.Breath + DeltaTime * 40.f);

	// Out again where it is shallow
	if (Surface - GetFeet().Z < 122.f)
	{
		FindFloor(UpdatedComponent->GetComponentLocation(), CurrentFloor, false);
		if (CurrentFloor.IsWalkableFloor())
		{
			Velocity.Z = 0.f;
			SetMovementMode(MOVE_Walking);
		}
	}
}

void UBCCharacterMovement::ProcessLanded(const FHitResult& Hit, float RemainingTime, int32 Iterations)
{
	const float Fall = -Velocity.Z;
	if (Fall > 620.f)
	{
		State.LandLagStart = State.LandLag = FMath::GetMappedRangeValueClamped(FVector2D(620.0, 1300.0), FVector2D(0.25, 1.1), static_cast<double>(Fall));
		Velocity.X *= 0.5f;
		Velocity.Y *= 0.5f;
	}
	Super::ProcessLanded(Hit, RemainingTime, Iterations);
}

void UBCCharacterMovement::SimulateMovement(float DeltaTime)
{
	if (IsBCMode(EBCMoveMode::Traverse) || IsBCMode(EBCMoveMode::Ladder))
	{
		// Other people's machines carry on along the last velocity; walls would stop them half way over a fence.
		if (UpdatedComponent && CharacterOwner && !CharacterOwner->IsReplicatingMovement())
		{
			return;
		}
		if (UpdatedComponent && bNetworkUpdateReceived)
		{
			bNetworkUpdateReceived = false;
			if (bNetworkMovementModeChanged)
			{
				ApplyNetworkMovementMode(CharacterOwner->GetReplicatedMovementMode());
				bNetworkMovementModeChanged = false;
			}
		}
		if (UpdatedComponent)
		{
			MoveUpdatedComponent(Velocity * DeltaTime, UpdatedComponent->GetComponentQuat(), false);
		}
		return;
	}
	Super::SimulateMovement(DeltaTime);
}

void UBCCharacterMovement::PhysicsRotation(float DeltaTime)
{
	const EBCMoveMode Mode = GetBCMode();
	const ABCCharacter* Person = GetPerson();
	const ABCCharacter* Friend = Person ? Person->GetDragging() : nullptr;
	if (Friend && UpdatedComponent && MovementMode == MOVE_Walking && !bWantsAim)
	{
		// Backwards, with the eyes on the one who is dragged. With the pistol up they look where they aim.
		const FVector To = Friend->GetActorLocation() - UpdatedComponent->GetComponentLocation();
		const float Yaw = FMath::FixedTurn(static_cast<float>(UpdatedComponent->GetComponentRotation().Yaw), static_cast<float>(To.Rotation().Yaw), 260.f * DeltaTime);
		MoveUpdatedComponent(FVector::ZeroVector, FRotator(0.f, Yaw, 0.f), false);
		return;
	}
	if (Mode == EBCMoveMode::None && UpdatedComponent && MovementMode == MOVE_Walking && !bWantsAim && Acceleration.SizeSquared2D() < FMath::Square(GetMaxAcceleration() * 0.36f) && GetWorld()->GetTimeSeconds() < TurnUntil)
	{
		// The small step of StepBefore is as slow as this, and goes sideways or back with the face to the thing.
		// To whoever they speak to, or to the handle of a door. The last bit is left to the neck.
		const FVector To = TurnAt - UpdatedComponent->GetComponentLocation();
		const float Yaw = static_cast<float>(UpdatedComponent->GetComponentRotation().Yaw);
		const float Off = static_cast<float>(FMath::FindDeltaAngleDegrees(Yaw, static_cast<float>(To.Rotation().Yaw)));
		if (To.SizeSquared2D() > 400.0 && FMath::Abs(Off) > 12.f)
		{
			// Quick at first, slow at the end.
			const float Turn = FMath::Clamp(FMath::Abs(Off) * 6.f, 70.f, 400.f) * DeltaTime;
			MoveUpdatedComponent(FVector::ZeroVector, FRotator(0.f, Yaw + FMath::Clamp(Off, -Turn, Turn), 0.f), false);
		}
		return;
	}
	if (Mode == EBCMoveMode::None || !UpdatedComponent || !CharacterOwner)
	{
		Super::PhysicsRotation(DeltaTime);
		return;
	}

	FRotator Want = UpdatedComponent->GetComponentRotation();
	float Rate = 540.f;
	switch (Mode)
	{
	case EBCMoveMode::Cover:
		if (bWantsAim)
		{
			Want.Yaw = CharacterOwner->GetControlRotation().Yaw;
			Rate = 720.f;
		}
		else
		{
			// Shoulder to the wall, facing along it
			Want.Yaw = (FVector::CrossProduct(State.Normal, FVector::UpVector) * State.CoverSide).Rotation().Yaw;
		}
		break;
	case EBCMoveMode::Traverse:
		Want.Yaw = (State.To - State.From).GetSafeNormal2D().Rotation().Yaw;
		break;
	case EBCMoveMode::Ladder:
		Want.Yaw = (-State.Normal).Rotation().Yaw;
		break;
	case EBCMoveMode::Swim:
		if (Acceleration.SizeSquared2D() > 1.f)
		{
			Want.Yaw = Acceleration.Rotation().Yaw;
		}
		Rate = 170.f;
		break;
	default:
		break;
	}
	FRotator Now = UpdatedComponent->GetComponentRotation();
	Now.Pitch = Now.Roll = 0.f;
	Now.Yaw = FMath::FixedTurn(Now.Yaw, Want.Yaw, Rate * DeltaTime);
	MoveUpdatedComponent(FVector::ZeroVector, Now, false);
}

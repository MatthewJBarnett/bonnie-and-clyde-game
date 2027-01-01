#include "BCNPCCharacter.h"

#include "BCCsv.h"
#include "Animation/AnimSequence.h"
#include "Animation/PoseSnapshot.h"
#include "BCAISettings.h"
#include "BCAIWorldComponent.h"
#include "BCBarks.h"
#include "BCBrainComponent.h"
#include "BCCarClips.h"
#include "BCCollision.h"
#include "BCCrowdSubsystem.h"
#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCGangSubsystem.h"
#include "BCGroundRescue.h"
#include "BCMindSubsystem.h"
#include "BCNPCAnimInstance.h"
#include "BCNPCController.h"
#include "BCNPCLife.h"
#include "BCPair.h"
#include "BCPeopleSubsystem.h"
#include "BCLog.h"
#include "BCPerceptionSubsystem.h"
#include "BCVoiceLines.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Camera/PlayerCameraManager.h"
#include "BCReady.h"
#include "BCTestMap.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/BCAudioInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "NavigationInvokerComponent.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "PhysicsEngine/PhysicsAsset.h"

static TAutoConsoleVariable<int32> CVarBCAIUnseen(TEXT("bc.AI.Unseen"), 1, TEXT("1: calm people who are not in the picture of this machine walk twenty times a second, thirty with friends in the game. 0: in every frame."), ECVF_Default);
static TAutoConsoleVariable<float> CVarBCAIRays(TEXT("bc.AI.RayDistance"), 30.f, TEXT("Metres from the camera within which people are part of what the rays for light and reflections meet. Each of them is rebuilt for the rays whenever they move."), ECVF_Default);

ABCNPCCharacter::ABCNPCCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicatingMovement(true);
	SetNetUpdateFrequency(20.f);
	SetMinNetUpdateFrequency(3.f);
	SetNetCullDistanceSquared(FMath::Square(16000.f));
	NetPriority = 1.5f;

	AIControllerClass = ABCNPCController::StaticClass();
	AutoPossessAI = EAutoPossessAI::Spawned;
	bUseControllerRotationYaw = false;

	GetCapsuleComponent()->InitCapsuleSize(32.f, 90.f);
	GetCapsuleComponent()->SetCollisionProfileName(BCCollision::CharacterCapsule);
	// Prompts must find people whose body has not been made yet, or has no physics asset.
	GetCapsuleComponent()->SetCollisionResponseToChannel(BCCollision::Interaction, ECR_Block);
	GetMesh()->SetCollisionProfileName(BCCollision::CharacterMesh);
	GetMesh()->SetRelativeLocation(FVector(0.0, 0.0, -90.0));
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	GetMesh()->bEnableUpdateRateOptimizations = true;
	// Doors and guns on the ground feel the capsule. The body and its bones need not look for them as well.
	GetMesh()->SetGenerateOverlapEvents(false);
	GetMesh()->bUpdateOverlapsOnAnimationFinalize = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.0, 420.0, 0.0);
	Movement->MaxAcceleration = 1100.f;
	Movement->BrakingDecelerationWalking = 1300.f;
	Movement->MaxStepHeight = 45.f;
	Movement->SetWalkableFloorAngle(48.f);
	Movement->GetNavAgentPropertiesRef().bCanCrouch = true;
	Movement->MaxWalkSpeedCrouched = 150.f;
	// Who stands still keeps the floor they have. It is looked for again with the first step, or when what they stand on goes away.
	Movement->bAlwaysCheckFloor = false;
	Movement->bUseRVOAvoidance = true;
	Movement->AvoidanceConsiderationRadius = 220.f;

	StandIn = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StandIn"));
	StandIn->SetupAttachment(GetCapsuleComponent());
	StandIn->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	StandIn->SetGenerateOverlapEvents(false);
	StandIn->SetRelativeScale3D(FVector(0.42, 0.42, 1.74));
	StandIn->SetVisibility(false);

	NavInvoker = CreateDefaultSubobject<UNavigationInvokerComponent>(TEXT("NavInvoker"));
	// Each person makes the host build paths this far round them.
	NavInvoker->SetGenerationRadii(2500.f, 3500.f);
}

void ABCNPCCharacter::Setup(const FBCAISpawn& Spawn, int32 InCrowdPerson)
{
	Spawned = Spawn;
	Identity.Look = Spawn.Look;
	Identity.Role = Spawn.Role;
	Identity.Faction = Spawn.Faction;
	Identity.Seed = Spawn.Seed != 0 ? Spawn.Seed : FMath::RandRange(1, MAX_int32 - 1);
	Identity.CrowdPerson = InCrowdPerson;
	const UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
	if (People && !Spawn.Id.IsNone() && People->GetPopulation()->FindLook(Spawn.Id) != INDEX_NONE)
	{
		// A named resident with a face of their own, see residents() in bc/ai.py.
		Identity.Look = Spawn.Id;
	}
	const FBCPersonLook* Look = People ? People->FindDressedLook(Identity.Look) : nullptr;
	bFemale = Look && Look->bFemale;
	Identity.Name = Spawn.Name.IsEmpty() ? BCAI::MakeName(Identity.Seed, bFemale) : Spawn.Name;
	Identity.Id = Spawn.Id;
}

void ABCNPCCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCNPCCharacter, Behavior, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCNPCCharacter, bAimPose, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCNPCCharacter, Act, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCNPCCharacter, bOrdered, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCNPCCharacter, Speech, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCNPCCharacter, Ride, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCNPCCharacter, HeldBy, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCNPCCharacter, Knock, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCNPCCharacter, Identity, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCNPCCharacter, Taken, Params);
}

void ABCNPCCharacter::BeginPlay()
{
	Super::BeginPlay();
	if (UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>())
	{
		People->Register(this);
	}
	if (HasAuthority() || Identity.Seed != 0)
	{
		ApplyLook();
	}
	if (HasAuthority() && Spawned.bPersistent && !BCGroundRescue::IsLoaded(GetWorld(), GetActorLocation()))
	{
		// On the land they may walk, it is there everywhere. A hand above it there is a floor or a bridge.
		const UBCWorldMapBase* Map = UBCWorldMapBase::Get(this);
		const FVector Feet = GetActorLocation() - FVector(0.0, 0.0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
		if (Map && Map->IsReady() && Feet.Z > Map->GetGroundHeight(Feet.X, Feet.Y) + 35.0)
		{
			bWaitsForGround = true;
			GetCharacterMovement()->DisableMovement();
		}
	}
}

void ABCNPCCharacter::WatchGround()
{
	if (!HasAuthority() || GetRide() || GetHeldBy() || bRagdoll || GetCondition() != EBCCondition::Able)
	{
		return;
	}
	const FVector Here = GetActorLocation();
	if (bWaitsForGround)
	{
		if (BCGroundRescue::IsLoaded(GetWorld(), Here))
		{
			bWaitsForGround = false;
			if (GetCharacterMovement()->MovementMode == MOVE_None)
			{
				GetCharacterMovement()->SetMovementMode(MOVE_Walking);
			}
		}
		return;
	}
	if (GetAttachParentActor() || !BCGroundRescue::IsLost(GetWorld(), Here))
	{
		return;
	}
	FBCGoodGround Unknown;
	FTransform Place;
	const TCHAR* Where = TEXT("");
	if (BCGroundRescue::FindPlace(GetWorld(), Here, Unknown, 0.0, false, Place, Where))
	{
		const FVector Spot = Place.GetLocation() + FVector(0.0, 0.0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 5.0);
		GetCharacterMovement()->StopMovementImmediately();
		SetActorLocation(Spot, false, nullptr, ETeleportType::TeleportPhysics);
		BCGroundRescue::Report(GetWorld(), GetName(), Here, Spot, Where, Unknown);
	}
}

void ABCNPCCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>())
	{
		People->Unregister(this);
	}
	Super::EndPlay(Reason);
}

UBCBrainComponent* ABCNPCCharacter::GetBrain() const
{
	const ABCNPCController* Mind = Cast<ABCNPCController>(GetController());
	return Mind ? Mind->GetBrain() : nullptr;
}

IBCCombatantInterface* ABCNPCCharacter::GetCombatant() const
{
	if (!CombatantObject.IsValid())
	{
		CombatantFound = IBCCombatantInterface::Get(this);
		CombatantObject = Cast<UActorComponent>(CombatantFound);
	}
	return CombatantFound;
}

EBCCondition ABCNPCCharacter::GetCondition() const
{
	const IBCCombatantInterface* Combatant = GetCombatant();
	return Combatant ? Combatant->GetCondition() : EBCCondition::Able;
}

AActor* ABCNPCCharacter::GetEnemyActor() const
{
	const UBCBrainComponent* Brain = GetBrain();
	return Brain ? Brain->GetEnemy() : nullptr;
}

bool ABCNPCCharacter::IsAliveAndUp() const
{
	const EBCCondition Now = GetCondition();
	return Now == EBCCondition::Able || Now == EBCCondition::Surrendered;
}

FName ABCNPCCharacter::GetWeaponId() const
{
	const IBCCombatantInterface* Combatant = GetCombatant();
	return Combatant && !Combatant->GetEquipped().IsNone() ? Combatant->GetEquipped() : Spawned.Weapon;
}

bool ABCNPCCharacter::IsGunOut() const
{
	const IBCCombatantInterface* Combatant = GetCombatant();
	return Combatant && !Combatant->IsHolstered() && BCAI::FindGun(Combatant->GetEquipped()) != nullptr;
}

// ---- server: state

void ABCNPCCharacter::SetBehavior(EBCAIBehavior NewBehavior)
{
	if (Behavior != NewBehavior)
	{
		Behavior = NewBehavior;
		BehaviorSince = GetWorld()->GetTimeSeconds();
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCNPCCharacter, Behavior, this);
	}
}

float ABCNPCCharacter::GetBehaviorAge() const
{
	return static_cast<float>(GetWorld()->GetTimeSeconds() - BehaviorSince);
}

void ABCNPCCharacter::SetAimingPose(bool bInAiming)
{
	if (bAimPose != bInAiming)
	{
		bAimPose = bInAiming;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCNPCCharacter, bAimPose, this);
		// Face the target instead of the way we walk.
		GetCharacterMovement()->bOrientRotationToMovement = !bInAiming;
		GetCharacterMovement()->bUseControllerDesiredRotation = bInAiming;
	}
}

namespace
{
	float EstimateSeconds(const FString& Line)
	{
		return FMath::Clamp(Line.Len() * 0.065f, 1.2f, 7.f);
	}
}

FName ABCNPCCharacter::GetVoiceKind() const
{
	if (Identity.Role == EBCAIRole::Companion && !Identity.Id.IsNone())
	{
		return Identity.Id;
	}
	// The trade: the look of somebody with a face of their own is only their name.
	const FName Trade = Spawned.Look;
	float Years = Spawned.Age;
	if (Years <= 0.f)
	{
		const UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
		const FBCPersonLook* Look = People ? People->FindDressedLook(Identity.Look) : nullptr;
		Years = Look && Look->Dresses.Num() > 0 ? Look->Dresses[static_cast<uint32>(Identity.Seed) % static_cast<uint32>(Look->Dresses.Num())].Age : 0.f;
		Years = Years > 0.f ? Years : BCAI::HashRange(static_cast<uint32>(Identity.Seed), 81, 25.f, 55.f);
	}
	// The same rule as kindOf in assets-src/audio/voice-kinds.mjs.
	if (Years < 14.f)
	{
		return TEXT("child");
	}
	if (bFemale)
	{
		return Years >= 58.f ? TEXT("old_woman") : Trade == TEXT("woman_country") ? TEXT("country_woman") : Years < 30.f ? TEXT("young_woman") : TEXT("woman");
	}
	if (Identity.Faction == EBCAIFaction::Police || Identity.Faction == EBCAIFaction::Ranger || Trade == TEXT("deputy") || Trade == TEXT("police") || Trade == TEXT("ranger"))
	{
		return Years >= 42.f ? TEXT("deputy") : TEXT("policeman");
	}
	if (Trade == TEXT("preacher") || Trade == TEXT("hobo"))
	{
		return Trade;
	}
	if (Trade == TEXT("farmer") || Trade == TEXT("moonshiner"))
	{
		return TEXT("farmer");
	}
	return Years >= 58.f ? TEXT("old_man") : Trade == TEXT("worker") ? TEXT("worker") : Years < 30.f ? TEXT("young_man") : TEXT("man");
}

void ABCNPCCharacter::Say(const FString& Line)
{
	// What nobody has given a rank: small talk from somebody who is calm, else it is meant for whoever stands there.
	const bool bCalm = Behavior == EBCAIBehavior::Idle || Behavior == EBCAIBehavior::Stroll || Behavior == EBCAIBehavior::Work || Behavior == EBCAIBehavior::Sit || Behavior == EBCAIBehavior::Talk || Behavior == EBCAIBehavior::Follow;
	if (!Line.IsEmpty())
	{
		SayAs(bCalm && (Identity.Role == EBCAIRole::Civilian || Identity.Role == EBCAIRole::Companion) ? EBCVoiceRank::Talk : EBCVoiceRank::Direct, Line);
	}
}

bool ABCNPCCharacter::SayAs(EBCVoiceRank Rank, const FString& Line)
{
	const bool bScream = Line.IsEmpty() && Rank == EBCVoiceRank::Fear;
	UBCPerceptionSubsystem* Perception = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>();
	if (!HasAuthority() || !Perception || (Line.IsEmpty() && !bScream) || GetCondition() == EBCCondition::Dead || GetCondition() == EBCCondition::KnockedOut)
	{
		return false;
	}
	const FName Kind = GetVoiceKind();
	if (bScream && Kind == TEXT("child"))
	{
		return false;
	}
	const bool bTown = BCTestMap::IsTownGame(GetWorld());
	APawn* To = !bScream && GetWorld()->GetTimeSeconds() - AskedAt < 0.5 ? WhoAsked.Get() : nullptr;
	FString Words = bScream ? FString(TEXT("Aaah!")) : Line;
	const FBCVoiceLine* Recorded = bScream ? nullptr : BCVoiceLines::FindKind(Words, Kind);
	if (!Recorded && To && bTown)
	{
		// Whoever is asked is heard: a sentence with a recording instead of one without.
		const bool bShort = Speech.To == To || Perception->GetHeat(To) >= 0.5f;
		TArray<FString> Aloud = bShort ? TArray<FString>{ FString(TEXT("I have to get back to work. Goodbye.")), FString(TEXT("I have to go home and cook supper.")) }
			: TArray<FString>{ FString(TEXT("Hello. How are you today?")), FString(TEXT("Hello. Can I help you?")) };
		if (Identity.Faction == EBCAIFaction::Police)
		{
			Aloud = { FString(TEXT("Is everything all right here?")) };
		}
		Aloud.RemoveAll([Kind](const FString& One) { return !BCVoiceLines::FindKind(One, Kind); });
		if (!Aloud.IsEmpty())
		{
			Words = BCBarks::Fresh(Aloud, false, true);
			Recorded = BCVoiceLines::FindKind(Words, Kind);
		}
	}
	WhoAsked = nullptr;
	Rank = To ? EBCVoiceRank::Answer : Rank;
	if (bTown && !Recorded && !bScream)
	{
		// Nobody murmurs. What has no recording is not said; what has to be said has one (tools/voice-check.mjs --must).
		UE_LOG(LogBC, Verbose, TEXT("Not said, it is not recorded: %s: %s"), *Kind.ToString(), *Words);
		return false;
	}
	const float Wait = Perception->AskVoice(this, Rank, Words, Recorded ? Recorded->Seconds : bScream ? 1.f : EstimateSeconds(Words));
	if (Wait < 0.f)
	{
		return false;
	}
	const FName Voice = bScream ? FName(TEXT("scream")) : Recorded ? Kind : FName();
	if (Wait < 0.03f)
	{
		Speak(Rank, Words, Voice, To);
		return true;
	}
	FTimerHandle Later;
	GetWorldTimerManager().SetTimer(Later, FTimerDelegate::CreateWeakLambda(this, [this, Rank, Words, Voice]()
	{
		if (IsAliveAndUp())
		{
			Speak(Rank, Words, Voice, nullptr);
		}
	}), Wait, false);
	return true;
}

void ABCNPCCharacter::Speak(EBCVoiceRank Rank, const FString& Line, FName Voice, APawn* To)
{
	Speech.To = To;
	Speech.Voice = Voice;
	Speech.Rank = static_cast<uint8>(Rank);
	Speech.Line = Line;
	++Speech.Serial;
	Speech.Time = static_cast<float>(GetWorld()->GetTimeSeconds());
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCNPCCharacter, Speech, this);
	ShowSpeech();
}

void ABCNPCCharacter::AnswerTo(APawn* By)
{
	WhoAsked = By;
	AskedAt = GetWorld()->GetTimeSeconds();
}

bool ABCNPCCharacter::IsAnswering(const APawn* By) const
{
	const AGameStateBase* State = GetWorld()->GetGameState();
	if (!State || !By || Speech.To != By)
	{
		return false;
	}
	const FBCVoiceLine* Recorded = BCVoiceLines::FindKind(Speech.Line, Speech.Voice);
	return State->GetServerWorldTimeSeconds() - Speech.Time < FMath::Min(3.f, Recorded ? Recorded->Seconds : EstimateSeconds(Speech.Line));
}

bool ABCNPCCharacter::SayOneOf(const TArray<FString>& Lines, bool bUrgent, bool bAnswer)
{
	// What has a recording comes first; when all of that was said lately, the others.
	const FName Kind = GetVoiceKind();
	const TArray<FString> Heard = Lines.FilterByPredicate([Kind](const FString& One) { return BCVoiceLines::FindKind(One, Kind) != nullptr; });
	FString Line = HasAuthority() && Heard.Num() > 0 ? BCBarks::Fresh(Heard, bUrgent, false) : FString();
	if (Line.IsEmpty() && HasAuthority())
	{
		Line = BCBarks::Fresh(Lines, bUrgent, bAnswer);
	}
	Say(Line);
	return !Line.IsEmpty();
}

void ABCNPCCharacter::OnRep_Speech()
{
	ShowSpeech();
}

void ABCNPCCharacter::ShowSpeech()
{
	const AGameStateBase* State = GetWorld()->GetGameState();
	if (Speech.Serial == ShownSpeech || !State)
	{
		return;
	}
	ShownSpeech = Speech.Serial;
	if (State->GetServerWorldTimeSeconds() - Speech.Time > 4.0)
	{
		return;
	}
	// Before the audio hears of it: that knows the true length of a recording, and says so again.
	const FBCVoiceLine* Recorded = BCVoiceLines::FindKind(Speech.Line, Speech.Voice);
	const float Lasts = Recorded ? Recorded->Seconds : EstimateSeconds(Speech.Line);
	// A mouth that moves without a sound looks like a fault.
	const bool bAloud = Recorded || Speech.Voice == TEXT("scream");
	SpeakLine(bAloud ? Speech.Line : FString(), bAloud ? Lasts : 0.f);
	if (UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>())
	{
		People->NoticeVoice(this, Lasts);
	}
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		Events->Broadcast(BCAITags::Speech, this, nullptr, GetActorLocation(), Identity.Id, Lasts);
	}
	// Close to the camera the hands follow the words, see BCTalk.h; farther away, or before the new clips are there, one clip does for all.
	const bool bByWords = bSeenNear && Life.IsValid() && FBCNPCLife::Has(FBCNPCLife::Gestures) && FindClip(TEXT("say_open"));
	if (bAloud && !bByWords && Behavior != EBCAIBehavior::Combat && FindClip(TEXT("talk")) && ActionClipUntil < GetWorld()->GetTimeSeconds())
	{
		ActionClip = TEXT("talk");
		bActionWholeBody = false;
		ActionClipUntil = static_cast<float>(GetWorld()->GetTimeSeconds()) + Lasts;
	}
}

void ABCNPCCharacter::SetHeldBy(APawn* Holder)
{
	if (!HasAuthority() || HeldBy == Holder)
	{
		return;
	}
	if (Holder)
	{
		SetVehicle(nullptr, INDEX_NONE);
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->SetMovementMode(MOVE_None);
	}
	HeldBy = Holder;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCNPCCharacter, HeldBy, this);
	ApplyHold();
	if (!Holder && !bRagdoll)
	{
		// Not for somebody who was shot in the arms of a robber: the body lies, and its legs would walk on.
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
}

void ABCNPCCharacter::ApplyHold()
{
	// Held in front of the gun arm. The attachment itself is replicated by the engine; collision is not.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, HeldBy ? ECR_Ignore : ECR_Block);
	if (AttachedTo.IsValid() && AttachedTo.Get() != HeldBy)
	{
		AttachedTo->MoveIgnoreActorRemove(this);
	}
	if (HeldBy)
	{
		HeldBy->MoveIgnoreActorAdd(this);
	}
	AttachedTo = HeldBy;
	if (HasAuthority())
	{
		if (HeldBy)
		{
			AttachToActor(HeldBy, FAttachmentTransformRules::KeepWorldTransform);
			SetActorRelativeLocation(FVector(58.0, 10.0, 0.0));
			SetActorRelativeRotation(FRotator::ZeroRotator);
		}
		else if (!Ride.Vehicle)
		{
			DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		}
	}
}

void ABCNPCCharacter::OnRep_HeldBy()
{
	ApplyHold();
}

void ABCNPCCharacter::SetVehicle(APawn* Vehicle, int32 Seat)
{
	if (!HasAuthority() || (Ride.Vehicle == Vehicle && (!Vehicle || Ride.Seat == Seat)))
	{
		return;
	}
	APawn* Old = Ride.Vehicle;
	const int32 OldSeat = Ride.Seat;
	if (IBCAIVehicle* OldCar = Cast<IBCAIVehicle>(Old))
	{
		OldCar->SetSeatOccupant(Ride.Seat, nullptr);
	}
	Ride.Vehicle = Vehicle;
	Ride.Seat = static_cast<int8>(Vehicle ? Seat : -1);
	if (Vehicle || !Ride.bDragged)
	{
		Ride.bClip = Ride.bDragged = false;
		Ride.Seconds = 0.5f;
		Ride.Rate = 1.f;
	}
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCNPCCharacter, Ride, this);
	if (Vehicle)
	{
		// In a car nobody needs paths, and at 50 km/h they would be built along the whole road.
		NavInvoker->Deactivate();
	}
	else
	{
		NavInvoker->Activate();
	}
	if (Vehicle)
	{
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->SetMovementMode(MOVE_None);
		AttachToActor(Vehicle, FAttachmentTransformRules::KeepWorldTransform);
		if (IBCAIVehicle* Car = Cast<IBCAIVehicle>(Vehicle))
		{
			// The seat is the hip point; our origin is the middle of the capsule, at about the same height as standing hips.
			const FTransform SeatTransform = Car->GetSeatTransform(Seat);
			SetActorLocationAndRotation(SeatTransform.GetLocation(), SeatTransform.GetRotation());
			Car->SetSeatOccupant(Seat, this);
		}
	}
	else if (GetAttachParentActor() != Old)
	{
		// The vehicle has already put this person on the ground.
		GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	}
	else if (Old)
	{
		// Step out on the nearer free side, on the ground.
		DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		FVector Extent;
		FVector Origin;
		Old->GetActorBounds(true, Origin, Extent);
		const FVector Side = Old->GetActorRightVector() * (FVector::DotProduct(GetActorLocation() - Old->GetActorLocation(), Old->GetActorRightVector()) >= 0.0 ? 1.0 : -1.0);
		FVector Place = GetActorLocation() + Side * 130.0;
		if (GetWorld()->LineTraceTestByChannel(GetActorLocation(), Place, ECC_WorldStatic))
		{
			Place = GetActorLocation() - Side * 210.0;
		}
		if (const UBCLaneGraphSubsystem* Graph = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>())
		{
			Graph->SnapToGround(Place);
		}
		Place.Z += GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0;
		SetActorLocationAndRotation(Place, FRotator(0.0, Side.Rotation().Yaw, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
		GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		const IBCVehicleInterface* Metal = Cast<IBCVehicleInterface>(Old);
		const FVector Door = Metal && OldSeat >= 0 ? Metal->GetDoorTransform(OldSeat).GetLocation() : FVector::ZeroVector;
		const FName Clip = BCCarClips::Sided(BCCarClips::GetOut.Name, Old->GetActorTransform().InverseTransformPosition(Door).Y < 0.0);
		if (Metal && FindClip(Clip) && !bRagdoll && GetCondition() == EBCCondition::Able && FVector::DistSquared2D(Door, Place) < FMath::Square(60.0)
			&& Old->GetVelocity().SizeSquared() < FMath::Square(150.0) && BCCarClips::Fits(Metal->GetSeatRole(OldSeat), Door, Metal->GetSeatTransform(OldSeat).GetLocation()))
		{
			// With the clip they step out onto the door point and stay there until both feet stand. Whoever has a fight waiting is quicker.
			SetActorLocation(FVector(Door.X, Door.Y, Place.Z), false, nullptr, ETeleportType::TeleportPhysics);
			Ride.bClip = true;
			Ride.Rate = Behavior == EBCAIBehavior::Combat ? BCCarClips::Haste : 1.f;
			Ride.Seconds = BCCarClips::GetOut.Free / Ride.Rate;
			GetCharacterMovement()->StopMovementImmediately();
			GetCharacterMovement()->SetMovementMode(MOVE_None);
			SceneHold = GetWorld()->GetTimeSeconds() + Ride.Seconds;
		}
	}
	ApplyRide();
}

void ABCNPCCharacter::OnRep_Ride()
{
	ApplyRide();
}

bool ABCNPCCharacter::BeDragged(const FTransform& Stand, FName Clip, float Rate, float Seconds)
{
	if (!HasAuthority() || !Ride.Vehicle || bRagdoll)
	{
		return false;
	}
	Ride.bDragged = true;
	Ride.bClip = !Clip.IsNone();
	Ride.Rate = Rate;
	Ride.Seconds = Seconds;
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetActorLocationAndRotation(Stand.GetLocation(), Stand.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
	SetVehicle(nullptr, INDEX_NONE);
	// In the hands of the thief: nobody walks off. The fall ends it, see KnockDownAt.
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetMovementMode(MOVE_None);
	SceneHold = GetWorld()->GetTimeSeconds() + Seconds + 0.4;
	return true;
}

void ABCNPCCharacter::BeginRideShow()
{
	const APawn* Before = ShownCar.Get();
	const int32 SeatBefore = ShownSeat;
	if (Before == Ride.Vehicle.Get() && SeatBefore == Ride.Seat)
	{
		return;
	}
	ShownCar = Ride.Vehicle;
	ShownSeat = Ride.Seat;
	RideShow.bActive = false;
	const bool bOut = !Ride.Vehicle;
	AActor* Car = bOut ? const_cast<APawn*>(Before) : Ride.Vehicle.Get();
	const int32 Seat = bOut ? SeatBefore : Ride.Seat;
	IBCVehicleInterface* Metal = Cast<IBCVehicleInterface>(Car);
	// Whoever has just been made sits in the car from the beginning, and nobody comes from the other end of the town.
	if (!Metal || Seat < 0 || Seat >= Metal->GetNumSeats() || !bPlaceKnown || bRagdoll || GetGameTimeSinceCreation() < 0.7f || !GetMesh()->GetSkeletalMeshAsset())
	{
		return;
	}
	const FTransform DoorAt = Metal->GetDoorTransform(Seat);
	const FVector SeatAt = Metal->GetSeatTransform(Seat).GetLocation();
	const double Far = FVector::Dist2D(LastPlace.GetLocation(), bOut ? GetActorLocation() : SeatAt);
	if (Far < 25.0 || Far > 450.0)
	{
		return;
	}
	const FTransform& CarAt = Car->GetActorTransform();
	FRideShow Show;
	Show.bActive = true;
	Show.bOut = bOut;
	Show.Car = Car;
	Show.From = LastPlace.GetRelativeTransform(CarAt);
	Show.bLeftSide = CarAt.InverseTransformPosition(DoorAt.GetLocation()).Y < 0.0;
	const FVector Foot(DoorAt.GetLocation().X, DoorAt.GetLocation().Y, bOut ? DoorAt.GetLocation().Z : LastPlace.GetLocation().Z);
	Show.Door = FTransform(FRotator(0.0, DoorAt.Rotator().Yaw, 0.0).Quaternion() * GetBaseRotationOffset(), Foot, GetMesh()->GetComponentScale()).GetRelativeTransform(CarAt);
	Show.Seat = CarAt.InverseTransformPosition(SeatAt);
	const bool bFits = BCCarClips::Fits(Metal->GetSeatRole(Seat), DoorAt.GetLocation(), SeatAt);
	const float Haste = Behavior == EBCAIBehavior::Combat ? BCCarClips::Haste : 1.f;
	if (bOut)
	{
		Show.Rate = Ride.Rate;
		Show.Rest = FMath::Max(0.2f, Ride.Seconds);
		Show.Clip = Ride.bClip ? BCCarClips::Sided(Ride.bDragged ? BCCarClips::Driver : BCCarClips::GetOut.Name, Show.bLeftSide) : FName();
		if (HasAuthority() && !Ride.bDragged)
		{
			Metal->SwingDoor(Seat, Ride.bClip ? BCCarClips::GetOut.Opens / Show.Rate : 0.f, Ride.bClip ? BCCarClips::GetOut.Shuts / Show.Rate : 0.9f);
		}
	}
	else
	{
		const double Way = FVector::Dist2D(LastPlace.GetLocation(), Foot);
		Show.Walk = FMath::Clamp(static_cast<float>(Way) / 200.f, 0.1f, 1.2f) / Haste;
		Show.Speed = static_cast<float>(Way) / Show.Walk;
		const FName New = BCCarClips::Sided(BCCarClips::GetIn.Name, Show.bLeftSide);
		const FName Old = BCCarClips::Sided(BCCarClips::OldIn.Name, Show.bLeftSide);
		const bool bNew = bFits && FindClip(New);
		const bool bOld = bFits && !bNew && FindClip(Old);
		const FBCCarClip& Times = bNew ? BCCarClips::GetIn : BCCarClips::OldIn;
		Show.Clip = bNew ? New : bOld ? Old : FName();
		Show.Rate = Times.Pace * Haste;
		Show.Rest = bNew || bOld ? Times.Ends / Show.Rate : 0.6f / Haste;
		if (HasAuthority())
		{
			// Without a clip the door is open when they come to it.
			Metal->SwingDoor(Seat, bNew ? Show.Walk + Times.Opens / Show.Rate : FMath::Max(0.f, Show.Walk - BCCarClips::DoorFirst), Show.Walk + (bNew || bOld ? Times.Shuts / Show.Rate : Show.Rest - 0.1f));
		}
	}
	Show.Place = Seat;
	if (!Show.Clip.IsNone() && Metal->IsRearHinged(Seat) && FindClip(BCCarClips::Rear(Show.Clip)))
	{
		Show.bRear = true;
		Show.Clip = BCCarClips::Rear(Show.Clip);
	}
	RideShow = Show;
}

void ABCNPCCharacter::TickRideShow(UBCNPCAnimInstance& Anim, float DeltaSeconds)
{
	const FTransform Here = GetMesh()->GetComponentTransform();
	const AActor* Car = RideShow.Car.Get();
	FRideShow& Show = RideShow;
	Show.Time += FMath::Min(DeltaSeconds, BCCarClips::LongestStep);
	Show.bWalks = Show.bActive && !Show.bOut && Show.Time < Show.Walk;
	Show.bInClip = false;
	Show.bActive = Show.bActive && Car && !bRagdoll && Show.Time < Show.Walk + Show.Rest;
	Anim.Frame.bPlaced = Anim.Frame.bBend = false;
	Anim.Frame.DoorWeight = 0.f;
	LastPlace = Here;
	bPlaceKnown = true;
	if (!Show.bActive)
	{
		Show.bWalks = false;
		return;
	}
	const FTransform& CarAt = Car->GetActorTransform();
	const FTransform From = Show.From * CarAt;
	const FTransform Door = Show.Door * CarAt;
	const float In = FMath::Clamp((Show.Time - Show.Walk) / Show.Rest, 0.f, 1.f);
	FTransform Place;
	if (Show.bWalks)
	{
		const FVector Way = Door.GetLocation() - From.GetLocation();
		// Facing where they go; at the end they turn to the door.
		const FQuat Along = Way.SizeSquared2D() > FMath::Square(60.0) ? FRotator(0.0, Way.Rotation().Yaw, 0.0).Quaternion() * GetBaseRotationOffset() : Door.GetRotation();
		const FQuat Turned = FQuat::Slerp(From.GetRotation(), Along, FMath::Clamp(Show.Time / 0.25f, 0.f, 1.f));
		Place = FTransform(FQuat::Slerp(Turned, Door.GetRotation(), FMath::SmoothStep(0.f, 1.f, 1.f - (Show.Walk - Show.Time) / FMath::Min(0.3f, Show.Walk))), FMath::Lerp(From.GetLocation(), Door.GetLocation(), static_cast<double>(Show.Time / Show.Walk)), Here.GetScale3D());
		Anim.SetWalk(Show.Speed);
	}
	else if (!Show.Clip.IsNone() && FindClip(Show.Clip))
	{
		Show.bInClip = true;
		Place = Show.bOut ? Here : Door;
		const FVector Made = BCCarClips::SeatInClip(Show.bLeftSide, Show.bRear);
		Anim.Frame.bBend = true;
		Anim.Frame.BendMade = Show.bOut ? FVector(-Made.X, -Made.Y, Made.Z) : Made;
		Anim.Frame.BendSeat = Place.InverseTransformPosition(CarAt.TransformPosition(Show.Seat));
		EBCDoorPoint On = EBCDoorPoint::Handle;
		FVector HandAt = FVector::ZeroVector;
		const float Hold = BCCarClips::FindTouch(Show.Clip, (Show.Time - Show.Walk) * Show.Rate, Show.bLeftSide, Show.bRear, Anim.Frame.DoorHand, On);
		const IBCVehicleInterface* Metal = Cast<IBCVehicleInterface>(Car);
		if (Hold > 0.f && Metal && Metal->GetDoorPoint(Show.Place, Show.bLeftSide, On, HandAt))
		{
			Anim.Frame.DoorWeight = Hold;
			Anim.Frame.DoorAt = Place.InverseTransformPosition(HandAt);
		}
	}
	else
	{
		// Through the door from the one place to the other.
		Place.Blend(Show.bOut ? From : Door, Here, FMath::SmoothStep(0.f, 1.f, In));
	}
	Anim.Frame.bPlaced = true;
	Anim.Frame.Placed = Place.GetRelativeTransform(Here);
	LastPlace = Place;
}

void ABCNPCCharacter::ApplyRide()
{
	const bool bRiding = Ride.Vehicle != nullptr;
	// Bullets still find the body; the capsule must not push the car it sits in.
	GetCapsuleComponent()->SetCollisionEnabled(bRiding ? ECollisionEnabled::QueryOnly : ECollisionEnabled::QueryAndPhysics);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, bRiding ? ECR_Ignore : ECR_Block);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Vehicle, bRiding ? ECR_Ignore : ECR_Block);
	BeginRideShow();
}

// ---- looks

void ABCNPCCharacter::OnRep_Identity()
{
	ApplyLook();
	if (UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>())
	{
		People->Register(this);
	}
}

void ABCNPCCharacter::ApplyLook()
{
	if (bLookApplied || Identity.Seed == 0)
	{
		return;
	}
	bLookApplied = true;
	const UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
	const FBCPersonLook* Look = People ? People->FindDressedLook(Identity.Look) : nullptr;
	bFemale = Look && Look->bFemale;
	// The same choice as the crowd makes, so that nobody changes clothes when they become real.
	const float Height = BCAI::HashRange(static_cast<uint32>(Identity.Seed), 41, 0.95f, 1.05f);
	GetMesh()->SetVisibleInRayTracing(true);
	bInRays = true;
	if (Look && People->Dress(*GetMesh(), *Look, static_cast<uint32>(Identity.Seed), Clothes))
	{
		GetMesh()->SetRelativeRotation(FRotator(0.0, Look->MeshYaw, 0.0));
		GetMesh()->SetRelativeScale3D(FVector(Height));
		BCFall::Prepare(*GetMesh());
		if (!Look->AnimClass.IsNull())
		{
			GetMesh()->SetAnimInstanceClass(Look->AnimClass.LoadSynchronous());
		}
		else
		{
			for (const TPair<FName, TSoftObjectPtr<UAnimSequence>>& Clip : Look->Clips)
			{
				UAnimSequence* Sequence = Clip.Value.LoadSynchronous();
				if (!Sequence)
				{
					BCReady::Silent(FName(*(TEXT("movement ") + Clip.Value.ToString())), TEXT("People stand still where they should do this. build_all.py, step ai."));
				}
				Clips.Add(Clip.Key, Sequence);
			}
			GetMesh()->SetAnimInstanceClass(UBCNPCAnimInstance::StaticClass());
		}
		Life = MakePimpl<FBCNPCLife>();
		const FBCPersonDress* Worn = Look->Dresses.Num() > 0 ? &Look->Dresses[static_cast<uint32>(Identity.Seed) % static_cast<uint32>(Look->Dresses.Num())] : nullptr;
		Life->Begin(*this, Worn ? Worn->Age : 0.f);
		if (UAnimSequence* Own = Worn ? FindClip(Worn->Walk) : nullptr; Own && Worn->Walk != TEXT("walk"))
		{
			// All walks cover the same ground in a second, so this is all there is to change.
			Clips.Add(TEXT("walk"), Own);
			if (Worn->Walk == TEXT("walk_old"))
			{
				// The clip is bent and takes short steps already.
				Life->Habit.Stoop *= 0.3f;
				Life->Habit.Stride = FMath::Max(Life->Habit.Stride, 0.9f);
			}
		}
		// The network smoothing of the character needs to know where the mesh belongs.
		CacheInitialMeshOffset(GetMesh()->GetRelativeLocation(), GetMesh()->GetRelativeRotation());
	}
	else
	{
		// Solid on every machine, or bullets and eyes would pass through a town that has no bodies yet.
		StandIn->SetStaticMesh(UBCAISettings::Get().StandInMesh.LoadSynchronous());
		StandIn->SetVisibility(true);
		StandIn->SetCollisionProfileName(BCCollision::CharacterMesh);
	}
}

UAnimSequence* ABCNPCCharacter::FindClip(FName Clip) const
{
	const TObjectPtr<UAnimSequence>* Found = Clips.Find(Clip);
	return Found ? Found->Get() : nullptr;
}

// ---- combat component

void ABCNPCCharacter::BindCombat()
{
	IBCCombatantInterface* Combatant = GetCombatant();
	if (!Combatant)
	{
		return;
	}
	bCombatBound = true;
	Combatant->OnConditionChanged().AddUObject(this, &ABCNPCCharacter::OnConditionChanged);
	Combatant->OnCombatAction().AddUObject(this, &ABCNPCCharacter::OnCombatAction);
	if (HasAuthority())
	{
		Combatant->SetMaxHealth(FMath::Max(Spawned.Health, 1.f), true);
		if (!Spawned.Weapon.IsNone())
		{
			const FBCAIGun* Gun = BCAI::FindGun(Spawned.Weapon);
			Combatant->GiveWeapon(Spawned.Weapon, Gun ? Gun->Magazine * 6 : 1, true);
			Combatant->SetHolstered(true);
		}
	}
	if (Combatant->GetCondition() != EBCCondition::Able)
	{
		OnConditionChanged(Combatant->GetCondition(), nullptr);
	}
}

void ABCNPCCharacter::OnConditionChanged(EBCCondition NewCondition, AActor* By)
{
	const bool bLimp = NewCondition == EBCCondition::Dead || NewCondition == EBCCondition::KnockedOut;
	if (bLimp && !Ride.Vehicle)
	{
		StartRagdoll(By);
	}
	else if (NewCondition == EBCCondition::Able && bRagdoll && !bThrown)
	{
		// Awake again: the server lets them get up from where they lie, as after a fall.
		bThrown = true;
		ThrownAt = KnockUntil = GetWorld()->GetTimeSeconds();
		ThrowSpeed = FVector::ZeroVector;
	}
	if (!HasAuthority())
	{
		return;
	}
	if (UBCBrainComponent* Brain = GetBrain())
	{
		Brain->OnCondition(NewCondition, By);
	}
	if (NewCondition == EBCCondition::Dead)
	{
		SetBehavior(EBCAIBehavior::Dead);
		SetHeldBy(nullptr);
		SetAimingPose(false);
		if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
		{
			Events->Broadcast(BCAITags::Killed, By, this, GetActorLocation(), Identity.Id);
		}
		if (Identity.CrowdPerson != INDEX_NONE)
		{
			GetWorld()->GetSubsystem<UBCCrowdSubsystem>()->SendAway(Identity.CrowdPerson, 2400.f);
		}
		if (UBCGangSubsystem* Gang = GetWorld()->GetSubsystem<UBCGangSubsystem>())
		{
			Gang->OnPersonDied(this, By);
		}
		if (AController* Mind = GetController())
		{
			Mind->UnPossess();
			Mind->Destroy();
		}
		SetNetUpdateFrequency(2.f);
	}
}

void ABCNPCCharacter::LiftOutOfGround()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextLift || Now - RagdollSince > 12.0)
	{
		return;
	}
	NextLift = Now + 0.25;
	double Deep = 0.0;
	for (const FName Bone : { FName(TEXT("hips")), FName(TEXT("neck")) })
	{
		const FVector Part = GetMesh()->GetBoneLocation(Bone);
		FHitResult Floor;
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(BCBodyFloor), false, this);
		if (GetWorld()->LineTraceSingleByChannel(Floor, Part + FVector(0.0, 0.0, 70.0), Part, ECC_WorldStatic, Params) && !Floor.bStartPenetrating && Floor.ImpactNormal.Z > 0.6)
		{
			Deep = FMath::Max(Deep, Floor.ImpactPoint.Z - Part.Z);
		}
	}
	if (Deep > 3.0)
	{
		// The hips are the root body; the others go along.
		GetMesh()->SetAllPhysicsPosition(GetMesh()->GetBoneLocation(TEXT("hips")) + FVector(0.0, 0.0, Deep + 9.0));
	}
}

void ABCNPCCharacter::StartRagdoll(const AActor* By)
{
	if (bRagdoll)
	{
		return;
	}
	bRagdoll = true;
	// The body falls from where it is seen.
	RideShow = FRideShow();
	RagdollSince = GetWorld()->GetTimeSeconds();
	if (Life.IsValid())
	{
		// Whatever they held is not held any more.
		Life->Prop.Show(*this, nullptr, 0.f);
	}
	NextLift = RagdollSince + 0.15;
	// Before the movement is stopped: whoever is shot while running falls on running.
	const FVector Going = GetVelocity();
	const bool bHit = RagdollSince - LastBlowTime < 0.6;
	const FVector Blow = bHit ? LastBlow : By && By != this ? (GetActorLocation() - By->GetActorLocation()).GetSafeNormal2D() : FVector::ZeroVector;
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Ignore);
	// The springs of a car feel for the road with this channel, and the capsule still stands upright where somebody lies: a wheel would jump onto it.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Ignore);
	if (GetNetMode() != NM_DedicatedServer && BCFall::Prepare(*GetMesh()))
	{
		BCFall::Begin(*GetMesh(), FallState, bThrown && Knock.How == static_cast<uint8>(EBCFallHow::Plain) ? FVector::ZeroVector : Going * 0.85);
		if (bThrown)
		{
			BCFall::Strike(*GetMesh(), FallState, ThrowSpeed, Knock.At, static_cast<EBCFallHow>(Knock.How));
		}
		else
		{
			// On the part that was hit: a shoulder turns them round, a leg goes from under them.
			BCFall::Strike(*GetMesh(), FallState, Blow * 120.0, BCFall::PlaceOf(*GetMesh(), bHit ? LastPart : EBCBodyPart::Torso, Blow), EBCFallHow::Bullet);
		}
	}
	else
	{
		// Nobody stays upright because an asset is missing.
		bFallsByClip = true;
		StandIn->SetRelativeLocationAndRotation(FVector(0.0, 0.0, -72.0), FRotator(90.0, 0.0, 0.0));
		if (GetMesh()->GetSkeletalMeshAsset() && !FindClip(TEXT("death")))
		{
			GetMesh()->SetRelativeLocationAndRotation(FVector(-60.0, 0.0, -78.0), (FRotator(90.0, 0.0, 0.0).Quaternion() * GetBaseRotationOffset()).Rotator());
		}
	}
}

FVector2D ABCNPCCharacter::GetCarNoticed() const
{
	const UBCBrainComponent* Mind = GetBrain();
	return Mind ? Mind->CarNoticed : FVector2D::ZeroVector;
}

bool ABCNPCCharacter::IsFallen() const
{
	return bRagdoll || GetWorld()->GetTimeSeconds() < GetUpUntil;
}

void ABCNPCCharacter::KnockDown(const FVector& ImpulseNs, float Seconds)
{
	KnockDownAt(ImpulseNs, Seconds, FVector::ZeroVector, EBCFallHow::Plain);
}

void ABCNPCCharacter::KnockDownAt(const FVector& ImpulseNs, float Seconds, const FVector& At, EBCFallHow How)
{
	if (!HasAuthority() || Ride.Vehicle || !GetCharacterMovement())
	{
		return;
	}
	SetHeldBy(nullptr);
	// Out of any scene, chair or pose.
	SceneHold = 0.0;
	ShowAct(NAME_None);
	const double Now = GetWorld()->GetTimeSeconds();
	KnockUntil = Now + FMath::Clamp(Seconds, 0.8f, 10.f);
	// A person of 70 kg; newton seconds to cm/s.
	Knock.Speed = (ImpulseNs * (100.0 / 70.0)).GetClampedToMaxSize(2600.0);
	Knock.bUp = false;
	Knock.At = At;
	Knock.How = static_cast<uint8>(How);
	++Knock.Serial;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCNPCCharacter, Knock, this);
	OnRep_Knock();
}

void ABCNPCCharacter::OnRep_Knock()
{
	if (Knock.Serial == ShownKnock)
	{
		return;
	}
	ShownKnock = Knock.Serial;
	if (Knock.bUp)
	{
		StandUp();
		return;
	}
	if (UBCAudioServiceBase* Audio = UBCAudioServiceBase::Get(this))
	{
		// On every machine: metal or not, a body makes a dull sound.
		Audio->PlayAt(TEXT("body_fall"), GetActorLocation(), FMath::Clamp(static_cast<float>(Knock.Speed.Size()) / 900.f, 0.5f, 1.4f), 0.85f);
		// And the metal with it, where a car did it. A person is too light for the car to slow down, so its own crash does not tell.
		TArray<APawn*> Cars;
		if (const UBCVehicleServiceBase* Vehicles = Knock.Speed.Size2D() > 250.0 ? UBCVehicleServiceBase::Get(this) : nullptr)
		{
			Vehicles->GetVehicles(Cars);
		}
		for (const APawn* Car : Cars)
		{
			if (Car && FVector::DistSquared(Car->GetActorLocation(), GetActorLocation()) < FMath::Square(420.0) && Car->GetVelocity().Size2D() > 250.0)
			{
				Audio->PlayAt(TEXT("crash_light"), GetActorLocation(), FMath::Clamp(static_cast<float>(Car->GetVelocity().Size2D()) / 1200.f, 0.5f, 1.5f), 0.75f);
				break;
			}
		}
	}
	GetUpUntil = 0.0;
	ThrownAt = GetWorld()->GetTimeSeconds();
	ThrowSpeed = Knock.Speed;
	const EBCCondition Condition = GetCondition();
	bThrown = Condition != EBCCondition::Dead && Condition != EBCCondition::KnockedOut;
	if (bRagdoll)
	{
		if (GetMesh()->IsSimulatingPhysics())
		{
			BCFall::Strike(*GetMesh(), FallState, ThrowSpeed, Knock.At, static_cast<EBCFallHow>(Knock.How));
		}
		return;
	}
	const bool bLives = bThrown;
	bThrown = true;
	StartRagdoll(nullptr);
	bThrown = bLives;
}

void ABCNPCCharacter::TickThrown(float DeltaSeconds)
{
	const double Now = GetWorld()->GetTimeSeconds();
	USkeletalMeshComponent* Body = GetMesh();
	const bool bFalls = Body->IsSimulatingPhysics();
	if (bRagdoll && Now - ThrownAt < 8.0)
	{
		// Prompts, blood and the other machines look for the person where the body is.
		const FVector Here = GetActorLocation();
		FVector Goal = Here;
		if (bFalls)
		{
			Goal = Body->GetBoneLocation(TEXT("hips"));
		}
		else
		{
			Goal += FVector(ThrowSpeed.X, ThrowSpeed.Y, 0.0) * DeltaSeconds;
			ThrowSpeed *= FMath::Exp(-2.6f * DeltaSeconds);
		}
		FHitResult Floor;
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(BCThrownFloor), false, this);
		const bool bFloor = GetWorld()->LineTraceSingleByChannel(Floor, Goal + FVector(0.0, 0.0, 60.0), Goal - FVector(0.0, 0.0, 400.0), ECC_WorldStatic, Params) && !Floor.bStartPenetrating;
		FHitResult Wall;
		if (bFalls || !GetWorld()->LineTraceSingleByChannel(Wall, Here, Goal, ECC_WorldStatic, Params))
		{
			// No teleport: the body stays attached to the capsule while it falls, and a teleport would carry it along by the same distance in every frame, faster and faster.
			SetActorLocation(FVector(Goal.X, Goal.Y, bFloor ? Floor.ImpactPoint.Z + GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : Here.Z), false, nullptr, ETeleportType::None);
		}
	}
	if (!bThrown)
	{
		return;
	}
	const EBCCondition Condition = GetCondition();
	if (Condition == EBCCondition::Dead || Condition == EBCCondition::KnockedOut || Condition == EBCCondition::Down)
	{
		// They stay where they are.
		bThrown = false;
		return;
	}
	if (Now < KnockUntil || (bFalls && Now < KnockUntil + 3.0 && Body->GetPhysicsLinearVelocity(TEXT("hips")).SizeSquared() > FMath::Square(80.0)))
	{
		return;
	}
	// Nobody gets up under a car: they wait until it has gone, and after a while they get up beside it.
	FVector Place = GetActorLocation();
	const FCollisionQueryParams Under(SCENE_QUERY_STAT(BCGetUp), false, this);
	if (Now - ThrownAt < 14.0 && GetWorld()->OverlapAnyTestByObjectType(Place, FQuat::Identity, FCollisionObjectQueryParams(ECC_Vehicle), FCollisionShape::MakeCapsule(30.f, 60.f), Under))
	{
		KnockUntil = Now + 0.5;
		return;
	}
	// The hips may lie closer to a wall than somebody can stand: then a step away from it, instead of being pushed out of it afterwards.
	if (!GetWorld()->FindTeleportSpot(this, Place, GetActorRotation()) || FVector::DistSquared(Place, GetActorLocation()) > FMath::Square(90.0))
	{
		Place = GetActorLocation();
	}
	Knock.bUp = true;
	Knock.At = Place;
	Knock.Yaw = static_cast<float>(GetActorRotation().Yaw);
	Knock.bOnBack = true;
	if (bFalls)
	{
		const FVector Up = Body->GetBoneLocation(TEXT("neck")) - Body->GetBoneLocation(TEXT("hips"));
		const FVector Across = Body->GetBoneLocation(TEXT("upper_arm_r")) - Body->GetBoneLocation(TEXT("upper_arm_l"));
		Knock.bOnBack = FVector::CrossProduct(Across, Up).Z > 0.0;
		// The clips begin with the head ahead on the belly and behind on the back.
		Knock.Yaw = static_cast<float>((Knock.bOnBack ? -Up : Up).GetSafeNormal2D().Rotation().Yaw);
	}
	++Knock.Serial;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCNPCCharacter, Knock, this);
	OnRep_Knock();
}

void ABCNPCCharacter::StandUp()
{
	if (!bRagdoll || GetCondition() == EBCCondition::Dead)
	{
		return;
	}
	USkeletalMeshComponent* Body = GetMesh();
	FPoseSnapshot Lay;
	const bool bFell = Body->IsSimulatingPhysics();
	FTransform Hips = FTransform::Identity;
	if (bFell)
	{
		Body->SnapshotPose(Lay);
		Hips = Body->GetSocketTransform(TEXT("hips"), RTS_World);
	}
	bRagdoll = bThrown = bFallsByClip = false;
	BCFall::End(*Body, FallState);
	Body->SetSimulatePhysics(false);
	Body->SetAllBodiesSimulatePhysics(false);
	Body->SetPhysicsBlendWeight(0.f);
	Body->SetCollisionProfileName(BCCollision::CharacterMesh);
	SetActorLocationAndRotation(Knock.At, FRotator(0.0, Knock.Yaw, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
	Body->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::KeepWorldTransform);
	Body->SetRelativeLocationAndRotation(GetBaseTranslationOffset(), GetBaseRotationOffset());
	StandIn->SetRelativeLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);
	GetCapsuleComponent()->SetCollisionProfileName(BCCollision::CharacterCapsule);
	GetCapsuleComponent()->SetCollisionResponseToChannel(BCCollision::Interaction, ECR_Block);
	GetUpClip = Knock.bOnBack ? TEXT("get_up_back") : TEXT("get_up_front");
	GetUpUntil = GetWorld()->GetTimeSeconds() + (FindClip(GetUpClip) ? (Knock.bOnBack ? 2.1 : 1.9) : 0.3);
	UBCNPCAnimInstance* Anim = Cast<UBCNPCAnimInstance>(Body->GetAnimInstance());
	if (Anim && GetWorld()->GetTimeSeconds() - LastBlowTime < 14.0)
	{
		// Whoever was shot down or run over gets up with a hand on it, bent, and runs like that.
		Anim->HoldWound(9.f);
	}
	if (Anim && bFell && Lay.bIsValid && Lay.LocalTransforms.Num() > 0)
	{
		// The hips are the first bone: where they lay in the world, seen from the body's new place.
		Lay.LocalTransforms[0] = Hips.GetRelativeTransform(Body->GetComponentTransform());
		Anim->StartFrom(Lay.LocalTransforms, 0.45f);
	}
}

void ABCNPCCharacter::OnCombatAction(EBCCombatAction Action, FName Weapon, float Seconds, int32 Variant)
{
	const TCHAR* Clip = nullptr;
	bActionWholeBody = false;
	switch (Action)
	{
	case EBCCombatAction::Reload:
	case EBCCombatAction::ReloadRound:
		Clip = TEXT("reload");
		break;
	case EBCCombatAction::MeleeSwing:
	case EBCCombatAction::MeleeHeavy:
		Clip = TEXT("punch");
		break;
	case EBCCombatAction::HitReact:
	{
		const FBCHitCode Hit = FBCHitCode::Read(Variant, *this);
		LastBlow = Hit.Way;
		LastPart = Hit.Part;
		LastBlowTime = GetWorld()->GetTimeSeconds();
		if (UBCNPCAnimInstance* Anim = Cast<UBCNPCAnimInstance>(GetMesh()->GetAnimInstance()))
		{
			const FVector Way = GetActorTransform().InverseTransformVectorNoScale(Hit.Way);
			Anim->Knock(FVector2D(Way.X, Way.Y), 0.5f, static_cast<int32>(Hit.Part));
		}
		if (Life.IsValid())
		{
			Life->HurtUntil = LastBlowTime + 0.9;
		}
		// Close by the body itself shows from where it came; the clip knows only one way.
		if (bSeenNear)
		{
			return;
		}
		Clip = TEXT("hit");
		break;
	}
	case EBCCombatAction::Stagger:
		Clip = TEXT("hit");
		break;
	case EBCCombatAction::Throw:
		Clip = TEXT("throw");
		break;
	case EBCCombatAction::Equip:
	{
		// Out of the belt or from the back, and there again: a gun does not simply appear in the hand. Variant 1 puts it away.
		const FBCAIGun* Drawn = BCAI::FindGun(Weapon);
		const bool bLong = Drawn && Drawn->bLong;
		Clip = Variant == 1 ? (bLong ? TEXT("holster_long") : TEXT("holster")) : (bLong ? TEXT("equip_long") : TEXT("equip"));
		if (!FindClip(Clip))
		{
			return;
		}
		Seconds = 0.7f;
		break;
	}
	case EBCCombatAction::None:
		// The reload was broken off.
		ActionClipUntil = ActionClip == TEXT("reload") ? 0.f : ActionClipUntil;
		return;
	default:
		return;
	}
	ActionClip = Clip;
	ActionClipUntil = static_cast<float>(GetWorld()->GetTimeSeconds()) + FMath::Max(Seconds, 0.35f);
}

// ---- every frame

void ABCNPCCharacter::Tick(float DeltaSeconds)
{
	CSV_SCOPED_TIMING_STAT(BC, PersonEach);
	Super::Tick(DeltaSeconds);
	if (!bCombatBound)
	{
		BindCombat();
	}
	if (HasAuthority() && HeldBy)
	{
		const IBCAITarget* Holder = Cast<IBCAITarget>(HeldBy.Get());
		if (!IsValid(HeldBy) || (Holder && (Holder->IsDowned() || Holder->GetCurrentVehicle())))
		{
			// Nobody can hold on to somebody while bleeding or driving.
			if (UBCBrainComponent* Brain = GetBrain())
			{
				Brain->ReleaseHostage(false);
			}
			SetHeldBy(nullptr);
		}
	}
	if (HasAuthority() && Ride.Vehicle && !IsValid(Ride.Vehicle))
	{
		SetVehicle(nullptr, INDEX_NONE);
	}
	if (HasAuthority())
	{
		if (SceneHold > 0.0 && GetWorld()->GetTimeSeconds() >= SceneHold)
		{
			SceneHold = 0.0;
			if (!bRagdoll && !Ride.Vehicle && !HeldBy && GetCharacterMovement()->MovementMode == MOVE_None)
			{
				GetCharacterMovement()->SetMovementMode(MOVE_Walking);
			}
		}
		if (GetWorld()->GetTimeSeconds() - ThrownAt < 20.0)
		{
			TickThrown(DeltaSeconds);
			if (GetUpUntil > 0.0 && GetWorld()->GetTimeSeconds() >= GetUpUntil)
			{
				GetUpUntil = 0.0;
				if (!bRagdoll && !Ride.Vehicle && GetCharacterMovement()->MovementMode == MOVE_None)
				{
					GetCharacterMovement()->SetMovementMode(MOVE_Walking);
				}
			}
		}
		UpdateMoveRate();
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		if (bRagdoll && GetMesh()->IsSimulatingPhysics())
		{
			// Every machine lets the body fall by itself, but it must come to rest where the server has it, or prompts would float.
			LiftOutOfGround();
			const EBCCondition Health = GetCondition();
			BCFall::Tick(*GetMesh(), FallState, DeltaSeconds, Health != EBCCondition::Dead && Health != EBCCondition::KnockedOut);
			const FVector Hips = GetMesh()->GetBoneLocation(TEXT("hips"));
			const FVector Off = GetActorLocation() - Hips;
			const double Distance = Off.Size2D();
			if (HasAuthority() && (Health == EBCCondition::Dead || Health == EBCCondition::KnockedOut) && FVector::DistSquared(Off, FVector(0.0, 0.0, 75.0)) > FMath::Square(35.0))
			{
				// Whoever searches them finds them where they are seen to lie, not where they stood when they were hit. The body itself hangs on nothing and stays.
				SetActorLocation(Hips + FVector(0.0, 0.0, 75.0), false, nullptr, ETeleportType::TeleportPhysics);
			}
			// Not while they fly: of the dead a guest hears twice a second, and would brake them in the air.
			if (!HasAuthority() && Distance > 60.0 && Distance < 2000.0 && GetWorld()->GetTimeSeconds() - ThrownAt > 1.2)
			{
				GetMesh()->AddForce(FVector(Off.X, Off.Y, 0.0) / Distance * FMath::Min((Distance - 60.0) * 12.0, 1400.0), TEXT("hips"), true);
			}
		}
		else
		{
			UpdateAnimation(DeltaSeconds);
		}
	}
}

void ABCNPCCharacter::SetPlayerDistance(double Distance)
{
	MoveInterval = Distance > 9000.0 ? 0.1f : Distance > 4500.0 ? 0.033f : 0.f;
	// A falling body is pulled along by a force in every frame.
	SetActorTickInterval(bRagdoll ? 0.f : MoveInterval);
	if (AController* Mind = GetController())
	{
		Mind->SetActorTickInterval(MoveInterval);
	}
	UpdateMoveRate();
}

void ABCNPCCharacter::UpdateMoveRate()
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	bool bStill = Movement->Velocity.SizeSquared() < 1.0 && Movement->GetCurrentAcceleration().IsNearlyZero() && !Movement->IsFalling() && !bAimPose;
	if (bStill && Movement->bUseControllerDesiredRotation)
	{
		// Turning on the spot is work for the movement too.
		bStill = FMath::Abs(FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, GetControlRotation().Yaw)) < 2.0;
	}
	// The first step comes a tenth of a second late at most; then every frame counts again.
	const UBCBrainComponent* Brain = GetBrain();
	// A game played alone is open as well (?listen), so the players are counted. Asked again with each of these steps, so whoever comes into the picture is back at the full rate after a twentieth of a second.
	const bool bUnseen = CVarBCAIUnseen.GetValueOnGameThread() != 0 && HasAuthority() && GetNetMode() != NM_DedicatedServer && !bRagdoll && !Ride.Vehicle && Brain && Brain->IsCalm() && !GetMesh()->WasRecentlyRendered(0.25f);
	// A friend is told about them twenty times a second, whatever happens here: thirty steps are enough for that.
	const float Slow = bUnseen ? FMath::Max(MoveInterval, GetWorld()->GetNumPlayerControllers() < 2 ? 0.05f : 0.033f) : MoveInterval;
	if (!bRagdoll && GetActorTickInterval() != Slow)
	{
		SetActorTickInterval(Slow);
	}
	const float Interval = bStill ? 0.1f : Slow;
	if (Movement->GetComponentTickInterval() != Interval)
	{
		Movement->SetComponentTickInterval(Interval);
	}
}

UAnimSequence* ABCNPCCharacter::ChooseGait(float Speed, float Direction, float& OutSpeed, float& OutTurned) const
{
	struct FWay
	{
		const TCHAR* Clip;
		float Speed;
		float Turned;
	};
	// The speeds are those of SourceArt/characters/anim/clips.json. In the order of GaitSide.
	static const FWay Walks[] = { { TEXT("walk"), 150.f, 0.f }, { TEXT("walk_r"), 125.f, 90.f }, { TEXT("walk_b"), 120.f, 180.f }, { TEXT("walk_l"), 125.f, -90.f } };
	static const FWay Runs[] = { { TEXT("run"), 390.f, 0.f }, { TEXT("run_r"), 310.f, 90.f }, { TEXT("run_b"), 260.f, 180.f }, { TEXT("run_l"), 310.f, -90.f } };
	const FWay* Ways = Speed > 235.f ? Runs : Walks;
	UAnimSequence* Clip = IsCrouched() && GaitSide == 0 ? FindClip(TEXT("crouch_walk")) : nullptr;
	if (Clip)
	{
		OutSpeed = 150.f;
		OutTurned = 0.f;
		return Clip;
	}
	Clip = FindClip(FName(Ways[GaitSide].Clip));
	OutSpeed = Ways[GaitSide].Speed;
	OutTurned = Ways[GaitSide].Turned;
	if (!Clip)
	{
		// A population asset from before has no clips for the sides: ahead then, as it was.
		Clip = FindClip(FName(Ways[0].Clip));
		OutSpeed = Ways[0].Speed;
		OutTurned = Direction;
	}
	return Clip;
}

void ABCNPCCharacter::UpdateAnimation(float DeltaSeconds)
{
	UBCNPCAnimInstance* Anim = Cast<UBCNPCAnimInstance>(GetMesh()->GetAnimInstance());
	if (!Anim || (bRagdoll && !bFallsByClip) || !Life.IsValid())
	{
		return;
	}
	const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
	const bool bCamera = Viewer && Viewer->IsLocalController() && Viewer->PlayerCameraManager;
	const double Away = bCamera ? FVector::DistSquared(Viewer->PlayerCameraManager->GetCameraLocation(), GetActorLocation()) : MAX_dbl;
	// Some slack, so that nobody flickers between two ways of standing.
	const bool bDrawn = Away < FMath::Square(3000.0) && GetMesh()->WasRecentlyRendered(0.3f);
	const double Share = UBCAISettings::GetLifeShare();
	bSeenNear = bDrawn && Away < FMath::Square((bSeenNear ? 2500.0 : 2200.0) * Share);
	const double RayReach = FMath::Max(0.0, static_cast<double>(CVarBCAIRays.GetValueOnGameThread())) * (bInRays ? 115.0 : 100.0);
	if (const bool bRays = Away < FMath::Square(RayReach); bRays != bInRays)
	{
		bInRays = bRays;
		GetMesh()->SetVisibleInRayTracing(bRays);
		for (const TObjectPtr<USkeletalMeshComponent>& Piece : Clothes)
		{
			if (Piece)
			{
				Piece->SetVisibleInRayTracing(bRays);
			}
		}
	}
	bSeenFace = bDrawn && Away < FMath::Square((bSeenFace ? 1400.0 : 1200.0) * Share);
	Life->Tick(*this, *Anim, DeltaSeconds, bSeenNear, bSeenFace);
	const bool bWasInClip = RideShow.bInClip;
	TickRideShow(*Anim, DeltaSeconds);

	const FVector Going = RideShow.bWalks ? GetActorForwardVector() * RideShow.Speed : GetVelocity();
	const float Speed = static_cast<float>(Going.Size2D());
	const bool bCrouch = IsCrouched();
	const EBCCondition Condition = GetCondition();
	FName Base = TEXT("idle");
	float Rate = Life->Habit.Pace;
	float Blend = 0.24f;
	bool bLoop = true;
	bool bLegs = false;
	FName Doing;
	if (Ride.Vehicle && !RideShow.bWalks)
	{
		const IBCVehicleInterface* Car = Ride.Seat == 0 ? Cast<IBCVehicleInterface>(Ride.Vehicle.Get()) : nullptr;
		Base = Car && Car->HasHighSeat() && FindClip(TEXT("drive_high")) ? TEXT("drive_high")
			: Ride.Seat == 0 && FindClip(TEXT("drive")) ? TEXT("drive") : FindClip(TEXT("sit_car")) ? TEXT("sit_car") : TEXT("sit");
		const IBCVehicleInterface* Wagon = Cast<IBCVehicleInterface>(Ride.Vehicle.Get());
		if (Wagon && Wagon->IsTeam() && FindClip(TEXT("wagon_drive")))
		{
			// Reins or empty hands; a flick is made once.
			const FName Rein = Ride.Seat == 0 ? Life->ChooseRein(*Wagon, GetWorld()->GetTimeSeconds()) : FName(TEXT("wagon_sit"));
			Base = FindClip(Rein) ? Rein : FName(TEXT("wagon_drive"));
			bLoop = Base != TEXT("wagon_go");
		}
	}
	else if (Condition == EBCCondition::Dead || Condition == EBCCondition::KnockedOut)
	{
		Base = TEXT("death");
		Rate = 1.f;
		bLoop = false;
	}
	else if (Condition == EBCCondition::Down)
	{
		Base = TEXT("down");
	}
	else if (GetWorld()->GetTimeSeconds() < SceneUntil && Speed < 60.f)
	{
		// Hand in hand with somebody else: both in the same time, so nobody at their own pace.
		Base = SceneClip;
		Rate = 1.f;
		bLoop = false;
		if (SceneClip == TEXT("arrest"))
		{
			// The capsule has gone to its place already, and the clip begins a step behind it: blended in, the body would slide.
			Blend = 0.03f;
		}
	}
	else
	{
		// Under the steps there is always a way to stand: a slow or a last step is a part of each.
		bLegs = true;
		if (bCrouch)
		{
			Base = TEXT("crouch");
		}
		if (Speed <= 12.f)
		{
			switch (Behavior)
			{
			case EBCAIBehavior::Cower: Base = TEXT("cower"); bLegs = false; break;
			case EBCAIBehavior::Surrender:
			case EBCAIBehavior::Held: Base = TEXT("hands_up"); Blend = 0.4f; break;
			case EBCAIBehavior::Sit:
				Doing = Life->Mouth.IsSpeaking() ? FName() : Life->ChooseAct(*this, true);
				Base = FindClip(Doing) ? Doing : Life->Mouth.IsSpeaking() && FindClip(TEXT("sit_talk")) ? FName(TEXT("sit_talk")) : FName(TEXT("sit"));
				Blend = 0.7f;
				bLegs = false;
				break;
			case EBCAIBehavior::Work:
				Doing = bCrouch ? FName() : Life->ChooseAct(*this, false);
				Blend = 0.6f;
				if (FindClip(Doing))
				{
					Base = Doing;
				}
				else if (GetAIRole() == EBCAIRole::Clerk && Life->Writes(*this))
				{
					Base = TEXT("write");
				}
				else if (bSeenNear && !bCrouch)
				{
					// Customers, and people who wait for somebody: they have no pen, and a clerk looks up from the book as well.
					const FName Waits = Life->ChooseWait(*this, Clips);
					Base = Waits.IsNone() ? Base : Waits;
					Blend = 0.7f;
					bLoop = Waits != TEXT("light_cigarette");
				}
				break;
			case EBCAIBehavior::Phone: Base = TEXT("phone"); break;
			case EBCAIBehavior::Gawk:
			case EBCAIBehavior::Watch: Base = TEXT("look"); break;
			case EBCAIBehavior::Idle:
			case EBCAIBehavior::MoveTo:
			case EBCAIBehavior::Stroll:
			case EBCAIBehavior::Talk:
			case EBCAIBehavior::Guard:
				Doing = bCrouch || bAimPose || Behavior == EBCAIBehavior::Talk ? FName() : Life->ChooseAct(*this, false);
				if (FindClip(Doing))
				{
					Base = Doing;
					Blend = 0.6f;
					// The key turns once; everything else goes on.
					bLoop = Doing != TEXT("unlock");
				}
				else if (bSeenNear && !bCrouch && !bAimPose)
				{
					const FName Waits = Life->ChooseWait(*this, Clips);
					Base = Waits.IsNone() ? Base : Waits;
					Blend = 0.7f;
					bLoop = Waits != TEXT("light_cigarette");
				}
				break;
			default: break;
			}
		}
	}
	if (!Ride.Vehicle && Condition != EBCCondition::Dead && Condition != EBCCondition::KnockedOut && Condition != EBCCondition::Down && Speed <= 12.f)
	{
		if (HeldBy && FindClip(TEXT("held")))
		{
			// An arm round the neck: both hands on it.
			Base = TEXT("held");
			Blend = 0.35f;
		}
		else if (GetWorld()->GetTimeSeconds() >= SceneUntil)
		{
			Base = Life->ChooseFear(*this, Clips, Base, Rate, bLoop, Blend);
			const BCNPCActs::FStaged* Staged = BCNPCActs::FindStaged(GetAct());
			if (Staged && FindClip(Staged->Clip) && (Staged->bSeat || Behavior == EBCAIBehavior::Work))
			{
				Base = Staged->Clip;
				Rate = Staged->Rate > 0.f ? Staged->Rate : Rate;
				bLoop = Staged->Rate <= 0.f;
				Blend = Staged->bSeat ? 0.12f : 0.25f;
				bLegs = bLegs && !Staged->bSeat;
				if (Staged->bSeat)
				{
					Life->AfterSeat();
				}
			}
		}
	}
	const BCNPCActs::FStaged* Whole = BCNPCActs::FindStaged(GetAct());
	if (bFallsByClip)
	{
		Base = TEXT("death");
		Rate = 1.f;
		Blend = 0.08f;
		bLoop = bLegs = false;
	}
	else if (GetWorld()->GetTimeSeconds() < GetUpUntil)
	{
		Base = GetUpClip;
		Rate = 1.f;
		Blend = 0.02f;
		bLoop = bLegs = false;
	}
	else if (Whole && Whole->bSeat && Speed > 12.f && FindClip(Whole->Clip))
	{
		// Out of the way of a car: the body flies while the person moves.
		Base = Whole->Clip;
		Rate = 1.f;
		Blend = 0.1f;
		bLoop = bLegs = false;
	}
	if (RideShow.bInClip)
	{
		Base = RideShow.Clip;
		Rate = RideShow.Rate;
		Blend = 0.2f;
		bLoop = bLegs = false;
	}
	UAnimSequence* Clip = FindClip(Base);
	Anim->SetBase(Clip ? Clip : FindClip(TEXT("idle")), Rate, bLoop, Blend);
	if (RideShow.bInClip != bWasInClip && (RideShow.bOut ? RideShow.bInClip : bWasInClip))
	{
		// On the seat, in the clip as well as in the pose that follows; only what counts as the place of the person changes in this moment.
		Anim->CutBase();
	}
	// A broom can be seen across the street. The clip has to be well under way, or it would hang in empty hands.
	const bool bProp = FBCNPCLife::Has(FBCNPCLife::Things) && Away < FMath::Square(4200.0 * Share) && Clip && Speed <= 12.f && Anim->Frame.Blend > 0.55f;
	Life->Prop.Show(*this, bProp ? BCNPCActs::FindByClip(Base) : nullptr, bProp ? Anim->Frame.BaseTime / FMath::Max(0.1f, Clip->GetPlayLength()) : 0.f);

	// Which of the four ways: with some slack at the corners, or somebody who goes at forty-five degrees changes step all the time.
	float Direction = 0.f;
	if (Speed > 12.f)
	{
		Direction = static_cast<float>(FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, Going.Rotation().Yaw));
		if (FMath::Abs(FMath::FindDeltaAngleDegrees(static_cast<float>(GaitSide) * 90.f, Direction)) > 58.f)
		{
			GaitSide = FMath::RoundToInt32(FMath::Fmod(Direction + 360.f, 360.f) / 90.f) % 4;
		}
	}
	else if (!Anim->IsStepping())
	{
		GaitSide = 0;
	}
	float ClipSpeed = 150.f;
	float Turned = 0.f;
	UAnimSequence* Gait = bLegs ? ChooseGait(Speed, Direction, ClipSpeed, Turned) : nullptr;
	Anim->SetGait(Gait, ClipSpeed, Turned);

	UAnimSequence* Upper = nullptr;
	bool bUpperLoop = true;
	const float Now = static_cast<float>(GetWorld()->GetTimeSeconds());
	if (Now < ActionClipUntil)
	{
		Upper = FindClip(ActionClip);
		bUpperLoop = ActionClip == TEXT("talk");
	}
	else if (bAimPose)
	{
		const FBCAIGun* Gun = BCAI::FindGun(GetWeaponId());
		Upper = FindClip(Gun && Gun->bLong ? TEXT("aim_rifle") : TEXT("aim_pistol"));
	}
	else if ((Behavior == EBCAIBehavior::Held || Behavior == EBCAIBehavior::Surrender || Condition == EBCCondition::Surrendered) && Speed > 12.f)
	{
		Upper = FindClip(Life->GetFearHands());
	}
	else if (bSeenNear && Condition == EBCCondition::Able && !Ride.Vehicle && !BCNPCActs::FindByClip(Base))
	{
		// Only with empty hands.
		const FName Gesture = Life->GetGesture(*this);
		Upper = Gesture.IsNone() ? nullptr : FindClip(Gesture);
		bUpperLoop = Gesture == TEXT("talk") || Gesture == TEXT("talk_2") || Gesture == TEXT("idle_2") || Gesture == TEXT("idle_3");
	}
	Anim->SetUpper(Upper, bUpperLoop);
}

void ABCNPCCharacter::SpeakLine(const FString& Line, float Seconds)
{
	if (Life.IsValid())
	{
		Life->Saying = BCMood::Read(Line);
		BCMood::Say(Life->Saying.Mood);
		Life->Hands.Say(Line, Life->Saying, Line.IsEmpty() ? 0.f : Seconds, static_cast<uint32>(Identity.Seed));
		Life->Mouth.Say(Line, Seconds);
	}
}

void ABCNPCCharacter::NoticeVoice(AActor* Speaker, float Seconds)
{
	if (bSeenNear && Life.IsValid() && Speaker && Speaker != this)
	{
		Life->Notice(*this, EBCNPCGlance::Voice, Speaker, Speaker->GetActorLocation(), Seconds + 0.5f, 0.f);
		Life->Hands.Listen(Seconds, static_cast<uint32>(Identity.Seed));
		if (BCMood::Heard() == EBCMood::Amused)
		{
			// A laugh is catching.
			Life->AmusedUntil = GetWorld()->GetTimeSeconds() + Seconds + 1.2;
		}
	}
}

void ABCNPCCharacter::NoticeBang(const FVector& Where, float Strength)
{
	if (bSeenNear && Life.IsValid())
	{
		Life->Notice(*this, EBCNPCGlance::Alarm, nullptr, Where, 1.2f + 1.6f * Strength, Strength);
	}
}

// ---- acts

void ABCNPCCharacter::ShowAct(FName InAct)
{
	if (HasAuthority() && (Act.Name != InAct || Act.bScene) && GetWorld()->GetTimeSeconds() >= SceneHold)
	{
		Act.Name = InAct;
		Act.bScene = false;
		++Act.Serial;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCNPCCharacter, Act, this);
	}
}

void ABCNPCCharacter::SetOrdered(bool bNew)
{
	if (HasAuthority() && bOrdered != bNew)
	{
		bOrdered = bNew;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCNPCCharacter, bOrdered, this);
	}
}

bool ABCNPCCharacter::PlayPairClip(FName Clip, float Yaw, bool bPlay)
{
	// The dedicated server has the names of the clips as well: the look is applied everywhere.
	if (!HasAuthority() || !Clips.Contains(Clip) || bRagdoll || Ride.Vehicle || HeldBy || GetCondition() != EBCCondition::Able)
	{
		return false;
	}
	if (bPlay)
	{
		UnCrouch();
		SetActorRotation(FRotator(0.0, Yaw, 0.0));
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->SetMovementMode(MOVE_None);
		// The arrest is twice as long as the others.
		SceneHold = GetWorld()->GetTimeSeconds() + (Clip == TEXT("arrest") || Clip == TEXT("arrested") ? 3.0 : 1.5);
		Act.Name = Clip;
		Act.bScene = true;
		++Act.Serial;
		const AGameStateBase* State = GetWorld()->GetGameState();
		Act.Time = State ? static_cast<float>(State->GetServerWorldTimeSeconds()) : 0.f;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCNPCCharacter, Act, this);
		OnRep_Act();
	}
	return true;
}

void ABCNPCCharacter::OnRep_Act()
{
	const AGameStateBase* State = GetWorld()->GetGameState();
	if (Act.bScene && State && State->GetServerWorldTimeSeconds() - Act.Time < 1.0)
	{
		SceneClip = Act.Name;
		const bool bThrows = Act.Name == TEXT("throw_wallet") || Act.Name == TEXT("throw_purse");
		SceneUntil = GetWorld()->GetTimeSeconds() + (Act.Name == TEXT("arrest") || Act.Name == TEXT("arrested") ? 3.0 : bThrows ? 1.45 : 1.95);
	}
	else if (!Act.bScene && (SceneClip == TEXT("throw_wallet") || SceneClip == TEXT("throw_purse")))
	{
		// Broken off.
		SceneUntil = 0.0;
	}
}

// ---- commands

void ABCNPCCharacter::CommandMove(const FVector& Destination, bool bRun, TFunction<void(bool)> OnDone)
{
	if (UBCBrainComponent* Brain = GetBrain())
	{
		Brain->CommandMove(Destination, bRun, MoveTemp(OnDone));
	}
	else if (OnDone)
	{
		OnDone(false);
	}
}

void ABCNPCCharacter::CommandBehavior(EBCAIBehavior InBehavior, AActor* Focus)
{
	if (UBCBrainComponent* Brain = GetBrain())
	{
		Brain->CommandBehavior(InBehavior, Focus);
	}
}

void ABCNPCCharacter::SetCommandSoft()
{
	if (UBCBrainComponent* Mine = GetBrain())
	{
		Mine->SetCommandSoft();
	}
}

void ABCNPCCharacter::SetPostYaw(float Yaw)
{
	if (UBCBrainComponent* Mind = GetBrain())
	{
		Mind->SetPostYaw(Yaw);
	}
}

void ABCNPCCharacter::ReleaseCommand()
{
	if (UBCBrainComponent* Brain = GetBrain())
	{
		Brain->ReleaseCommand();
	}
	// What was shown belonged to the command.
	ShowAct(NAME_None);
}

void ABCNPCCharacter::SetEnemy(AActor* Enemy)
{
	if (UBCBrainComponent* Brain = GetBrain())
	{
		if (Enemy)
		{
			Brain->Provoke(Enemy);
		}
		else
		{
			// "Nobody" did nothing at all.
			Brain->MakePeace();
		}
	}
}

// ---- what a player can do with this person

bool ABCNPCCharacter::MayAct(const APawn* By) const
{
	const IBCCombatantInterface* Combatant = By ? IBCCombatantInterface::Get(By) : nullptr;
	return By && By != this && (!Combatant || Combatant->GetCondition() == EBCCondition::Able) && FVector::DistSquared(By->GetActorLocation(), GetActorLocation()) < FMath::Square(330.0);
}

void ABCNPCCharacter::GetActions(const APawn* By, TArray<FName>& OutActions) const
{
	OutActions.Reset();
	if (!MayAct(By) || Ride.Vehicle)
	{
		return;
	}
	const EBCCondition Condition = GetCondition();
	if (Condition == EBCCondition::Down)
	{
		if (IsGang())
		{
			OutActions.Add(TEXT("revive"));
		}
		return;
	}
	if (Condition == EBCCondition::Dead || Condition == EBCCondition::KnockedOut)
	{
		if (!(Taken & 2))
		{
			OutActions.Add(TEXT("loot"));
		}
		return;
	}
	if (HeldBy)
	{
		if (HeldBy == By)
		{
			OutActions.Add(TEXT("release"));
		}
		return;
	}
	if (Behavior == EBCAIBehavior::Surrender)
	{
		// Behind a counter the drawer is what is robbed, and the gun alone does it.
		if (!(Taken & 1) && !IsChild() && Identity.Role != EBCAIRole::Clerk)
		{
			OutActions.Add(TEXT("rob"));
		}
		OutActions.Add(TEXT("hostage"));
		OutActions.Add(TEXT("order_quiet"));
		OutActions.Add(TEXT("send_away"));
		return;
	}
	if (Behavior != EBCAIBehavior::Combat && Behavior != EBCAIBehavior::Flee && Behavior != EBCAIBehavior::Cower && Behavior != EBCAIBehavior::Phone)
	{
		// The button promises an answer: not while they lie there, and not again before they have finished.
		if (!bRagdoll && !IsFallen() && !IsAnswering(By) && (!HasAuthority() || GetBrain()))
		{
			OutActions.Add(TEXT("talk"));
		}
		if (!(Taken & 4) && Identity.Look.ToString().Contains(TEXT("hobo")))
		{
			OutActions.Add(TEXT("give"));
		}
	}
}

int32 ABCNPCCharacter::PurseCents() const
{
	// In cents. Richer people carry more; the dead of the Depression carry little.
	const uint32 Purse = BCAI::Hash(static_cast<uint32>(Identity.Seed), 71);
	const FString Dress = Identity.Look.ToString();
	const int32 Rich = Dress.Contains(TEXT("banker")) || Dress.Contains(TEXT("gangster")) ? 3400 : Dress.Contains(TEXT("hobo")) ? 40 : Dress.Contains(TEXT("farmer")) || Dress.Contains(TEXT("worker")) ? 420 : 850;
	const int32 Usual = 15 + static_cast<int32>(Purse % static_cast<uint32>(Rich));
	// Somebody with a life of their own has what they have saved, but not all of it in the pocket.
	const UBCMindSubsystem* Minds = GetWorld()->GetSubsystem<UBCMindSubsystem>();
	return FMath::Min(Minds && Minds->IsReady() ? Minds->PurseOf(this, Usual) : Usual, 3400);
}

bool ABCNPCCharacter::IsChild() const
{
	return GetVoiceKind() == TEXT("child");
}

bool ABCNPCCharacter::MayThrowWallet(const APawn* By) const
{
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
	return HasAuthority() && By && !(Taken & 1) && !IsChild() && !(Missions && Missions->IsMissionActor(this));
}

bool ABCNPCCharacter::BeginThrow(const APawn* By)
{
	const FName Clip = bFemale ? FName(TEXT("throw_purse")) : FName(TEXT("throw_wallet"));
	const EBCCondition State = GetCondition();
	if (!MayThrowWallet(By) || !FindClip(Clip) || bRagdoll || IsFallen() || Ride.Vehicle || HeldBy || (State != EBCCondition::Able && State != EBCCondition::Surrendered))
	{
		return false;
	}
	UnCrouch();
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetMovementMode(MOVE_None);
	SceneHold = GetWorld()->GetTimeSeconds() + 1.45;
	Act.Name = Clip;
	Act.bScene = true;
	++Act.Serial;
	const AGameStateBase* Game = GetWorld()->GetGameState();
	Act.Time = Game ? static_cast<float>(Game->GetServerWorldTimeSeconds()) : 0.f;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCNPCCharacter, Act, this);
	OnRep_Act();
	return true;
}

void ABCNPCCharacter::StopThrow()
{
	if (HasAuthority() && Act.bScene && (Act.Name == TEXT("throw_wallet") || Act.Name == TEXT("throw_purse")))
	{
		// The next picture gives the feet back.
		SceneHold = SceneHold > 0.0 ? GetWorld()->GetTimeSeconds() : 0.0;
		Act.Name = NAME_None;
		Act.bScene = false;
		++Act.Serial;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCNPCCharacter, Act, this);
		OnRep_Act();
	}
}

FVector ABCNPCCharacter::WalletPlace(const APawn* By) const
{
	const FVector Chest = GetActorLocation();
	const double Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Toward = (By->GetActorLocation() - Chest).GetSafeNormal2D();
	const double Wanted = FMath::Clamp(FVector::Dist2D(By->GetActorLocation(), Chest) - 100.0, 60.0, 300.0);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCWalletPlace), false, this);
	Params.AddIgnoredActor(By);
	for (const double Far : { Wanted, 200.0, 110.0, 60.0 })
	{
		const FVector Over = Chest + Toward * Far;
		FHitResult Hit;
		if (Far > Wanted || GetWorld()->LineTraceSingleByChannel(Hit, Chest, Over, ECC_Visibility, Params))
		{
			continue;
		}
		if (!GetWorld()->LineTraceSingleByChannel(Hit, Over, Over - FVector(0.0, 0.0, Half + 70.0), ECC_Visibility, Params) || Hit.bStartPenetrating || Hit.ImpactNormal.Z < 0.7)
		{
			continue;
		}
		// A kerb or a step is fine. A car, a counter or another person is not the ground.
		if (Hit.ImpactPoint.Z > Chest.Z - Half + 45.0 || Cast<APawn>(Hit.GetActor()))
		{
			continue;
		}
		return Hit.ImpactPoint + FVector(0.0, 0.0, 8.0);
	}
	return Chest + Toward * 35.0 - FVector(0.0, 0.0, Half - 8.0);
}

bool ABCNPCCharacter::ThrowWallet(APawn* By, bool bFromHand)
{
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
	UBCPerceptionSubsystem* Perception = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>();
	if (!MayThrowWallet(By) || !Events || !Things || !Perception)
	{
		return false;
	}
	const int32 Cents = PurseCents();
	const FVector Ground = WalletPlace(By);
	const FText Name = FText::FromString(TEXT("Wallet"));
	AActor* Wallet = bFromHand ? Things->SpawnThrownMoney(this, Cents, Ground, Name) : Things->SpawnPickup(NAME_None, NAME_None, Cents, Ground, Name);
	if (!Wallet)
	{
		return false;
	}
	MarkTaken(1);
	Perception->WatchWallet(Wallet);
	Say(BCBarks::Pick(this, TEXT("robbed")));
	Events->Broadcast(BCAITags::Robbed, By, this, GetActorLocation(), Identity.Id, static_cast<float>(Cents));
	if (UBCBrainComponent* Brain = GetBrain())
	{
		Brain->AddGrudge();
	}
	return true;
}

void ABCNPCCharacter::MarkTaken(uint8 Bits)
{
	Taken |= Bits;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCNPCCharacter, Taken, this);
}

bool ABCNPCCharacter::DoAction(FName Action, APawn* By)
{
	TArray<FName> Allowed;
	GetActions(By, Allowed);
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	if (!HasAuthority() || !Events || !Allowed.Contains(Action))
	{
		return false;
	}
	ABCPlayerState* Player = By->GetPlayerState<ABCPlayerState>();
	UBCBrainComponent* Brain = GetBrain();
	const int32 Cents = PurseCents();

	if (Action == TEXT("talk") && Brain)
	{
		if (IBCCharacterInterface* Asker = Cast<IBCCharacterInterface>(By))
		{
			Asker->TurnTowards(GetActorLocation());
		}
		const FString Before = Speech.Line;
		const auto Serial = Speech.Serial;
		Brain->OnTalkedTo(By);
		// Not over a page with choices, such as "Treat me".
		const IBCLifePlayerInterface* Pages = IBCLifePlayerInterface::Get(Player);
		const UBCMindSubsystem* Others = GetWorld()->GetSubsystem<UBCMindSubsystem>();
		const bool bPage = (Pages && !Pages->GetTalk().Resident.IsNone()) || (Others && Player && Others->GetTalkPartner(Player->CastId) == this);
		if (!bPage && (Speech.Serial == Serial || Speech.Line == Before))
		{
			// The button promises an answer, and the same sentence twice is none.
			TArray<FString> Short = { TEXT("I have to get back to work. Goodbye."), TEXT("Goodbye. Take care of yourself."), TEXT("I can't stand here talking all day.") };
			Short.Remove(Before);
			AnswerTo(By);
			SayOneOf(Short, false, true);
		}
		return true;
	}
	if (Action == TEXT("rob") || Action == TEXT("loot"))
	{
		const bool bLoot = Action == TEXT("loot");
		if (!(Taken & 1) && Player)
		{
			Player->AddMoney(Cents);
		}
		MarkTaken(bLoot ? 3 : 1);
		if (bLoot)
		{
			IBCCombatantInterface* Mine = GetCombatant();
			IBCCombatantInterface* Theirs = IBCCombatantInterface::Get(By);
			const FBCAIGun* Gun = BCAI::FindGun(Spawned.Weapon);
			if (Mine && Theirs && Gun && Mine->TakeWeapon(Spawned.Weapon))
			{
				Theirs->GiveWeapon(Spawned.Weapon, Gun->Magazine * 2, false);
			}
			Events->Broadcast(BCAITags::Looted, By, this, GetActorLocation(), Identity.Id, static_cast<float>(Cents));
		}
		else
		{
			Say(BCBarks::Pick(this, TEXT("robbed")));
			Events->Broadcast(BCAITags::Robbed, By, this, GetActorLocation(), Identity.Id, static_cast<float>(Cents));
			if (Brain)
			{
				// They run, and tell it when they are a few steps away.
				Brain->AddGrudge();
				Brain->RunRobbed(By);
			}
		}
		return true;
	}
	if (Action == TEXT("hostage") && Brain)
	{
		return Brain->TakeHostage(By);
	}
	if (Action == TEXT("release") && Brain)
	{
		Brain->ReleaseHostage(true);
		return true;
	}
	if (Action == TEXT("send_away") && Brain)
	{
		Brain->SendAway(By);
		return true;
	}
	if (Action == TEXT("order_quiet") && Brain)
	{
		Brain->OrderQuiet(By);
		return true;
	}
	if (Action == TEXT("give") && Player && Player->AddMoney(-100))
	{
		MarkTaken(4);
		Say(BCBarks::Pick(this, TEXT("thanks")));
		Events->Broadcast(BCAITags::Gift, By, this, GetActorLocation(), Identity.Id, 100.f);
		if (Brain)
		{
			Brain->AddThanks();
		}
		return true;
	}
	if (Action == TEXT("revive"))
	{
		if (IBCCombatantInterface* Combatant = GetCombatant())
		{
			Combatant->Revive(45.f);
			BCPair::StandUp(this, By);
			if (UBCGangSubsystem* Gang = GetWorld()->GetSubsystem<UBCGangSubsystem>())
			{
				Gang->AddLoyalty(Identity.Id, 8.f);
			}
			return true;
		}
	}
	return false;
}

// ---- the law

bool ABCNPCCharacter::CanWitness() const
{
	return IsAliveAndUp() && !HeldBy && Behavior != EBCAIBehavior::Surrender && !IsGang();
}

float ABCNPCCharacter::GetWitnessNerve() const
{
	const UBCBrainComponent* Brain = GetBrain();
	return Brain ? Brain->GetWitnessNerve() : 0.4f;
}

bool ABCNPCCharacter::RunToPhone(const FVector& Location)
{
	UBCBrainComponent* Brain = GetBrain();
	return Brain && Brain->RunToPhone(Location);
}

void ABCNPCCharacter::OnWitnessEvent(EBCWitnessEvent Event)
{
	if (UBCBrainComponent* Brain = GetBrain())
	{
		Brain->OnWitnessEvent(Event);
	}
}

FBCLawBody ABCNPCCharacter::GetLawBody() const
{
	FBCLawBody Body;
	const EBCCondition Condition = GetCondition();
	Body.bAlive = Condition != EBCCondition::Dead;
	Body.bDown = Condition == EBCCondition::Down || Condition == EBCCondition::KnockedOut;
	Body.bCrouching = IsCrouched();
	Body.bWeaponOut = IsGunOut();
	return Body;
}

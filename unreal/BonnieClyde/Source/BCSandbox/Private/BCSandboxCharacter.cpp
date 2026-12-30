#include "BCSandboxCharacter.h"

#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/BlendSpace.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/SkeletalMesh.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** One step of the player's movement, kept until the host confirms it. */
	class FSavedStep : public FSavedMove_Character
	{
		using Super = FSavedMove_Character;

	public:
		virtual void Clear() override
		{
			Super::Clear();
			bRunning = false;
		}

		virtual uint8 GetCompressedFlags() const override
		{
			return Super::GetCompressedFlags() | (bRunning ? FLAG_Custom_0 : 0);
		}

		virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* Character, float MaxDelta) const override
		{
			return bRunning == static_cast<const FSavedStep*>(NewMove.Get())->bRunning && Super::CanCombineWith(NewMove, Character, MaxDelta);
		}

		virtual void SetMoveFor(ACharacter* Character, float DeltaTime, const FVector& NewAcceleration, FNetworkPredictionData_Client_Character& ClientData) override
		{
			Super::SetMoveFor(Character, DeltaTime, NewAcceleration, ClientData);
			bRunning = CastChecked<UBCSandboxMovement>(Character->GetCharacterMovement())->bWantsToRun;
		}

	private:
		bool bRunning = false;
	};

	class FSandboxPrediction : public FNetworkPredictionData_Client_Character
	{
	public:
		using FNetworkPredictionData_Client_Character::FNetworkPredictionData_Client_Character;

		virtual FSavedMovePtr AllocateNewMove() override
		{
			return MakeShared<FSavedStep>();
		}
	};
}

float UBCSandboxMovement::GetMaxSpeed() const
{
	return bWantsToRun && (MovementMode == MOVE_Walking || MovementMode == MOVE_NavWalking || MovementMode == MOVE_Falling) ? ABCSandboxCharacter::RunSpeed : Super::GetMaxSpeed();
}

void UBCSandboxMovement::UpdateFromCompressedFlags(uint8 Flags)
{
	Super::UpdateFromCompressedFlags(Flags);
	bWantsToRun = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;
}

FNetworkPredictionData_Client* UBCSandboxMovement::GetPredictionData_Client() const
{
	if (!ClientPredictionData)
	{
		const_cast<UBCSandboxMovement*>(this)->ClientPredictionData = new FSandboxPrediction(*this);
	}
	return ClientPredictionData;
}

void UBCSandboxMovement::OnClientCorrectionReceived(FNetworkPredictionData_Client_Character& ClientData, float TimeStamp, FVector NewLocation, FVector NewVelocity,
	FMovementBaseInterfaceData* NewMovementBaseInterfaceData, FName NewBaseBoneName, bool bHasBase, bool bBaseRelativePosition, uint8 ServerMovementMode, FVector ServerGravityDirection)
{
	++Corrections;
	Super::OnClientCorrectionReceived(ClientData, TimeStamp, NewLocation, NewVelocity, NewMovementBaseInterfaceData, NewBaseBoneName, bHasBase, bBaseRelativePosition, ServerMovementMode, ServerGravityDirection);
}

ABCSandboxCharacter::ABCSandboxCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UBCSandboxMovement>(ACharacter::CharacterMovementComponentName))
{
	GetCapsuleComponent()->InitCapsuleSize(35.f, 96.f);
	// Someone walking behind a player must not push that player's camera forward.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.f, 420.f, 0.f);
	Movement->MaxWalkSpeed = WalkSpeed;
	Movement->MaxAcceleration = 900.f;
	Movement->BrakingDecelerationWalking = 1100.f;
	Movement->GroundFriction = 6.f;
	Movement->MaxStepHeight = 35.f;
	// Clears about 55 cm.
	Movement->JumpZVelocity = 330.f;
	Movement->AirControl = 0.15f;

	CameraArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
	CameraArm->SetupAttachment(GetCapsuleComponent());
	CameraArm->SetRelativeLocation(FVector(0.f, 0.f, 62.f));
	CameraArm->TargetArmLength = 340.f;
	CameraArm->SocketOffset = FVector(0.f, 45.f, 12.f);
	CameraArm->ProbeSize = 14.f;
	CameraArm->bUsePawnControlRotation = true;
	CameraArm->bEnableCameraLag = true;
	CameraArm->CameraLagSpeed = 14.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraArm, USpringArmComponent::SocketName);
	Camera->SetFieldOfView(75.f);

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Body(TEXT("/Engine/Tutorial/SubEditors/TutorialAssets/Character/TutorialTPP.TutorialTPP"));
	// The tutorial's own animation Blueprint only works on the tutorial's character, so the blend is driven from Tick.
	static ConstructorHelpers::FObjectFinder<UBlendSpace> Animation(TEXT("/Engine/Tutorial/SubEditors/TutorialAssets/Character/NewBlendSpace1D.NewBlendSpace1D"));
	StandToWalk = Animation.Object;
	GetMesh()->SetSkeletalMesh(Body.Object);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -96.f), FRotator(0.f, -90.f, 0.f));
}

void ABCSandboxCharacter::BeginPlay()
{
	Super::BeginPlay();
	GetMesh()->PlayAnimation(StandToWalk, true);
}

void ABCSandboxCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (IsLocallyControlled())
	{
		// With its back to a wall the camera ends up inside the body, so the player stops seeing it.
		GetMesh()->SetOwnerNoSee(FVector::Dist2D(Camera->GetComponentLocation(), GetActorLocation()) < 75.f);
	}
	if (UAnimSingleNodeInstance* Animation = GetMesh()->GetSingleNodeInstance())
	{
		// Measured from the planted foot of the walk: at this speed the feet do not slide. There is no run, so running is a fast walk.
		constexpr float AnimatedSpeed = 190.f;
		const float Speed = GetVelocity().Size2D();
		const float Walking = FMath::Clamp(Speed / WalkSpeed, 0.f, 1.f);
		Animation->SetBlendSpacePosition(FVector(125.f * Walking, 0.f, 0.f));
		Animation->SetPlayRate(GetCharacterMovement()->IsFalling() ? 0.2f : FMath::Lerp(1.f, Speed / AnimatedSpeed, Walking));
	}
}

void ABCSandboxCharacter::CreateInput()
{
	auto MakeAction = [this](const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(this, Name);
		Action->ValueType = Type;
		return Action;
	};
	MoveAction = MakeAction(TEXT("Move"), EInputActionValueType::Axis2D);
	LookAction = MakeAction(TEXT("Look"), EInputActionValueType::Axis2D);
	LookStickAction = MakeAction(TEXT("LookStick"), EInputActionValueType::Axis2D);
	RunAction = MakeAction(TEXT("Run"), EInputActionValueType::Boolean);
	JumpAction = MakeAction(TEXT("Jump"), EInputActionValueType::Boolean);

	Mapping = NewObject<UInputMappingContext>(this, TEXT("SandboxKeys"));
	// Keys push along X. Forward and back are turned onto Y; left and back are reversed.
	auto MapMoveKey = [this](FKey Key, bool bForwardAxis, bool bReverse)
	{
		FEnhancedActionKeyMapping& Row = Mapping->MapKey(MoveAction, Key);
		if (bReverse)
		{
			Row.Modifiers.Add(NewObject<UInputModifierNegate>(Mapping));
		}
		if (bForwardAxis)
		{
			Row.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Mapping));
		}
	};
	MapMoveKey(EKeys::W, true, false);
	MapMoveKey(EKeys::Up, true, false);
	MapMoveKey(EKeys::S, true, true);
	MapMoveKey(EKeys::Down, true, true);
	MapMoveKey(EKeys::A, false, true);
	MapMoveKey(EKeys::Left, false, true);
	MapMoveKey(EKeys::D, false, false);
	MapMoveKey(EKeys::Right, false, false);
	Mapping->MapKey(MoveAction, EKeys::Gamepad_Left2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(Mapping));

	Mapping->MapKey(LookAction, EKeys::Mouse2D);
	Mapping->MapKey(LookStickAction, EKeys::Gamepad_Right2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(Mapping));
	Mapping->MapKey(RunAction, EKeys::LeftShift);
	Mapping->MapKey(RunAction, EKeys::Gamepad_LeftThumbstick);
	Mapping->MapKey(JumpAction, EKeys::SpaceBar);
	Mapping->MapKey(JumpAction, EKeys::Gamepad_FaceButton_Bottom);
}

void ABCSandboxCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (!Mapping)
	{
		CreateInput();
	}

	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	const ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
	{
		Subsystem->AddMappingContext(Mapping, 0);
	}

	UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(PlayerInputComponent);
	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ABCSandboxCharacter::Move);
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &ABCSandboxCharacter::Look);
	Input->BindAction(LookStickAction, ETriggerEvent::Triggered, this, &ABCSandboxCharacter::LookStick);
	Input->BindAction(RunAction, ETriggerEvent::Started, this, &ABCSandboxCharacter::SetRunning, true);
	Input->BindAction(RunAction, ETriggerEvent::Completed, this, &ABCSandboxCharacter::SetRunning, false);
	Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
	Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
}

void ABCSandboxCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Direction = Value.Get<FVector2D>();
	const FRotationMatrix Facing(FRotator(0.f, GetControlRotation().Yaw, 0.f));
	AddMovementInput(Facing.GetUnitAxis(EAxis::X), Direction.Y);
	AddMovementInput(Facing.GetUnitAxis(EAxis::Y), Direction.X);
}

void ABCSandboxCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Turn = Value.Get<FVector2D>();
	AddControllerYawInput(Turn.X);
	AddControllerPitchInput(-Turn.Y);
}

void ABCSandboxCharacter::LookStick(const FInputActionValue& Value)
{
	// A stick gives a speed, not a distance: 150 degrees a second at full tilt, whatever the frame rate. The controller multiplies by its own scale.
	const FVector2D Turn = Value.Get<FVector2D>() * 60.f * GetWorld()->GetDeltaSeconds();
	AddControllerYawInput(Turn.X);
	AddControllerPitchInput(-Turn.Y);
}

void ABCSandboxCharacter::SetRunning(bool bRunning)
{
	GetSandboxMovement()->bWantsToRun = bRunning;
}

ABCSandboxGameMode::ABCSandboxGameMode()
{
	DefaultPawnClass = ABCSandboxCharacter::StaticClass();
}

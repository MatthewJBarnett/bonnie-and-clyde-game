#include "BCPlayerController.h"

#include "BCCharacter.h"
#include "BCInputSubsystem.h"
#include "BCPartyComponent.h"
#include "BCPlayerCameraManager.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedPlayerInput.h"
#include "EngineUtils.h"
#include "InputActionValue.h"
#include "InputCoreTypes.h"
#include "Net/UnrealNetwork.h"

namespace
{
	uint8 ToByte(double Degrees)
	{
		return static_cast<uint8>(FMath::RoundToInt32(FRotator::ClampAxis(Degrees) * 256.0 / 360.0) & 255);
	}
}

ABCPlayerController::ABCPlayerController()
{
	PlayerCameraManagerClass = ABCPlayerCameraManager::StaticClass();
	bShowMouseCursor = false;
}

void ABCPlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABCPlayerController, HomeCharacter);
}

ABCPlayerCameraManager* ABCPlayerController::GetBCCamera() const
{
	return Cast<ABCPlayerCameraManager>(PlayerCameraManager);
}

APawn* ABCPlayerController::GetPlayerCharacter() const
{
	return HomeCharacter;
}

// ---------------------------------------------------------------- whose character

void ABCPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (IsLocalController())
	{
		SetInputMode(FInputModeGameOnly());
	}
}

void ABCPlayerController::SetHomeCharacter(ABCCharacter* NewHome)
{
	if (HasAuthority() && HomeCharacter != NewHome)
	{
		HomeCharacter = NewHome;
		ForceNetUpdate();
	}
}

void ABCPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	if (ABCCharacter* Person = Cast<ABCCharacter>(InPawn))
	{
		SetHomeCharacter(Person);
		if (UBCPartyComponent* Party = UBCPartyComponent::Get(this))
		{
			Party->OnPlayerPossessed(this, Person);
		}
	}
	else if (HomeCharacter)
	{
		// Driving: the person in the seat stays ours, or his own messages would no longer reach us.
		HomeCharacter->SetOwner(this);
	}
}

void ABCPlayerController::OnRep_Pawn()
{
	Super::OnRep_Pawn();
	bFireSent = bAimSent = bBlockSent = false;
}

void ABCPlayerController::PawnLeavingGame()
{
	// The engine would destroy the pawn. Ours waits for the player to come back; a car stays where it is.
	UBCPartyComponent* Party = UBCPartyComponent::Get(this);
	if (HomeCharacter && Party)
	{
		ABCCharacter* Person = HomeCharacter;
		if (GetPawn())
		{
			UnPossess();
		}
		HomeCharacter = nullptr;
		Party->HoldForReturn(this, Person);
		return;
	}
	Super::PawnLeavingGame();
}

void ABCPlayerController::ServerGroundReady_Implementation()
{
	if (HomeCharacter && HomeCharacter->IsHeldForGround())
	{
		HomeCharacter->ConfirmGround();
	}
}

void ABCPlayerController::RequestCast(FName CastId)
{
	ServerRequestCast(CastId);
}

void ABCPlayerController::ServerRequestCast_Implementation(FName CastId)
{
	if (UBCPartyComponent* Party = UBCPartyComponent::Get(this))
	{
		Party->ChangeCast(this, CastId);
	}
}

void ABCPlayerController::RequestSwitchCharacter()
{
	ServerSwitchCharacter();
}

void ABCPlayerController::ServerSwitchCharacter_Implementation()
{
	if (UBCPartyComponent* Party = UBCPartyComponent::Get(this))
	{
		Party->SwitchToPartner(this);
	}
}

void ABCPlayerController::ServerOrderPartner_Implementation(EBCPartnerOrder Order, FVector_NetQuantize Place)
{
	UBCPartyComponent* Party = UBCPartyComponent::Get(this);
	if (Party && HomeCharacter && Order <= EBCPartnerOrder::GoTo && FVector::DistSquared(Place, HomeCharacter->GetActorLocation()) < FMath::Square(20000.0))
	{
		Party->OrderPartner(HomeCharacter, Order, Place);
	}
}

void ABCPlayerController::ServerRevive_Implementation(ABCCharacter* Friend, bool bStart)
{
	// The character checks distance and condition itself.
	if (Friend && HomeCharacter)
	{
		Friend->SetRevivedBy(HomeCharacter, bStart);
	}
}

void ABCPlayerController::ServerGiveUp_Implementation()
{
	if (HomeCharacter)
	{
		HomeCharacter->GiveUp();
	}
}

void ABCPlayerController::ServerSeatView_Implementation(uint8 Yaw, uint8 Pitch)
{
	if (HomeCharacter && HomeCharacter->GetSeat().Vehicle)
	{
		HomeCharacter->SetSeatView(Yaw, Pitch);
	}
}

// ---------------------------------------------------------------- input set-up

void ABCPlayerController::SetupInputComponent()
{
	// Enhanced Input even if the project settings name another class.
	if (!InputComponent)
	{
		InputComponent = NewObject<UEnhancedInputComponent>(this, TEXT("PC_InputComponent0"));
		InputComponent->RegisterComponent();
	}
	Super::SetupInputComponent();

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent);
	const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(this);
	if (!Input || !Keys)
	{
		return;
	}

	Input->BindAction(Keys->GetAction(BCInput::Move), ETriggerEvent::Triggered, this, &ABCPlayerController::OnMove);
	Input->BindAction(Keys->GetAction(BCInput::Look), ETriggerEvent::Triggered, this, &ABCPlayerController::OnLook);

	using FHandler = void (ABCPlayerController::*)();
	const auto Bind = [this, Input, Keys](FName Name, FHandler Pressed, FHandler Released)
	{
		const UInputAction* Action = Keys->GetAction(Name);
		if (!Action)
		{
			return;
		}
		if (Pressed)
		{
			Input->BindAction(Action, ETriggerEvent::Started, this, Pressed);
		}
		if (Released)
		{
			Input->BindAction(Action, ETriggerEvent::Completed, this, Released);
			Input->BindAction(Action, ETriggerEvent::Canceled, this, Released);
		}
	};
	using ThisPlayer = ABCPlayerController;
	Bind(BCInput::Walk, &ThisPlayer::OnWalkStart, &ThisPlayer::OnWalkStop);
	Bind(BCInput::Sprint, &ThisPlayer::OnSprintStart, &ThisPlayer::OnSprintStop);
	Bind(BCInput::Crouch, &ThisPlayer::OnCrouch, nullptr);
	Bind(BCInput::Jump, &ThisPlayer::OnJump, nullptr);
	Bind(BCInput::Cover, &ThisPlayer::OnCover, nullptr);
	Bind(BCInput::Aim, &ThisPlayer::OnAimStart, &ThisPlayer::OnAimStop);
	Bind(BCInput::Fire, &ThisPlayer::OnFireStart, &ThisPlayer::OnFireStop);
	Bind(BCInput::Reload, &ThisPlayer::OnReload, nullptr);
	Bind(BCInput::Melee, &ThisPlayer::OnMeleeStart, &ThisPlayer::OnMeleeStop);
	Bind(BCInput::Throw, &ThisPlayer::OnThrow, nullptr);
	Bind(BCInput::Holster, &ThisPlayer::OnHolsterStart, &ThisPlayer::OnHolsterStop);
	Bind(BCInput::NextWeapon, &ThisPlayer::OnNextWeapon, nullptr);
	Bind(BCInput::PreviousWeapon, &ThisPlayer::OnPreviousWeapon, nullptr);
	Bind(BCInput::Weapon1, &ThisPlayer::OnWeapon1, nullptr);
	Bind(BCInput::Weapon2, &ThisPlayer::OnWeapon2, nullptr);
	Bind(BCInput::Weapon3, &ThisPlayer::OnWeapon3, nullptr);
	Bind(BCInput::Weapon4, &ThisPlayer::OnWeapon4, nullptr);
	Bind(BCInput::HandsUp, &ThisPlayer::OnHandsUp, nullptr);
	Bind(BCInput::ShoulderSwap, &ThisPlayer::OnShoulderSwap, nullptr);
	Bind(BCInput::CameraMode, &ThisPlayer::OnCameraMode, nullptr);
	Bind(BCInput::LookBack, &ThisPlayer::OnLookBackStart, &ThisPlayer::OnLookBackStop);
	Bind(BCInput::Interact, &ThisPlayer::OnInteractStart, &ThisPlayer::OnInteractStop);
	Bind(BCInput::OrderPartner, &ThisPlayer::OnOrderPartner, nullptr);
	Bind(BCInput::SwitchCharacter, &ThisPlayer::RequestSwitchCharacter, nullptr);
}

void ABCPlayerController::UpdateContexts()
{
	const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(this);
	const ULocalPlayer* Local = GetLocalPlayer();
	if (!Keys || !Local)
	{
		return;
	}
	const bool bInCar = HomeCharacter && HomeCharacter->GetSeat().Vehicle;
	if (!bContextsReady)
	{
		bContextsReady = true;
		Keys->SetContextActive(Local, BCInput::ContextCommon, true);
		Keys->SetContextActive(Local, BCInput::ContextWeapon, true);
	}
	else if (bInCar == bVehicleContext)
	{
		return;
	}
	bVehicleContext = bInCar;
	Keys->SetContextActive(Local, BCInput::ContextFoot, !bInCar);
	Keys->SetContextActive(Local, BCInput::ContextVehicle, bInCar);
	bWalking = bSprintHeld = false;
}

void ABCPlayerController::SetInputBlocked(FName Source, bool bBlocked)
{
	if (bBlocked)
	{
		InputBlocks.Add(Source);
		OnMeleeStop();
		OnInteractStop();
		MeleeHeld = HolsterHeld = -1.f;
	}
	else
	{
		InputBlocks.Remove(Source);
	}
}

// ---------------------------------------------------------------- every frame, local

IBCCombatantInterface* ABCPlayerController::GetCombatant() const
{
	return HomeCharacter ? HomeCharacter->GetCombatant() : nullptr;
}

void ABCPlayerController::PlayerTick(float DeltaTime)
{
	UpdateContexts();
	Super::PlayerTick(DeltaTime);

	BindCombat();
	UpdateIntent();
	UpdateSeatView(DeltaTime);
	UpdateFade();

	if (MeleeHeld >= 0.f)
	{
		MeleeHeld += DeltaTime;
		IBCCombatantInterface* Combatant = GetCombatant();
		if (MeleeHeld > 0.32f && Combatant)
		{
			Combatant->RequestMelee(true);
			MeleeHeld = -1.f;
		}
	}
	if (HolsterHeld >= 0.f)
	{
		HolsterHeld += DeltaTime;
		if (HolsterHeld > 0.5f && HomeCharacter)
		{
			HomeCharacter->RequestMask(!HomeCharacter->IsMasked());
			HolsterHeld = -1.f;
		}
	}
	if (GiveUpHeld >= 0.f)
	{
		GiveUpHeld += DeltaTime;
		if (GiveUpHeld > 1.5f)
		{
			GiveUpHeld = -1.f;
			ServerGiveUp();
		}
	}
	if (Reviving.IsValid() && !Reviving->IsDowned())
	{
		Reviving.Reset();
	}
}

void ABCPlayerController::UpdateIntent()
{
	if (!HomeCharacter)
	{
		return;
	}
	const bool bFree = !IsInputBlocked() && HomeCharacter->GetCondition() == EBCCondition::Able;
	IBCCombatantInterface* Combatant = GetCombatant();
	const bool bGunReady = Combatant && !Combatant->IsHolstered() && HomeCharacter->GetHoldStance() != EBCHoldStance::Melee && HomeCharacter->GetHoldStance() != EBCHoldStance::None
		&& HomeCharacter->GetHoldStance() != EBCHoldStance::Carry;

	// Shooting from the hip turns the body as well.
	const bool bAim = bFree && bGunReady && (bAimHeld || bFireHeld);
	if (GetPawn() == HomeCharacter)
	{
		UBCCharacterMovement* Movement = HomeCharacter->GetBCMovement();
		Movement->bWantsAim = bAim && !HomeCharacter->GetSeat().Vehicle;
		Movement->bWantsSprint = bFree && bSprintHeld && !bWalking;
	}
	if (!Combatant)
	{
		return;
	}
	const bool bSendAim = bFree && bGunReady && bAimHeld;
	if (bSendAim != bAimSent)
	{
		bAimSent = bSendAim;
		Combatant->SetAiming(bSendAim);
	}
	const bool bBlock = bFree && !bGunReady && bAimHeld;
	if (bBlock != bBlockSent)
	{
		bBlockSent = bBlock;
		Combatant->SetBlocking(bBlock);
	}
	const bool bFire = bFree && bFireHeld;
	if (bFire != bFireSent)
	{
		bFireSent = bFire;
		if (!bGunReady && bFire)
		{
			Combatant->RequestMelee(false);
		}
		else
		{
			Combatant->SetTrigger(bFire);
		}
	}
}

void ABCPlayerController::UpdateSeatView(float DeltaTime)
{
	SeatViewTimer += DeltaTime;
	if (!HomeCharacter || !HomeCharacter->GetSeat().Vehicle || SeatViewTimer < 0.08f)
	{
		return;
	}
	SeatViewTimer = 0.f;
	const FRotator View = GetControlRotation();
	const uint8 Yaw = ToByte(View.Yaw);
	const uint8 Pitch = ToByte(View.Pitch);
	if (Yaw != SentViewYaw || Pitch != SentViewPitch)
	{
		SentViewYaw = Yaw;
		SentViewPitch = Pitch;
		if (HasAuthority())
		{
			HomeCharacter->SetSeatView(Yaw, Pitch);
		}
		else
		{
			ServerSeatView(Yaw, Pitch);
		}
	}
}

void ABCPlayerController::UpdateFade()
{
	if (!PlayerCameraManager || !HomeCharacter)
	{
		return;
	}
	const bool bWant = HomeCharacter->GetCondition() == EBCCondition::Dead || HomeCharacter->IsHeldForGround();
	if (bWant != bFaded)
	{
		bFaded = bWant;
		if (bWant)
		{
			PlayerCameraManager->StartCameraFade(0.f, 1.f, HomeCharacter->IsHeldForGround() ? 0.15f : 3.f, FLinearColor(0.012f, 0.009f, 0.006f), false, true);
		}
		else
		{
			PlayerCameraManager->StartCameraFade(1.f, 0.f, 1.4f, FLinearColor(0.012f, 0.009f, 0.006f), false, false);
		}
	}
}

void ABCPlayerController::BindCombat()
{
	if (BoundCombat.Get() == HomeCharacter)
	{
		return;
	}
	if (BoundCombat.IsValid())
	{
		if (IBCCombatantInterface* Old = BoundCombat->GetCombatant())
		{
			Old->OnHurt().RemoveAll(this);
			Old->OnCombatAction().RemoveAll(this);
			Old->SetTrigger(false);
			Old->SetAiming(false);
		}
		BoundCombat.Reset();
	}
	if (IBCCombatantInterface* Combatant = GetCombatant())
	{
		Combatant->OnHurt().AddUObject(this, &ABCPlayerController::OnHurt);
		Combatant->OnCombatAction().AddUObject(this, &ABCPlayerController::OnCombatAction);
		BoundCombat = HomeCharacter;
		bFireSent = bAimSent = bBlockSent = false;
	}
}

void ABCPlayerController::OnHurt(FVector From, float Amount)
{
	AddCameraShake(FMath::Clamp(Amount / 70.f, 0.05f, 0.5f));
}

void ABCPlayerController::OnCombatAction(EBCCombatAction Action, FName Weapon, float Seconds, int32 Variant)
{
	if (Action == EBCCombatAction::MeleeHeavy || Action == EBCCombatAction::Parry)
	{
		AddCameraShake(0.18f);
	}
}

// ---------------------------------------------------------------- input handlers

void ABCPlayerController::OnMove(const FInputActionValue& Value)
{
	APawn* Mine = GetPawn();
	if (IsInputBlocked() || !HomeCharacter || Mine != HomeCharacter)
	{
		return;
	}
	const FVector2D Input = Value.Get<FVector2D>().GetSafeNormal() * FMath::Min(1.0, Value.Get<FVector2D>().Size());
	// Walking is a third of a run, whichever device asks for it.
	const FBCPlayStyle& Style = HomeCharacter->GetStyle();
	const float Scale = bWalking && !HomeCharacter->bIsCrouched ? Style.Walk / FMath::Max(1.f, Style.Run) : 1.f;
	const FRotationMatrix Frame(FRotator(0.f, GetControlRotation().Yaw, 0.f));
	Mine->AddMovementInput(Frame.GetUnitAxis(EAxis::X), static_cast<float>(Input.Y) * Scale);
	Mine->AddMovementInput(Frame.GetUnitAxis(EAxis::Y), static_cast<float>(Input.X) * Scale);
}

void ABCPlayerController::OnLook(const FInputActionValue& Value)
{
	ABCPlayerCameraManager* Camera = GetBCCamera();
	if (IsInputBlocked() || (Camera && Camera->IsSweeping()))
	{
		return;
	}
	const FVector2D Input = Value.Get<FVector2D>();
	const float DeltaTime = GetWorld()->GetDeltaSeconds();
	const float Zoom = Camera ? Camera->GetZoomFactor() : 1.f;
	const bool bStick = FMath::Abs(GetInputAnalogKeyState(EKeys::Gamepad_RightX)) > 0.1f || FMath::Abs(GetInputAnalogKeyState(EKeys::Gamepad_RightY)) > 0.1f;
	FRotator Turn = FRotator::ZeroRotator;
	if (bStick)
	{
		// Finer near the middle
		const FVector2D Curved = Input * FMath::Min(1.0, Input.Size());
		Turn.Yaw = Curved.X * StickSensitivity * DeltaTime * Zoom;
		Turn.Pitch = Curved.Y * StickSensitivity * 0.62f * DeltaTime * Zoom;
		if (IBCCombatantInterface* Combatant = bAimHeld ? GetCombatant() : nullptr)
		{
			Turn = Combatant->ApplyAimAssist(Turn, DeltaTime);
		}
	}
	else
	{
		Turn.Yaw = Input.X * MouseSensitivity * Zoom;
		Turn.Pitch = Input.Y * MouseSensitivity * Zoom;
	}
	if (bInvertPitch)
	{
		Turn.Pitch = -Turn.Pitch;
	}
	RotationInput += Turn;
	if (Camera)
	{
		Camera->NoteLookInput();
	}
}

void ABCPlayerController::OnCrouch()
{
	if (IsInputBlocked() || !HomeCharacter || GetPawn() != HomeCharacter || !HomeCharacter->CanAct())
	{
		return;
	}
	UBCCharacterMovement* Movement = HomeCharacter->GetBCMovement();
	if (Movement->IsBCMode(EBCMoveMode::Cover))
	{
		return;
	}
	// In water the same key dives and comes up again.
	Movement->bWantsToCrouch = !Movement->bWantsToCrouch;
}

void ABCPlayerController::OnJump()
{
	if (!IsInputBlocked() && HomeCharacter && GetPawn() == HomeCharacter)
	{
		HomeCharacter->TraverseOrJump();
	}
}

void ABCPlayerController::OnCover()
{
	if (!IsInputBlocked() && HomeCharacter && GetPawn() == HomeCharacter)
	{
		HomeCharacter->SetWantsCover(!HomeCharacter->IsInCover());
	}
}

void ABCPlayerController::OnReload()
{
	IBCCombatantInterface* Combatant = GetCombatant();
	if (Combatant && !IsInputBlocked())
	{
		Combatant->RequestReload();
	}
}

void ABCPlayerController::OnMeleeStart()
{
	IBCCombatantInterface* Combatant = GetCombatant();
	if (!Combatant || IsInputBlocked())
	{
		return;
	}
	if (bAimHeld)
	{
		// Aim and strike: grab the person in front.
		Combatant->RequestGrapple();
		return;
	}
	MeleeHeld = 0.f;
}

void ABCPlayerController::OnMeleeStop()
{
	IBCCombatantInterface* Combatant = GetCombatant();
	if (MeleeHeld >= 0.f && Combatant && !IsInputBlocked())
	{
		Combatant->RequestMelee(false);
	}
	MeleeHeld = -1.f;
}

void ABCPlayerController::OnThrow()
{
	IBCCombatantInterface* Combatant = GetCombatant();
	if (!Combatant || IsInputBlocked())
	{
		return;
	}
	static const FName Thrown[] = { TEXT("dynamite"), TEXT("molotov"), TEXT("tear_gas") };
	TArray<FBCLoadoutEntry> Loadout;
	Combatant->GetLoadout(Loadout);
	const FName Now = Combatant->GetEquipped();
	// The next throwable after the one in the hand; firing throws it.
	int32 Start = 0;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Thrown); ++Index)
	{
		if (Thrown[Index] == Now)
		{
			Start = Index + 1;
		}
	}
	for (int32 Step = 0; Step < UE_ARRAY_COUNT(Thrown); ++Step)
	{
		const FName Wanted = Thrown[(Start + Step) % UE_ARRAY_COUNT(Thrown)];
		if (Loadout.ContainsByPredicate([Wanted](const FBCLoadoutEntry& Entry) { return Entry.Weapon == Wanted; }))
		{
			Combatant->SelectWeapon(Wanted);
			return;
		}
	}
}

void ABCPlayerController::OnHolsterStart()
{
	if (!IsInputBlocked())
	{
		HolsterHeld = 0.f;
	}
}

void ABCPlayerController::OnHolsterStop()
{
	IBCCombatantInterface* Combatant = GetCombatant();
	if (HolsterHeld >= 0.f && Combatant)
	{
		Combatant->SetHolstered(!Combatant->IsHolstered());
	}
	HolsterHeld = -1.f;
}

void ABCPlayerController::OnNextWeapon()
{
	IBCCombatantInterface* Combatant = GetCombatant();
	if (Combatant && !IsInputBlocked())
	{
		Combatant->CycleWeapon(1);
	}
}

void ABCPlayerController::OnPreviousWeapon()
{
	IBCCombatantInterface* Combatant = GetCombatant();
	if (Combatant && !IsInputBlocked())
	{
		Combatant->CycleWeapon(-1);
	}
}

void ABCPlayerController::PickWeapon(int32 Index)
{
	IBCCombatantInterface* Combatant = GetCombatant();
	if (!Combatant || IsInputBlocked())
	{
		return;
	}
	TArray<FBCLoadoutEntry> Loadout;
	Combatant->GetLoadout(Loadout);
	if (Loadout.IsValidIndex(Index))
	{
		Combatant->SelectWeapon(Loadout[Index].Weapon);
	}
}

void ABCPlayerController::OnHandsUp()
{
	IBCCombatantInterface* Combatant = GetCombatant();
	if (Combatant && !IsInputBlocked())
	{
		Combatant->RequestSurrender(Combatant->GetCondition() != EBCCondition::Surrendered);
	}
}

void ABCPlayerController::OnShoulderSwap()
{
	if (ABCPlayerCameraManager* Camera = GetBCCamera())
	{
		Camera->SwapShoulder();
	}
}

void ABCPlayerController::OnCameraMode()
{
	if (ABCPlayerCameraManager* Camera = GetBCCamera())
	{
		Camera->ToggleFirstPerson();
	}
}

void ABCPlayerController::OnLookBackStart()
{
	if (ABCPlayerCameraManager* Camera = GetBCCamera())
	{
		Camera->SetLookBack(true);
	}
}

void ABCPlayerController::OnLookBackStop()
{
	if (ABCPlayerCameraManager* Camera = GetBCCamera())
	{
		Camera->SetLookBack(false);
	}
}

void ABCPlayerController::OnInteractStart()
{
	if (IsInputBlocked() || !HomeCharacter)
	{
		return;
	}
	if (HomeCharacter->IsDowned())
	{
		GiveUpHeld = 0.f;
		return;
	}
	// A friend on the ground comes before every other use of this key.
	ABCCharacter* Friend = nullptr;
	double Best = FMath::Square(190.0);
	for (TActorIterator<ABCCharacter> It(GetWorld()); It; ++It)
	{
		const double Distance = FVector::DistSquared(It->GetActorLocation(), HomeCharacter->GetActorLocation());
		if (*It != HomeCharacter && It->IsDowned() && It->IsPlayerSide() && Distance < Best)
		{
			Best = Distance;
			Friend = *It;
		}
	}
	if (Friend)
	{
		Reviving = Friend;
		ServerRevive(Friend, true);
	}
}

void ABCPlayerController::OnInteractStop()
{
	GiveUpHeld = -1.f;
	if (Reviving.IsValid())
	{
		ServerRevive(Reviving.Get(), false);
		Reviving.Reset();
	}
}

void ABCPlayerController::OnOrderPartner()
{
	if (IsInputBlocked() || !HomeCharacter)
	{
		return;
	}
	FVector Place = HomeCharacter->GetActorLocation();
	EBCPartnerOrder Order = NextOrder;
	if (bAimHeld)
	{
		// Pointing at a place sends the partner there.
		FVector Origin, Direction;
		HomeCharacter->GetAimRay(Origin, Direction);
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BCOrder), false, HomeCharacter);
		if (GetWorld()->LineTraceSingleByChannel(Hit, Origin, Origin + Direction * 8000.0, ECC_Visibility, Params))
		{
			Place = Hit.ImpactPoint;
			Order = EBCPartnerOrder::GoTo;
		}
	}
	ServerOrderPartner(Order, Place);
	switch (Order)
	{
	case EBCPartnerOrder::Follow: NextOrder = EBCPartnerOrder::Wait; break;
	case EBCPartnerOrder::Wait: NextOrder = EBCPartnerOrder::TakeCover; break;
	case EBCPartnerOrder::TakeCover: NextOrder = EBCPartnerOrder::Fight; break;
	default: NextOrder = EBCPartnerOrder::Follow; break;
	}
}

// ---------------------------------------------------------------- camera for others

void ABCPlayerController::AddCameraRecoil(float Pitch, float Yaw)
{
	if (ABCPlayerCameraManager* Camera = GetBCCamera())
	{
		Camera->AddRecoil(Pitch, Yaw);
	}
}

void ABCPlayerController::AddCameraShake(float Strength)
{
	if (ABCPlayerCameraManager* Camera = GetBCCamera())
	{
		Camera->AddShake(Strength);
	}
}

void ABCPlayerController::SetCameraOverride(AActor* ViewActor, float BlendSeconds)
{
	AActor* Target = ViewActor ? ViewActor : Cast<AActor>(GetPawn());
	if (Target && IsLocalController())
	{
		// The server's own copy would otherwise put the view back.
		bAutoManageActiveCameraTarget = ViewActor == nullptr;
		SetViewTargetWithBlend(Target, FMath::Max(0.f, BlendSeconds), VTBlend_Cubic);
	}
}

bool ABCPlayerController::IsFirstPerson() const
{
	const ABCPlayerCameraManager* Camera = GetBCCamera();
	return Camera && Camera->IsFirstPerson();
}

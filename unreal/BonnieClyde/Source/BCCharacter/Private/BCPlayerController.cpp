#include "BCPlayerController.h"

#include "BCTestMap.h"
#include "BCAppearanceComponent.h"
#include "BCCharacter.h"
#include "BCFall.h"
#include "BCFeel.h"
#include "BCInputSubsystem.h"
#include "BCLog.h"
#include "BCPartyComponent.h"
#include "BCPlayerCameraManager.h"
#include "BCReady.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedPlayerInput.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "InputActionValue.h"
#include "InputKeyEventArgs.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCInteractionInterface.h"
#include "InputCoreTypes.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCMinigamesInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "WorldPartition/WorldPartitionStreamingSource.h"

namespace
{
	TAutoConsoleVariable<float> CVarGuestRange(TEXT("bc.Net.GuestRange"), 0.6f, TEXT("How much of the map the host keeps loaded round each guest, as a part of what a player sees: 0.6 is 360 m. The host only needs the ground, walls and doors there; the guest loads all of it on their own computer. 1: as much as for the host."), ECVF_Default);

	uint8 ToByte(double Degrees)
	{
		return static_cast<uint8>(FMath::RoundToInt32(FRotator::ClampAxis(Degrees) * 256.0 / 360.0) & 255);
	}

	/** What the engine multiplies every step of a mouse with before GetInputMouseDelta (BaseInput.ini, AxisConfig). */
	constexpr float EngineMouseScale = 0.07f;
	/** Seconds: a shorter press of the key for aiming is a tap. */
	constexpr float AimTap = 0.35f;
}

/** Listens before everybody else and takes nothing away. The engine forgets every key when a page opens or closes, and does not ask again what is still held. */
class FBCHeldKeys : public IInputProcessor
{
public:
	/** Each key that is down, and for how many pictures the game has not known of it. */
	TMap<FKey, int32> Down;

	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override
	{
		// Out of the window, or with Cmd held on a Mac, nobody hears that a key is let go.
		if (!SlateApp.IsActive() || SlateApp.GetModifierKeys().IsCommandDown() || SlateApp.GetModifierKeys().IsControlDown())
		{
			Down.Reset();
		}
	}
	virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override
	{
		Down.FindOrAdd(InKeyEvent.GetKey());
		return false;
	}
	virtual bool HandleKeyUpEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override
	{
		Down.Remove(InKeyEvent.GetKey());
		return false;
	}
	virtual bool HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
	{
		Down.FindOrAdd(MouseEvent.GetEffectingButton());
		return false;
	}
	virtual bool HandleMouseButtonDoubleClickEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
	{
		Down.FindOrAdd(MouseEvent.GetEffectingButton());
		return false;
	}
	virtual bool HandleMouseButtonUpEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
	{
		Down.Remove(MouseEvent.GetEffectingButton());
		return false;
	}
	virtual const TCHAR* GetDebugName() const override { return TEXT("BCHeldKeys"); }
};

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
		if (FSlateApplication::IsInitialized())
		{
			HeldKeys = MakeShared<FBCHeldKeys>();
			FSlateApplication::Get().RegisterInputPreProcessor(HeldKeys);
		}
		AnswerReady();
	}
	else if (HasAuthority())
	{
		ApplyGuestRange();
		// So that the switch also works in a running game.
		FTimerHandle Again;
		GetWorldTimerManager().SetTimer(Again, this, &ABCPlayerController::ApplyGuestRange, 1.f, true);
	}
}

void ABCPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HeldKeys.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(HeldKeys);
	}
	HeldKeys.Reset();
	Super::EndPlay(EndPlayReason);
}

void ABCPlayerController::ApplyGuestRange()
{
	const float Share = FMath::Clamp(CVarGuestRange.GetValueOnGameThread(), 0.35f, 1.f);
	if (StreamingSourceShapes.Num() == 1 && StreamingSourceShapes[0].LoadingRangeScale == Share)
	{
		return;
	}
	FStreamingSourceShape Shape;
	Shape.bUseGridLoadingRange = true;
	Shape.LoadingRangeScale = Share;
	StreamingSourceShapes.Reset();
	StreamingSourceShapes.Add(Shape);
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

bool ABCPlayerController::SpendRequest()
{
	const double Now = GetWorld()->GetTimeSeconds();
	RequestBudget = FMath::Min(6.f, RequestBudget + static_cast<float>(Now - RequestTime) * 3.f);
	RequestTime = Now;
	if (RequestBudget < 1.f)
	{
		return false;
	}
	RequestBudget -= 1.f;
	return true;
}

void ABCPlayerController::ServerGroundReady_Implementation(FVector_NetQuantize At)
{
	if (HomeCharacter)
	{
		HomeCharacter->ConfirmGround(At);
	}
}

void ABCPlayerController::RequestCast(FName CastId)
{
	ServerRequestCast(CastId);
}

void ABCPlayerController::ServerRequestCast_Implementation(FName CastId)
{
	UBCPartyComponent* Party = UBCPartyComponent::Get(this);
	if (Party && SpendRequest())
	{
		Party->ChangeCast(this, CastId);
	}
}

void ABCPlayerController::RequestSwitchCharacter()
{
	ServerSwitchCharacter();
}

void ABCPlayerController::OnSwitchCharacter()
{
	// Not in cutscenes, menus and the like.
	if (!IsInputBlocked())
	{
		RequestSwitchCharacter();
	}
}

void ABCPlayerController::ChangeForStory(FName CastId, bool bPartner)
{
	UBCPartyComponent* Party = HasAuthority() ? UBCPartyComponent::Get(this) : nullptr;
	if (!Party)
	{
		return;
	}
	if (bPartner)
	{
		Party->SwitchToPartner(this, true);
	}
	else
	{
		Party->ChangeCast(this, CastId, true);
	}
}

void ABCPlayerController::ClientTell_Implementation(const FString& Text)
{
	if (UBCUIServiceBase* UI = UBCUIServiceBase::Get(this))
	{
		UI->ShowToast(Text, EBCUITone::Bad, NAME_None, TEXT("switch"));
	}
}

void ABCPlayerController::ServerSwitchCharacter_Implementation()
{
	UBCPartyComponent* Party = UBCPartyComponent::Get(this);
	if (Party && SpendRequest())
	{
		Party->SwitchToPartner(this);
	}
}

void ABCPlayerController::ServerOrderPartner_Implementation(EBCPartnerOrder Order, FVector_NetQuantize Place)
{
	UBCPartyComponent* Party = UBCPartyComponent::Get(this);
	if (Party && HomeCharacter && SpendRequest() && Order <= EBCPartnerOrder::GoTo && FVector::DistSquared(Place, HomeCharacter->GetActorLocation()) < FMath::Square(20000.0))
	{
		Party->OrderPartner(HomeCharacter, Order, Place);
	}
}

void ABCPlayerController::ServerGiveUp_Implementation()
{
	if (HomeCharacter)
	{
		HomeCharacter->GiveUp();
	}
}

void ABCPlayerController::ServerLetGo_Implementation()
{
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	if (HomeCharacter && !HomeCharacter->IsHidden() && SpendRequest() && (!Law || Law->GetCustody(PlayerState) != EBCCustody::Held))
	{
		HomeCharacter->LetGo();
	}
}

void ABCPlayerController::WatchStuck(float DeltaTime)
{
	if (!IsLocalController() || !GetWorld() || GetWorld()->IsPaused())
	{
		return;
	}
	const float Passed = FMath::Min(DeltaTime, 0.1f);
	bool bAlive = false;
	FString Names;
	for (TPair<FName, float>& Block : InputBlocks)
	{
		Block.Value += Passed;
		bAlive |= Block.Value < 1.f;
		Names += Block.Key.ToString() + TEXT(" ");
	}
	const IBCCombatantInterface* Combatant = GetCombatant();
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	// Whoever fishes or takes a photograph stands still for as long as they like, with the keys free.
	const IBCMinigameService* Games = IBCMinigameService::Get(this);
	// Whoever is held behind the picture until the town is there is let go by ABCCharacter::TickGroundHold, which has its own longest time.
	const bool bReason = !HomeCharacter || HomeCharacter->IsHeldForGround() || (Games && Games->FindSessionOf(PlayerState)) || HomeCharacter->IsHidden() || !Combatant || Combatant->GetCondition() != EBCCondition::Able || Combatant->IsBeingHeld()
		|| (Law && Law->GetCustody(PlayerState) == EBCCustody::Held);
	const FString Body = bReason ? FString() : HomeCharacter->WhatHolds();
	StuckFor = !bAlive && (InputBlocks.Num() > 0 || !Body.IsEmpty()) ? StuckFor + Passed : 0.f;
	if (StuckFor < 10.f)
	{
		return;
	}
	StuckFor = 0.f;
	UE_LOG(LogBC, Warning, TEXT("Stuck: nothing moved for 10 s. The keys were held by: %s. The body was held by: %s. Let go."), Names.IsEmpty() ? TEXT("nobody") : *Names, Body.IsEmpty() ? TEXT("nobody") : *Body);
	InputBlocks.Reset();
	if (!Body.IsEmpty())
	{
		SetCameraOverride(nullptr, 0.3f);
		HomeCharacter->LetGo();
		if (!HasAuthority())
		{
			ServerLetGo();
		}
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
		BCReady::Silent(TEXT("keys of the player"), TEXT("No Enhanced Input component or no list of keys: nobody can walk, look or shoot."));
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
	Bind(BCInput::Crouch, &ThisPlayer::OnCrouch, &ThisPlayer::OnCrouchStop);
	Bind(BCInput::Jump, &ThisPlayer::OnJump, &ThisPlayer::OnJumpStop);
	Bind(BCInput::Cover, &ThisPlayer::OnCover, nullptr);
	Bind(BCInput::Handbrake, &ThisPlayer::OnHandbrakeStart, &ThisPlayer::OnHandbrakeStop);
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
	Bind(BCInput::Special, &ThisPlayer::OnSpecial, nullptr);
	Bind(BCInput::SwitchCharacter, &ThisPlayer::OnSwitchCharacter, nullptr);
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
		// Left over when the last world ended in the middle of a scene.
		Keys->SetContextActive(Local, BCInput::ContextScene, false);
		// The keys of a scene come before all others: left over, they would take E, Q and Enter away for good.
		Keys->SetContextActive(Local, BCInput::ContextMenu, false);
	}
	else if (bInCar == bVehicleContext)
	{
		return;
	}
	bVehicleContext = bInCar;
	bAimHeld = bAimHeld && !bAimToggles;
	Keys->SetContextActive(Local, BCInput::ContextFoot, !bInCar);
	Keys->SetContextActive(Local, BCInput::ContextVehicle, bInCar);
	bWalking = bSprintHeld = false;
}

void ABCPlayerController::WatchContexts(float DeltaTime)
{
	ContextWait -= DeltaTime;
	if (ContextWait > 0.f)
	{
		return;
	}
	ContextWait = 1.f;
	const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(this);
	const ULocalPlayer* Local = GetLocalPlayer();
	if (!Keys || !Local || !bContextsReady)
	{
		return;
	}
	// Nobody ever turns these off.
	Keys->SetContextActive(Local, BCInput::ContextCommon, true);
	const IBCMinigameService* Games = IBCMinigameService::Get(this);
	const FName Needed = bVehicleContext ? BCInput::ContextVehicle : BCInput::ContextFoot;
	// A scene has keys of its own, and whoever fishes or takes a photograph has neither feet nor a gun.
	const bool bOthers = IsInputBlocked() || (Games && Games->FindSessionOf(PlayerState)) || Keys->IsContextActive(Local, BCInput::ContextMenu) || Keys->IsContextActive(Local, BCInput::ContextScene);
	const bool bWhole = Keys->IsContextActive(Local, Needed) && Keys->IsContextActive(Local, BCInput::ContextWeapon);
	KeysGone = bOthers || bWhole ? 0.f : KeysGone + 1.f;
	if (KeysGone > 2.f)
	{
		KeysGone = 0.f;
		UE_LOG(LogBC, Warning, TEXT("Keys: those for %s or for the gun were off and nobody had a reason. Turned on again."), *Needed.ToString());
		Keys->SetContextActive(Local, Needed, true);
		Keys->SetContextActive(Local, BCInput::ContextWeapon, true);
	}
}

void ABCPlayerController::AnswerReady()
{
	BCReady::Watch(TEXT("keys bound"), this, [this](FString& Words)
	{
		const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(this);
		if (!Keys)
		{
			Words = TEXT("there is no list of keys");
			return BCReady::EAnswer::No;
		}
		return Keys->Check(this, Words);
	});
	BCReady::Watch(TEXT("body"), this, [this](FString& Words)
	{
		if (!HomeCharacter)
		{
			Words = TEXT("the player has nobody");
			return BCReady::EAnswer::No;
		}
		const USkeletalMeshComponent* Mesh = HomeCharacter->GetMesh();
		const UBCAppearanceComponent* Clothes = HomeCharacter->GetAppearance();
		const bool bMesh = Mesh && Mesh->GetSkeletalMeshAsset();
		const bool bMoves = bMesh && Mesh->GetAnimInstance() && Clothes && Clothes->GetAnimSet();
		const bool bFalls = bMesh && BCFall::IsWhole(Mesh->GetPhysicsAsset());
		Words = FString::Printf(TEXT("%s, model %s, movements %s, physics %s"), *HomeCharacter->GetName(), bMesh ? TEXT("there") : TEXT("missing"), bMoves ? TEXT("there") : TEXT("missing"), bFalls ? TEXT("there") : TEXT("missing"));
		return bMesh && bMoves && bFalls ? BCReady::EAnswer::Yes : BCReady::EAnswer::No;
	});
	BCReady::Watch(TEXT("camera"), this, [this](FString& Words)
	{
		if (!HomeCharacter || !PlayerCameraManager)
		{
			Words = PlayerCameraManager ? TEXT("there is nobody to look at") : TEXT("there is no camera");
			return BCReady::EAnswer::No;
		}
		const double Away = FVector::Dist(PlayerCameraManager->GetCameraLocation(), HomeCharacter->GetActorLocation());
		Words = FString::Printf(TEXT("%.1f m from the player%s"), Away * 0.01, IsInputBlocked() ? TEXT(", during a scene or a page") : TEXT(""));
		return Away < 1500.0 ? BCReady::EAnswer::Yes : IsInputBlocked() ? BCReady::EAnswer::NotNow : BCReady::EAnswer::No;
	});
}

void ABCPlayerController::SetInputBlocked(FName Source, bool bBlocked)
{
	if (float* Silent = bBlocked ? InputBlocks.Find(Source) : nullptr)
	{
		*Silent = 0.f;
		return;
	}
	if (bBlocked)
	{
		InputBlocks.Add(Source, 0.f);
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

bool ABCPlayerController::InputKey(const FInputKeyEventArgs& Params)
{
	// Only pages keep what they use to themselves. The wheel, scenes and the games at a table read the same keys from here: the last click of one must not become a shot.
	static const FName PageSource(TEXT("UI"));
	bool bOthers = false;
	for (const TPair<FName, float>& Pair : InputBlocks)
	{
		bOthers |= Pair.Key != PageSource;
	}
	if (Params.Event == IE_Pressed && !bOthers && (IsInputBlocked() || (GetWorld() && GetWorld()->IsPaused())))
	{
		// A click beside a question is passed on by its page, and while one takes a picture the keys belong to the camera: no shot may come of either.
		const UBCUIServiceBase* Screen = UBCUIServiceBase::Get(this);
		const EBCUIPage Page = Screen ? Screen->GetPage() : EBCUIPage::None;
		const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(this);
		const bool bShot = Keys && (Keys->GetKey(BCInput::Fire, false) == Params.Key || Keys->GetKey(BCInput::Fire, true) == Params.Key);
		if (Page != EBCUIPage::Photo && !(bShot && Page == EBCUIPage::Choice))
		{
			EarlyKeys.Add(Params.Key, FPlatformTime::Seconds());
		}
	}
	return Super::InputKey(Params);
}

void ABCPlayerController::PressAgain()
{
	const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(this);
	if (!HeldKeys.IsValid() || !Keys)
	{
		return;
	}
	// Only what one holds. A shot, a jump or a door is a press of its own: nothing that was meant for a page may fire.
	static const FName OnFoot[] = { TEXT("Aim"), TEXT("Aim.Key"), TEXT("Sprint"), TEXT("Walk"), TEXT("Move.Forward"), TEXT("Move.Back"), TEXT("Move.Left"), TEXT("Move.Right") };
	// Not the handbrake: Space and A close pages, and beside the driver they shoot (OnHandbrakeStart).
	static const FName AtWheel[] = { TEXT("Aim"), TEXT("Aim.Key"), TEXT("Throttle"), TEXT("Brake"), TEXT("Steer.Left"), TEXT("Steer.Right") };
	const TConstArrayView<FName> Wanted = bVehicleContext ? TConstArrayView<FName>(AtWheel) : TConstArrayView<FName>(OnFoot);
	const bool bOpen = !IsInputBlocked() && GetWorld() && !GetWorld()->IsPaused();
	for (TPair<FKey, int32>& Pair : HeldKeys->Down)
	{
		const FKey Key = Pair.Key;
		Pair.Value = bOpen && Key.IsValid() && !IsInputKeyDown(Key) ? Pair.Value + 1 : 0;
		// Three pictures: the ordinary way comes first.
		if (Pair.Value > 3 && Wanted.ContainsByPredicate([Keys, &Key](FName Name) { return Keys->GetKey(Name, false) == Key || Keys->GetKey(Name, true) == Key; }))
		{
			Pair.Value = 0;
			Super::InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Pressed, 1.f));
		}
	}
}

void ABCPlayerController::HearEarlyKeys()
{
	const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(this);
	IBCPromptInterface* Hands = BCInteract::Find<IBCPromptInterface>(this);
	const auto Is = [Keys](const FKey& Key, FName Action) { return Keys && (Keys->GetKey(Action, false) == Key || Keys->GetKey(Action, true) == Key); };
	for (int32 Index = LateKeys.Num() - 1; Index >= 0; --Index)
	{
		const FKey Key = LateKeys[Index];
		if (IsInputKeyDown(Key))
		{
			continue;
		}
		// Nobody else hears that they are let go: the actions never began.
		LateKeys.RemoveAt(Index);
		if (Is(Key, BCInput::Aim))
		{
			OnAimStop();
		}
		if (Is(Key, BCInput::Fire))
		{
			OnFireStop();
		}
		if (Hands && Is(Key, BCInput::Interact))
		{
			Hands->ReleaseLate();
		}
	}
	if (IsInputBlocked())
	{
		OpenPictures = 0;
		return;
	}
	const double Now = FPlatformTime::Seconds();
	OpenSince = OpenPictures == 0 ? Now : OpenSince;
	// Two pictures for the ordinary way: what it has heard by then is not done twice.
	if (++OpenPictures < 3 || EarlyKeys.IsEmpty())
	{
		return;
	}
	for (auto It = EarlyKeys.CreateIterator(); It; ++It)
	{
		const FKey Key = It.Key();
		const bool bDown = IsInputKeyDown(Key);
		if (!bDown && OpenSince - It.Value() > 0.3)
		{
			It.RemoveCurrent();
			continue;
		}
		if (Is(Key, BCInput::Aim) && bDown && !bAimHeld)
		{
			OnAimStart();
			LateKeys.AddUnique(Key);
		}
		if (Is(Key, BCInput::Fire) && !bFireHeld && FireHeard < OpenSince)
		{
			OnFireStart();
			if (bDown)
			{
				LateKeys.AddUnique(Key);
			}
			else
			{
				OnFireStop();
			}
		}
		if (Hands && Is(Key, BCInput::Interact))
		{
			if (!Hands->PressLate(bDown) && Now - OpenSince < 0.5)
			{
				// What stands in front of the player is looked for a few times a second.
				continue;
			}
			if (bDown)
			{
				LateKeys.AddUnique(Key);
			}
		}
		It.RemoveCurrent();
	}
}

void ABCPlayerController::PlayerTick(float DeltaTime)
{
	UpdateContexts();
	WatchContexts(DeltaTime);
	WatchStuck(DeltaTime);
	ReadSettings(DeltaTime);
	if (!bLookedThisFrame)
	{
		StickHeld = 0.f;
		if (IBCCombatantInterface* Combatant = bAimHeld && bStickLooks && !IsInputBlocked() ? GetCombatant() : nullptr)
		{
			// The thumb rests: only when the gun comes up, or while walking sideways round somebody, does the view lean a little.
			RotationInput += Combatant->ApplyAimAssist(FRotator::ZeroRotator, FMath::Min(DeltaTime, 0.05f));
		}
	}
	bLookedThisFrame = false;
	Super::PlayerTick(DeltaTime);

	HearEarlyKeys();
	PressAgain();
	BindCombat();
	WatchClickAim(DeltaTime);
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
		if (HolsterHeld > 0.5f && HomeCharacter && !BCTestMap::IsLeftOut(GetWorld(), TEXT("mask")))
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
}

void ABCPlayerController::ReadSettings(float DeltaTime)
{
	SettingsTimer -= DeltaTime;
	const UBCUIServiceBase* UI = SettingsTimer <= 0.f ? UBCUIServiceBase::Get(this) : nullptr;
	if (!UI)
	{
		return;
	}
	SettingsTimer = 0.5f;
	MouseShare = UI->GetSetting(TEXT("camera.sensitivity"), 100.f) * 0.01f;
	StickShare = UI->GetSetting(TEXT("camera.sensitivity_pad"), 100.f) * 0.01f;
	AimShare = UI->GetSetting(TEXT("camera.sensitivity_aim"), 100.f) * 0.01f;
	ShakeShare = UI->GetSetting(TEXT("camera.shake"), 100.f) * 0.01f;
	bInvertSetting = UI->GetSetting(TEXT("camera.invert"), 0.f) > 0.5f;
	bSprintToggles = UI->GetSetting(TEXT("input.sprint_toggle"), 0.f) > 0.5f;
	bAimToggles = UI->GetSetting(TEXT("input.aim_toggle"), 0.f) > 0.5f;
	bCrouchToggles = UI->GetSetting(TEXT("input.crouch_toggle"), 1.f) > 0.5f;
	bOneHand = FMath::RoundToInt32(UI->GetSetting(TEXT("input.play"), 0.f)) == 1;
	bMouseNow = UI->GetSetting(TEXT("input.mouse_now"), 0.f) > 0.5f;
	if (ABCPlayerCameraManager* Camera = GetBCCamera())
	{
		// 75 on that page is the lens this game was made for.
		Camera->SetFovOffset(UI->GetSetting(TEXT("camera.fov"), 75.f) - 75.f);
		Camera->SetDistanceShare(UI->GetSetting(TEXT("camera.distance"), 100.f) * 0.01f);
	}
}

void ABCPlayerController::ServerHelpless_Implementation(EBCHelplessAct Act, FVector_NetQuantizeNormal Direction)
{
	// Letting go is always heard, or the hand would stay on the wound.
	if (!HomeCharacter || (Act != EBCHelplessAct::LetGo && !SpendRequest()))
	{
		return;
	}
	switch (Act)
	{
	case EBCHelplessAct::Press: HomeCharacter->PressWound(true); break;
	case EBCHelplessAct::LetGo: HomeCharacter->PressWound(false); break;
	case EBCHelplessAct::Call: HomeCharacter->CallOut(); break;
	case EBCHelplessAct::Point: HomeCharacter->PointOut(Direction); break;
	case EBCHelplessAct::Toss: HomeCharacter->TossToFriend(Direction); break;
	default: break;
	}
}

bool ABCPlayerController::AskHelpless(EBCHelplessAct Act)
{
	if (IsInputBlocked() || !HomeCharacter || !HomeCharacter->IsDowned())
	{
		return false;
	}
	if (!BCTestMap::IsTownGame(GetWorld()))
	{
		ServerHelpless(Act, FVector_NetQuantizeNormal(GetControlRotation().Vector()));
	}
	// In Grapevine the key does nothing here: a friend comes, or one gives up.
	return true;
}

void ABCPlayerController::ServerSpecial_Implementation()
{
	if (HomeCharacter && SpendRequest())
	{
		HomeCharacter->UseSpecial();
	}
}

void ABCPlayerController::UpdateIntent()
{
	if (!HomeCharacter)
	{
		return;
	}
	const bool bFree = !IsInputBlocked() && HomeCharacter->GetCondition() == EBCCondition::Able;
	if (bAimToggles && HomeCharacter->GetCondition() != EBCCondition::Able)
	{
		// Nobody stands up again with the gun raised.
		bAimHeld = false;
	}
	IBCCombatantInterface* Combatant = GetCombatant();
	// Read from the weapon and not from the replicated stance, which is a round trip late.
	const EBCHoldStance Held = Combatant ? ABCCharacter::StanceOf(Combatant->GetEquipped()) : EBCHoldStance::None;
	const bool bArmed = Held != EBCHoldStance::None && Held != EBCHoldStance::Melee && HomeCharacter->GetHoldStance() != EBCHoldStance::Carry;
	const bool bGunReady = bArmed && !Combatant->IsHolstered();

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
	// Aiming with the gun put away draws it: combat does that in SetAiming, and a tap on the trigger does the same in SetTrigger.
	const bool bSendAim = bFree && bArmed && bAimHeld;
	if (bSendAim != bAimSent)
	{
		bAimSent = bSendAim;
		AimAskedAt = GetWorld()->GetTimeSeconds();
		Combatant->SetAiming(bSendAim);
	}
	else if (bSendAim && !Combatant->IsAimingWeapon() && !Combatant->IsHolstered() && GetWorld()->GetTimeSeconds() - AimAskedAt > 0.2)
	{
		// Pressed while a blow still made them stagger: combat refused it, and the camera aimed without the gun.
		AimAskedAt = GetWorld()->GetTimeSeconds();
		Combatant->SetAiming(true);
	}
	const bool bBlock = bFree && !bArmed && bAimHeld;
	if (bBlock != bBlockSent)
	{
		bBlockSent = bBlock;
		Combatant->SetBlocking(bBlock);
	}
	// Somebody who bleeds still fires a pistol that is in the hand; combat decides about the rest.
	const bool bLying = !IsInputBlocked() && HomeCharacter->IsDowned() && Held == EBCHoldStance::Pistol && !Combatant->IsHolstered();
	// At the wheel, with the gun put away, a click is the horn: UBCVehicleUserComponent. Whoever wants to shoot from there aims first.
	const FBCSeat& Chair = HomeCharacter->GetSeat();
	const bool bHorn = Cast<IBCVehicleInterface>(Chair.Vehicle.Get()) && Chair.Index == 0 && (!bArmed || Combatant->IsHolstered()) && !bAimHeld;
	const bool bFire = (bFree || bLying) && !bHorn && (bFireHeld || bFireTapped);
	const bool bAgain = bFireTapped && bFireSent && bFire && bArmed;
	bFireTapped = false;
	if (bAgain)
	{
		// Let go and pressed again within one frame: a click of its own.
		Combatant->SetTrigger(false);
		Combatant->SetTrigger(true);
	}
	if (bFire != bFireSent)
	{
		bFireSent = bFire;
		if (!bArmed && bFire)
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
	SeatViewAge += SeatViewTimer;
	SeatViewTimer = 0.f;
	const FRotator View = GetControlRotation();
	const uint8 Yaw = ToByte(View.Yaw);
	const uint8 Pitch = ToByte(View.Pitch);
	// Once a second also without a change: the last one may have been lost.
	if (Yaw != SentViewYaw || Pitch != SentViewPitch || SeatViewAge > 1.f)
	{
		SeatViewAge = 0.f;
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
	// An arrest in the small game ends after five seconds before the jail (FBCLawCustody): black around that jump, or the street changes in one picture.
	const IBCLawInterface* Law = BCTestMap::IsTownGame(GetWorld()) ? IBCLawInterface::Get(GetWorld()) : nullptr;
	const bool bCuffed = Law && PlayerState && Law->GetCustody(PlayerState) == EBCCustody::Held;
	CuffedFor = bCuffed ? CuffedFor + FMath::Min(GetWorld()->GetDeltaSeconds(), 0.1f) : 0.f;
	// With an officer who takes hold of them it is over sooner: dark as soon as the handcuffs have clicked.
	const bool bJail = CuffedFor > (HomeCharacter->IsBeingArrested() ? 2.6f : 4.4f);
	const bool bWant = HomeCharacter->GetCondition() == EBCCondition::Dead || HomeCharacter->IsHeldForGround() || bJail;
	if (bWant != bFaded)
	{
		bFaded = bWant;
		if (bWant)
		{
			PlayerCameraManager->StartCameraFade(HomeCharacter->IsHeldForGround() ? 1.f : 0.f, 1.f, HomeCharacter->IsHeldForGround() ? 0.1f : bJail ? 0.4f : BCTestMap::IsTownGame(GetWorld()) ? 1.5f : 3.f, FLinearColor(0.012f, 0.009f, 0.006f), false, true);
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
	// The jolt comes from the combat module, once.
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
	if (!Input.IsNearlyZero())
	{
		HomeCharacter->EndStep();
	}
	const FRotationMatrix Frame(FRotator(0.f, GetControlRotation().Yaw, 0.f));
	if (HomeCharacter->GetCarAhead() || (HomeCharacter->GetBoard().bActive && !HomeCharacter->GetBoard().bLeaving))
	{
		// A key that was still down when it began says nothing until it is let go: whoever runs past the door, or is led round the car, would call it off without wanting to.
		const double Now = GetWorld()->GetTimeSeconds();
		if (Now - PushBeforeAt < FMath::Max(0.2, 2.5 * GetWorld()->GetDeltaSeconds()) && FVector2D::DotProduct(Input.GetSafeNormal(), PushBefore) > 0.7)
		{
			PushBeforeAt = Now;
			return;
		}
		// They walk to the door by themselves. Only a new push away from the car says something.
		UBCVehicleServiceBase* Cars = HomeCharacter->IsLeavingCar(Frame.GetUnitAxis(EAxis::X) * Input.Y + Frame.GetUnitAxis(EAxis::Y) * Input.X) ? UBCVehicleServiceBase::Get(this) : nullptr;
		if (Cars)
		{
			Cars->RequestBreakOff();
		}
		return;
	}
	if (!Input.IsNearlyZero())
	{
		PushBefore = Input.GetSafeNormal();
		PushBeforeAt = GetWorld()->GetTimeSeconds();
	}
	// Walking is a third of a run, whichever device asks for it.
	const FBCPlayStyle& Style = HomeCharacter->GetStyle();
	const float Scale = bWalking && !HomeCharacter->bIsCrouched ? Style.Walk / FMath::Max(1.f, Style.Run) : 1.f;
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
	// A hitch does not turn the view by a quarter.
	const float DeltaTime = FMath::Min(GetWorld()->GetDeltaSeconds(), 0.05f);
	const float Zoom = (Camera ? Camera->GetZoomFactor() : 1.f) * (bAimHeld ? AimShare : 1.f);
	const bool bStick = FMath::Abs(GetInputAnalogKeyState(EKeys::Gamepad_RightX)) > 0.1f || FMath::Abs(GetInputAnalogKeyState(EKeys::Gamepad_RightY)) > 0.1f;
	FRotator Turn = FRotator::ZeroRotator;
	const float Upright = bInvertPitch != bInvertSetting ? -1.f : 1.f;
	bLookedThisFrame = true;
	bStickLooks = bStick;
	if (bStick)
	{
		// Finer near the middle
		const FVector2D Curved = Input * FMath::Min(1.0, Input.Size());
		// Held right over, it gathers speed for a third of a second: turning round without losing the fine middle.
		StickHeld = Input.Size() > 0.92 && !bAimHeld ? FMath::Min(1.f, StickHeld + DeltaTime / 0.35f) : 0.f;
		const float Speed = StickSensitivity * StickShare * BCFeel::Get(BCFeel::Stick) * (1.f + 0.45f * StickHeld) * DeltaTime * Zoom;
		Turn.Yaw = Curved.X * Speed;
		Turn.Pitch = Curved.Y * Speed * 0.62f * Upright;
		if (IBCCombatantInterface* Combatant = bAimHeld ? GetCombatant() : nullptr)
		{
			Turn = Combatant->ApplyAimAssist(Turn, DeltaTime);
		}
	}
	else
	{
		// Straight from the mouse: what an action hands on has been through the engine's own scale in some versions and not in others.
		float CountX = 0.f;
		float CountY = 0.f;
		GetInputMouseDelta(CountX, CountY);
		// A finger has eight centimetres where a mouse has a table: twice as far for the same way.
		const float Degrees = (bOneHand && !bMouseNow ? 2.f : 1.f) * MouseSensitivity * MouseShare * BCFeel::Get(BCFeel::Mouse) * Zoom / EngineMouseScale;
		// A quick swipe goes further, so that one turns round without lifting the finger three times. Slow ones, and aiming, stay exact.
		const float Swipe = FVector2f(CountX, CountY).Size() / (EngineMouseScale * FMath::Max(DeltaTime, 0.004f));
		const float Swift = bOneHand && !bMouseNow && !bAimHeld ? FMath::GetMappedRangeValueClamped(FVector2f(1000.f, 3500.f), FVector2f(1.f, 1.6f), Swipe) : 1.f;
		Turn.Yaw = CountX * Degrees * Swift;
		Turn.Pitch = CountY * Degrees * Upright;
		// The arrow keys: slowly at first, so that a tap moves the sights by a little.
		const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(this);
		const auto Held = [this, Keys](const TCHAR* Binding)
		{
			const FKey Key = Keys ? Keys->GetKey(Binding, false) : FKey();
			return Key.IsValid() && IsInputKeyDown(Key) ? 1.f : 0.f;
		};
		const FVector2D Arrows(Held(TEXT("Look.Right")) - Held(TEXT("Look.Left")), Held(TEXT("Look.Up")) - Held(TEXT("Look.Down")));
		if (!Arrows.IsZero())
		{
			StickHeld = FMath::Min(1.f, StickHeld + DeltaTime / 0.45f);
			const float Speed = StickSensitivity * StickShare * BCFeel::Get(BCFeel::Stick) * FMath::Lerp(0.18f, 0.75f, StickHeld) * DeltaTime * Zoom;
			Turn.Yaw += Arrows.X * Speed;
			Turn.Pitch += Arrows.Y * Speed * 0.6f * Upright;
		}
		if (IBCCombatantInterface* Combatant = bOneHand && !bMouseNow && bAimHeld ? GetCombatant() : nullptr)
		{
			// The same help as with a gamepad, and no more.
			bStickLooks = true;
			Turn = Combatant->ApplyAimAssist(Turn, DeltaTime);
		}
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
	Movement->bWantsToCrouch = !bCrouchToggles || !Movement->bWantsToCrouch;
}

void ABCPlayerController::OnCrouchStop()
{
	if (!bCrouchToggles && HomeCharacter)
	{
		HomeCharacter->GetBCMovement()->bWantsToCrouch = false;
	}
}

void ABCPlayerController::OnAimStart()
{
	const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(this);
	const FKey Trigger = Keys ? Keys->GetKey(BCInput::Aim, true) : FKey();
	bPadAims = bOneHand && Trigger.IsValid() && IsInputKeyDown(Trigger);
	// Raised by a shot: the key keeps it up.
	const bool bWas = bAimHeld && !bClickAims;
	bAimHeld = bPadAims || !bAimToggles || !bWas;
	bClickAims = false;
	AimDown = bOneHand ? 0.f : -1.f;
	bAimTurnedOff = bWas && !bAimHeld;
}

void ABCPlayerController::OnAimStop()
{
	// The right button of a mouse is held, F and two fingers are tapped. Both work, without a choice.
	const bool bWasHeld = AimDown > AimTap;
	bAimHeld = bAimToggles && !bPadAims && !bWasHeld && bAimHeld;
	bPadAims = false;
	AimDown = -1.f;
}

bool ABCPlayerController::IsListening() const
{
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
	return Missions && Missions->IsListening(PlayerState);
}

void ABCPlayerController::OnFireStart()
{
	const IBCCombatantInterface* Arms = IBCCombatantInterface::Get(HomeCharacter);
	if (Arms && Arms->IsHolstered() && IsListening())
	{
		// Otherwise "next line" would be a blow in the face of whoever is speaking.
		return;
	}
	FireHeard = FPlatformTime::Seconds();
	AimByShooting();
	bFireHeld = bFireTapped = true;
}

void ABCPlayerController::AimByShooting()
{
	const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(this);
	const FKey Trigger = Keys ? Keys->GetKey(BCInput::Fire, true) : FKey();
	const IBCCombatantInterface* Arms = GetCombatant();
	if (!bOneHand || bAimHeld || IsInputBlocked() || !Arms || Arms->IsHolstered() || (Trigger.IsValid() && IsInputKeyDown(Trigger)))
	{
		return;
	}
	// Whoever is aimed at puts their hands up: only for a click that also fires.
	TArray<FBCLoadoutEntry> Loadout;
	Arms->GetLoadout(Loadout);
	const FName Gun = Arms->GetEquipped();
	const FBCLoadoutEntry* Mine = Loadout.FindByPredicate([Gun](const FBCLoadoutEntry& Entry) { return Entry.Weapon == Gun; });
	const EBCHoldStance Stance = ABCCharacter::StanceOf(Gun);
	if ((Stance == EBCHoldStance::Pistol || Stance == EBCHoldStance::LongGun) && Mine && Mine->Clip > 0 && Arms->GetSight() != EBCSight::Spared)
	{
		bAimHeld = bClickAims = true;
		ClickAimLeft = 1.5f;
	}
}

void ABCPlayerController::WatchClickAim(float DeltaTime)
{
	if (AimDown >= 0.f)
	{
		AimDown += DeltaTime;
		if (bAimTurnedOff && AimDown > AimTap)
		{
			bAimTurnedOff = false;
			bAimHeld = true;
		}
	}
	if (!bClickAims)
	{
		return;
	}
	ClickAimLeft = bFireHeld ? 1.5f : ClickAimLeft - DeltaTime;
	if (!bAimHeld || ClickAimLeft <= 0.f)
	{
		bAimHeld = bClickAims = false;
	}
}

bool ABCPlayerController::ShootWithSpace()
{
	// While only a click holds the gun up, Space still jumps.
	if (!bOneHand || bPadAims || !bAimHeld || bClickAims || IsInputBlocked())
	{
		return false;
	}
	bSpaceShoots = bFireHeld = true;
	return true;
}

void ABCPlayerController::OnHandbrakeStart()
{
	// Whoever drives needs the brake. The others have nothing to do with it.
	if (HomeCharacter && HomeCharacter->GetSeat().Vehicle && HomeCharacter->GetSeat().Index > 0)
	{
		ShootWithSpace();
	}
}

void ABCPlayerController::OnHandbrakeStop()
{
	if (bSpaceShoots)
	{
		bSpaceShoots = bFireHeld = false;
	}
}

void ABCPlayerController::OnJumpStop()
{
	OnHandbrakeStop();
	if (bPressing)
	{
		bPressing = false;
		ServerHelpless(EBCHelplessAct::LetGo, FVector_NetQuantizeNormal(FVector::ForwardVector));
	}
}

void ABCPlayerController::OnJump()
{
	if (AskHelpless(EBCHelplessAct::Press))
	{
		bPressing = true;
		return;
	}
	if (IBCCombatantInterface* Combatant = GetCombatant(); Combatant && !IsInputBlocked() && Combatant->GetCondition() == EBCCondition::Surrendered)
	{
		// The way out of raised hands for everybody, however they went up.
		Combatant->RequestSurrender(false);
		return;
	}
	if (ShootWithSpace())
	{
		return;
	}
	if (!IsInputBlocked() && !IsListening() && HomeCharacter && GetPawn() == HomeCharacter)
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
	if (AskHelpless(EBCHelplessAct::Call))
	{
		return;
	}
	IBCCombatantInterface* Combatant = GetCombatant();
	if (!Combatant || IsInputBlocked())
	{
		return;
	}
	if (BCTestMap::IsLeftOut(GetWorld(), TEXT("grab")))
	{
		// One key, one blow, at once.
		Combatant->RequestMelee(false);
		return;
	}
	if (bAimHeld && !BCTestMap::IsLeftOut(GetWorld(), TEXT("hostage")))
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
	if (AskHelpless(EBCHelplessAct::Toss))
	{
		return;
	}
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
	TellKey(TEXT("You have nothing to throw."));
}

void ABCPlayerController::TellKey(const TCHAR* Text)
{
	if (UBCUIServiceBase* UI = UBCUIServiceBase::Get(this))
	{
		UI->ShowToast(Text, EBCUITone::Plain, NAME_None, TEXT("empty_key"));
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
		bAimHeld = bAimHeld && !bAimToggles;
		TArray<FBCLoadoutEntry> Loadout;
		Combatant->GetLoadout(Loadout);
		if (Loadout.IsEmpty())
		{
			TellKey(TEXT("You have no gun."));
		}
		Combatant->SetHolstered(!Combatant->IsHolstered());
	}
	HolsterHeld = -1.f;
}

bool ABCPlayerController::IsScrolling(FName Action) const
{
	// Two fingers that slide a little while they click would run through all the guns. 1 to 4 and Tab choose one.
	const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(this);
	const FKey Key = Keys ? Keys->GetKey(Action, false) : FKey();
	return Key == EKeys::MouseScrollUp || Key == EKeys::MouseScrollDown;
}

void ABCPlayerController::OnNextWeapon()
{
	IBCCombatantInterface* Combatant = GetCombatant();
	if (IsScrolling(BCInput::NextWeapon) && ((bOneHand && !bMouseNow) || !Combatant || Combatant->IsHolstered()))
	{
		// A wheel or two fingers that slip do not draw a gun in the street. The number keys and Tab do.
		return;
	}
	if (Combatant && !IsInputBlocked())
	{
		Combatant->CycleWeapon(1);
	}
}

void ABCPlayerController::OnPreviousWeapon()
{
	IBCCombatantInterface* Combatant = GetCombatant();
	if (IsScrolling(BCInput::PreviousWeapon) && ((bOneHand && !bMouseNow) || !Combatant || Combatant->IsHolstered()))
	{
		return;
	}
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
	if (Loadout.IsValidIndex(Index) && Combatant->GetEquipped() == Loadout[Index].Weapon && !Combatant->IsHolstered())
	{
		// The same number again puts it away.
		bAimHeld = bAimHeld && !bAimToggles;
		Combatant->SetHolstered(true);
	}
	else if (Loadout.IsValidIndex(Index))
	{
		Combatant->SelectWeapon(Loadout[Index].Weapon);
	}
	else
	{
		TellKey(Loadout.IsEmpty() ? TEXT("You have no gun.") : Loadout.Num() == 1 ? TEXT("You have only one weapon.") : TEXT("There is no weapon on this key."));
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
		// Everything else this key does is in BCInteraction.
		GiveUpHeld = 0.f;
	}
}

void ABCPlayerController::OnInteractStop()
{
	GiveUpHeld = -1.f;
}

void ABCPlayerController::OnOrderPartner()
{
	if (AskHelpless(EBCHelplessAct::Point))
	{
		return;
	}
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
		Camera->AddShake(Strength * ShakeShare);
	}
}

void ABCPlayerController::SetCameraOverride(AActor* ViewActor, float BlendSeconds)
{
	AActor* Target = ViewActor ? ViewActor : Cast<AActor>(GetPawn());
	if (!Target)
	{
		// Between two bodies: the camera of a scene must not stay where the scene was.
		Target = HomeCharacter;
	}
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

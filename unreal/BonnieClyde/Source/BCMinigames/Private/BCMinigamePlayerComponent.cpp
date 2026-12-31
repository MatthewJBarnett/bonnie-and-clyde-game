#include "BCMinigamePlayerComponent.h"

#include "BCGameFramework.h"
#include "BCInputSubsystem.h"
#include "BCLog.h"
#include "BCMinigamePainter.h"
#include "BCMinigameService.h"
#include "BCMinigameSession.h"
#include "BCMinigameSettings.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Net/UnrealNetwork.h"
#include "Widgets/SWidget.h"
#include "Net/Core/PushModel/PushModel.h"

namespace
{
	const FName InputSource(TEXT("Minigame"));
	/** Seconds the leave button is held: one slip must not cost a hand of cards. */
	constexpr float CancelSeconds = 0.6f;
}

UBCMinigamePlayerComponent::UBCMinigamePlayerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UBCMinigamePlayerComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	Params.Condition = COND_OwnerOnly;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCMinigamePlayerComponent, Session, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCMinigamePlayerComponent, Secrets, Params);
}

// ---------------------------------------------------------------- who is who

UBCMinigamePlayerComponent* UBCMinigamePlayerComponent::Find(const APlayerState* Player)
{
	const APlayerController* Controller = Player ? Player->GetPlayerController() : nullptr;
	return Controller ? Controller->FindComponentByClass<UBCMinigamePlayerComponent>() : nullptr;
}

APawn* UBCMinigamePlayerComponent::GetPerson(const APlayerState* Player)
{
	if (!Player)
	{
		return nullptr;
	}
	if (const IBCPlayerInterface* Controller = Cast<IBCPlayerInterface>(Player->GetPlayerController()))
	{
		if (APawn* Person = Controller->GetPlayerCharacter())
		{
			return Person;
		}
	}
	return Player->GetPawn();
}

APlayerState* UBCMinigamePlayerComponent::GetPlayerOf(const APawn* Pawn)
{
	if (!Pawn)
	{
		return nullptr;
	}
	if (APlayerState* Player = Pawn->GetPlayerState())
	{
		return Player->IsABot() ? nullptr : Player;
	}
	const UWorld* World = Pawn->GetWorld();
	if (const AGameStateBase* State = World ? World->GetGameState() : nullptr)
	{
		for (APlayerState* Player : State->PlayerArray)
		{
			if (Player && GetPerson(Player) == Pawn)
			{
				return Player;
			}
		}
	}
	return nullptr;
}

APlayerController* UBCMinigamePlayerComponent::GetController() const
{
	return Cast<APlayerController>(GetOwner());
}

APlayerState* UBCMinigamePlayerComponent::GetPlayer() const
{
	const APlayerController* Controller = GetController();
	return Controller ? Controller->PlayerState.Get() : nullptr;
}

// ---------------------------------------------------------------- server

void UBCMinigamePlayerComponent::SetSession(ABCMinigameSession* NewSession, const ABCMinigameSession* From)
{
	if (!NewSession && Session != From)
	{
		return;
	}
	if (Session == NewSession)
	{
		return;
	}
	Session = NewSession;
	Secrets.Reset();
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCMinigamePlayerComponent, Session, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCMinigamePlayerComponent, Secrets, this);
}

void UBCMinigamePlayerComponent::SetSecret(uint8 Kind, const TArray<uint8>& Data)
{
	FBCMinigameSecret* Secret = Secrets.FindByPredicate([Kind](const FBCMinigameSecret& Other) { return Other.Kind == Kind; });
	if (Secret && Secret->Data == Data)
	{
		return;
	}
	if (!Secret)
	{
		Secret = &Secrets.AddDefaulted_GetRef();
		Secret->Kind = Kind;
	}
	Secret->Data = Data;
	++Secret->Serial;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCMinigamePlayerComponent, Secrets, this);
}

bool UBCMinigamePlayerComponent::AllowStart()
{
	const UWorld* World = GetWorld();
	if (!World || World->GetTimeSeconds() < NextStart)
	{
		return false;
	}
	NextStart = World->GetTimeSeconds() + 0.5;
	return true;
}

void UBCMinigamePlayerComponent::ServerJoin_Implementation(ABCMinigameSession* Which)
{
	const APawn* Person = GetPerson(GetPlayer());
	if (!IsValid(Which) || !Person || !AllowStart() || (IsValid(Session) && Session->IsPlaying()))
	{
		return;
	}
	if (FVector::DistSquared(Person->GetActorLocation(), Which->GetActorLocation()) < FMath::Square(600.0))
	{
		Which->Join(GetPlayer());
	}
}

void UBCMinigamePlayerComponent::ServerHelp_Implementation(ABCMinigameSession* Which)
{
	const APawn* Person = GetPerson(GetPlayer());
	if (IsValid(Which) && Person && AllowStart() && !(IsValid(Session) && Session->IsPlaying()) && FVector::DistSquared(Person->GetActorLocation(), Which->GetActorLocation()) < FMath::Square(600.0))
	{
		Which->Help(GetPlayer());
	}
}

void UBCMinigamePlayerComponent::ServerSpot_Implementation(FName SpotId)
{
	UBCMinigameServiceComponent* Service = UBCMinigameServiceComponent::Find(this);
	if (Service && AllowStart() && !(IsValid(Session) && Session->IsPlaying()))
	{
		Service->StartSpot(GetPlayer(), SpotId);
	}
}

void UBCMinigamePlayerComponent::ServerStart_Implementation(EBCMinigame Game, AActor* Target)
{
	UBCMinigameServiceComponent* Service = UBCMinigameServiceComponent::Find(this);
	if (Service && AllowStart() && !(IsValid(Session) && Session->IsPlaying()))
	{
		Service->StartAlone(GetPlayer(), Game, Target);
	}
}

void UBCMinigamePlayerComponent::ServerLeave_Implementation()
{
	if (IsValid(Session))
	{
		Session->Leave(GetPlayer());
	}
}

void UBCMinigamePlayerComponent::ServerAct_Implementation(ABCMinigameSession* Which, const FBCMinigameAct& What)
{
	// Late requests for an earlier game are dropped here.
	if (IsValid(Which) && Which == Session)
	{
		Which->ReceiveAct(GetPlayer(), What);
	}
}

void UBCMinigamePlayerComponent::ServerStick_Implementation(ABCMinigameSession* Which, const FBCMinigameStick& What)
{
	if (IsValid(Which) && Which == Session)
	{
		Which->ReceiveStick(GetPlayer(), What);
	}
}

// ---------------------------------------------------------------- player's machine

void UBCMinigamePlayerComponent::Act(uint8 Verb, int32 A, int32 B, float Value)
{
	if (IsValid(Session) && Session->IsPlaying())
	{
		FBCMinigameAct What;
		What.Verb = Verb;
		What.A = static_cast<int16>(FMath::Clamp(A, -32768, 32767));
		What.B = static_cast<int16>(FMath::Clamp(B, -32768, 32767));
		What.Value = Value;
		What.Time = Session->GetNow();
		ServerAct(Session, What);
	}
}

void UBCMinigamePlayerComponent::SendStick(int32 X, int32 Y, uint8 Buttons, float Clock)
{
	const UWorld* World = GetWorld();
	if (!IsValid(Session) || !World || World->GetTimeSeconds() < NextStick)
	{
		return;
	}
	FBCMinigameStick What;
	What.X = static_cast<int8>(FMath::Clamp(X, -100, 100));
	What.Y = static_cast<int8>(FMath::Clamp(Y, -100, 100));
	What.Buttons = Buttons;
	What.Clock = FMath::RoundToInt32(Clock * 100.f);
	// A resting hand is repeated a few times, because packets get lost, and then only once a second.
	const bool bSame = What.X == LastSent.X && What.Y == LastSent.Y && What.Buttons == LastSent.Buttons && What.Clock == LastSent.Clock;
	IdleSends = bSame ? IdleSends + 1 : 0;
	NextStick = World->GetTimeSeconds() + (IdleSends > 4 ? 0.0 : 0.05);
	if (IdleSends > 4 && IdleSends % 60 != 0)
	{
		return;
	}
	LastSent = What;
	ServerStick(Session, What);
}

const FBCMinigameSecret* UBCMinigamePlayerComponent::GetSecret(uint8 Kind) const
{
	return Secrets.FindByPredicate([Kind](const FBCMinigameSecret& Other) { return Other.Kind == Kind; });
}

void UBCMinigamePlayerComponent::Rumble(float Strength, float Seconds) const
{
	APlayerController* Controller = GetController();
	if (Controller && bGamepad)
	{
		Controller->PlayDynamicForceFeedback(FMath::Clamp(Strength, 0.f, 1.f), Seconds, true, true, true, true);
	}
}

void UBCMinigamePlayerComponent::ReadInput(FBCMinigameInput& Out, float DeltaTime)
{
	const APlayerController* Controller = GetController();
	const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(this);
	const auto Key = [Keys](FName Binding, bool bPad) { return Keys ? Keys->GetKey(Binding, bPad) : FKey(EKeys::Invalid); };
	const auto Down = [Controller](const FKey& Which) { return Which.IsValid() && Controller->IsInputKeyDown(Which); };
	const auto Pressed = [Controller](const FKey& Which) { return Which.IsValid() && Controller->WasInputKeyJustPressed(Which); };
	const auto Released = [Controller](const FKey& Which) { return Which.IsValid() && Controller->WasInputKeyJustReleased(Which); };

	FVector2D Digital(0.0, 0.0);
	Digital.X += Down(Key(TEXT("Move.Right"), false)) || Down(EKeys::Right) ? 1.0 : 0.0;
	Digital.X -= Down(Key(TEXT("Move.Left"), false)) || Down(EKeys::Left) ? 1.0 : 0.0;
	Digital.Y += Down(Key(TEXT("Move.Forward"), false)) || Down(EKeys::Up) ? 1.0 : 0.0;
	Digital.Y -= Down(Key(TEXT("Move.Back"), false)) || Down(EKeys::Down) ? 1.0 : 0.0;
	Digital.X += Down(EKeys::Gamepad_DPad_Right) ? 1.0 : 0.0;
	Digital.X -= Down(EKeys::Gamepad_DPad_Left) ? 1.0 : 0.0;
	Digital.Y += Down(EKeys::Gamepad_DPad_Up) ? 1.0 : 0.0;
	Digital.Y -= Down(EKeys::Gamepad_DPad_Down) ? 1.0 : 0.0;

	const auto Rest = [](FVector2D Value) { return Value.Size() < 0.15 ? FVector2D::ZeroVector : Value; };
	const FVector2D Left = Rest(FVector2D(Controller->GetInputAnalogKeyState(EKeys::Gamepad_LeftX), Controller->GetInputAnalogKeyState(EKeys::Gamepad_LeftY)));
	const FVector2D Right = Rest(FVector2D(Controller->GetInputAnalogKeyState(EKeys::Gamepad_RightX), Controller->GetInputAnalogKeyState(EKeys::Gamepad_RightY)));
	const FVector2D Mouse(Controller->GetInputAnalogKeyState(EKeys::MouseX), Controller->GetInputAnalogKeyState(EKeys::MouseY));
	Out.Stick = FVector2D(FMath::Clamp(Digital.X + Left.X, -1.0, 1.0), FMath::Clamp(Digital.Y + Left.Y, -1.0, 1.0));
	Out.Drag = Mouse * 1.2 + Right * 110.0 * DeltaTime;
	Out.Wheel = (Pressed(EKeys::MouseScrollUp) ? 1.f : 0.f) - (Pressed(EKeys::MouseScrollDown) ? 1.f : 0.f);

	const FKey AcceptKey = Key(BCInput::MenuAccept, false);
	const FKey AcceptPad = Key(BCInput::MenuAccept, true);
	Out.bPrimary = Down(EKeys::LeftMouseButton) || Down(AcceptKey) || Down(EKeys::SpaceBar) || Down(AcceptPad) || Down(EKeys::Gamepad_RightTrigger);
	Out.bPrimaryPressed = Pressed(EKeys::LeftMouseButton) || Pressed(AcceptKey) || Pressed(EKeys::SpaceBar) || Pressed(AcceptPad) || Pressed(EKeys::Gamepad_RightTrigger);
	Out.bPrimaryReleased = !Out.bPrimary && (Released(EKeys::LeftMouseButton) || Released(AcceptKey) || Released(EKeys::SpaceBar) || Released(AcceptPad) || Released(EKeys::Gamepad_RightTrigger));
	Out.bSecondary = Down(EKeys::RightMouseButton) || Down(EKeys::LeftShift) || Down(EKeys::RightShift) || Down(EKeys::Gamepad_FaceButton_Left) || Down(EKeys::Gamepad_LeftTrigger);
	Out.bSecondaryPressed = Pressed(EKeys::RightMouseButton) || Pressed(EKeys::LeftShift) || Pressed(EKeys::RightShift) || Pressed(EKeys::Gamepad_FaceButton_Left) || Pressed(EKeys::Gamepad_LeftTrigger);
	Out.bCancel = Down(Key(BCInput::MenuBack, false)) || Down(Key(BCInput::MenuBack, true));
	Out.bPrevious = Pressed(Key(BCInput::MenuPrevious, false)) || Pressed(Key(BCInput::MenuPrevious, true)) || Out.Wheel < 0.f;
	Out.bNext = Pressed(Key(BCInput::MenuNext, false)) || Pressed(Key(BCInput::MenuNext, true)) || Out.Wheel > 0.f;

	Out.bLeft = Out.Stick.X < -0.6 && LastStick.X >= -0.6;
	Out.bRight = Out.Stick.X > 0.6 && LastStick.X <= 0.6;
	Out.bDown = Out.Stick.Y < -0.6 && LastStick.Y >= -0.6;
	Out.bUp = Out.Stick.Y > 0.6 && LastStick.Y <= 0.6;
	LastStick = Out.Stick;

	if (!Left.IsZero() || !Right.IsZero() || Down(AcceptPad) || Down(EKeys::Gamepad_RightTrigger) || Down(EKeys::Gamepad_LeftTrigger) || Down(EKeys::Gamepad_FaceButton_Left))
	{
		bGamepad = true;
	}
	else if (!Mouse.IsNearlyZero() || Down(EKeys::LeftMouseButton) || Down(AcceptKey))
	{
		bGamepad = false;
	}
	Out.bGamepad = bGamepad;
}

void UBCMinigamePlayerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	APlayerController* Controller = GetController();
	if (!Controller || !Controller->IsLocalController())
	{
		return;
	}

	ABCMinigameSession* Now = IsValid(Session) ? Session.Get() : nullptr;
	if (Current.Get() != Now)
	{
		Current = Now;
		for (float& Value : Local)
		{
			Value = 0.f;
		}
		Picked = 0;
		Mask = 0;
		SeenSerial = 0;
		CancelFor = 0.f;
		IdleSends = 0;
		LastSent = FBCMinigameStick();
		Orphan = 0.f;
		LeaveUntil = 0.0;
		LetGo = nullptr;
	}
	// The picture belongs to a player who sits there. The words after the end stay a few seconds.
	const bool bAlone = Now && !Now->IsOver() && Now->Shared.Phase != EBCMinigamePhase::Setup && Now->FindSeat(GetPlayer()) == INDEX_NONE;
	const bool bOver = Now && Now->IsOver();
	Orphan = bAlone || bOver ? Orphan + FMath::Min(DeltaTime, 0.1f) : 0.f;
	if (Now && LetGo.Get() != Now && Orphan > (bOver ? UBCMinigameSettings::Get().EndSeconds + 1.f : 1.f))
	{
		UE_LOG(LogBC, Warning, TEXT("Minigame: taken away: the picture of a game that is over for this player."));
		LetGo = Now;
	}
	UpdateControls();

	FBCMinigameInput Input;
	ReadInput(Input, DeltaTime);
	if (Now && Now->IsPlaying() && Now->FindSeat(GetPlayer()) != INDEX_NONE)
	{
		CancelFor = Input.bCancel ? CancelFor + DeltaTime : 0.f;
		if (CancelFor > CancelSeconds)
		{
			CancelFor = -1.f;
			ServerLeave();
		}
		Now->LocalTick(*this, Input, DeltaTime);
		OfferedSession = nullptr;
		OfferedSpot = NAME_None;
		Watched = nullptr;
	}
	else
	{
		OfferIn -= DeltaTime;
		if (OfferIn <= 0.f)
		{
			OfferIn = 0.2f;
			FindOffer();
		}
		const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(this);
		const bool bOffer = OfferedSession.IsValid() || !OfferedSpot.IsNone();
		// One key, one thing: whatever the interaction module points at comes first.
		const IBCPromptInterface* Prompts = BCInteract::Find<IBCPromptInterface>(Controller);
		const IBCPlayerInterface* Controls = Cast<IBCPlayerInterface>(Controller);
		const bool bBusy = (Prompts && Prompts->GetPrompt().Target.IsValidTarget()) || (Controls && Controls->IsInputBlocked());
		if (bOffer && !bBusy && Keys && UBCMinigameSettings::Get().bOwnInteractKey)
		{
			const FKey Hand = Keys->GetKey(BCInput::Interact, false);
			const FKey Pad = Keys->GetKey(BCInput::Interact, true);
			if ((Hand.IsValid() && Controller->WasInputKeyJustPressed(Hand)) || (Pad.IsValid() && Controller->WasInputKeyJustPressed(Pad)))
			{
				if (ABCMinigameSession* Which = OfferedSession.Get())
				{
					if (bOfferHelp)
					{
						ServerHelp(Which);
					}
					else
					{
						ServerJoin(Which);
					}
				}
				else
				{
					ServerSpot(OfferedSpot);
				}
				OfferIn = 1.f;
				OfferedSession = nullptr;
				OfferedSpot = NAME_None;
			}
		}
	}
	ShowOverlay(Now && LetGo.Get() != Now);
}

void UBCMinigamePlayerComponent::FindOffer()
{
	OfferedSession = nullptr;
	OfferedSpot = NAME_None;
	OfferText.Reset();
	OfferDetail.Reset();
	bOfferHelp = false;
	Watched = nullptr;
	APlayerState* Player = GetPlayer();
	const APawn* Person = GetPerson(Player);
	const APlayerController* Controller = GetController();
	if (!Person || !Controller || Controller->GetPawn() != Person)
	{
		// Nobody, or somebody in a car.
		return;
	}
	const FVector Here = Person->GetActorLocation();
	double Best = FMath::Square(320.0);
	for (TActorIterator<ABCMinigameSession> It(GetWorld()); It; ++It)
	{
		const double Distance = FVector::DistSquared(It->GetActorLocation(), Here);
		if (Distance < Best && It->CanJoin(Player))
		{
			Best = Distance;
			OfferedSession = *It;
			OfferText = It->GetJoinPrompt();
			OfferDetail = It->Shared.BuyIn > 0 ? FString::Printf(TEXT("$%.2f"), It->Shared.BuyIn / 100.0) : FString();
		}
	}
	// Over the shoulder: what happens there, and one thing to help with.
	const ABCPlayerState* Purse = Cast<ABCPlayerState>(Player);
	const bool bPoor = OfferedSession.IsValid() && OfferedSession->Shared.BuyIn > 0 && Purse && Purse->Money < OfferedSession->Shared.BuyIn;
	double Closest = FMath::Square(450.0);
	for (TActorIterator<ABCMinigameSession> It(GetWorld()); It; ++It)
	{
		const double Distance = FVector::DistSquared(It->GetActorLocation(), Here);
		if (Distance < Closest && It->IsPlaying())
		{
			Closest = Distance;
			Watched = *It;
		}
	}
	if (Watched.IsValid() && (!OfferedSession.IsValid() || bPoor) && Watched->CanHelp(Player))
	{
		OfferedSession = Watched;
		bOfferHelp = true;
		OfferText = Watched->GetHelpPrompt();
		OfferDetail.Reset();
	}
	const UBCMinigameServiceComponent* Service = UBCMinigameServiceComponent::Find(this);
	if (!OfferedSession.IsValid() && !Watched.IsValid() && Service)
	{
		if (const FBCMinigameSpot* Spot = Service->FindSpot(Here))
		{
			OfferedSpot = Spot->Id;
			OfferText = Spot->Prompt;
			OfferDetail = Spot->Request.Stake > 0 ? FString::Printf(TEXT("$%.2f"), Spot->Request.Stake / 100.0) : FString();
		}
	}
	const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person);
	if (Body && Body->GetSeat().Vehicle)
	{
		// On a chair the key means "Stand up" and nothing else. Watching goes on.
		OfferedSession = nullptr;
		OfferedSpot = NAME_None;
		OfferText.Reset();
		OfferDetail.Reset();
		bOfferHelp = false;
	}
}

void UBCMinigamePlayerComponent::UpdateControls()
{
	APlayerController* Controller = GetController();
	const bool bPlaying = IsValid(Session) && Session->IsPlaying() && LetGo.Get() != Session.Get();
	const EBCMinigameHold Wanted = bPlaying ? Session->GetHold() : EBCMinigameHold::Free;
	if (Wanted != Held || bPlaying != bHeldControls)
	{
		if (IBCPlayerInterface* Player = Cast<IBCPlayerInterface>(Controller))
		{
			Player->SetInputBlocked(InputSource, Wanted == EBCMinigameHold::Full);
		}
		if (const UBCInputSubsystem* Input = UBCInputSubsystem::Get(this))
		{
			// Looking around stays possible, but the trigger belongs to the camera or the fishing rod now.
			const bool bLook = Wanted == EBCMinigameHold::Look;
			if (bLook != (Held == EBCMinigameHold::Look))
			{
				Input->SetContextActive(Controller->GetLocalPlayer(), BCInput::ContextWeapon, !bLook);
				Input->SetContextActive(Controller->GetLocalPlayer(), BCInput::ContextFoot, !bLook);
			}
		}
		if (UBCUIServiceBase* UI = UBCUIServiceBase::Get(Controller))
		{
			UI->SetHudHidden(InputSource, bPlaying && Wanted != EBCMinigameHold::Free);
		}
		Held = Wanted;
		bHeldControls = bPlaying;
	}
	else if (bPlaying && Wanted != EBCMinigameHold::Free)
	{
		if (UBCUIServiceBase* UI = UBCUIServiceBase::Get(Controller))
		{
			// Every frame, see UBCUIServiceBase::SetHudHidden.
			UI->SetHudHidden(InputSource, true);
		}
	}
	if (IBCPlayerInterface* Holder = Held == EBCMinigameHold::Full ? Cast<IBCPlayerInterface>(Controller) : nullptr)
	{
		// Said again in every frame: what is not said again is let go by the controller.
		Holder->SetInputBlocked(InputSource, true);
	}

	const float View = bPlaying ? Session->GetView(*this) : 0.f;
	if (Controller->PlayerCameraManager && (View > 0.f || bViewSet))
	{
		if (View > 0.f)
		{
			Controller->PlayerCameraManager->SetFOV(View);
		}
		else
		{
			Controller->PlayerCameraManager->UnlockFOV();
		}
		bViewSet = View > 0.f;
	}
}

void UBCMinigamePlayerComponent::ShowOverlay(bool bShow)
{
	const UWorld* World = GetWorld();
	UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
	if (bShow && !Overlay.IsValid() && Viewport)
	{
		const TSharedRef<SBCMinigameOverlay> Widget = SNew(SBCMinigameOverlay, this);
		Viewport->AddViewportWidgetContent(Widget, 40);
		Overlay = Widget;
	}
	else if (!bShow && Overlay.IsValid())
	{
		if (Viewport)
		{
			Viewport->RemoveViewportWidgetContent(Overlay.ToSharedRef());
		}
		Overlay.Reset();
	}
}

void UBCMinigamePlayerComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	// The interface and the key bindings belong to the person at this machine and outlive this connection: give them back.
	APlayerController* Controller = GetController();
	if (Controller && Controller->IsLocalController() && (bHeldControls || bViewSet))
	{
		if (IBCPlayerInterface* Player = Cast<IBCPlayerInterface>(Controller))
		{
			Player->SetInputBlocked(InputSource, false);
		}
		const UBCInputSubsystem* Input = UBCInputSubsystem::Get(this);
		if (Input && Held == EBCMinigameHold::Look)
		{
			Input->SetContextActive(Controller->GetLocalPlayer(), BCInput::ContextWeapon, true);
			Input->SetContextActive(Controller->GetLocalPlayer(), BCInput::ContextFoot, true);
		}
		if (UBCUIServiceBase* UI = UBCUIServiceBase::Get(Controller))
		{
			UI->SetHudHidden(InputSource, false);
		}
		if (bViewSet && Controller->PlayerCameraManager)
		{
			Controller->PlayerCameraManager->UnlockFOV();
		}
		Held = EBCMinigameHold::Free;
		bHeldControls = bViewSet = false;
	}
	ShowOverlay(false);
	Super::EndPlay(Reason);
}

void UBCMinigamePlayerComponent::Paint(FBCMinigamePainter& Painter) const
{
	const ABCMinigameSession* Now = Session;
	if (!IsValid(Now) || Now->Shared.Phase == EBCMinigamePhase::Setup)
	{
		return;
	}
	Now->Draw(Painter, *this);

	const FBCMinigameShared& Shared = Now->Shared;
	if (!Shared.Label.IsEmpty())
	{
		Painter.Text(FVector2D(0.0, -490.0), Shared.Label, 26.f, BCInk::Paper, 0.5f, true);
	}
	if (Shared.Deadline > 0.0 && Now->IsPlaying())
	{
		const int32 Left = FMath::Max(0, FMath::CeilToInt32(Shared.Deadline - Now->GetNow()));
		Painter.Text(FVector2D(0.0, -455.0), FString::Printf(TEXT("%d:%02d"), Left / 60, Left % 60), 26.f, Left < 10 ? BCInk::Red : BCInk::Faint, 0.5f, true);
	}
	if (Now->IsOver())
	{
		const int32 Seat = Now->FindSeat(GetPlayer());
		const bool bWon = Shared.Phase == EBCMinigamePhase::Won && (Seat == INDEX_NONE || Shared.Seats[Seat].bWon);
		Painter.Panel(FVector2D(0.0, 400.0), FVector2D(760.0, 80.0));
		Painter.Paragraph(FVector2D(0.0, 372.0), Shared.Notice, 26.f, 720.f, bWon ? BCInk::Paper : BCInk::Faint);
		return;
	}
	if (!Shared.Notice.IsEmpty())
	{
		Painter.Text(FVector2D(0.0, 430.0), Shared.Notice, 24.f, BCInk::Paper);
	}
	const bool bAsked = FPlatformTime::Seconds() < LeaveUntil;
	Painter.Text(FVector2D(0.0, 480.0), bAsked ? FString(TEXT("Press Esc again to leave the game")) : Now->GetHelp(bGamepad) + (bGamepad ? TEXT("   Hold B: leave") : TEXT("   Esc: leave")), bAsked ? 24.f : 19.f, bAsked ? BCInk::Paper : BCInk::Faint);
	if (CancelFor > 0.05f)
	{
		Painter.Bar(FVector2D(0.0, 505.0), FVector2D(200.0, 6.0), CancelFor / CancelSeconds, BCInk::Red);
	}
}

// ---------------------------------------------------------------- interface

void UBCMinigamePlayerComponent::GetUIPrompts(const APlayerController* Player, TArray<FBCUIPrompt>& Out) const
{
	if (Player == GetOwner() && !OfferText.IsEmpty() && (OfferedSession.IsValid() || !OfferedSpot.IsNone()))
	{
		FBCUIPrompt& Prompt = Out.AddDefaulted_GetRef();
		Prompt.Text = OfferText;
		Prompt.Detail = OfferDetail;
		Prompt.Priority = -5;
	}
	if (Player == GetOwner() && Watched.IsValid() && Watched->IsPlaying() && !Watched->Shared.Notice.IsEmpty())
	{
		FBCUIPrompt& Seen = Out.AddDefaulted_GetRef();
		Seen.Text = Watched->Shared.Notice;
		Seen.Priority = -7;
	}
}

bool UBCMinigamePlayerComponent::RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount)
{
	if (Player != GetOwner() || Action != TEXT("screen.close") || !IsValid(Session) || LetGo.Get() == Session.Get())
	{
		return false;
	}
	if (Session->IsOver())
	{
		LetGo = Session.Get();
		return true;
	}
	if (!Session->IsPlaying())
	{
		return false;
	}
	const double Now = FPlatformTime::Seconds();
	if ((Session->Shared.BuyIn > 0 || Session->GetHold() == EBCMinigameHold::Free) && Now >= LeaveUntil)
	{
		LeaveUntil = Now + 4.0;
		return true;
	}
	LeaveUntil = 0.0;
	ServerLeave();
	return true;
}

bool UBCMinigamePlayerComponent::GetUIObjective(const APlayerController* Player, FBCUIObjective& Out) const
{
	// Only for games that leave the ordinary display on; the others draw everything themselves.
	if (Player != GetOwner() || !IsValid(Session) || !Session->IsPlaying() || Session->GetHold() != EBCMinigameHold::Free)
	{
		return false;
	}
	Out.Title = Session->Shared.Label;
	Out.Text = Session->Shared.Notice;
	Out.TimeLeft = Session->Shared.Deadline > 0.0 ? static_cast<float>(FMath::Max(0.0, Session->Shared.Deadline - Session->GetNow())) : -1.f;
	return true;
}

void UBCMinigamePlayerComponent::GetUIMarkers(const APlayerController* Player, TArray<FBCUIMarker>& Out) const
{
	if (Player != GetOwner() || !IsValid(Session) || !Session->IsPlaying())
	{
		return;
	}
	TArray<TPair<FVector, FString>> Marks;
	Session->GetMarks(GetPlayer(), Marks);
	for (int32 Index = 0; Index < Marks.Num(); ++Index)
	{
		FBCUIMarker& Marker = Out.AddDefaulted_GetRef();
		Marker.Id = FName(TEXT("Minigame"), Index + 1);
		Marker.Position = Marks[Index].Key;
		Marker.Label = Marks[Index].Value;
		Marker.bInWorld = true;
		Marker.bEdge = Index == 0;
	}
}

#include "BCInputSubsystem.h"

#include "BCGameUserSettings.h"
#include "BCLog.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedActionKeyMapping.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

namespace
{
	/** Which way a key pushes a two-dimensional action, or how an axis is treated. */
	enum class EPush : uint8 { Button, Right, Left, Up, Down, Positive, Negative, Stick, Mouse, Trigger };

	struct FRow
	{
		FName Action;
		/** Added to the action's name for the controls screen when one action has several keys. */
		const TCHAR* Suffix;
		FName Context;
		EPush Push;
		FKey Key;
		bool bGamepad;
	};

	/**
	 * The keys of the game. The order is the order of the controls screen.
	 * The first key of an action must be one that every MacBook has without fn: no F keys, Insert, Home, Page up or number pad, no middle button. No Backspace either: a Mac calls it
	 * Delete, and nobody finds it. Back is always Esc. tools/keys-check.py looks after that, and after texts that name a key by hand.
	 * A second key for the same thing has a suffix of its own, because a changed key is remembered by its name.
	 */
	const TArray<FRow>& Rows()
	{
		using namespace BCInput;
		static const TArray<FRow> Table = {
			// Always
			{ Look, TEXT(""), ContextCommon, EPush::Mouse, EKeys::Mouse2D, false },
			{ Look, TEXT(""), ContextCommon, EPush::Stick, EKeys::Gamepad_Right2D, true },
			// For a hand that has no mouse
			{ Look, TEXT(".Up"), ContextCommon, EPush::Up, EKeys::Up, false },
			{ Look, TEXT(".Down"), ContextCommon, EPush::Down, EKeys::Down, false },
			{ Look, TEXT(".Left"), ContextCommon, EPush::Left, EKeys::Left, false },
			{ Look, TEXT(".Right"), ContextCommon, EPush::Right, EKeys::Right, false },
			{ BCInput::Menu, TEXT(""), ContextCommon, EPush::Button, EKeys::Escape, false },
			{ BCInput::Menu, TEXT(""), ContextCommon, EPush::Button, EKeys::Gamepad_Special_Right, true },
			{ Map, TEXT(""), ContextCommon, EPush::Button, EKeys::M, false },
			{ Map, TEXT(""), ContextCommon, EPush::Button, EKeys::Gamepad_Special_Left, true },
			{ Journal, TEXT(""), ContextCommon, EPush::Button, EKeys::J, false },
			{ PhotoMode, TEXT(""), ContextCommon, EPush::Button, EKeys::P, false },
			{ PushToTalk, TEXT(""), ContextCommon, EPush::Button, EKeys::N, false },
			{ Ping, TEXT(""), ContextCommon, EPush::Button, EKeys::Five, false },
			{ Ping, TEXT(".Mouse"), ContextCommon, EPush::Button, EKeys::MiddleMouseButton, false },
			{ TellUs, TEXT(""), ContextCommon, EPush::Button, EKeys::I, false },
			{ Help, TEXT(""), ContextCommon, EPush::Button, EKeys::H, false },
			{ CameraMode, TEXT(""), ContextCommon, EPush::Button, EKeys::Comma, false },
			{ SwitchCharacter, TEXT(""), ContextCommon, EPush::Button, EKeys::O, false },
			{ SwitchCharacter, TEXT(""), ContextCommon, EPush::Button, EKeys::Gamepad_DPad_Down, true },
			{ CoverEars, TEXT(""), ContextCommon, EPush::Button, EKeys::K, false },
			// On foot
			{ BCInput::Move, TEXT(".Forward"), ContextFoot, EPush::Up, EKeys::W, false },
			{ BCInput::Move, TEXT(".Back"), ContextFoot, EPush::Down, EKeys::S, false },
			{ BCInput::Move, TEXT(".Left"), ContextFoot, EPush::Left, EKeys::A, false },
			{ BCInput::Move, TEXT(".Right"), ContextFoot, EPush::Right, EKeys::D, false },
			{ BCInput::Move, TEXT(""), ContextFoot, EPush::Stick, EKeys::Gamepad_Left2D, true },
			{ Walk, TEXT(""), ContextFoot, EPush::Button, EKeys::LeftAlt, false },
			{ Sprint, TEXT(""), ContextFoot, EPush::Button, EKeys::LeftShift, false },
			{ Sprint, TEXT(""), ContextFoot, EPush::Button, EKeys::Gamepad_LeftThumbstick, true },
			{ Crouch, TEXT(""), ContextFoot, EPush::Button, EKeys::C, false },
			{ Crouch, TEXT(""), ContextFoot, EPush::Button, EKeys::Gamepad_FaceButton_Right, true },
			{ Jump, TEXT(""), ContextFoot, EPush::Button, EKeys::SpaceBar, false },
			{ Jump, TEXT(""), ContextFoot, EPush::Button, EKeys::Gamepad_FaceButton_Bottom, true },
			{ Cover, TEXT(""), ContextFoot, EPush::Button, EKeys::Q, false },
			{ Cover, TEXT(""), ContextFoot, EPush::Button, EKeys::Gamepad_DPad_Right, true },
			{ Interact, TEXT(""), ContextFoot, EPush::Button, EKeys::E, false },
			{ Interact, TEXT(""), ContextFoot, EPush::Button, EKeys::Gamepad_FaceButton_Top, true },
			{ EnterVehicle, TEXT(""), ContextFoot, EPush::Button, EKeys::F, false },
			{ EnterVehicle, TEXT(""), ContextFoot, EPush::Button, EKeys::Gamepad_DPad_Up, true },
			{ Special, TEXT(""), ContextCommon, EPush::Button, EKeys::X, false },
			{ Special, TEXT(""), ContextCommon, EPush::Button, EKeys::Gamepad_DPad_Up, true },
			{ Melee, TEXT(""), ContextFoot, EPush::Button, EKeys::V, false },
			{ Melee, TEXT(""), ContextFoot, EPush::Button, EKeys::Gamepad_RightShoulder, true },
			{ HandsUp, TEXT(""), ContextFoot, EPush::Button, EKeys::U, false },
			{ OrderPartner, TEXT(""), ContextFoot, EPush::Button, EKeys::Z, false },
			{ OrderPartner, TEXT(""), ContextFoot, EPush::Button, EKeys::Gamepad_DPad_Left, true },
			// Weapons
			{ Fire, TEXT(""), ContextWeapon, EPush::Button, EKeys::LeftMouseButton, false },
			{ Fire, TEXT(".Key"), ContextWeapon, EPush::Button, EKeys::Enter, false },
			{ Fire, TEXT(""), ContextWeapon, EPush::Button, EKeys::Gamepad_RightTrigger, true },
			{ Aim, TEXT(""), ContextWeapon, EPush::Button, EKeys::RightMouseButton, false },
			{ Aim, TEXT(".Key"), ContextWeapon, EPush::Button, EKeys::RightShift, false },
			{ Aim, TEXT(""), ContextWeapon, EPush::Button, EKeys::Gamepad_LeftTrigger, true },
			{ Reload, TEXT(""), ContextWeapon, EPush::Button, EKeys::R, false },
			{ Reload, TEXT(""), ContextWeapon, EPush::Button, EKeys::Gamepad_FaceButton_Left, true },
			{ Holster, TEXT(""), ContextWeapon, EPush::Button, EKeys::B, false },
			{ Throw, TEXT(""), ContextWeapon, EPush::Button, EKeys::G, false },
			{ ShoulderSwap, TEXT(""), ContextWeapon, EPush::Button, EKeys::T, false },
			{ ShoulderSwap, TEXT(""), ContextWeapon, EPush::Button, EKeys::Gamepad_RightThumbstick, true },
			{ FireMode, TEXT(""), ContextWeapon, EPush::Button, EKeys::Six, false },
			{ WeaponWheel, TEXT(""), ContextWeapon, EPush::Button, EKeys::Tab, false },
			{ WeaponWheel, TEXT(""), ContextWeapon, EPush::Button, EKeys::Gamepad_LeftShoulder, true },
			{ NextWeapon, TEXT(""), ContextWeapon, EPush::Button, EKeys::MouseScrollDown, false },
			{ PreviousWeapon, TEXT(""), ContextWeapon, EPush::Button, EKeys::MouseScrollUp, false },
			{ Weapon1, TEXT(""), ContextWeapon, EPush::Button, EKeys::One, false },
			{ Weapon2, TEXT(""), ContextWeapon, EPush::Button, EKeys::Two, false },
			{ Weapon3, TEXT(""), ContextWeapon, EPush::Button, EKeys::Three, false },
			{ Weapon4, TEXT(""), ContextWeapon, EPush::Button, EKeys::Four, false },
			// Vehicle
			{ Throttle, TEXT(""), ContextVehicle, EPush::Trigger, EKeys::W, false },
			{ Throttle, TEXT(""), ContextVehicle, EPush::Trigger, EKeys::Gamepad_RightTriggerAxis, true },
			{ Brake, TEXT(""), ContextVehicle, EPush::Trigger, EKeys::S, false },
			{ Brake, TEXT(""), ContextVehicle, EPush::Trigger, EKeys::Gamepad_LeftTriggerAxis, true },
			{ Steer, TEXT(".Left"), ContextVehicle, EPush::Negative, EKeys::A, false },
			{ Steer, TEXT(".Right"), ContextVehicle, EPush::Positive, EKeys::D, false },
			{ Steer, TEXT(""), ContextVehicle, EPush::Positive, EKeys::Gamepad_LeftX, true },
			{ Handbrake, TEXT(""), ContextVehicle, EPush::Button, EKeys::SpaceBar, false },
			{ Handbrake, TEXT(""), ContextVehicle, EPush::Button, EKeys::Gamepad_FaceButton_Bottom, true },
			// Not Ctrl: with an arrow key, which looks around, macOS changes to another desktop.
			{ Horn, TEXT(""), ContextVehicle, EPush::Button, EKeys::Z, false },
			{ Horn, TEXT(""), ContextVehicle, EPush::Button, EKeys::Gamepad_LeftThumbstick, true },
			{ Headlights, TEXT(""), ContextVehicle, EPush::Button, EKeys::L, false },
			{ Headlights, TEXT(""), ContextVehicle, EPush::Button, EKeys::Gamepad_FaceButton_Right, true },
			{ ExitVehicle, TEXT(""), ContextVehicle, EPush::Button, EKeys::E, false },
			{ ExitVehicle, TEXT(".F"), ContextVehicle, EPush::Button, EKeys::F, false },
			{ ExitVehicle, TEXT(""), ContextVehicle, EPush::Button, EKeys::Gamepad_FaceButton_Top, true },
			{ ChangeSeat, TEXT(""), ContextVehicle, EPush::Button, EKeys::C, false },
			{ LookBack, TEXT(""), ContextVehicle, EPush::Button, EKeys::Q, false },
			{ LookBack, TEXT(""), ContextVehicle, EPush::Button, EKeys::Gamepad_RightShoulder, true },
			{ RadioNext, TEXT(""), ContextVehicle, EPush::Button, EKeys::Period, false },
			{ RadioNext, TEXT(""), ContextVehicle, EPush::Button, EKeys::Gamepad_DPad_Left, true },
			{ BCInput::Engine, TEXT(""), ContextVehicle, EPush::Button, EKeys::Y, false },
			// Menus and minigames
			{ MenuMove, TEXT(".Up"), ContextMenu, EPush::Up, EKeys::Up, false },
			{ MenuMove, TEXT(".Down"), ContextMenu, EPush::Down, EKeys::Down, false },
			{ MenuMove, TEXT(".Left"), ContextMenu, EPush::Left, EKeys::Left, false },
			{ MenuMove, TEXT(".Right"), ContextMenu, EPush::Right, EKeys::Right, false },
			{ MenuMove, TEXT(""), ContextMenu, EPush::Stick, EKeys::Gamepad_Left2D, true },
			{ MenuAccept, TEXT(""), ContextMenu, EPush::Button, EKeys::Enter, false },
			{ MenuAccept, TEXT(""), ContextMenu, EPush::Button, EKeys::Gamepad_FaceButton_Bottom, true },
			{ MenuBack, TEXT(""), ContextMenu, EPush::Button, EKeys::Escape, false },
			{ MenuBack, TEXT(""), ContextMenu, EPush::Button, EKeys::Gamepad_FaceButton_Right, true },
			{ MenuPrevious, TEXT(""), ContextMenu, EPush::Button, EKeys::Q, false },
			{ MenuPrevious, TEXT(""), ContextMenu, EPush::Button, EKeys::Gamepad_LeftShoulder, true },
			{ MenuNext, TEXT(""), ContextMenu, EPush::Button, EKeys::E, false },
			{ MenuNext, TEXT(""), ContextMenu, EPush::Button, EKeys::Gamepad_RightShoulder, true },
			{ SkipScene, TEXT(""), ContextMenu, EPush::Button, EKeys::SpaceBar, false },
			{ SkipScene, TEXT(""), ContextMenu, EPush::Button, EKeys::Gamepad_FaceButton_Left, true },
		};
		return Table;
	}

	FName BindingName(const FRow& Row)
	{
		return Row.Suffix[0] ? FName(*(Row.Action.ToString() + Row.Suffix)) : Row.Action;
	}

	/**
	 * What nobody needs, and what somebody who presses it by accident does not understand. On the page "More keys" they can be turned on. What a player has to know is in BCPageKeys.cpp.
	 * The horn has a click of the mouse instead of its key (UBCVehicleUserComponent). On a gamepad it has a button of its own.
	 */
	bool IsExtra(const FRow& Row)
	{
		using namespace BCInput;
		static const TSet<FName> Extra = { PhotoMode, PushToTalk, Ping, CameraMode, SwitchCharacter, CoverEars, Walk, Cover, Special, HandsUp, OrderPartner, ShoulderSwap, FireMode, RadioNext, BCInput::Engine };
		return Extra.Contains(Row.Action) || (Row.Action == Horn && !Row.bGamepad);
	}

	bool CanChange(const FRow& Row)
	{
		return Row.Key != EKeys::Escape && Row.Push != EPush::Stick && Row.Push != EPush::Mouse && !Row.Key.IsAxis1D();
	}

	EInputActionValueType ValueType(EPush Push)
	{
		switch (Push)
		{
		case EPush::Button:
			return EInputActionValueType::Boolean;
		case EPush::Positive:
		case EPush::Negative:
		case EPush::Trigger:
			return EInputActionValueType::Axis1D;
		default:
			return EInputActionValueType::Axis2D;
		}
	}

	/** Walking and driving never happen together, and a menu takes all keys. Everything else would steal a key it shares. */
	bool AreActiveTogether(FName A, FName B)
	{
		using namespace BCInput;
		if ((A == ContextScene && B == ContextWeapon) || (A == ContextWeapon && B == ContextScene))
		{
			return false;
		}
		return A == B || (A != ContextMenu && B != ContextMenu && !(A == ContextFoot && B == ContextVehicle) && !(A == ContextVehicle && B == ContextFoot));
	}

	int32 ContextPriority(FName Context)
	{
		if (Context == BCInput::ContextMenu)
		{
			return 100;
		}
		return Context == BCInput::ContextCommon ? 0 : 10;
	}
}

UBCInputSubsystem* UBCInputSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
	return Instance ? Instance->GetSubsystem<UBCInputSubsystem>() : nullptr;
}

void UBCInputSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// Raise it when the table changes so much that old changes make no sense: they are forgotten once.
	constexpr int32 TableNow = 2;
	if (UBCGameUserSettings* Settings = UBCGameUserSettings::Get(); Settings && Settings->KeyTable < TableNow)
	{
		Settings->KeyTable = TableNow;
		Settings->KeyOverrides.Reset();
		Settings->SaveSettings();
	}
	for (const FRow& Row : Rows())
	{
		if (!Actions.Contains(Row.Action))
		{
			UInputAction* Action = NewObject<UInputAction>(this, FName(*(TEXT("IA_") + Row.Action.ToString())));
			Action->ValueType = ValueType(Row.Push);
			Actions.Add(Row.Action, Action);
		}
		if (!Contexts.Contains(Row.Context))
		{
			Contexts.Add(Row.Context, NewObject<UInputMappingContext>(this, FName(*(TEXT("IMC_") + Row.Context.ToString()))));
		}
	}
	BuildContexts();
}

const UInputAction* UBCInputSubsystem::GetAction(FName Action) const
{
	const TObjectPtr<UInputAction>* Found = Actions.Find(Action);
	if (!Found)
	{
		UE_LOG(LogBC, Error, TEXT("No input action called %s. The list is in BCInputSubsystem.h."), *Action.ToString());
		return nullptr;
	}
	return Found->Get();
}

const UInputMappingContext* UBCInputSubsystem::GetContext(FName Context) const
{
	const TObjectPtr<UInputMappingContext>* Found = Contexts.Find(Context);
	return Found ? Found->Get() : nullptr;
}

void UBCInputSubsystem::SetContextActive(const ULocalPlayer* Player, FName Context, bool bActive) const
{
	const UInputMappingContext* Mapping = GetContext(Context);
	UEnhancedInputLocalPlayerSubsystem* Input = Player ? Player->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	if (!Mapping || !Input)
	{
		if (bActive)
		{
			BCReady::Silent(FName(*(TEXT("keys of ") + Context.ToString())), TEXT("Turned on before the player or the list of keys was there. ABCPlayerController asks again every second."));
		}
		return;
	}
	if (!bActive)
	{
		Input->RemoveMappingContext(Mapping);
	}
	else if (!Input->HasMappingContext(Mapping))
	{
		Input->AddMappingContext(Mapping, ContextPriority(Context));
	}
}

bool UBCInputSubsystem::IsContextActive(const ULocalPlayer* Player, FName Context) const
{
	const UInputMappingContext* Mapping = GetContext(Context);
	const UEnhancedInputLocalPlayerSubsystem* Input = Player ? Player->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	return Mapping && Input && Input->HasMappingContext(Mapping);
}

BCReady::EAnswer UBCInputSubsystem::Check(const APlayerController* Player, FString& OutWords) const
{
	const ULocalPlayer* Local = Player ? Player->GetLocalPlayer() : nullptr;
	const UEnhancedInputLocalPlayerSubsystem* Input = Local ? Local->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	const UEnhancedInputComponent* Bound = Player ? Cast<UEnhancedInputComponent>(Player->InputComponent) : nullptr;
	if (!Input || !Bound)
	{
		OutWords = TEXT("the player has no Enhanced Input component, no key does anything");
		return BCReady::EAnswer::No;
	}
	TSet<const UInputAction*> Heard;
	for (const TUniquePtr<FEnhancedInputActionEventBinding>& One : Bound->GetActionEventBindings())
	{
		Heard.Add(One->GetAction());
	}
	const bool bCovered = IsContextActive(Local, BCInput::ContextMenu) || IsContextActive(Local, BCInput::ContextScene);
	const bool bFoot = IsContextActive(Local, BCInput::ContextFoot);
	const bool bCar = IsContextActive(Local, BCInput::ContextVehicle);
	TArray<FString> Lost;
	int32 Keys = 0;
	for (const FName Name : { BCInput::Look, BCInput::Menu, BCInput::Map, BCInput::Move, BCInput::Jump, BCInput::Sprint, BCInput::Interact, BCInput::Aim, BCInput::Fire, BCInput::Reload })
	{
		const UInputAction* Action = GetAction(Name);
		const bool bAlways = Name == BCInput::Look || Name == BCInput::Menu || Name == BCInput::Map;
		const int32 Found = Action ? Input->QueryKeysMappedToAction(Action).Num() : 0;
		Keys += Found;
		if (!Heard.Contains(Action))
		{
			Lost.Add(Name.ToString() + TEXT(": nobody listens"));
		}
		else if (Found == 0 && !bCovered && (bAlways || bFoot))
		{
			Lost.Add(Name.ToString() + TEXT(": no key leads to it"));
		}
	}
	if (!bFoot && !bCar && !bCovered)
	{
		OutWords = TEXT("neither the keys for walking nor those for driving are on. ");
	}
	OutWords += FString::Printf(TEXT("%d actions have listeners, %d keys for the ten that matter%s%s"), Heard.Num(), Keys, Lost.IsEmpty() ? TEXT("") : TEXT(". Lost: "), *FString::Join(Lost, TEXT(", ")));
	return !Lost.IsEmpty() ? BCReady::EAnswer::No : bFoot || bCar ? BCReady::EAnswer::Yes : bCovered ? BCReady::EAnswer::NotNow : BCReady::EAnswer::No;
}

FKey UBCInputSubsystem::ResolveKey(int32 RowIndex, bool bEvenOff) const
{
	const FRow& Row = Rows()[RowIndex];
	if (!bEvenOff && !AreMoreKeysOn() && (IsExtra(Row) || (!bOneHand && FCString::Strcmp(Row.Suffix, TEXT(".Key")) == 0)))
	{
		// The second keys for aiming and shooting are for those who have no mouse: for the others Return would fire the gun.
		return EKeys::Invalid;
	}
	if (!bEvenOff && Row.bGamepad && Row.Action == BCInput::EnterVehicle && AreMoreKeysOn())
	{
		// The same button is the special talent then.
		return EKeys::Invalid;
	}
	if (CanChange(Row))
	{
		if (const UBCGameUserSettings* Settings = UBCGameUserSettings::Get())
		{
			const FName Binding = BindingName(Row);
			for (const FBCKeyOverride& Override : Settings->KeyOverrides)
			{
				if (Override.Binding == Binding && Override.bGamepad == Row.bGamepad)
				{
					return Override.Key;
				}
			}
		}
	}
	if (bOneHand && !Row.bGamepad)
	{
		const FName Binding = BindingName(Row);
		if (Binding == TEXT("Aim.Key"))
		{
			return EKeys::F;
		}
		if (Row.Key == EKeys::F)
		{
			// Aiming has taken it. E gets in and out.
			return EKeys::Invalid;
		}
	}
	return Row.Key;
}

bool UBCInputSubsystem::AreMoreKeysOn() const
{
	const UBCGameUserSettings* Settings = UBCGameUserSettings::Get();
	return Settings && Settings->bMoreKeys;
}

void UBCInputSubsystem::SetMoreKeys(bool bOn)
{
	UBCGameUserSettings* Settings = UBCGameUserSettings::Get();
	if (Settings && Settings->bMoreKeys != bOn)
	{
		Settings->bMoreKeys = bOn;
		Settings->SaveSettings();
		BuildContexts();
		RefreshPlayers();
	}
}

void UBCInputSubsystem::SetOneHand(bool bNew)
{
	if (bNew != bOneHand)
	{
		bOneHand = bNew;
		BuildContexts();
		RefreshPlayers();
	}
}

void UBCInputSubsystem::BuildContexts()
{
	for (const TPair<FName, TObjectPtr<UInputMappingContext>>& Pair : Contexts)
	{
		Pair.Value->UnmapAll();
	}

	for (int32 Index = 0; Index < Rows().Num(); ++Index)
	{
		const FRow& Row = Rows()[Index];
		const FKey Key = ResolveKey(Index);
		if (!Key.IsValid())
		{
			continue;
		}

		UInputMappingContext* Context = Contexts.FindChecked(Row.Context);
		FEnhancedActionKeyMapping& Mapping = Context->MapKey(Actions.FindChecked(Row.Action), Key);
		if (Row.Push == EPush::Up || Row.Push == EPush::Down)
		{
			// A key is an X value; this makes it Y.
			UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(Context);
			Swizzle->Order = EInputAxisSwizzle::YXZ;
			Mapping.Modifiers.Add(Swizzle);
		}
		if (Row.Push == EPush::Left || Row.Push == EPush::Down || Row.Push == EPush::Negative)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(Context));
		}
		if (Row.Push == EPush::Stick || Key == EKeys::Gamepad_LeftX)
		{
			UInputModifierDeadZone* DeadZone = NewObject<UInputModifierDeadZone>(Context);
			DeadZone->LowerThreshold = 0.15f;
			DeadZone->UpperThreshold = 0.95f;
			DeadZone->Type = EDeadZoneType::Radial;
			Mapping.Modifiers.Add(DeadZone);
		}
	}
}

void UBCInputSubsystem::RefreshPlayers() const
{
	for (const ULocalPlayer* Player : GetGameInstance()->GetLocalPlayers())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Input = Player ? Player->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr)
		{
			Input->RequestRebuildControlMappings();
		}
	}
}

TArray<FBCInputBinding> UBCInputSubsystem::GetBindings() const
{
	TArray<FBCInputBinding> Result;
	for (int32 Index = 0; Index < Rows().Num(); ++Index)
	{
		const FRow& Row = Rows()[Index];
		if (!ResolveKey(Index).IsValid())
		{
			// Turned off.
			continue;
		}
		FBCInputBinding& Binding = Result.AddDefaulted_GetRef();
		Binding.Binding = BindingName(Row);
		Binding.Context = Row.Context;
		Binding.bGamepad = Row.bGamepad;
		Binding.Key = ResolveKey(Index);
		Binding.bCanChange = CanChange(Row);
	}
	return Result;
}

FKey UBCInputSubsystem::GetKey(FName Binding, bool bGamepad, bool bEvenOff) const
{
	for (int32 Index = 0; Index < Rows().Num(); ++Index)
	{
		if (Rows()[Index].bGamepad == bGamepad && BindingName(Rows()[Index]) == Binding)
		{
			return ResolveKey(Index, bEvenOff);
		}
	}
	return EKeys::Invalid;
}

FName UBCInputSubsystem::SetKey(FName Binding, bool bGamepad, FKey Key)
{
	UBCGameUserSettings* Settings = UBCGameUserSettings::Get();
	const int32 Target = Rows().IndexOfByPredicate([Binding, bGamepad](const FRow& Row) { return Row.bGamepad == bGamepad && BindingName(Row) == Binding; });
	if (!Settings || Target == INDEX_NONE || !CanChange(Rows()[Target]) || !Key.IsValid() || Key.IsGamepadKey() != bGamepad || Key == EKeys::Escape)
	{
		return NAME_None;
	}

	const auto Store = [Settings, bGamepad](FName Name, const FKey& NewKey)
	{
		FBCKeyOverride* Override = Settings->KeyOverrides.FindByPredicate([Name, bGamepad](const FBCKeyOverride& Item) { return Item.Binding == Name && Item.bGamepad == bGamepad; });
		if (!Override)
		{
			Override = &Settings->KeyOverrides.AddDefaulted_GetRef();
			Override->Binding = Name;
			Override->bGamepad = bGamepad;
		}
		Override->Key = NewKey;
	};

	// Two actions that are possible at the same time cannot share a key. The other one takes the key that is being given up.
	FName Swapped;
	// The keys that are turned off count as well: turned on later, two things would lie on one key.
	const FKey Old = ResolveKey(Target, true);
	for (int32 Index = 0; Index < Rows().Num(); ++Index)
	{
		const FRow& Row = Rows()[Index];
		if (Index != Target && Row.bGamepad == bGamepad && AreActiveTogether(Row.Context, Rows()[Target].Context) && CanChange(Row) && ResolveKey(Index, true) == Key)
		{
			const FName Other = BindingName(Row);
			// Nobody has to hear of a key that does nothing now.
			Swapped = ResolveKey(Index).IsValid() ? Other : FName();
			Store(Other, Old);
			break;
		}
	}
	Store(Binding, Key);
	Settings->SaveSettings();
	BuildContexts();
	RefreshPlayers();
	return Swapped;
}

void UBCInputSubsystem::ResetKeys()
{
	if (UBCGameUserSettings* Settings = UBCGameUserSettings::Get())
	{
		Settings->KeyOverrides.Reset();
		Settings->SaveSettings();
	}
	BuildContexts();
	RefreshPlayers();
}

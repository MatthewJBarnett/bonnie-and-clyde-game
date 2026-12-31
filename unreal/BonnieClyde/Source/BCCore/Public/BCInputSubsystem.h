#pragma once

#include "CoreMinimal.h"
#include "BCReady.h"
#include "InputCoreTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BCInputSubsystem.generated.h"

class APlayerController;
class ULocalPlayer;
class UInputAction;
class UInputMappingContext;

/** Input action names. Bind with UBCInputSubsystem::GetAction(BCInput::Sprint). */
namespace BCInput
{
	// Always
	inline const FName Look = TEXT("Look");
	inline const FName Menu = TEXT("Menu");
	inline const FName Map = TEXT("Map");
	inline const FName Journal = TEXT("Journal");
	inline const FName PhotoMode = TEXT("PhotoMode");
	inline const FName PushToTalk = TEXT("PushToTalk");
	inline const FName Ping = TEXT("Ping");
	/** A note for the people who make the game: "Tell us what's wrong here". */
	inline const FName TellUs = TEXT("TellUs");
	/** Shows and hides the list of keys at the side of the screen. */
	inline const FName Help = TEXT("Help");
	inline const FName CameraMode = TEXT("CameraMode");
	inline const FName SwitchCharacter = TEXT("SwitchCharacter");
	/** Hands over the ears while it is held. */
	inline const FName CoverEars = TEXT("CoverEars");
	// On foot
	inline const FName Move = TEXT("Move");
	inline const FName Walk = TEXT("Walk");
	inline const FName Sprint = TEXT("Sprint");
	inline const FName Crouch = TEXT("Crouch");
	inline const FName Jump = TEXT("Jump");
	inline const FName Cover = TEXT("Cover");
	/** Everything around the player: talk, doors, take, use, get in. */
	inline const FName Interact = TEXT("Interact");
	/** Only cars, for those who look for it on F. Interact does it too. */
	inline const FName EnterVehicle = TEXT("EnterVehicle");
	inline const FName Special = TEXT("Special");
	inline const FName Melee = TEXT("Melee");
	inline const FName HandsUp = TEXT("HandsUp");
	inline const FName OrderPartner = TEXT("OrderPartner");
	// Weapons, on foot and out of a car window
	inline const FName Fire = TEXT("Fire");
	inline const FName Aim = TEXT("Aim");
	inline const FName Reload = TEXT("Reload");
	inline const FName Holster = TEXT("Holster");
	inline const FName Throw = TEXT("Throw");
	inline const FName ShoulderSwap = TEXT("ShoulderSwap");
	inline const FName FireMode = TEXT("FireMode");
	inline const FName WeaponWheel = TEXT("WeaponWheel");
	inline const FName NextWeapon = TEXT("NextWeapon");
	inline const FName PreviousWeapon = TEXT("PreviousWeapon");
	inline const FName Weapon1 = TEXT("Weapon1");
	inline const FName Weapon2 = TEXT("Weapon2");
	inline const FName Weapon3 = TEXT("Weapon3");
	inline const FName Weapon4 = TEXT("Weapon4");
	// Vehicle
	inline const FName Throttle = TEXT("Throttle");
	inline const FName Brake = TEXT("Brake");
	inline const FName Steer = TEXT("Steer");
	inline const FName Handbrake = TEXT("Handbrake");
	inline const FName Horn = TEXT("Horn");
	inline const FName Headlights = TEXT("Headlights");
	inline const FName ExitVehicle = TEXT("ExitVehicle");
	inline const FName ChangeSeat = TEXT("ChangeSeat");
	inline const FName LookBack = TEXT("LookBack");
	inline const FName RadioNext = TEXT("RadioNext");
	inline const FName Engine = TEXT("Engine");
	// Menus and minigames
	inline const FName MenuMove = TEXT("MenuMove");
	inline const FName MenuAccept = TEXT("MenuAccept");
	inline const FName MenuBack = TEXT("MenuBack");
	inline const FName MenuPrevious = TEXT("MenuPrevious");
	inline const FName MenuNext = TEXT("MenuNext");
	/** Held down in a scene. MenuBack does the same at once. */
	inline const FName SkipScene = TEXT("SkipScene");

	// Mapping contexts
	inline const FName ContextCommon = TEXT("Common");
	inline const FName ContextFoot = TEXT("Foot");
	inline const FName ContextWeapon = TEXT("Weapon");
	inline const FName ContextVehicle = TEXT("Vehicle");
	inline const FName ContextMenu = TEXT("Menu");
	/** Beside a scene: takes the place of the weapons. */
	inline const FName ContextScene = TEXT("Scene");
}

/** One key the player changed. Stored in the user's settings file. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCKeyOverride
{
	GENERATED_BODY()

	/** As listed by GetBindings: the action, with a direction for axes, such as "Move.Forward". */
	UPROPERTY(Config, BlueprintReadWrite, Category = "BC") FName Binding;
	UPROPERTY(Config, BlueprintReadWrite, Category = "BC") bool bGamepad = false;
	UPROPERTY(Config, BlueprintReadWrite, Category = "BC") FKey Key;
};

/** A line of the controls screen. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCInputBinding
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "BC") FName Binding;
	UPROPERTY(BlueprintReadOnly, Category = "BC") FName Context;
	UPROPERTY(BlueprintReadOnly, Category = "BC") bool bGamepad = false;
	UPROPERTY(BlueprintReadOnly, Category = "BC") FKey Key;
	/** Sticks and mouse movement cannot be changed. */
	UPROPERTY(BlueprintReadOnly, Category = "BC") bool bCanChange = true;
};

/**
 * Every input action and mapping context of the game, built in code so that they need no assets and cannot be out of date.
 * Local only: nothing here is replicated.
 */
UCLASS()
class BCCORE_API UBCInputSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UBCInputSubsystem* Get(const UObject* WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Null, with an error in the log, for an unknown name. */
	const UInputAction* GetAction(FName Action) const;
	const UInputMappingContext* GetContext(FName Context) const;

	/** Turns a context on or off for a local player. Menu has the highest priority and hides keys it shares with the others. */
	void SetContextActive(const ULocalPlayer* Player, FName Context, bool bActive) const;
	bool IsContextActive(const ULocalPlayer* Player, FName Context) const;
	/** The line "keys bound" of BCReady.h: asks the engine whether somebody listens to each of the most important actions and which keys lead to them now. */
	BCReady::EAnswer Check(const APlayerController* Player, FString& OutWords) const;

	/** For the controls screen: only the keys that do something now. */
	TArray<FBCInputBinding> GetBindings() const;
	/** The key shown in a prompt; invalid when the action has none on that device, or is one of the extra keys and those are off. bEvenOff: for the page that turns them on. */
	FKey GetKey(FName Binding, bool bGamepad, bool bEvenOff = false) const;
	/** Changes a key and saves it. Returns the binding of the same context that lost this key, or none. */
	FName SetKey(FName Binding, bool bGamepad, FKey Key);
	void ResetKeys();

	/**
	 * The keys that nobody needs for anything, such as pointing, the camera or hands up: off until somebody turns them on (menu, More keys), so that a wrong key does nothing.
	 * Which they are: IsExtra in the .cpp.
	 */
	void SetMoreKeys(bool bOn);
	bool AreMoreKeysOn() const;

	/**
	 * For a trackpad, or for the arrow keys: the right hand looks, and a click shoots with the gun raised by itself. A tap on F keeps it raised, and Space shoots
	 * as well while it is (ABCPlayerController); so F is no key for cars there. Keys that somebody has changed stay as they are.
	 */
	void SetOneHand(bool bNew);
	bool IsOneHand() const { return bOneHand; }

private:
	void BuildContexts();
	void RefreshPlayers() const;
	FKey ResolveKey(int32 Row, bool bEvenOff = false) const;

	bool bOneHand = false;

	UPROPERTY() TMap<FName, TObjectPtr<UInputAction>> Actions;
	UPROPERTY() TMap<FName, TObjectPtr<UInputMappingContext>> Contexts;
};

#pragma once

#include "BCTypes.h"
#include "UObject/Interface.h"
#include "BCCharacterInterface.generated.h"

enum class EBCFallHow : uint8;
class AActor;
class AController;
class APawn;
class APlayerState;
class UPrimitiveComponent;
class USceneComponent;
class USkeletalMeshComponent;

/**
 * Everything other modules need from people and players. Implemented by BCCharacter. Get it with Cast<IBCCharacterInterface>(Actor).
 * Health, wounds, conditions and weapons are combat's: IBCCombatantInterface::Get(Actor) in BCCombatInterface.h.
 */

/** How the upper body holds what is in the hands. */
UENUM(BlueprintType)
enum class EBCHoldStance : uint8
{
	None,
	Pistol,
	/** Rifle, shotgun, BAR, Thompson: stock at the shoulder when aiming. */
	LongGun,
	Melee,
	Thrown,
	/** One heavy thing in both arms: crate, body, money bags. */
	Carry
};

UENUM(BlueprintType)
enum class EBCSeatPose : uint8
{
	Drive,
	Passenger,
	/** Leaning out of the window to shoot. */
	LeanOut,
	Chair,
	Motorcycle,
	Horse,
	/** On the running board, one hand on the car. */
	Stand
};

UENUM(BlueprintType)
enum class EBCEmotion : uint8
{
	Neutral,
	Happy,
	Angry,
	Afraid,
	Pain,
	Sad,
	Determined,
	Surprised
};

UENUM(BlueprintType)
enum class EBCPartnerOrder : uint8
{
	Follow,
	Wait,
	TakeCover,
	/** Use weapons freely. */
	Fight,
	/** Go to the place in the order. */
	GoTo
};

/** A place to sit. Replicated in full on the character, so late joiners see it. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCSeat
{
	GENERATED_BODY()

	/** Null when standing. */
	UPROPERTY(BlueprintReadWrite) TObjectPtr<AActor> Vehicle = nullptr;
	/** Component the person is attached to. It must exist on every machine (default subobject or net addressable). Null means the root. */
	UPROPERTY(BlueprintReadWrite) TObjectPtr<USceneComponent> Attach = nullptr;
	/** The socket sits at the hip point, X forward. */
	UPROPERTY(BlueprintReadWrite) FName Socket;
	UPROPERTY(BlueprintReadWrite) FVector_NetQuantize10 Offset = FVector_NetQuantize10(ForceInitToZero);
	UPROPERTY(BlueprintReadWrite) uint8 Index = 0;
	UPROPERTY(BlueprintReadWrite) EBCSeatPose Pose = EBCSeatPose::Passenger;

	bool operator==(const FBCSeat& Other) const
	{
		return Vehicle == Other.Vehicle && Attach == Other.Attach && Socket == Other.Socket && Offset == Other.Offset && Index == Other.Index && Pose == Other.Pose;
	}
	bool operator!=(const FBCSeat& Other) const { return !(*this == Other); }
};

/** What the save system keeps about a person. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCCharacterRecord
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, SaveGame) FName CastId;
	UPROPERTY(BlueprintReadWrite, SaveGame) FName Outfit;
	UPROPERTY(BlueprintReadWrite, SaveGame) FName Hat;
	UPROPERTY(BlueprintReadWrite, SaveGame) FName Mask;
	UPROPERTY(BlueprintReadWrite, SaveGame) FTransform Transform;
	UPROPERTY(BlueprintReadWrite, SaveGame) float Health = 100.f;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCCharacterInterface : public UInterface
{
	GENERATED_BODY()
};

/** Functions marked Server do nothing on clients. */
class IBCCharacterInterface
{
	GENERATED_BODY()

public:
	// Read anywhere
	/** 0 to 1. Only right for the owner and the server. */
	virtual float GetStaminaFraction() const = 0;
	/** 0 to 1; below 1 only under water. Only right for the owner and the server. */
	virtual float GetBreathFraction() const = 0;
	/** 0 to 1 while down: how much time is left. 1 otherwise. */
	virtual float GetBleedOutFraction() const = 0;
	/** 0 to 1 while somebody is reviving this person. */
	virtual float GetReviveFraction() const = 0;
	/** Cast id or resident id; none for passers-by. */
	virtual FName GetCastId() const = 0;
	/** Play style multiplier from cast.json, for example "vehicleGrip". 1 when there is none. */
	virtual float GetStyleMod(FName Key) const = 0;
	/** One of the up to six humans, or the partner of a solo player. */
	virtual bool IsPlayerSide() const = 0;
	virtual bool IsAimingNow() const = 0;
	virtual bool IsInCover() const = 0;
	virtual bool IsSprintingNow() const = 0;
	virtual bool IsMasked() const = 0;
	/** Has been put somewhere else, and waits until the ground there has loaded. */
	virtual bool IsHeldForGround() const { return false; }
	virtual const FBCSeat& GetSeat() const = 0;
	virtual EBCHoldStance GetHoldStance() const = 0;
	/** Where shots start and point: the camera for the local player, the replicated view for everybody else. */
	virtual void GetAimRay(FVector& OutOrigin, FVector& OutDirection) const = 0;
	/** Metres at which steps can be heard now. */
	virtual float GetNoiseRadius() const = 0;
	virtual USkeletalMeshComponent* GetBodyMesh() const = 0;

	// Server
	/** Starts (or, with false, stops) getting this person back on their feet. By must stay close; it takes a few seconds. */
	virtual void SetRevivedBy(APawn* By, bool bReviving) = 0;
	/** Falls over as a ragdoll and gets up after Seconds. */
	virtual void KnockDown(const FVector& ImpulseNs, float Seconds) = 0;
	/** The same, with the place that was hit in the world (zero: not known) and what hit it: BCFall. */
	virtual void KnockDownAt(const FVector& ImpulseNs, float Seconds, const FVector& At, EBCFallHow How) { KnockDown(ImpulseNs, Seconds); }
	virtual void EnterSeat(const FBCSeat& Seat) = 0;
	/** Leaves the seat and stands at Location if there is room, else at the nearest free spot. */
	virtual void LeaveSeat(const FVector& Location, const FRotator& Rotation) = 0;
	virtual void SetHoldStance(EBCHoldStance Stance) = 0;
	virtual void SetOutfit(FName Outfit) = 0;
	virtual void SetHat(FName Hat) = 0;
	virtual void SetMask(FName Mask, bool bOn) = 0;
	/** Multiplies ground speed until set back to 1. Each Source has its own value. */
	virtual void SetSpeedScale(FName Source, float Scale) = 0;
	/** No walking while any Source holds a lock (cutscene, tied up, dialogue). */
	virtual void SetMovementLocked(FName Source, bool bLocked) = 0;
	/** Plays a clip from the animation set for everyone, late joiners included if it loops. */
	virtual void PlayClip(FName Clip, bool bUpperBody, bool bLoop, float Rate) = 0;
	/**
	 * The hands go to At in the world: the knob of a door, a drawer, a dial, somebody's hand. With the clip of that name where there is one, and by itself where
	 * there is none; "reach" is only a hand that goes there and back. A loop goes on until StopClip.
	 */
	virtual void PlayReach(FName Clip, bool bLoop, const FVector& At) { PlayClip(Clip, true, bLoop, 1.f); }
	/** On the machine of the player and on the server. The body turns to it, unless they walk or aim; the camera takes Whom into the picture. */
	virtual void TurnTowards(const FVector& At, AActor* Whom = nullptr) {}
	/**
	 * On the machine of the player: a small step so that they stand at arm's length from Hand, for tall and small. Front: the side of the thing where one stands,
	 * or zero for the side where they are. Any step of their own ends it.
	 */
	virtual void StepBefore(const FVector& Hand, const FVector& Front) {}
	/** As PlayClip, with a root motion clip that is warped so that it ends at Target. The clip needs a Motion Warping window called "Target". */
	virtual void PlayWarpedClip(FName Clip, const FTransform& Target, float Rate) = 0;
	virtual void StopClip(FName Clip) = 0;
	/** Is this clip in their animation set? */
	virtual bool HasClip(FName Clip) const { return false; }
	/** Server. On foot to the door of this seat, round the car where it is in the way; Clip is the one that follows and says by its _l or _r which door. StopWalkToCar ends it. */
	virtual void WalkToCar(AActor* Vehicle, int32 Seat, FName Clip) {}
	virtual void StopWalkToCar() {}
	/** Server and own machine: the car to whose door they are walking. */
	virtual const AActor* GetCarAhead() const { return nullptr; }
	/** Server. One of the clips of BCCarClips.h, begun Skip seconds into it; below zero they wait at the door first. */
	virtual void PlayCarClip(FName Clip, const FTransform& Seat, float Rate, float Skip) { PlayWarpedClip(Clip, Seat, Rate); }
	/** Server: above 1 when they have just been hurt and everything has to go quicker. */
	virtual float GetHaste() const { return 1.f; }
	/** Server. One half of a scene for two, see BCPair.h: turned to Yaw at once. Without bPlay only the answer whether it could be played now. */
	virtual bool PlayPairClip(FName Clip, float Yaw, bool bPlay) { return false; }
	virtual void SetEmotion(EBCEmotion Emotion) = 0;
	/** Walks with a limp and loses no speed. */
	virtual void SetLimp(bool bOn) {}
	/** Head and eyes follow this actor; null returns them to normal. */
	virtual void SetGazeTarget(AActor* Target) = 0;
	/** Moves the person anywhere on the map and holds them until the ground there has loaded. */
	virtual void TeleportCharacter(const FVector& Location, const FRotator& Rotation) = 0;
	virtual void WriteRecord(FBCCharacterRecord& OutRecord) const = 0;
	virtual void ReadRecord(const FBCCharacterRecord& Record) = 0;

	// Cosmetic, on each machine
	/** The left hand holds this component (fore grip of a gun, crate handle). Null lets go. */
	virtual void SetLeftHandGrip(USceneComponent* Grip, FName Socket) = 0;
	/** Extra kick of the arms and shoulders, 0 to 1. */
	virtual void AddRecoilPose(float Strength) = 0;
	/** Opens the mouth for this long. */
	virtual void Speak(float Seconds) = 0;
	/** The same with the words, so that lips and pauses fit them. */
	virtual void SpeakLine(const FString& Line, float Seconds) { Speak(Seconds); }
	/** Loudness of the voice now, 0 to 1, from whoever plays it; ask again at least ten times a second. Without it the mouth moves by itself. */
	virtual void SetVoiceLevel(float Level) {}
	/** Somebody beside them speaks for so long: head and eyes turn there when nothing else holds them. */
	virtual void NoticeVoice(AActor* Speaker, float Seconds) {}
	/** A shot, an explosion or a horn that they did not expect. 1 is right beside the ear. */
	virtual void NoticeBang(const FVector& Where, float Strength) {}
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCPlayerInterface : public UInterface
{
	GENERATED_BODY()
};

/** Implemented by the player controller. */
class IBCPlayerInterface
{
	GENERATED_BODY()

public:
	/** The person this player is, also while the controller possesses a car. */
	virtual APawn* GetPlayerCharacter() const = 0;
	/** Local. Menus and cutscenes: the character ignores input while any Source blocks it. */
	/** Whoever blocks says so again in every frame. A Source that has been silent for a second counts as forgotten, and ten seconds later the controller takes its block away. */
	virtual void SetInputBlocked(FName Source, bool bBlocked) = 0;
	/** Local. Whoever reads keys of their own asks this first: a page, a scene or a wheel has them. */
	virtual bool IsInputBlocked() const { return false; }
	/** Local. Degrees; recovers by itself. */
	virtual void AddCameraRecoil(float Pitch, float Yaw) = 0;
	/** Local. 0 to 1. */
	virtual void AddCameraShake(float Strength) = 0;
	/** Local. Cutscenes: look through this actor or its camera component; null returns with a blend. */
	virtual void SetCameraOverride(AActor* ViewActor, float BlendSeconds) = 0;
	/** Local. */
	virtual bool IsFirstPerson() const = 0;
	/** Asks the server to become another member of the cast. */
	virtual void RequestCast(FName CastId) = 0;
	/** Asks the server to swap with the partner. */
	virtual void RequestSwitchCharacter() = 0;
	/** Server, for missions: the story decides who is played, also with stars on the head, and nobody has to ask. Not in handcuffs or a cell. bPartner: into the body of the partner. */
	virtual void ChangeForStory(FName CastId, bool bPartner) = 0;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCPartnerBrain : public UInterface
{
	GENERATED_BODY()
};

/** Implemented by the AIController that plays the partner. Server only. BCCharacter has a complete one; set PartnerControllerClass in DefaultBCCharacter.ini to replace it. */
class IBCPartnerBrain
{
	GENERATED_BODY()

public:
	virtual void SetLeader(APawn* Leader) = 0;
	virtual void GiveOrder(EBCPartnerOrder Order, const FVector& Place) = 0;
	virtual EBCPartnerOrder GetOrder() const = 0;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCPartyInterface : public UInterface
{
	GENERATED_BODY()
};

/** The players and their characters. Implemented by a component on the game state. Server only unless it says otherwise. */
class IBCPartyInterface
{
	GENERATED_BODY()

public:
	/** Any machine: the characters of all players and the partner. */
	virtual void GetParty(TArray<APawn*>& Out) const = 0;
	/** The computer-controlled partner, or null. */
	virtual APawn* GetPartner() const = 0;
	/** Any machine: why this player may not become somebody else now, in a sentence for them. Empty when they may. The law files people by their name in the cast. */
	virtual FString GetSwitchProblem(const APlayerState* Player, bool bStory = false) const { return FString(); }
	/** Healthy again at the nearest doctor, or at the nearest police station after an arrest. */
	virtual void Respawn(APawn* Person, bool bCustody) = 0;
	/**
	 * Reconnecting: gives a waiting character back. Key is the player's unique net id as text; without one it is "<network address>/<player name>".
	 * It happens by itself for a player who joins with the same key.
	 */
	virtual bool Reclaim(AController* Player, const FString& Key) = 0;
	/** A character waits for this key, so its player may enter a full game. */
	virtual bool IsHeld(const FString& Key) const = 0;
	/** They are on the way back in: keep the character for at least so many more seconds. */
	virtual void ExtendHold(const FString& Key, float Seconds) = 0;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCWaterProviderInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Implemented by a UWorldSubsystem that knows where rivers and lakes are. Its class path goes into Config/DefaultBCCharacter.ini.
 * It must give the same answer on the server and on clients, from data and not from what has streamed in.
 */
class IBCWaterProviderInterface
{
	GENERATED_BODY()

public:
	/** True when Location is above or in water. Heights in world centimetres, current in cm/s. */
	virtual bool GetWaterAt(const FVector& Location, float& OutSurfaceZ, FVector& OutCurrent) const = 0;
};

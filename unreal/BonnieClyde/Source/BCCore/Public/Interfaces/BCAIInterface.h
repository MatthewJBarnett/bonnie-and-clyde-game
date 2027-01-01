#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "UObject/Interface.h"
#include "BCAIInterface.generated.h"

enum class EBCFallHow : uint8;
class APawn;
class APlayerState;

UENUM(BlueprintType)
enum class EBCAIFaction : uint8 { Civilian, Guard, Police, Ranger, Criminal, Gang };

UENUM(BlueprintType)
enum class EBCAIRole : uint8 { Civilian, Clerk, Guard, Police, Gunman, Companion };

/** What a person is doing right now. Replicated; late joiners get it with the actor. */
UENUM(BlueprintType)
enum class EBCAIBehavior : uint8
{
	Idle, Stroll, Work, Sit, Talk, Gawk, Watch, Flee, Cower, Phone, Surrender, Held, Follow, Guard, Investigate, Combat, Arrest, MoveTo, Ride, Revive, Down, Dead
};

UENUM(BlueprintType)
enum class EBCAIStimulus : uint8 { Gunshot, Explosion, Body, Crime, Noise, WeaponDrawn, Horn, Fire };

UENUM(BlueprintType)
enum class EBCAIOrder : uint8 { Follow, Hold, Attack, CoverMe, WatchCrowd, StandDown, GetIn, GetOut };

/** Something that can be seen or heard. Send these on the server only. */
USTRUCT(BlueprintType, meta = (ScriptName = "BCAIStimulusReport"))
struct FBCAIStimulus
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "AI") EBCAIStimulus Type = EBCAIStimulus::Noise;
	UPROPERTY(BlueprintReadWrite, Category = "AI") FVector Position = FVector::ZeroVector;
	/** Centimetres. 0 uses the usual radius of the type. */
	UPROPERTY(BlueprintReadWrite, Category = "AI") float Radius = 0.f;
	/** 0 to 1.5. */
	UPROPERTY(BlueprintReadWrite, Category = "AI") float Severity = 1.f;
	/** Who caused it, usually a pawn. */
	UPROPERTY(BlueprintReadWrite, Category = "AI") TObjectPtr<AActor> Source = nullptr;
	/** The one it happened to; that person does not react a second time. */
	UPROPERTY(BlueprintReadWrite, Category = "AI") TObjectPtr<AActor> Victim = nullptr;
	/** What a witness would call it on the telephone: murder, armed_robbery, assault... */
	UPROPERTY(BlueprintReadWrite, Category = "AI") FName Crime;
};

USTRUCT(BlueprintType)
struct FBCAISpawn
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "AI") FTransform Transform;
	UPROPERTY(BlueprintReadWrite, Category = "AI") EBCAIRole Role = EBCAIRole::Civilian;
	UPROPERTY(BlueprintReadWrite, Category = "AI") EBCAIFaction Faction = EBCAIFaction::Civilian;
	/** A look in the population asset, such as man_town, deputy or banker. */
	UPROPERTY(BlueprintReadWrite, Category = "AI") FName Look = TEXT("man_town");
	/** A mission or resident id. Also the key of a companion's loyalty. */
	UPROPERTY(BlueprintReadWrite, Category = "AI") FName Id;
	UPROPERTY(BlueprintReadWrite, Category = "AI") FString Name;
	/** revolver, colt45, shotgun, sawed_off, rifle, bar, thompson, or none. */
	UPROPERTY(BlueprintReadWrite, Category = "AI") FName Weapon;
	UPROPERTY(BlueprintReadWrite, Category = "AI") float Health = 100.f;
	/** 0 to 1. Negative picks one that suits the role. */
	UPROPERTY(BlueprintReadWrite, Category = "AI") float Skill = -1.f;
	UPROPERTY(BlueprintReadWrite, Category = "AI") float Bravery = -1.f;
	/** Stays within this distance of the start while calm. 0 stays put. */
	UPROPERTY(BlueprintReadWrite, Category = "AI") float HomeRadius = 0.f;
	/** Fights this one at once. */
	UPROPERTY(BlueprintReadWrite, Category = "AI") TObjectPtr<AActor> Enemy = nullptr;
	/** The player a companion rides with. */
	UPROPERTY(BlueprintReadWrite, Category = "AI") TObjectPtr<AActor> Leader = nullptr;
	/** Cannot be killed, only knocked down. */
	UPROPERTY(BlueprintReadWrite, Category = "AI") bool bEssential = false;
	/** Stays when nobody is near. */
	UPROPERTY(BlueprintReadWrite, Category = "AI") bool bPersistent = true;
	UPROPERTY(BlueprintReadWrite, Category = "AI") int32 Seed = 0;
	/** Years, for the voice. 0: not known, then the body decides. */
	UPROPERTY(BlueprintReadWrite, Category = "AI") float Age = 0.f;
	/** Somebody who calls out what they sell: vendor. */
	UPROPERTY(BlueprintReadWrite, Category = "AI") FName Trade;
};

/** A car of the ambient traffic, which is not an actor anybody else can find. For engine sound, horns and steam on this machine. */
USTRUCT(BlueprintType)
struct FBCAITrafficCar
{
	GENERATED_BODY()

	/** The same car keeps its number while it is near. */
	UPROPERTY(BlueprintReadOnly, Category = "AI") int32 Id = 0;
	UPROPERTY(BlueprintReadOnly, Category = "AI") FName Model;
	UPROPERTY(BlueprintReadOnly, Category = "AI") FVector Location = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly, Category = "AI") FVector Velocity = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly, Category = "AI") bool bHorn = false;
	/** Standing at the side with the engine boiling. */
	UPROPERTY(BlueprintReadOnly, Category = "AI") bool bBroken = false;
};

/** How much it matters that a voice is heard, the least first. The places of each rank: UBCPerceptionSubsystem::MayAsk. */
enum class EBCVoiceRank : uint8
{
	/** Small talk that nobody asked for. */
	Talk,
	/** A remark with a reason: pushed, a horn, something to look at, a sale. */
	Call,
	/** Fright: people run, lie down, scream. */
	Fear,
	/** Said to somebody's face: orders of the police, a guard, a warning, a plea. */
	Direct,
	/** A player has asked with the key. Always heard. */
	Answer
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCAIPerson : public UInterface
{
	GENERATED_BODY()
};

/** Every person who is not a player. Reads work on any machine; changes work on the server. */
class IBCAIPerson
{
	GENERATED_BODY()

public:
	virtual EBCAIBehavior GetBehavior() const = 0;
	virtual EBCAIFaction GetFaction() const = 0;
	virtual EBCAIRole GetAIRole() const = 0;
	/** For the voice. */
	virtual bool IsFemale() const { return false; }
	virtual FName GetPersonId() const = 0;
	virtual FString GetPersonName() const = 0;
	virtual bool IsAliveAndUp() const = 0;
	virtual FName GetWeaponId() const = 0;
	/** The story needs them: guards and people who gave up die only by a player's own hand. */
	virtual bool IsEssential() const { return false; }
	/** Server. Combat has just given them a body that can be hurt. Health, weapon and reactions are set up now, not a frame after the first bullet. */
	virtual void CombatReady() {}

	/** Mission control: walk or run somewhere and stay until released. OnDone gets true on arrival. */
	virtual void CommandMove(const FVector& Destination, bool bRun, TFunction<void(bool)> OnDone) = 0;
	/** Holds one behaviour until ReleaseCommand. */
	virtual void CommandBehavior(EBCAIBehavior Behavior, AActor* Focus) = 0;
	virtual void ReleaseCommand() = 0;
	/** For errands: the command that was given last ends by itself when there are shots, a gun in the face or a wound, and the person decides alone. OnDone gets false. */
	virtual void SetCommandSoft() {}
	virtual void SetEnemy(AActor* Enemy) = 0;
	/** Server. Whom they are fighting, or null. */
	virtual AActor* GetEnemyActor() const { return nullptr; }
	/** Ids of what By may do to this person now: talk, rob, hostage, release, send_away, revive, loot, give, order_quiet. */
	virtual void GetActions(const APawn* By, TArray<FName>& OutActions) const = 0;
	/** Runs one of those on the server, checking distance and state again. */
	virtual bool DoAction(FName Action, APawn* By) = 0;
	/** Shows and speaks a line. Everyone near hears it. */
	virtual void Say(const FString& Line) = 0;
	/** Server. One of these that nobody has said lately: ten minutes for what is urgent, an evening for a remark. Says nothing when all are too fresh, except bAnswer: then the one longest ago. */
	virtual bool SayOneOf(const TArray<FString>& Lines, bool bUrgent, bool bAnswer = false) { return false; }
	/** Any machine. The line belonging to the latest BC.Event.AI.Speech of this person. */
	virtual FString GetLastLine() const = 0;
	/** Any machine. The kind of voice of that line, see BCVoiceLines::FindKind. None: too many talk at once, it can only be read. */
	virtual FName GetLastVoice() const { return NAME_None; }
	/** Any machine. The last line was an answer to this one, who had spoken to them. */
	virtual bool WasSaidTo(const APawn* By) const { return false; }
	/** Server. They stay here for their work, and this is the way they look at it. */
	virtual void SetPostYaw(float Yaw) {}
	/** Any machine. Whom that line answers: a player who has pressed the key for it. Null: said to anybody. */
	virtual const APawn* GetLastAsker() const { return nullptr; }
	/** Any machine. How much that line matters: how loud it is, and whether it is written. */
	virtual EBCVoiceRank GetLastRank() const { return EBCVoiceRank::Direct; }
	/** Any machine, called by the audio: the lips follow the letters for Seconds. An empty line shuts the mouth. */
	virtual void SpeakLine(const FString& Line, float Seconds) {}
	/** Server. Thrown over by a car, a blow or a blast, as IBCCharacterInterface::KnockDown: every machine sees the fall; who lives gets up after Seconds. */
	virtual void KnockDown(const FVector& ImpulseNs, float Seconds) {}
	/** The same, with the place that was hit in the world (zero: not known) and what hit it: BCFall. */
	virtual void KnockDownAt(const FVector& ImpulseNs, float Seconds, const FVector& At, EBCFallHow How) { KnockDown(ImpulseNs, Seconds); }
	/** Server, for the test runover. World seconds: X when they last noticed the car of a player, Y when they move because of it (0: rooted to the spot). */
	virtual FVector2D GetCarNoticed() const { return FVector2D::ZeroVector; }
	/** Server. One half of a scene for two, see BCPair.h. Without bPlay only the answer whether it could be played now. */
	virtual bool PlayPairClip(FName Clip, float Yaw, bool bPlay) { return false; }
	/**
	 * Server. What they do with hands and body while they stand, sit or work: sweep read sew haul play wrench wash cook ... (BCNPCActs.cpp). Shown on every machine as
	 * long as they are calm and on the spot; changes nothing of what they decide. None: back to what the body chooses by itself.
	 */
	virtual void ShowAct(FName Act) {}
	/** Puts the person in a seat of a vehicle, or takes them out with null. */
	virtual void SetVehicle(APawn* Vehicle, int32 Seat) = 0;
	/** Is there a clip of this name for them? */
	virtual bool HasClip(FName Clip) const { return false; }
	/**
	 * Server. Pulled out of the car they sit in, to Stand (the middle of the body, turned away from the car), in Seconds, in which they can do nothing else.
	 * With the clip where there is one, else along the way out of the door. False when they sit in no car.
	 */
	virtual bool BeDragged(const FTransform& Stand, FName Clip, float Rate, float Seconds) { return false; }
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCAITarget : public UInterface
{
	GENERATED_BODY()
};

/** Optional, for player characters and other pawns people should judge correctly. Without it they are seen by movement alone. */
class IBCAITarget
{
	GENERATED_BODY()

public:
	virtual bool IsGunOut() const { return false; }
	virtual bool IsAiming() const { return false; }
	virtual bool IsMasked() const { return false; }
	virtual bool IsDisguised() const { return false; }
	virtual bool IsDowned() const { return false; }
	virtual bool IsCrouching() const { return false; }
	/** The vehicle this pawn sits in, if any. */
	virtual APawn* GetCurrentVehicle() const { return nullptr; }
	/** Play-style multiplier from cast.json: detection, noise, crowdPanic, crowdControl, witnessReports... 1 when there is none. */
	virtual float GetCastMod(FName Key) const { return 1.f; }
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCAIVehicle : public UInterface
{
	GENERATED_BODY()
};

/** For vehicles computers can drive. */
class IBCAIVehicle
{
	GENERATED_BODY()

public:
	virtual void SetAIControls(float Throttle, float Brake, float Steering, bool bHandbrake) = 0;
	virtual int32 FindFreeSeat(bool bDriver) const = 0;
	virtual FTransform GetSeatTransform(int32 Seat) const = 0;
	/** Model id and paint seed, applied before the vehicle is shown. */
	virtual void SetAppearance(FName Model, int32 PaintSeed) = 0;
	virtual void SetEngineOn(bool bOn) = 0;
	/** A person of ours took or left a seat. Pawn is null when the seat becomes free. */
	virtual void SetSeatOccupant(int32 Seat, APawn* Pawn) = 0;
	/** The body in the space of the actor: how long and wide it stands in the road. */
	virtual FBox GetFootprint() const { return FBox(FVector(-200.0, -82.0, 0.0), FVector(200.0, 82.0, 170.0)); }
};

/** Where, how far it frightens (cm), how loud it is there (0 to 1), who made it. At a distance d the fright is Loud * (1 - d / Reach) squared, as for people. */
DECLARE_MULTICAST_DELEGATE_FourParams(FBCBangHeard, const FVector&, float, float, const AActor*);

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCAIService : public UInterface
{
	GENERATED_BODY()
};

/** People, crowds, traffic and what they notice. Lives on the game state. Everything here is for the server unless it says otherwise. */
class IBCAIService
{
	GENERATED_BODY()

public:
	/** Null before the world has started. */
	static IBCAIService* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const AGameStateBase* State = World ? World->GetGameState() : nullptr;
		return State ? Cast<IBCAIService>(State->FindComponentByInterface(UBCAIService::StaticClass())) : nullptr;
	}

	// ---- perception, shared by the law, missions and residents
	virtual void ReportStimulus(const FBCAIStimulus& Stimulus) = 0;
	/** Any machine, for the eye only: somebody speaks for so long, and people beside them turn their heads. */
	virtual void NoticeVoice(AActor* Speaker, float Seconds) {}
	/** Any machine, for the eye only: every shot, explosion and horn that makes people jump. For horses. Null: nobody tells. */
	virtual FBCBangHeard* GetBangs() { return nullptr; }
	/** Everyone who can see Position now, including passers-by who are not full characters yet: those are made real first. */
	virtual void GetWitnesses(const FVector& Position, float Radius, const AActor* Suspect, TArray<AActor*>& OutWitnesses) = 0;
	virtual bool CanSee(const AActor* Viewer, const AActor* Target, float Range) = 0;
	/** 0 to 1 each, and heat 0 to 5. Call whenever they change. */
	virtual void SetPublicMood(float Fame, float Sympathy, int32 Heat) = 0;
	/** 0 to 1 each. Thins the streets and slows the traffic. */
	virtual void SetWeather(float Rain, float Dust, float Cold) = 0;

	// ---- people
	virtual APawn* SpawnNPC(const FBCAISpawn& Spawn) = 0;
	/** Makes the first passer-by on a line real, so that a bullet or a click has something to hit. */
	virtual APawn* PromoteCrowdOnRay(const FVector& Start, const FVector& End, float Radius) = 0;
	virtual void PromoteCrowdInRadius(const FVector& Position, float Radius, int32 Max, TArray<APawn*>& OutPeople) = 0;
	/** Any machine. Where a line first meets a passer-by who is only a figure: they have no collision, and an aim that does not know them goes past them. */
	virtual bool FindCrowdOnRay(const FVector& Start, const FVector& End, float Radius, FVector& OutPoint) const { return false; }
	/** Server. A passing car that is only a picture and stands in this line becomes a real one with a driver. Null when there is none. */
	virtual APawn* PromoteTrafficOnRay(const FVector& Start, const FVector& End) { return nullptr; }
	/** Any machine. */
	virtual int32 CountCrowd(const FVector& Position, float Radius) const = 0;
	/** On this computer everybody who belongs in the street is drawn, and every car. The picture opens then. */
	virtual bool IsStreetFull() const { return true; }

	// ---- gang
	virtual bool GiveOrder(APawn* Leader, EBCAIOrder Order, AActor* Target, const FVector& Position) = 0;
	virtual float GetLoyalty(FName CompanionId) const = 0;
	virtual void AddLoyalty(FName CompanionId, float Delta) = 0;

	// ---- roads
	/** Any machine. A point on the right-hand lane of the nearest road, facing along it. */
	virtual bool FindRoadPoint(const FVector& Near, float MaxDistance, FTransform& OutTransform) const = 0;
	/** Any machine. */
	virtual bool FindRoadRoute(const FVector& From, const FVector& To, TArray<FVector>& OutPoints) const = 0;
	/** Any machine with a screen. Moving ambient cars within Radius of a point; real vehicles are found through BCVehicles. */
	virtual void GetTraffic(const FVector& Position, float Radius, TArray<FBCAITrafficCar>& Out) const = 0;
	/** Traffic stops short of this place and new cars take other roads. Seconds 0 opens it again. */
	virtual void CloseRoad(const FVector& Position, float Radius, float Seconds) = 0;
	/** Server: no ambient car stands parked here for a while. One that somebody has moved, damaged or sat in stays, and so does one that a player sees who is not in Watching: those who look at a scene and not at the street. They come back later, when nobody looks. */
	virtual void KeepParkingFree(const FVector& Position, float Radius, float Seconds, const TArray<TObjectPtr<APlayerState>>& Watching) {}
	/** Server, while the screen is dark: nobody of the street stands or walks nearer than Width to this line for so long. */
	virtual void KeepPictureFree(const FVector& From, const FVector& To, float Width, float Seconds) {}
	/** Server: the companions of this player do as they are told. False when there are none, or none who listen. */
	virtual bool OrderGang(APawn* Leader, EBCAIOrder Order, AActor* Target, const FVector& Position) { return false; }
	virtual APawn* SpawnDrivenVehicle(FName Model, const FTransform& Transform, const FBCAISpawn& Driver) = 0;
	/** The computer drives Vehicle to a place, or after Chase. Speed in cm/s. */
	virtual bool DriveTo(APawn* Vehicle, const FVector& Destination, AActor* Chase, float Speed, bool bSiren) = 0;
	virtual void StopDriving(APawn* Vehicle) = 0;
};

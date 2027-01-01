#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/Interface.h"
#include "BCAudioInterface.generated.h"

class AActor;
class APlayerState;
class USceneComponent;

/**
 * Sound for other modules. Most of it happens by itself: guns, cars, trains, steps, doors, weather, crowds and music follow the FX events and replicated state.
 * Names of sounds are in SourceArt/audio/manifest.json, for example "cash_register", "safe_tumbler", "telephone".
 */

/** The faders of the settings page. */
UENUM(BlueprintType)
enum class EBCVolume : uint8
{
	Master,
	Music,
	Effects,
	Ambience,
	/** People in the game. */
	Voice,
	Interface,
	Radio,
	/** The other players' microphones. */
	Chat,
	Count UMETA(Hidden)
};

/** Things that change how everything sounds. Several can be on at once. */
UENUM(BlueprintType)
enum class EBCMixState : uint8
{
	/** A page covers the screen: the world steps back. */
	Menu,
	/** Voices and music first. */
	Cutscene,
	/** The world stays, everything else waits: a safe dial, eavesdropping. */
	Focus,
	Underwater,
	/** Ears ringing after a blast. Set by the module itself. */
	Concussed,
	Count UMETA(Hidden)
};

/** A line of a mission, as the server has announced it to everybody who is part of it. */
struct FBCStoryLine
{
	/** Null: a voice over the pictures, a letter that is read out, the radio. In the ears then, dry. */
	AActor* Speaker = nullptr;
	FName SpeakerId;
	FString Text;
	/** The server has given it the length of its recording. False: there is none, and it is only written. */
	bool bVoiced = false;
	/** Seconds since it began, by the server's clock; negative: that long until it begins. */
	float Into = 0.f;
	float Seconds = 0.f;
};

/** A voice of the street that was really played on this machine. For the check "heard". */
struct FBCHeardVoice
{
	TWeakObjectPtr<const AActor> Speaker;
	/** Empty: a scream or a laugh without words. */
	FString Line;
	/** World time. */
	double Time = 0.0;
	float Metres = 0.f;
};

/** The player at this machine. Null on a dedicated server: always test it. Nothing here is sent to anybody. */
UCLASS(Abstract)
class BCCORE_API UBCAudioServiceBase : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UBCAudioServiceBase* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		return World ? World->GetSubsystem<UBCAudioServiceBase>() : nullptr;
	}

	virtual bool HasSound(FName Sound) const PURE_VIRTUAL(UBCAudioServiceBase::HasSound, return false;);
	/** Once, at a place. Far sounds arrive late. */
	virtual void PlayAt(FName Sound, const FVector& Location, float Volume = 1.f, float Pitch = 1.f) PURE_VIRTUAL(UBCAudioServiceBase::PlayAt, );
	/** Once, in the player's ears: menus, hands, the dial in front of the face. */
	virtual void PlayFlat(FName Sound, float Volume = 1.f, float Pitch = 1.f) PURE_VIRTUAL(UBCAudioServiceBase::PlayFlat, );
	/** Goes on until StopLoop, or until Attach is gone. Null Attach: in the ears. Returns 0 when the sound does not exist. */
	virtual int32 StartLoop(FName Sound, USceneComponent* Attach, float Volume = 1.f, float Pitch = 1.f) PURE_VIRTUAL(UBCAudioServiceBase::StartLoop, return 0;);
	virtual void SetLoop(int32 Handle, float Volume, float Pitch) PURE_VIRTUAL(UBCAudioServiceBase::SetLoop, );
	virtual void StopLoop(int32 Handle, float FadeSeconds = 0.2f) PURE_VIRTUAL(UBCAudioServiceBase::StopLoop, );

	/** Somebody says a line: the recording, and the mouth moves with it. Without one nothing is heard and no mouth moves. Returns the seconds it takes, or would take to read. */
	virtual float Speak(AActor* Speaker, const FString& Line, FName SpeakerId = NAME_None) PURE_VIRTUAL(UBCAudioServiceBase::Speak, return 0.f;);

	/** A line of the story. One at a time: it stops the one before, and bystanders do not murmur into a recording. */
	virtual void SpeakStory(const FBCStoryLine& Line) PURE_VIRTUAL(UBCAudioServiceBase::SpeakStory, );
	/** Skipped, failed, over: the voice stops at once. */
	virtual void StopStory() PURE_VIRTUAL(UBCAudioServiceBase::StopStory, );
	/** Loads the recordings of these lines, in the voices of these players, in the background and lets go of the ones before. No mission: lets go of all. */
	virtual void PrepareStory(FName Mission, const TArray<FString>& Lines, const TArray<FName>& Party) PURE_VIRTUAL(UBCAudioServiceBase::PrepareStory, );
	/** 0 to 1: how loud the recording is that this person speaks right now. Negative when none is playing: the mouth then goes by the letters. Cheap, and the same on every machine. */
	/** What was heard of the street since that world time, the last hundred at most. */
	virtual void GetHeard(double Since, TArray<FBCHeardVoice>& Out) const {}
	/** How many crashes of the car this player sits in have been heard, and of the last one how hard it was, m/s, and how loud. */
	virtual int32 GetCrashes(float& OutBlow, float& OutLoud) const { return 0; }
	virtual float GetVoiceLevel(const AActor* Speaker) const PURE_VIRTUAL(UBCAudioServiceBase::GetVoiceLevel, return -1.f;);

	/**
	 * Music that wins over everything else on this machine: title screen, minigames. None gives the choice back.
	 * menu explore town blues sorrow romance tension chase shootout speakeasy church newsreel finale, or silence.
	 */
	virtual void SetMusic(FName Mood) PURE_VIRTUAL(UBCAudioServiceBase::SetMusic, );
	/** A few bars: passed failed discovery chapter busted star evaded. */
	virtual void PlaySting(FName Sting) PURE_VIRTUAL(UBCAudioServiceBase::PlaySting, );
	/** Every Source that turns a state on must turn it off again. */
	virtual void SetMixState(EBCMixState State, FName Source, bool bOn) PURE_VIRTUAL(UBCAudioServiceBase::SetMixState, );
	/** 0 to 1. The settings page does not need it: audio.master, audio.music... are read from UBCUIServiceBase::GetSetting by themselves, and win. */
	virtual void SetVolume(EBCVolume Bus, float Volume) PURE_VIRTUAL(UBCAudioServiceBase::SetVolume, );
	virtual float GetVolume(EBCVolume Bus) const PURE_VIRTUAL(UBCAudioServiceBase::GetVolume, return 1.f;);

	/** Asks the server to turn the dial of the car this player sits in: next station, then off. The key RadioNext does the same. */
	virtual void RequestNextStation() PURE_VIRTUAL(UBCAudioServiceBase::RequestNextStation, );
	/** The station playing in a car, for the HUD: "WDAL Dallas". Empty when it is off. */
	virtual FString GetStationName(const AActor* Vehicle) const PURE_VIRTUAL(UBCAudioServiceBase::GetStationName, return FString(););

	/** 0 to 1: how loud this player's microphone should be here, with distance and walls. For meters over the head. */
	virtual float GetChatLevel(const APlayerState* Speaker) const PURE_VIRTUAL(UBCAudioServiceBase::GetChatLevel, return 0.f;);
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCAudioWorldInterface : public UInterface
{
	GENERATED_BODY()
};

/** Sounds that belong to the world and go on: alarms, record players, car radios, news. On the game state, so somebody who joins later hears them too. Server only unless it says otherwise. */
class IBCAudioWorldInterface
{
	GENERATED_BODY()

public:
	static IBCAudioWorldInterface* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const AGameStateBase* State = World ? World->GetGameState() : nullptr;
		return State ? Cast<IBCAudioWorldInterface>(State->FindComponentByInterface(UBCAudioWorldInterface::StaticClass())) : nullptr;
	}

	/**
	 * Starts, or replaces, the sound with this Id. Sound is a name from the manifest, or a station: "station:dallas".
	 * It follows Anchor when there is one, which must be replicated. Seconds 0: until StopWorldSound.
	 */
	virtual void StartWorldSound(FName Id, FName Sound, const FVector& Location, AActor* Anchor = nullptr, float Seconds = 0.f, float Volume = 1.f) = 0;
	virtual void StopWorldSound(FName Id) = 0;
	/** None turns it off. dallas, border or farm. */
	virtual void SetVehicleStation(AActor* Vehicle, FName Station) = 0;
	/** Any machine. */
	virtual FName GetVehicleStation(const AActor* Vehicle) const = 0;
	/** The announcer breaks in on every station: robbery chase help quiet blizzard. Waits its turn; the same item is not repeated within ten minutes. */
	virtual void PostBulletin(FName Kind) = 0;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCVoiceTransport : public UInterface
{
	GENERATED_BODY()
};

/**
 * What carries the microphones, implemented by the online service (the same object that UBCOnlineServiceBase::Get returns).
 * It moves the voices; this module decides how loud each one is here and tells it ten times a second. Both functions only touch this machine.
 */
class IBCVoiceTransport
{
	GENERATED_BODY()

public:
	/** Gain 0 to 1. Pan -1 left to 1 right. Muffle 0 clear to 1 behind a wall; a transport without filters may ignore Pan and Muffle. */
	virtual void SetSpeakerMix(const APlayerState* Speaker, float Gain, float Pan, float Muffle) = 0;
	/** Sound is arriving from this player right now. */
	virtual bool IsSpeaking(const APlayerState* Speaker) const = 0;
};

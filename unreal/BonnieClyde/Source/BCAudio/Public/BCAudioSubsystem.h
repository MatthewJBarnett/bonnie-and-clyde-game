#pragma once

#include "BCAudioSettings.h"
#include "BCTypes.h"
#include "Interfaces/BCAudioInterface.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "GameplayTagContainer.h"
#include "BCAudioSubsystem.generated.h"

class APlayerController;
class UAudioComponent;
class UBCAudioSubsystem;
class UBCAudioWorldComponent;
class FBCAudioCars;
class FBCAudioAmbience;
class FBCAudioMusic;
class FBCAudioRadio;
class FBCAudioChat;
class USoundBase;
struct FBCVoiceLine;
struct FHitResult;
struct FStreamableHandle;

/** Where the ears are. */
struct FBCEars
{
	FVector Location = FVector::ZeroVector;
	FVector Front = FVector::ForwardVector;
	FVector Right = FVector::RightVector;
	FVector Velocity = FVector::ZeroVector;
};

/** What is around them. */
struct FBCSpace
{
	/** open street woods hills room hall cave car */
	FName Name;
	/** 0 under the sky to 1 in a room, gliding. */
	float Inside = 0.f;
	/** The use of the building they are in: bank, cafe, home... */
	FName Use;
	FName Building;
	/** Place that contains or is nearest to the ears, and the town they are in, if any. */
	FName Town;
	FName Region;
	bool bUnderwater = false;
};

/** How one loop should sound now. */
struct FBCDrive
{
	FName Sound;
	/** Null: in the ears. */
	const FVector* At = nullptr;
	float Volume = 1.f;
	float Pitch = 1.f;
	/** Hz; 0 leaves it open. */
	float LowPass = 0.f;
	/** Seconds into the sound, when it has to be started. */
	float From = 0.f;
	/** Instead of the sound's own. */
	FName Shape;
	FName Bus;
};

/** A loop that is started when it can be heard and stopped when it cannot. Call Drive every frame. */
struct FBCLoopVoice
{
	void Drive(UBCAudioSubsystem& Audio, const FBCDrive& How);
	void Stop(float Fade = 0.2f);
	FName GetSound() const { return Sound; }
	/** The engine really plays it, not only that it was asked to. */
	bool IsPlaying() const;

private:
	TWeakObjectPtr<UAudioComponent> Component;
	FName Sound;
	bool bPlaced = false;
	float Quiet = 0.f;
};

/** Everything heard on this machine. Never on a dedicated server. Reads replicated state and the FX events; sends nothing. */
UCLASS()
class BCAUDIO_API UBCAudioSubsystem : public UBCAudioServiceBase
{
	GENERATED_BODY()

public:
	// UBCAudioServiceBase
	virtual bool HasSound(FName Sound) const override;
	virtual void PlayAt(FName Sound, const FVector& Location, float Volume = 1.f, float Pitch = 1.f) override;
	virtual void PlayFlat(FName Sound, float Volume = 1.f, float Pitch = 1.f) override;
	virtual int32 StartLoop(FName Sound, USceneComponent* Attach, float Volume = 1.f, float Pitch = 1.f) override;
	virtual void SetLoop(int32 Handle, float Volume, float Pitch) override;
	virtual void StopLoop(int32 Handle, float FadeSeconds = 0.2f) override;
	virtual float Speak(AActor* Speaker, const FString& Line, FName SpeakerId = NAME_None) override;
	virtual void SpeakStory(const FBCStoryLine& Line) override;
	virtual void StopStory() override;
	virtual void PrepareStory(FName Mission, const TArray<FString>& Lines, const TArray<FName>& Party) override;
	virtual float GetVoiceLevel(const AActor* Speaker) const override;
	virtual void GetHeard(double Since, TArray<FBCHeardVoice>& Out) const override;
	virtual int32 GetCrashes(float& OutBlow, float& OutLoud) const override;
	/** A laugh or a call of somebody who really walks there. */
	void HearNeighbour();
	virtual void SetMusic(FName Mood) override;
	virtual void PlaySting(FName Sting) override;
	virtual void SetMixState(EBCMixState State, FName Source, bool bOn) override;
	virtual void SetVolume(EBCVolume Bus, float Volume) override;
	virtual float GetVolume(EBCVolume Bus) const override;
	virtual void RequestNextStation() override;
	virtual FString GetStationName(const AActor* Vehicle) const override;
	virtual float GetChatLevel(const APlayerState* Speaker) const override;

	// USubsystem
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override { return bReady; }
	virtual TStatId GetStatId() const override;

	// ---- For the parts of this module
	const FBCSoundEntry* Find(FName Sound) const;
	const UBCAudioBank* GetBank() const { return Bank; }
	/** A component that is registered but silent. Null when it cannot be made. */
	UAudioComponent* MakeVoice(const FBCSoundEntry& Entry, USoundBase* Source, const FVector* At, FName Shape, FName Bus, bool bOnce);
	/** One sound at a place. Follow: keeps to this actor until it starts. */
	void Emit(FName Sound, const FVector& At, float Volume = 1.f, float Pitch = 1.f, float Delay = 0.f, AActor* Follow = nullptr, float LowPass = 0.f);
	void EmitFlat(FName Sound, float Volume = 1.f, float Pitch = 1.f, float Delay = 0.f);
	/** Where to put a source: in front when the player wants the same in both ears. */
	FVector Place(const FVector& At) const;
	float GetMetres(const FVector& At) const { return static_cast<float>(FVector::Dist(At, Ears.Location) * 0.01); }
	float GetDoppler(const FVector& At, const FVector& Velocity) const;
	/** Pushes the rest down for a moment. */
	void Duck(float Amount, float Seconds, bool bMusicToo = true);
	void Concuss(float Strength);
	/** brick, wood, metal, glass: what such a hit has met. */
	static FName GetMatter(const FHitResult& Hit);
	/** For GetCrashes. */
	void NoteCrash(float Blow, float Loud);
	/** 0 to 1 */
	float GetSetting(const TCHAR* Key, float Default) const;
	static float GetReach(FName Shape);

	const FBCEars& GetEars() const { return Ears; }
	const FBCSpace& GetSpace() const { return Space; }
	const FBCWeatherSample& GetWeather() const { return Weather; }
	APlayerController* GetPlayer() const;
	APawn* GetPerson() const { return Person.Get(); }
	AActor* GetVehicle() const { return Vehicle.Get(); }
	UBCAudioWorldComponent* GetWorldPart() const;
	float GetServerTime() const;
	float GetHour() const { return Hour; }
	int32 GetMonth() const { return Month; }
	bool IsSunday() const { return bSunday; }
	bool IsNight() const { return bNight; }
	/** Shots heard lately, fading; and how long ago the last one was. */
	float GetGunfire() const { return Gunfire; }
	float GetDeafness() const { return Deafness; }
	bool IsMixState(EBCMixState State) const { return !MixSources[static_cast<int32>(State)].IsEmpty(); }
	bool IsRadioHeard() const;
	bool IsBandHeard() const;

private:
	/** Its lines of the page READY, see BCReady.h. */
	void AnswerReady();
	void Listen(const TCHAR* Tag, void (UBCAudioSubsystem::*Handler)(const FBCEvent&));
	void OnCombat(const FBCEvent& Event);
	void OnCharacter(const FBCEvent& Event);
	void OnVehicle(const FBCEvent& Event);
	void OnSpeech(const FBCEvent& Event);
	void OnWorldEvent(const FBCEvent& Event);
	void OnMission(const FBCEvent& Event);

	void Shot(const FVector& At, FName Weapon);
	static float GetToneOf(const AActor& Who);
	/** How loud somebody of the street is: by what it matters, and less while a job is told or somebody answers this player. */
	float GetRankVolume(const AActor* Who) const;
	void NoteHeard(const AActor* Speaker, const FString& Line, const FVector& Where);
	void Blast(const FVector& At, float RadiusMetres);
	void Action(AActor* Who, FName Weapon, int32 Which, const FVector& At);
	void Step(const FBCEvent& Event);

	void UpdateContext(float DeltaTime);
	void UpdateSpace(float DeltaTime);
	void UpdateQueue();
	void UpdateLoops();
	void UpdateBody(float DeltaTime);
	void UpdateMix(float DeltaTime);
	void WatchMix(const float* Goal, float DeltaTime);
	void UpdateStory(float DeltaTime);
	/** Where to put the voice of the story, so that it is where the speaker is and can still be understood. */
	FVector PlaceStory(const AActor& Speaker) const;
	/** A recorded line of somebody who stands in the world. False: not now, not here or not imported. */
	bool SpeakRecorded(AActor* Speaker, const FString& Line, const FBCVoiceLine& Recorded, FName Who, bool bToMe);
	/** The lips, and the heads of people beside them. An empty line shuts the mouth. */
	void MoveMouth(AActor* Speaker, const FString& Line, float Seconds) const;
	USoundBase* FindRecording(FName Name) const;
	/** A line of the street with a recording. False: there is none here. */
	bool SpeakStreet(AActor* Speaker, const FString& Line, FName Kind);
	void UpdateStreet();
	static FVector MouthOf(const AActor& Speaker);
	void Start(const FBCSoundEntry& Entry, const FVector* At, float Volume, float Pitch, float LowPass);

	struct FPending
	{
		double Time = 0.0;
		FName Sound;
		FVector At = FVector::ZeroVector;
		TWeakObjectPtr<AActor> Follow;
		bool bFollow = false;
		bool bFlat = false;
		float Volume = 1.f;
		float Pitch = 1.f;
		float LowPass = 0.f;
	};
	struct FLoop
	{
		FBCLoopVoice Voice;
		FName Sound;
		TWeakObjectPtr<USceneComponent> Attach;
		bool bAttached = false;
		float Volume = 1.f;
		float Pitch = 1.f;
	};
	struct FRunning
	{
		double Last = -100.0;
		int32 LastTake = INDEX_NONE;
		TArray<TWeakObjectPtr<UAudioComponent>> Voices;
	};

	/** The line of the story that is being said, or is about to be. */
	struct FStory
	{
		TWeakObjectPtr<UAudioComponent> Voice;
		TWeakObjectPtr<AActor> Speaker;
		FName SpeakerId;
		FString Text;
		/** World time. */
		double Start = 0.0;
		float Seconds = 0.f;
		/** Null: not recorded, only written. Lives as long as the program. */
		const FBCVoiceLine* Line = nullptr;
		bool bWaits = false;
		bool bOn = false;
	};
	FStory Story;
	/** Recorded words of people in the street. How many at once: UBCPerceptionSubsystem::MayAsk, on the server. */
	struct FStreet
	{
		TWeakObjectPtr<UAudioComponent> Voice;
		TWeakObjectPtr<AActor> Speaker;
		/** Keeps the sound until it has been said. */
		TSharedPtr<FStreamableHandle> Loaded;
		const FBCVoiceLine* Line = nullptr;
		FString Words;
		/** World time. */
		double Start = 0.0;
		bool bWaits = true;
		/** Answers the player of this machine: heard as well as the story. */
		bool bToMe = false;
		float Tone = 1.f;
	};
	TArray<FStreet> Street;
	/** 1 while a job is told or somebody answers this player, gliding. */
	float WordsHush = 0.f;
	TArray<FBCHeardVoice> HeardVoices;
	FVector PlaceStreet(const FStreet& Said) const;
	/** A voice. Walls between dull it, less than other sounds, and not at all when somebody speaks to the player. */
	UAudioComponent* MakeSpeech(FName Recording, const FVector* At, FName Bus, bool bToMe, bool bCry = false);
	/** The line of the moment, or the last one, was recorded. */
	bool bStoryVoiced = false;
	/** 1 while a recording is heard, gliding: the world steps back. */
	float StoryHush = 0.f;
	float NarratorVolume = -1.f;
	FName PreparedFor;
	TSharedPtr<FStreamableHandle> Prepared;

	UPROPERTY(Transient) TObjectPtr<UBCAudioBank> Bank;
	/** Owns the components, so that they live and die with the world. */
	UPROPERTY(Transient) TObjectPtr<AActor> Rig;

	TSharedPtr<FBCAudioCars> Cars;
	TSharedPtr<FBCAudioAmbience> Ambience;
	TSharedPtr<FBCAudioMusic> Music;
	TSharedPtr<FBCAudioRadio> Radio;
	TSharedPtr<FBCAudioChat> Chat;

	TArray<TPair<FGameplayTag, FDelegateHandle>> Handles;
	TArray<FPending> Pending;
	TMap<int32, FLoop> Loops;
	TMap<FName, FRunning> Running;
	int32 NextLoop = 1;

	FBCEars Ears;
	FBCSpace Space;
	FBCWeatherSample Weather;
	TWeakObjectPtr<APawn> Person;
	TWeakObjectPtr<AActor> Vehicle;
	float Hour = 9.f;
	int32 Month = 3;
	bool bSunday = false;
	bool bNight = false;
	float Gunfire = 0.f;
	double LastTail = -10.0;
	FVector LastBlast = FVector::ZeroVector;
	double LastBlastTime = -10.0;

	float Rays[10];
	int32 NextRay = 0;
	FName WantedSpace;
	int32 WantedFor = 0;
	float SpaceIn = 0.f;

	TSet<FName> MixSources[static_cast<int32>(EBCMixState::Count)];
	bool bMixPushed[static_cast<int32>(EBCMixState::Count)] = {};
	float Volumes[static_cast<int32>(EBCVolume::Count)];
	float Applied[static_cast<int32>(EBCVolume::Count)];
	float DuckNow = 0.f;
	float DuckMusic = 0.f;
	float DuckFall = 1.f;
	float Concussion = 0.f;
	int32 Crashes = 0;
	float CrashBlow = 0.f;
	float CrashLoud = 0.f;
	/** 0 hears everything to 1 hears nothing, gliding after IBCHearingInterface. */
	float Deafness = 0.f;
	float RingIn = 0.f;
	float RingLevel = 0.4f;
	float SpeechDuck = 0.f;
	/** Seconds in which the world was softer than it should be, see WatchMix. */
	float SoftFor = 0.f;
	float SettingsIn = 0.f;
	bool bMono = false;
	bool bReady = false;
	FBCLoopVoice Heart;
	FBCLoopVoice Water;

	/** When a train was last heard whistling, in seconds of the computer. */
	double FarWhistle = -1000.0;
};

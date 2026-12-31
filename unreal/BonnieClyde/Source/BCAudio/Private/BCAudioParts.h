#pragma once

#include "BCAudioSubsystem.h"
#include "Interfaces/BCVehiclesInterface.h"

/** Engines, tyres, horns, sirens and trains, from the readouts every machine has. */
class FBCAudioCars
{
public:
	void Update(UBCAudioSubsystem& Audio, float DeltaTime);
	void Clear();
	/** Cars near enough to be heard whose engine runs, and how many of those have a loop that plays. */
	void CountEngines(const UBCAudioSubsystem& Audio, int32& OutRunning, int32& OutHeard) const;

private:
	/** Eight loops in one: four speeds, each with the throttle open and shut. */
	struct FEngine
	{
		void Drive(UBCAudioSubsystem& Audio, FName Id, float Rpm, float Load, const FVector& At, float Volume, float Doppler, float LowPass);
		void Stop(float Fade);
		bool IsHeard() const;

		TWeakObjectPtr<UAudioComponent> Source;
		FName Playing;
		FBCLoopVoice Layers[8];
	};
	struct FCar
	{
		TWeakObjectPtr<APawn> Pawn;
		FEngine Engine;
		FBCLoopVoice Roll, Wet, Skid, Horn, Siren, Wind, Rattle, Hiss, Fire;
		float Rpm = 0.f;
		float Load = 0.f;
		float HoldEngine = 0.f;
		int32 Gear = 0;
		bool bOn = false;
		bool bKnown = false;
		bool bLoaded = false;
	};
	struct FTrain
	{
		TWeakObjectPtr<AActor> Actor;
		FBCLoopVoice Chuff, Wheels, Bell;
		float Speed = 0.f;
		bool bBraking = false;
	};
	/** A car of the ambient traffic: a picture without an actor. */
	struct FPassing
	{
		int32 Id = 0;
		FName Model;
		FVector At = FVector::ZeroVector;
		FVector Velocity = FVector::ZeroVector;
		bool bHorn = false;
		bool bBroken = false;
		FEngine Engine;
		FBCLoopVoice Horn, Hiss;
	};
	void UpdateCar(UBCAudioSubsystem& Audio, FCar& Car, bool bFull, float DeltaTime);
	void UpdateTrain(UBCAudioSubsystem& Audio, FTrain& Train, float DeltaTime);
	static void StopCar(FCar& Car);
	void UpdateTraffic(UBCAudioSubsystem& Audio, float DeltaTime);

	TArray<FCar> Cars;
	TArray<FTrain> Trains;
	TArray<FPassing> Passing;
	float ScanIn = 0.f;
	float PassingIn = 0.f;
};

/** Beds for place, hour and weather; the sounds of places; stray events far off; church bells. */
class FBCAudioAmbience
{
public:
	void Update(UBCAudioSubsystem& Audio, float DeltaTime);
	void Strike(UBCAudioSubsystem& Audio, int32 AtHour);
	/** A mission scene: none gives it back. */
	void SetScene(FName Name) { Scene = Name; }
	bool IsBandHeard() const { return bBand; }
	/** Wind, birds, rooms: how many are wanted now, and how many play. */
	void CountBeds(int32& OutWanted, int32& OutPlaying) const;

private:
	struct FBed
	{
		FBCLoopVoice Voice;
		float Now = 0.f;
		float Goal = 0.f;
		float LowPass = 0.f;
	};
	struct FPlace
	{
		FBCLoopVoice Noise;
		FBCLoopVoice Band;
		FVector At = FVector::ZeroVector;
		FName Type;
	};
	void Choose(UBCAudioSubsystem& Audio);
	void Want(FName Sound, float Volume, float LowPass = 0.f);
	void Stray(UBCAudioSubsystem& Audio);

	TMap<FName, FBed> Beds;
	TMap<FName, FPlace> Places;
	FBCLoopVoice Tornado;
	FName Scene;
	float ChooseIn = 0.f;
	float StrayIn = 10.f;
	float River = 0.f;
	float Crowd = 0.f;
	bool bBand = false;
};

/** The score for this player. */
class FBCAudioMusic
{
public:
	void Update(UBCAudioSubsystem& Audio, float DeltaTime);
	void SetLocal(FName NewMood) { Local = NewMood; }
	void SetMission(FName NewMood) { Mission = NewMood; }

private:
	FName Choose(UBCAudioSubsystem& Audio, float DeltaTime);

	FName Local;
	FName Mission;
	FName Mood;
	FName Calm;
	/** The piece that is playing: held back and all out, bar for bar the same length. A calm piece uses only the first. */
	FBCLoopVoice Low, High;
	FName LowName, HighName;
	float Level = 0.f;
	float Heat = 0.f;
	float Cooling = 0.f;
	/** Seconds until the next calm piece, or until this one ends. The town is heard first. */
	float CalmFor = 240.f;
	/** What a job asks for, and since when: calm pieces and tension play once and make room again. */
	FName Asked;
	float AskedFor = 0.f;
	/** Seconds since a policeman saw the player or somebody shot. */
	float Unseen = 1000.f;
};

/** Sounds of the world component, and what the stations play. */
class FBCAudioRadio
{
public:
	void Update(UBCAudioSubsystem& Audio, float DeltaTime);
	bool IsHeard() const { return bHeard; }

private:
	struct FSource
	{
		FBCLoopVoice Voice;
		FBCLoopVoice Static;
		bool bSeen = false;
	};
	/** What a station plays at this second. */
	bool Tune(const UBCAudioSubsystem& Audio, FName Station, float Time, FName& OutSound, float& OutFrom) const;
	void Caption(UBCAudioSubsystem& Audio, FName Station, FName Sound, float From);
	/** The words of a script, spoken and written, one line at a time. */
	void Read(UBCAudioSubsystem& Audio, FName Script, float From);

	TMap<FName, FSource> Sources;
	FName CaptionSound;
	int32 CaptionLine = INDEX_NONE;
	FName ReadScript;
	int32 ReadLine = INDEX_NONE;
	bool bHeard = false;
};

/** How loud each friend's microphone is here. */
class FBCAudioChat
{
public:
	void Update(UBCAudioSubsystem& Audio, float DeltaTime);
	float GetLevel(const APlayerState* Speaker) const;
	bool IsAnyoneTalking() const { return bTalking; }

private:
	struct FFriend
	{
		TWeakObjectPtr<APlayerState> State;
		float Gain = 0.f;
		float Muffle = 0.f;
	};
	TArray<FFriend> Friends;
	float In = 0.f;
	bool bTalking = false;
};

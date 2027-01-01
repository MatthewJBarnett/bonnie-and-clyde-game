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
		/** At null: in the ears. */
		void Drive(UBCAudioSubsystem& Audio, FName Id, float Rpm, float Load, const FVector* At, float Volume, float Doppler, float LowPass);
		void Stop(float Fade);
		bool IsHeard() const;

		TWeakObjectPtr<UAudioComponent> Source;
		FName Playing;
		FName Names[8];
		bool bPlaced = false;
		FBCLoopVoice Layers[8];
	};
	/** Begins at once, where a loop voice swells for a quarter of a second: a tap on the horn, a starter that turns for a third of one. */
	struct FQuick
	{
		void Drive(UBCAudioSubsystem& Audio, FName Id, const FVector* At, float Volume, float Pitch);
		void Stop(float Fade);

		TWeakObjectPtr<UAudioComponent> Source;
		FName Playing;
		bool bPlaced = false;
	};
	struct FCar
	{
		TWeakObjectPtr<APawn> Pawn;
		FEngine Engine;
		FQuick Starter, Horn;
		FBCLoopVoice Roll, Wet, Skid, Siren, Wind, Rattle, Hiss, Fire, Scrape;
		float Rpm = 0.f;
		float Load = 0.f;
		/** Seconds since it is listened to. */
		float Age = 0.f;
		/** How fast it gains speed, m/s2, smoothed. */
		float Pull = 0.f;
		float Speed = 0.f;
		/** For blows: the velocity a moment ago, and how long ago that was. */
		FVector Velocity = FVector::ZeroVector;
		float Since = 0.f;
		float QuietFor = 0.f;
		/** A blow that is being measured: how long already, negative when there is none, the hardest so far, and what it was before. */
		float Held = -1.f;
		float Blow = 0.f;
		float LastBlow = 0.f;
		FVector Before = FVector::ZeroVector;
		FVector HeldAt = FVector::ZeroVector;
		FVector Place = FVector::ZeroVector;
		float ScrapeIn = 0.f;
		bool bScrapes = false;
		bool bWreck = false;
		/** The last one that was in, never neutral. */
		int32 Gear = 0;
		bool bOn = false;
		bool bOpen = false;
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
		int32 Gear = 1;
		float Rpm = 0.f;
		float Load = 0.f;
		FEngine Engine;
		FQuick Horn;
		FBCLoopVoice Hiss;
	};
	void UpdateCar(UBCAudioSubsystem& Audio, FCar& Car, bool bFull, float DeltaTime);
	/** Every crash is heard from here and nowhere else: by the change of speed, on every machine, whatever it did to the car. */
	void UpdateBlow(UBCAudioSubsystem& Audio, FCar& Car, const APawn& Pawn, bool bWrecked, bool bMine, float DeltaTime);
	void Crash(UBCAudioSubsystem& Audio, const APawn& Pawn, const FVector& Change, float Blow, bool bMine);
	void UpdateTrain(UBCAudioSubsystem& Audio, FTrain& Train, float DeltaTime);
	static void StopCar(FCar& Car);
	void UpdateTraffic(UBCAudioSubsystem& Audio, float DeltaTime);

	TArray<FCar> Cars;
	TArray<FTrain> Trains;
	TArray<FPassing> Passing;
	float ScanIn = 0.f;
	float PassingIn = 0.f;
	/** Real cars whose engine can be heard, and sirens so far in this frame. */
	int32 Running = 0;
	int32 Sirens = 0;
	/** Two cars that meet are one crash. */
	double CrashTime = -10.0;
	FVector CrashPlace = FVector::ZeroVector;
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
	float NeighbourIn = 12.f;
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
	/** A phonograph in a cafe, or a set in a living room: the markers `radio` of the buildings. */
	struct FRoomSet
	{
		FBCLoopVoice Voice;
		FVector At = FVector::ZeroVector;
		/** As FBCSpace names the building. */
		FName Building;
		bool bHome = false;
		bool bNear = false;
	};
	void UpdateRooms(UBCAudioSubsystem& Audio, float DeltaTime);
	/** Which record turns at this second, and how far it is. False in the pause between two. */
	bool FindRecord(const UBCAudioSubsystem& Audio, uint32 Seed, float Time, FName& OutSound, float& OutFrom) const;
	TMap<FName, FRoomSet> Rooms;
	float LookIn = 0.f;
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

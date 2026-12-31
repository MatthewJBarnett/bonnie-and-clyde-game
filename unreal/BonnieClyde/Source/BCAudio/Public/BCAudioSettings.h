#pragma once

#include "Engine/DataAsset.h"
#include "Engine/DeveloperSettings.h"
#include "Interfaces/BCAudioInterface.h"
#include "BCAudioSettings.generated.h"

class UReverbEffect;
class USoundAttenuation;
class USoundBase;
class USoundClass;
class USoundMix;

/** One sound by name. Written by Content/Python/bc/audio.py from SourceArt/audio/manifest.json. */
USTRUCT(BlueprintType)
struct FBCSoundEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") FName Id;
	/** One is picked each time, never the same twice running. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") TArray<TObjectPtr<USoundBase>> Takes;
	/** master music effects ambience voice interface radio */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") FName Bus;
	/** Falloff: tiny small medium large huge vast sky, or none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") FName Shape;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") float Volume = 0.5f;
	/** Each playing differs by up to this share. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") float PitchSpread = 0.f;
	/** 0 to 10. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") float Priority = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") int32 Limit = 6;
	/** Least time between two, seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") float Gap = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") float Seconds = 1.f;
	/** How far everything else steps back, 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") float Duck = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") bool bLoop = false;
	/** Travels at the speed of sound. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") bool bDelayed = false;
	/** What is said in it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") FString Caption;
};

USTRUCT(BlueprintType)
struct FBCEngineEntry
{
	GENERATED_BODY()

	/** As FBCVehicleReadout::Engine. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") FName Id;
	/** The four speeds it was recorded at, rising. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") TArray<float> Rpm;
};

USTRUCT(BlueprintType)
struct FBCStationEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") FString Name;
	/** Sounds that follow each other, round and round, by the server's clock. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") TArray<FName> Items;
};

/** Every sound of the game. /Game/Generated/Audio/DA_AudioBank */
UCLASS(BlueprintType)
class BCAUDIO_API UBCAudioBank : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") TArray<FBCSoundEntry> Sounds;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") TArray<FBCEngineEntry> Engines;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") TArray<FBCStationEntry> Stations;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") TMap<FName, TObjectPtr<USoundAttenuation>> Shapes;
	/** By bus name, with chat left out: that is not ours to play. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") TMap<FName, TObjectPtr<USoundClass>> Classes;
	/** open street woods room hall cave car */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") TMap<FName, TObjectPtr<UReverbEffect>> Spaces;
	/** Its class volumes are overridden all the time: the faders and ducking. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") TObjectPtr<USoundMix> FaderMix;
	/** menu cutscene focus underwater concussed: filters on the classes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") TMap<FName, TObjectPtr<USoundMix>> States;
	/** MetaSound that blends the eight engine loops in one voice. Without it the game plays the loops one by one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") TObjectPtr<USoundBase> EngineSource;

	const FBCSoundEntry* Find(FName Id) const;
	const FBCEngineEntry* FindEngine(FName Id) const;
	const FBCStationEntry* FindStation(FName Id) const;

private:
	mutable TMap<FName, int32> Index;
};

/** Tuning, in Project Settings and Config/DefaultGame.ini under [/Script/BCAudio.BCAudioSettings]. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "BC Audio"))
class BCAUDIO_API UBCAudioSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UBCAudioSettings();

	static const UBCAudioSettings& Get() { return *GetDefault<UBCAudioSettings>(); }

	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<UBCAudioBank> Bank = TSoftObjectPtr<UBCAudioBank>(FSoftObjectPath(TEXT("/Game/Generated/Audio/DA_AudioBank.DA_AudioBank")));

	/** Cars with every sound, and cars with an engine at all. */
	UPROPERTY(Config, EditAnywhere, Category = "Cars") int32 FullCars = 6;
	UPROPERTY(Config, EditAnywhere, Category = "Cars") int32 EngineCars = 14;
	/** Metres. */
	UPROPERTY(Config, EditAnywhere, Category = "Cars") float CarRange = 320.f;
	/** Stations a dial goes through, in order. The server uses this list. */
	UPROPERTY(Config, EditAnywhere, Category = "Radio") TArray<FName> Dial;
	/** Seconds between two breaking news items. */
	UPROPERTY(Config, EditAnywhere, Category = "Radio") float BulletinGap = 90.f;
	/** Seconds after a crime before the radio knows. */
	UPROPERTY(Config, EditAnywhere, Category = "Radio") float BulletinDelay = 45.f;
	/** Seconds a bank's bell rings. */
	UPROPERTY(Config, EditAnywhere, Category = "World") float AlarmSeconds = 100.f;

	/** Voice chat, metres: as loud as life up to Near, gone at Far. */
	UPROPERTY(Config, EditAnywhere, Category = "Chat") float ChatNear = 4.f;
	UPROPERTY(Config, EditAnywhere, Category = "Chat") float ChatFar = 45.f;
	/** What is left of a friend who is out of earshot. 0: strictly by distance. */
	UPROPERTY(Config, EditAnywhere, Category = "Chat") float ChatFloor = 0.35f;

	/** Engines through the MetaSound that bc/audio.py makes, instead of plain loops. Only when somebody has heard that it works. */
	UPROPERTY(Config, EditAnywhere, Category = "Cars") bool bEngineMixer = false;
	/** Music without a place it comes from, while one plays: calm pieces, jobs, chases, shootouts. Off since 31 December 2026: people who played want music only from radios, phonographs, bands and cars. The first page and scenes keep theirs. */
	UPROPERTY(Config, EditAnywhere, Category = "Music") bool bScore = false;
	/** Seconds of quiet between two calm pieces, least and most. */
	UPROPERTY(Config, EditAnywhere, Category = "Music") FVector2D MusicSilence = FVector2D(480.0, 900.0);
	/** Murmur when there is no recording of a line. */
	UPROPERTY(Config, EditAnywhere, Category = "Voices") bool bMurmur = true;
};

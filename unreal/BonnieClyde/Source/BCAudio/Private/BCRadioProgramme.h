#pragma once

#include "CoreMinimal.h"

class UObject;
struct FBCOnAir;

/** One item of radio.json: a show, an advertisement, a bulletin, or the words before a song. */
struct FBCRadioScript
{
	struct FLine
	{
		FString Speaker;
		FString Text;
		float Seconds = 0.f;
		/** A noise described in words: shown in brackets and not spoken. */
		bool bNoise = false;
	};

	FName Id;
	FName Station;
	FString Title;
	TArray<FLine> Lines;
	/** Words only, without the song. */
	float Seconds = 0.f;
	/** A mood of the music: the song they announce. */
	FName Music;
	bool bBulletin = false;

	// When it may be sent. Dates are YYYY-MM or YYYY-MM-DD.
	FString From;
	FString Before;
	FName After;
	FString Weekday;
	FString Weather;
	int32 FirstHour = -1;
	int32 LastHour = -1;
	int32 FirstMonth = 0;
	int32 LastMonth = 0;
};

struct FBCRadioStation
{
	FName Id;
	FString Name;
	FVector Mast = FVector::ZeroVector;
	/** Centimetres from the mast within which it comes in clearly. 0: everywhere. */
	double Reach = 0.0;
	int32 Opens = 0;
	int32 Closes = 24;
	/** Recordings of the first version of the radio that suit this station. */
	TArray<FName> Recordings;
};

/** What the stations can send, the same on every machine, and the choice of what comes next, which only the server makes. */
class FBCRadioProgramme
{
public:
	/** Reads radio.json once. False until the data is there. */
	bool Load(const UObject* Context);
	const TArray<FBCRadioStation>& GetStations() const { return Stations; }
	const FBCRadioStation* FindStation(FName Id) const;
	const FBCRadioScript* FindScript(FName Id) const;
	/** 1 near the mast, less with the distance, never nothing. */
	float GetSignal(FName Station, const FVector& Where) const;

	/** Server. Fills in what follows on this station. False while it is off the air. */
	bool Choose(const UObject* Context, const FBCRadioStation& Station, FBCOnAir& Out);

	/** Seconds that a song is played for. */
	static constexpr float SongSeconds = 88.f;

private:
	bool Fits(const UObject* Context, const FBCRadioScript& Script) const;

	TArray<FBCRadioStation> Stations;
	TArray<FBCRadioScript> Scripts;
	TMap<FName, int32> ById;
	bool bLoaded = false;

	// Server
	/** When each was last sent, as a running number. */
	TMap<FName, int32> Sent;
	TMap<FName, int32> Turns;
	/** Mission to the day on which the radio could first know of it. */
	TMap<FName, int32> News;
	int32 Count = 0;
	bool bNewsKnown = false;
};

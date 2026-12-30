#pragma once

#include "BCMinigameSession.h"
#include "BCSaxGame.generated.h"

USTRUCT()
struct FBCSaxSeat
{
	GENERATED_BODY()

	/** Quarter semitones above the lowest note, or 255 when silent. */
	UPROPERTY() uint8 Note = 255;
	/** How well it goes, 0 to 100. */
	UPROPERTY() uint8 Mood = 50;
};

USTRUCT()
struct FBCSaxState
{
	GENERATED_BODY()

	/** An entry of minigames.json, the same on every machine. */
	UPROPERTY() FName Song;
	UPROPERTY() float Tempo = 80.f;
	UPROPERTY() double StartAt = 0.0;
	UPROPERTY() TArray<FBCSaxSeat> Seats;
};

struct FBCSongNote
{
	float Start = 0.f;
	float Length = 1.f;
	int32 Pitch = 0;
};

struct FBCSong
{
	FName Id;
	FString Title;
	float Tempo = 80.f;
	int32 BeatsPerBar = 4;
	/** MIDI number of pitch 0. */
	int32 Root = 50;
	TArray<FBCSongNote> Notes;
	/** Root of the bass in each bar, semitones above Root. */
	TArray<int32> Bars;
	float Beats = 0.f;
};

/**
 * Saxophone: hold the breath and bend the pitch along the melody. Everybody near hears what is really being played, mistakes included, because
 * the pitch is replicated and each machine makes the tone. Friends can sit in with their own horn.
 */
UCLASS(NotPlaceable)
class ABCSaxGame : public ABCMinigameSession
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FString GetJoinPrompt() const override { return TEXT("Sit in with your horn"); }
	virtual int32 GetMaxPlayers() const override { return 6; }
	virtual FString GetHelp(bool bGamepad) const override;
	virtual void LocalTick(UBCMinigamePlayerComponent& Me, const FBCMinigameInput& Input, float DeltaSeconds) override;
	virtual void Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const override;

protected:
	virtual bool Setup() override;
	virtual void ServerTick(float DeltaSeconds) override;
	virtual void HandleStick(int32 Seat, const FBCMinigameStick& Stick) override;
	virtual void OnJoined(int32 Seat) override;
	virtual void CosmeticTick(float DeltaSeconds) override;
	virtual void MarkState() override;
	virtual FName GetClip(int32 Seat) const override { return TEXT("saxophone"); }

private:
	struct FTake
	{
		float LastClock = 0.f;
		float Good = 0.f;
		float Heard = 0.f;
		float Noise = 0.f;
		float Mood = 0.5f;
		double LastArrival = 0.0;
	};

	bool LoadSong(FName Id);
	/** The note at this beat, or null in a rest. */
	const FBCSongNote* FindNote(float Beat) const;
	float GetTolerance(int32 Seat) const;
	void Conclude();

	UPROPERTY(Replicated) FBCSaxState State;
	UPROPERTY(Transient) TMap<int32, TObjectPtr<UBCMinigameSynth>> Horns;

	// Each machine, from the data
	FBCSong Song;
	TArray<FTake> Takes;
	int32 HeardBeat = -1;
};

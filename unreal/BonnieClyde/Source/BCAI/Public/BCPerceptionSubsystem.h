#pragma once

#include "BCAITypes.h"
#include "BCTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCPerceptionSubsystem.generated.h"

class ABCNPCCharacter;
class UBCBrainComponent;

/**
 * What everybody sees and hears, worked out once and shared: sight lines with a budget and a memory, sounds and crimes, faces known from the papers,
 * who is shooting at whom. Works on the server only; on clients every question is answered with nothing.
 */
UCLASS()
class BCAI_API UBCPerceptionSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	// ---- sight
	/** MinDot is the cosine of half the field of view: 0.35 is a normal person, -1 sees all round. */
	bool CanSee(const AActor* Viewer, const AActor* Target, float Range, float MinDot);
	bool CanSeePoint(const AActor* Viewer, const FVector& Point, float Range, float MinDot);
	void GetWitnesses(const FVector& Position, float Radius, int32 Max, const AActor* Suspect, TArray<AActor*>& Out);
	/** Everybody within reach whatever they can see, passers-by made real as needed. */
	void GatherPeople(const FVector& Position, float Radius, int32 Max, TArray<AActor*>& Out);
	/** 0 to 1: weather and light at this place. */
	float GetVisibility(const FVector& Position) const;
	/** What rain, wind and soil leave of a noise here, 0.3 to 1. */
	float GetHearing(const FVector& Position) const;
	/** Used only while there is no environment module. */
	void SetVisibility(float Value) { WeatherVisibility = FMath::Clamp(Value, 0.1f, 1.f); }

	// ---- sound and trouble
	void ReportStimulus(const FBCAIStimulus& Stimulus);
	/** Hands it to the law module, or raises the event when there is none. */
	void ReportCrime(FName Crime, AActor* Offender, AActor* Victim, const FVector& Position, float Severity);
	/** Friends of a wounded person join in. */
	void AlarmSquad(ABCNPCCharacter* Person, AActor* Attacker);
	void ShareEnemy(ABCNPCCharacter* Person, AActor* Enemy);
	/** Keeps frightened people near a guard of theirs on the floor. */
	void HoldCrowd(ABCNPCCharacter* Keeper, float Radius);

	// ---- the fight as a whole
	void GetFighters(const FVector& Position, float Radius, TArray<AActor*>& Out);
	int32 CountAttackers(const AActor* Target) const;
	/** Only a few may shoot at one person at the same time; the turn passes on every few seconds. */
	bool MayShoot(ABCNPCCharacter* Person, AActor* Target);
	void StopAttacking(ABCNPCCharacter* Person);
	bool ClaimFlank(ABCNPCCharacter* Person, AActor* Target);
	void ReleaseFlank(ABCNPCCharacter* Person);
	void QueueCoverSearch(UBCBrainComponent* Brain);
	bool IsCoverTaken(const ABCNPCCharacter* Person, const FVector& Place) const;
	bool IsHostageInTheWay(const ABCNPCCharacter* Shooter, const AActor* Target) const;
	bool IsAimedAt(const ABCNPCCharacter* Person);
	int32 CountGunsNear(const FVector& Position, float Radius);

	// ---- the public
	void SetPublicMood(float InFame, float InSympathy, int32 InHeat);
	/** Of this outlaw, or the highest of all when null. */
	float GetHeat(const AActor* Outlaw) const;
	/** Officers may fire at this outlaw: two stars or more, or fired near them. */
	bool MayPoliceFireAt(const AActor* Outlaw) const;
	/** One of the crew has hit somebody with a bullet in these last seconds. */
	bool HasShotSomebody(const AActor* Shooter, float Seconds) const;
	/** Server. Whoever of the players walks over it has it. */
	void WatchWallet(AActor* Wallet);
	/** The office that looks after this point has something on them, by name or by description. True while there is no word system. */
	bool OfficeKnows(const FVector& Where, const AActor* Outlaw) const;
	float GetPublicSympathy(const FVector& Position) const;
	FString GetOutlawName(const AActor* Outlaw) const;
	FString GetTownName(const FVector& Position) const;
	int32 CountLaw(const FVector& Position, float Radius, FVector& OutNearest) const;
	static FString GetCompass(const FVector& From, const FVector& To);
	float GetHour() const;
	/**
	 * Server. The one budget for all voices of the street; nobody else silences anybody. Near one player at once: small talk 1, remarks 2, fright 5, orders and warnings 3; answers always.
	 * The ranks do not wait for each other: whoever answers or tells a job is understood because UBCAudioSubsystem makes the others quieter for that moment.
	 */
	bool MayAsk(const APawn* Speaker, EBCVoiceRank Rank) const;
	/** The same, and takes the place. Seconds until they begin, so that no two begin together; negative: not now, or a player here has heard these words within the last minute. */
	float AskVoice(const APawn* Speaker, EBCVoiceRank Rank, const FString& Line, float Seconds);

private:
	void OnGameEvent(const FBCEvent& Event);
	/** Drawn: this one has just taken a gun in the hand, and everybody who sees it reacts now. */
	void UpdateThreats(const AActor* Drawn = nullptr);
	void UpdateRecognition();
	void UpdateCars();
	bool IsServer() const;
	static bool IsLaw(const AActor* Actor);

	struct FSight
	{
		bool bVisible = false;
		float Time = -100.f;
	};
	struct FAttacker
	{
		TWeakObjectPtr<ABCNPCCharacter> Person;
		TWeakObjectPtr<AActor> Target;
		float Seen = 0.f;		// last time it asked
		float TurnUntil = 0.f;	// may shoot until then
		float WaitUntil = 0.f;
		bool bFlanks = false;
	};
	FAttacker* FindAttacker(const ABCNPCCharacter* Person);

	TMap<uint64, FSight> Sights;
	TArray<FAttacker> Attackers;
	TArray<TWeakObjectPtr<UBCBrainComponent>> CoverQueue;
	struct FVoice
	{
		TWeakObjectPtr<const APawn> Speaker;
		double Until = 0.0;
		EBCVoiceRank Rank = EBCVoiceRank::Talk;
	};
	TArray<FVoice> Voices;
	/** The last small talk that each player has heard. */
	struct FTalkHeard
	{
		TWeakObjectPtr<const APawn> Player;
		TWeakObjectPtr<const APawn> Speaker;
		double Until = 0.0;
		/** Which line of a chat between two it was: the pause after it grows with it. */
		int32 Run = 1;
	};
	TArray<FTalkHeard> TalksHeard;
	struct FSaid
	{
		uint32 Line = 0;
		double Time = 0.0;
		FVector Where = FVector::ZeroVector;
	};
	TArray<FSaid> Said;
	/** When the last of them begins. */
	double LastVoiceAt = -10.0;
	/** The last time each player made the street turn round without a shot. */
	TMap<TWeakObjectPtr<const AActor>, float> LastFuss;
	/** People within earshot look up: "What's happening over there?" */
	void LookUp(AActor* Source, const FVector& Where, float Radius);
	FDelegateHandle CustodyHandle;
	/** When the first scene of the small game was last seen running. */
	double OpeningAt = -1000.0;
	FDelegateHandle CombatHandle;
	FDelegateHandle VehicleHandle;
	int32 TracesLeft = 0;
	float ThreatTimer = 0.f;
	float RecogniseTimer = 0.f;
	float CarTimer = 0.f;
	float TidyTimer = 0.f;
	float WeatherVisibility = 1.f;
	float Fame = 0.f;
	float Sympathy = 0.5f;
	int32 MoodHeat = 0;
	/** The last shot of each person, so that a burst is one noise. */
	TMap<TWeakObjectPtr<AActor>, float> LastNoise;
	void UpdateWallets();
	/** Thrown down at gunpoint, and since when. */
	TArray<TPair<TWeakObjectPtr<AActor>, float>> Wallets;
	/** When one of the crew last hit a person with a bullet. */
	TMap<TWeakObjectPtr<const AActor>, float> LastHit;
};

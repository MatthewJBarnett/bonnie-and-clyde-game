#pragma once

#include "BCLawTypes.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCLawSubsystem.generated.h"

struct FBCLawMan;
class ABCPlayerState;
class FBCLawCourts;
class FBCLawCustody;
class FBCLawDirector;
class FBCLawHunter;
class FBCLawRoadNet;
class FBCLawWitnesses;
class UBCLawPlayerComponent;
class UBCLawStateComponent;
struct FBCEvent;
struct FBCLawIncident;

/**
 * The law itself. Runs on the server only; clients see it through UBCLawStateComponent, UBCLawPlayerComponent and the replicated actors.
 * Other modules use IBCLawInterface, never this class.
 */
UCLASS()
class BCLAW_API UBCLawSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	bool IsAuthority() const;
	double Now() const;
	/** Days since the start of the game, with the hour as a fraction. */
	double Day() const;
	bool IsNight() const;
	float Difficulty() const;
	/** Everybody is out of reach. */
	bool IsSuppressed() const { return SuppressedBy.Num() > 0; }

	// ---- People
	using FOutlawMap = TMap<FName, TSharedPtr<FBCOutlaw>>;
	const FOutlawMap& GetOutlaws() const { return Outlaws; }
	FBCOutlaw* FindOutlaw(FName Id) const;
	/** Whoever is responsible for this actor: a pawn, the driver of a car, the instigator of a projectile. Null for everyone who is not an outlaw. */
	FBCOutlaw* OutlawOf(const AActor* Actor);
	FBCOutlaw* OutlawOfPlayer(const APlayerState* Player);
	static AActor* CarOf(const FBCOutlaw& Outlaw);
	static FBCLawLook LookOf(const FBCOutlaw& Outlaw);
	static FBCLawBody BodyOf(const FBCOutlaw& Outlaw);
	static void PutOutOfCar(const FBCOutlaw& Outlaw);
	static bool IsLaw(const AActor* Actor);
	/** A person whose hurt is a crime. */
	static bool IsCitizen(AActor* Actor);
	/** A lawman speaks, whoever runs him. */
	static void LetSpeak(AActor* Person, const TCHAR* Line);
	float Mod(const FBCOutlaw& Outlaw, const TCHAR* Key);

	// ---- Heat
	float HeatOf(const FBCOutlaw& Outlaw) const;
	void SetPersonal(FBCOutlaw& Outlaw, float Heat);
	/** 0 also takes them out of their crew file. */
	void ClearOutlaw(FBCOutlaw& Outlaw, bool bEvaded, bool bForgetRegions);
	FBCCrewFile* CrewOf(const FBCOutlaw& Outlaw);
	/** The law has seen A and B at it together. */
	void Associate(FBCOutlaw& Principal, FBCOutlaw& Other, float Involvement);
	void LeaveCrew(FBCOutlaw& Outlaw);
	/** A report has got through. Only the people somebody actually saw are named in it. */
	void ApplyReport(FBCLawIncident& Incident, const TMap<FName, FBCLawLook>& Named, AActor* DirectWitness, const FString& Via);
	void AddFederal(FBCOutlaw& Outlaw, float Amount);
	/** Act on changed heat at once instead of within a fifth of a second. */
	void RefreshNow() { RefreshHeat(); }
	static int32 FederalStars(const FBCOutlaw& Outlaw);

	// ---- Being seen and searched for
	/** 0 .. 1: how well they fit the bulletin right now. */
	float Match(const FBCOutlaw& Outlaw) const;
	bool CanSee(const AActor* Observer, const FBCOutlaw& Outlaw) const;
	void Spot(FBCOutlaw& Outlaw, AActor* By);
	void MoveSearch(FBCOutlaw& Outlaw, const FVector& Where, float RadiusMetres);
	/** The person an officer standing here should deal with. */
	FBCOutlaw* TargetFor(const FVector& From, FName Region, bool bCrossesLines, bool bWithDown) const;
	/** Humans the law can never be hidden from: eye points and directions of every player. */
	bool IsUnseen(const FVector& Where, float MinimumMetres) const;
	float NearestPlayer(const FVector& Where) const;
	bool FindGround(FVector& InOutPoint) const;

	// ---- Notices, events, money
	void Say(const FString& Speaker, const FString& Text, FName About = NAME_None);
	void Raise(const TCHAR* Tag, AActor* Instigator, AActor* Target, const FVector& Where, FName Name = NAME_None, float Amount = 0.f);
	bool TakeMoney(FBCOutlaw& Outlaw, int64 Cents, const TCHAR* Reason);
	FString PlaceName(const FVector& Where) const;
	/** The place of locations.json within 90 m, or none. */
	FName PlaceId(const FVector& Where) const;
	/** Somebody has told the men who search a story about another place. */
	void Misdirect(FName OutlawId, const FVector& Where, float Trust);

	// ---- Entry points
	void ReportCrime(const FBCCrimeReport& Report);
	void ReportHelp(AActor* Helper, AActor* Helped, EBCLawHelp Help);
	void SetHeat(const APlayerState* Player, float Stars);
	void ClearHeat(const APlayerState* Player);
	void SetSuppressed(FName Reason, bool bSuppressed, const APlayerState* Who);
	void OnOfficerHurt(FBCLawMan& Officer, AActor* Source, bool bDied);
	void NotifySleep(const APlayerState* Player, FName LocationId);
	FString ExportSave() const;
	bool ImportSave(const FString& Json);

	FBCLawRoadNet& Roads() const { return *RoadNet; }
	FBCLawWitnesses& Witnesses() const { return *WitnessDesk; }
	FBCLawDirector& Director() const { return *Dispatch; }
	FBCLawCustody& Custody() const { return *Jail; }
	FBCLawCourts& Courts() const { return *Rumours; }
	FBCLawHunter& Hunter() const { return *Hamer; }
	bool IsReady() const { return bReady; }
	UBCLawStateComponent* State() const { return StateComponent.Get(); }

	struct FStats
	{
		int32 Pursuits = 0;
		int32 Escapes = 0;
		int32 Roadblocks = 0;
		int32 LinesCut = 0;
		int32 Silenced = 0;
		int32 CleanJobs = 0;
		int32 Crossings = 0;
	};
	FStats Stats;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void StartUp();
	void RefreshRoster();
	void RefreshHeat();
	void BeginSearch(FBCOutlaw& Outlaw, const FVector& Where);
	void TickSight(float DeltaTime);
	void TickSearch(FBCOutlaw& Outlaw, float DeltaTime);
	void TickRegions(FBCOutlaw& Outlaw, float DeltaTime);
	void TickMemory();
	void TickHelp(float DeltaTime);
	void Describe(FBCOutlaw& Outlaw, const FBCLawLook& Look, bool bFace);
	void PublishPlayers();
	void ListenToEvents();
	void OnCrimeEvent(const FBCEvent& Event);
	void OnShotEvent(const FBCEvent& Event);
	void OnDeathEvent(const FBCEvent& Event);
	/** In Grapevine a death ends the hunt. */
	void OnRespawnedEvent(const FBCEvent& Event);
	void OnDamageEvent(const FBCEvent& Event);
	void OnExplosionEvent(const FBCEvent& Event);
	void OnRobberyEvent(const FBCEvent& Event);
	void OnBooksEvent(const FBCEvent& Event);
	void OnRunOverEvent(const FBCEvent& Event);
	void OnHornEvent(const FBCEvent& Event);
	void OnSurrenderEvent(const FBCEvent& Event);
	void OnRevivedEvent(const FBCEvent& Event);
	void OnArrestEvent(const FBCEvent& Event);
	void OnBagEvent(const FBCEvent& Event);
	void ShareMood() const;

	TSharedPtr<FBCLawRoadNet> RoadNet;
	TSharedPtr<FBCLawWitnesses> WitnessDesk;
	TSharedPtr<FBCLawDirector> Dispatch;
	TSharedPtr<FBCLawCustody> Jail;
	TSharedPtr<FBCLawCourts> Rumours;
	TSharedPtr<FBCLawHunter> Hamer;
	TWeakObjectPtr<UBCLawStateComponent> StateComponent;

	FOutlawMap Outlaws;
	TMap<int32, FBCCrewFile> Crews;
	int32 NextCrewId = 1;
	TSet<FName> SuppressedBy;
	bool bReady = false;

	struct FRecentCrime
	{
		FName Crime;
		FName Outlaw;
		TWeakObjectPtr<AActor> Victim;
		FVector Location = FVector::ZeroVector;
		double Time = 0.0;
	};
	TArray<FRecentCrime> Recent;

	TArray<TWeakObjectPtr<APawn>> Observers;
	int32 ObserverCursor = 0;
	float SightBudget = 0.f;
	float RosterIn = 0.f;
	float FastIn = 0.f;
	float SlowIn = 0.f;
	float PublishIn = 0.f;
	double LastMemoryDay = -1.0;
	struct FListener
	{
		FGameplayTag Tag;
		FDelegateHandle Handle;
	};
	TArray<FListener> Listeners;
};

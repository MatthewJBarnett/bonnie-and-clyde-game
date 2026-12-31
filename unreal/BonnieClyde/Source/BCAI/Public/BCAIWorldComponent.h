#pragma once

#include "BCAITypes.h"
#include "Components/ActorComponent.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCOnlineInterface.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "BCAIWorldComponent.generated.h"

class APawn;

class UBCAIWorldComponent;

/** Gunfire or worse. Every machine works out who runs, and where to, from this alone. */
USTRUCT()
struct FBCScare
{
	GENERATED_BODY()

	UPROPERTY() FVector_NetQuantize Position = FVector::ZeroVector;
	/** cm */
	UPROPERTY() float Radius = 0.f;
	/** Server world time in seconds. */
	UPROPERTY() float Time = -1.f;
};

UENUM()
enum class EBCCrowdState : uint8
{
	/** A full character stands in for this passer-by. */
	Promoted,
	/** Not on the street until the time given. */
	Away
};

USTRUCT()
struct FBCCrowdException : public FFastArraySerializerItem
{
	GENERATED_BODY()

	UPROPERTY() int32 Person = INDEX_NONE;
	UPROPERTY() EBCCrowdState State = EBCCrowdState::Promoted;
	/** Server world time for Away. */
	UPROPERTY() float Until = 0.f;
};

USTRUCT()
struct FBCCrowdExceptionArray : public FFastArraySerializer
{
	GENERATED_BODY()

	UPROPERTY() TArray<FBCCrowdException> Items;

	bool NetDeltaSerialize(FNetDeltaSerializeInfo& Params)
	{
		return FFastArraySerializer::FastArrayDeltaSerialize<FBCCrowdException, FBCCrowdExceptionArray>(Items, Params, *this);
	}
};

template <>
struct TStructOpsTypeTraits<FBCCrowdExceptionArray> : public TStructOpsTypeTraitsBase2<FBCCrowdExceptionArray>
{
	enum { WithNetDeltaSerializer = true };
};

/** A companion as everybody sees them, for the gang panel and the map. */
USTRUCT(BlueprintType)
struct FBCCompanionState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Gang") FName Id;
	UPROPERTY(BlueprintReadOnly, Category = "Gang") FString Name;
	UPROPERTY(BlueprintReadOnly, Category = "Gang") TObjectPtr<APawn> Pawn = nullptr;
	UPROPERTY(BlueprintReadOnly, Category = "Gang") TObjectPtr<APlayerState> Leader = nullptr;
	UPROPERTY(BlueprintReadOnly, Category = "Gang") EBCAIOrder Order = EBCAIOrder::Follow;
	/** 0 to 100 */
	UPROPERTY(BlueprintReadOnly, Category = "Gang") uint8 Loyalty = 60;
	UPROPERTY(BlueprintReadOnly, Category = "Gang") bool bDown = false;
};

/** The last thing one of the crew said. */
USTRUCT()
struct FBCCrewLine
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<APawn> Speaker = nullptr;
	UPROPERTY() FName CastId;
	UPROPERTY() FString Text;
	/** Server time. */
	UPROPERTY() float Time = 0.f;
	/** So that the same words twice count as two lines. */
	UPROPERTY() uint8 Serial = 0;
};

/** The shared truth about crowds and gang, on the game state, and the front door of this module. */
UCLASS()
class BCAI_API UBCAIWorldComponent : public UActorComponent, public IBCAIService, public IBCLawCrowdInterface, public IBCSaveable
{
	GENERATED_BODY()

public:
	UBCAIWorldComponent();

	static UBCAIWorldComponent* Get(const UObject* WorldContext);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	/** Seconds in a street-life epoch, and how many are remembered. */
	static constexpr float EpochSeconds = 60.f;
	static constexpr int32 EpochCount = 18;
	static constexpr int32 ScareCount = 24;
	/** A scare stops mattering after this many seconds: longer than any trip. */
	static constexpr float ScareLife = 460.f;

	// ---- street life. Row = epoch, column = town, the last column holds the hour times ten.
	void StartStreets(int32 Towns, uint32 InChecksum);
	void WriteEpoch(int32 Epoch, const TArray<float>& ActivityByTown, float Hour);
	bool HasStreets() const { return StreetColumns > 1 && Streets.Num() == StreetColumns * EpochCount; }
	float GetActivity(float ServerTime, int32 Town) const;
	float GetHourAt(float ServerTime) const;
	uint32 GetServerChecksum() const { return GraphChecksum; }
	/** Changes when the clock was put forward: everybody's day is planned anew. */
	uint8 GetStreetsTurn() const { return StreetsTurn; }
	void TurnStreets();

	void AddScare(const FVector& Position, float Radius, float ServerTime);
	const TArray<FBCScare>& GetScares() const { return Scares; }
	/** Changes when a scare arrives. */
	int32 GetScareRevision() const { return ScareRevision; }

	void SetException(int32 Person, EBCCrowdState State, float Until);
	void ClearException(int32 Person);
	const FBCCrowdException* FindException(int32 Person) const;
	const TArray<FBCCrowdException>& GetExceptions() const { return Exceptions.Items; }

	void SetParkingTaken(int32 Spot, bool bTaken);
	bool IsParkingTaken(int32 Spot) const { return TakenParking.Contains(static_cast<uint16>(Spot)); }

	/** Server. One of the crew says something; heard and read by whoever is near. */
	void SetCrewLine(APawn* Speaker, FName CastId, const FString& Text);

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Gang") TArray<FBCCompanionState> Companions;
	void ChangedCompanions();

	// ---- IBCAIService
	virtual void ReportStimulus(const FBCAIStimulus& Stimulus) override;
	virtual void NoticeVoice(AActor* Speaker, float Seconds) override;
	virtual FBCBangHeard* GetBangs() override;
	virtual void GetWitnesses(const FVector& Position, float Radius, const AActor* Suspect, TArray<AActor*>& OutWitnesses) override;
	virtual bool CanSee(const AActor* Viewer, const AActor* Target, float Range) override;
	virtual void SetPublicMood(float Fame, float Sympathy, int32 Heat) override;
	virtual void SetWeather(float Rain, float Dust, float Cold) override;
	virtual APawn* SpawnNPC(const FBCAISpawn& Spawn) override;
	virtual APawn* PromoteCrowdOnRay(const FVector& Start, const FVector& End, float Radius) override;
	virtual void PromoteCrowdInRadius(const FVector& Position, float Radius, int32 Max, TArray<APawn*>& OutPeople) override;
	virtual bool FindCrowdOnRay(const FVector& Start, const FVector& End, float Radius, FVector& OutPoint) const override;
	virtual APawn* PromoteTrafficOnRay(const FVector& Start, const FVector& End) override;
	virtual int32 CountCrowd(const FVector& Position, float Radius) const override;
	virtual bool GiveOrder(APawn* Leader, EBCAIOrder Order, AActor* Target, const FVector& Position) override;
	virtual float GetLoyalty(FName CompanionId) const override;
	virtual void AddLoyalty(FName CompanionId, float Delta) override;
	virtual bool FindRoadPoint(const FVector& Near, float MaxDistance, FTransform& OutTransform) const override;
	virtual bool IsStreetFull() const override;
	virtual bool FindRoadRoute(const FVector& From, const FVector& To, TArray<FVector>& OutPoints) const override;
	virtual void GetTraffic(const FVector& Position, float Radius, TArray<FBCAITrafficCar>& Out) const override;
	virtual void CloseRoad(const FVector& Position, float Radius, float Seconds) override;
	virtual void KeepParkingFree(const FVector& Position, float Radius, float Seconds, const TArray<TObjectPtr<APlayerState>>& Watching) override;
	virtual void KeepPictureFree(const FVector& From, const FVector& To, float Width, float Seconds) override;
	virtual bool OrderGang(APawn* Leader, EBCAIOrder Order, AActor* Target, const FVector& Position) override;
	virtual APawn* SpawnDrivenVehicle(FName Model, const FTransform& Transform, const FBCAISpawn& Driver) override;
	virtual bool DriveTo(APawn* Vehicle, const FVector& Destination, AActor* Chase, float Speed, bool bSiren) override;
	virtual void StopDriving(APawn* Vehicle) override;

	// ---- IBCSaveable: the gang and its loyalty. Crowds and traffic need no saving.
	virtual FName GetSaveName() const override { return TEXT("ai"); }
	virtual FString WriteSave() const override;
	virtual void ReadSave(const FString& Text, int32 Version) override;

	// ---- IBCLawCrowdInterface
	virtual void GatherWitnesses(const FVector& Location, float Radius, int32 Max, TArray<AActor*>& Out) override;

private:
	UFUNCTION() void OnRep_Scares();
	UFUNCTION() void OnRep_CrewLine();

	UPROPERTY(Replicated) TArray<uint8> Streets;
	UPROPERTY(Replicated) uint8 StreetColumns = 0;
	UPROPERTY(Replicated) uint32 GraphChecksum = 0;
	UPROPERTY(Replicated) uint8 StreetsTurn = 0;
	UPROPERTY(ReplicatedUsing = OnRep_Scares) TArray<FBCScare> Scares;
	UPROPERTY(Replicated) FBCCrowdExceptionArray Exceptions;
	UPROPERTY(ReplicatedUsing = OnRep_CrewLine) FBCCrewLine CrewLine;
	UPROPERTY(Replicated) TArray<uint16> TakenParking;

	int32 NextScare = 0;
	int32 ScareRevision = 0;
};

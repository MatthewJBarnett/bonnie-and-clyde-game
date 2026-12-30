#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameStateBase.h"
#include "UObject/Interface.h"
#include "BCLawInterface.generated.h"

class APawn;
class APlayerState;

/** Where a person stands with the law's hands on them. */
UENUM(BlueprintType)
enum class EBCCustody : uint8
{
	Free,
	/** An officer has cuffed them. The crew can still pull them loose. */
	Held,
	/** In a cell. */
	Jailed
};

/** Ways of helping somebody who is wanted. None of these counts unless a living witness or officer sees it. */
UENUM(BlueprintType)
enum class EBCLawHelp : uint8
{
	DroveCar,
	FiredAtLaw,
	CarriedLoot,
	Revived,
	BlockedLaw,
	FreedPrisoner
};

UENUM(BlueprintType)
enum class EBCWitnessEvent : uint8
{
	Shocked,
	RunningToPhone,
	Dialling,
	LineDead,
	RidingForHelp,
	Reported,
	Silenced
};

/** What a stranger could describe afterwards: clothes, mask, car and plate. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCLawLook
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite) FName Outfit;
	UPROPERTY(BlueprintReadWrite) bool bMasked = false;
	UPROPERTY(BlueprintReadWrite) FName CarModel;
	UPROPERTY(BlueprintReadWrite) FName CarColour;
	UPROPERTY(BlueprintReadWrite) FName Plate;

	bool HasCar() const { return !CarModel.IsNone() || !Plate.IsNone(); }
};

USTRUCT(BlueprintType)
struct BCCORE_API FBCLawBody
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite) bool bAlive = true;
	/** Bleeding out, waiting for a friend. */
	UPROPERTY(BlueprintReadWrite) bool bDown = false;
	UPROPERTY(BlueprintReadWrite) bool bCrouching = false;
	/** A weapon in the hand that anyone could see. */
	UPROPERTY(BlueprintReadWrite) bool bWeaponOut = false;
	/** 0 invisible, 1 in plain daylight: cover, darkness and smoke lower it. */
	UPROPERTY(BlueprintReadWrite) float Visibility = 1.f;
};

/** Something unlawful that happened. Server only. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCCrimeReport
{
	GENERATED_BODY()

	/** Id from the crime table: robbery, bank_robbery, gunfire, assault, murder, car_theft... Common synonyms are understood. */
	UPROPERTY(BlueprintReadWrite) FName Crime;
	UPROPERTY(BlueprintReadWrite) TObjectPtr<AActor> Offender = nullptr;
	UPROPERTY(BlueprintReadWrite) TObjectPtr<AActor> Victim = nullptr;
	UPROPERTY(BlueprintReadWrite) FVector Location = FVector::ZeroVector;
	/** 1 is ordinary. Clamped to 0.2 .. 3. */
	UPROPERTY(BlueprintReadWrite) float Severity = 1.f;
	/** The robbed place, when there is one. Its telephone and alarm are used. */
	UPROPERTY(BlueprintReadWrite) FName LocationId;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCLawSuspectInterface : public UInterface
{
	GENERATED_BODY()
};

/** On any pawn the law may chase: player characters and gang companions (or on one of their components). */
class BCCORE_API IBCLawSuspectInterface
{
	GENERATED_BODY()

public:
	/** Companions return their cast id. Players may return None: the player state's CastId is used. */
	virtual FName GetOutlawId() const { return NAME_None; }
	/** Outfit and mask. The car is read from GetLawVehicle. */
	virtual FBCLawLook GetLawLook() const { return FBCLawLook(); }
	virtual FBCLawBody GetLawBody() const { return FBCLawBody(); }
	virtual AActor* GetLawVehicle() const { return nullptr; }
	/** Server. Put the pawn out of any car at once. */
	virtual void LeaveVehicleForLaw() {}
	/** Server. Play the cuffed pose, holster, block weapons. The law system itself stops movement. */
	virtual void OnCustodyChanged(EBCCustody Custody) {}
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCLawVehicleInterface : public UInterface
{
	GENERATED_BODY()
};

/** On every car (or one of its components). The law reads its description and drives its own cars through this. */
class BCCORE_API IBCLawVehicleInterface
{
	GENERATED_BODY()

public:
	/** Fill CarModel, CarColour and Plate. */
	virtual void GetVehicleLook(FBCLawLook& Look) const {}
	virtual bool IsVehicleStolen() const { return false; }
	/** Engine alive, not burning, at most two flat tyres, not under water. */
	virtual bool IsVehicleDriveable() const { return true; }
	virtual APawn* GetVehicleDriver() const { return nullptr; }
	virtual void GetVehicleOccupants(TArray<APawn*>& Out) const {}
	/** Seat 0 is the driver. Server only. */
	virtual int32 GetSeatCount() const { return 4; }
	virtual bool SeatLawPawn(APawn* Pawn, int32 Seat) { return false; }
	virtual void UnseatLawPawn(APawn* Pawn) {}
	/** Server, every tick while an officer drives. Throttle -1 .. 1 (negative reverses), Steer -1 left .. 1 right, Brake 0 .. 1. */
	virtual void SetLawDriveInput(float Throttle, float Steer, float Brake, bool bHandbrake) {}
	virtual void SetSiren(bool bOn) {}
	/** Server. A nail board has caught the wheel nearest to this point. */
	virtual void BurstTyreNear(const FVector& Point) {}
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCLawWitnessInterface : public UInterface
{
	GENERATED_BODY()
};

/** On townspeople and other lawmen. Pawns without it still count as witnesses, with ordinary nerve. */
class BCCORE_API IBCLawWitnessInterface
{
	GENERATED_BODY()

public:
	/** Awake, alive and free to talk. False while cowering at gunpoint, tied up or already silenced. */
	virtual bool CanWitness() const { return true; }
	/** Officers and guards who are not run by BCLaw. */
	virtual bool IsLawman() const { return false; }
	/** 0 looks away, 1 would run a mile to a telephone. */
	virtual float GetWitnessNerve() const { return 0.5f; }
	/** Server. Start running there. Return false to let the law system count the time instead. */
	virtual bool RunToPhone(const FVector& Location) { return false; }
	virtual void OnWitnessEvent(EBCWitnessEvent Event) {}
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCLawCrowdInterface : public UInterface
{
	GENERATED_BODY()
};

/** Implemented once by the crowd system and passed to IBCLawInterface::RegisterCrowd, so that people who are only Mass entities can be witnesses. */
class BCCORE_API IBCLawCrowdInterface
{
	GENERATED_BODY()

public:
	/** Return an actor for every person near this point, turning entities into actors where needed. At most Max. */
	virtual void GatherWitnesses(const FVector& Location, float Radius, int32 Max, TArray<AActor*>& Out) {}
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCLawInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * The law service: a replicated component on the game state. Get it with IBCLawInterface::Get(this).
 * Functions marked Server do nothing on clients; the readers work everywhere, for late joiners too.
 */
class BCCORE_API IBCLawInterface
{
	GENERATED_BODY()

public:
	static IBCLawInterface* Get(const UObject* WorldContext)
	{
		const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
		const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
		if (GameState)
		{
			for (UActorComponent* Component : GameState->GetComponents())
			{
				if (IBCLawInterface* Law = Cast<IBCLawInterface>(Component))
				{
					return Law;
				}
			}
		}
		return nullptr;
	}

	// ---- Server: tell the law what happened
	virtual void ReportCrime(const FBCCrimeReport& Report) {}
	virtual void ReportHelp(AActor* Helper, AActor* Helped, EBCLawHelp Help) {}
	/** Anything people will talk about, good or bad. Sympathy -1 .. 1, Weight 0 .. 3. */
	virtual void SpreadRumour(FName OutlawId, FName Deed, float Sympathy, float Weight, const FVector& Where) {}
	virtual bool SilenceWitness(AActor* Witness) { return false; }
	virtual bool CutPhoneLine(AActor* By, FName LineKey) { return false; }
	/** A player went to bed here. Hamer pays attention. */
	virtual void NotifySleep(const APlayerState* Player, FName LocationId) {}

	// ---- Server: missions and other systems
	virtual void SetHeat(const APlayerState* Player, float Stars) {}
	virtual void ClearHeat(const APlayerState* Player) {}
	/** Cutscenes and scripted scenes. Counted by reason: every reason must be lifted again. */
	virtual void SetSuppressed(FName Reason, bool bSuppressed) {}
	/** Agency: marshal, deputy, state, ranger, posse or guard. They hunt whoever is wanted and leave afterwards. */
	virtual void SpawnPolice(FName Agency, const FVector& Near, int32 Cars) {}
	virtual void RegisterCrowd(UObject* Crowd) {}
	/** The world generator hands over the real road centre lines once. Until then straight lines between places are used. */
	virtual void RegisterRoad(const TArray<FVector>& Points, float Width, bool bDirt) {}
	virtual void FinishRoads() {}
	virtual FString ExportSave() const { return FString(); }
	virtual bool ImportSave(const FString& Json) { return false; }

	// ---- Everywhere
	/** 0 .. 5 stars, fractional. */
	virtual float GetHeat(const APlayerState* Player) const { return 0.f; }
	virtual EBCCustody GetCustody(const APlayerState* Player) const { return EBCCustody::Free; }
	/** Wanted here and now. False for an innocent standing next to a wanted friend. */
	virtual bool IsWanted(const AActor* Actor) const { return false; }
	virtual bool IsPhoneWorking(FName LocationId) const { return true; }
	/** What a town thinks of somebody, -1 hates to 1 loves. Dallas, west_dallas, joplin, gibsland, boise_city. */
	virtual float GetOpinion(FName OutlawId, FName TownId) const { return 0.f; }
	/** 0 not on the case .. 5 waiting for you. */
	virtual int32 GetHunterStage() const { return 0; }
	/** The state at this point: texas, oklahoma, missouri, arkansas or louisiana. */
	virtual FName GetRegion(const FVector& Location) const { return NAME_None; }
};

namespace BCLaw
{
	/** The interface on the actor itself, or on the first component that has it. */
	template <class TInterface>
	TInterface* Find(AActor* Actor)
	{
		if (!IsValid(Actor))
		{
			return nullptr;
		}
		if (TInterface* Direct = Cast<TInterface>(Actor))
		{
			return Direct;
		}
		for (UActorComponent* Component : Actor->GetComponents())
		{
			if (TInterface* Found = Cast<TInterface>(Component))
			{
				return Found;
			}
		}
		return nullptr;
	}
}

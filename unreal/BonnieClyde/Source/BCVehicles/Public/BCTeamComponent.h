#pragma once

#include "Components/ActorComponent.h"
#include "BCTeamComponent.generated.h"

class ABCVehicle;
class UBCAnimalAsset;
class UBCModelAsset;
class UBCVehicleVisualsComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;
struct FStreamableHandle;

/**
 * Two horses or mules in front of a wagon, for the eye only. Every machine works them out for itself from the speed, the steering and the driver that the wagon has here anyway,
 * so nothing is sent; a dedicated server has none. The wagon still moves by its own wheels: the animals follow its tongue and step as fast as the ground goes by.
 * Made by UBCVehicleVisualsComponent for vehicles with bHorse. Without the models in the build it switches itself off, and the wagon is as it was.
 */
UCLASS()
class BCVEHICLES_API UBCTeamComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBCTeamComponent();

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/** What one of the two does for itself. Left first. */
	struct FBeast
	{
		float IdleTime = 0.f;
		/** Tossing the head, shying. None: nothing. */
		FName Act;
		float ActTime = 0.f;
		float NextToss = 0.f;
		/** Seconds until a bang gets through to it; below zero: no bang. */
		float FrightIn = -1.f;
		/** Height of the ground under the fore and the hind hooves, in the world: as found, and as shown. */
		double Ground[2] = { 0.0, 0.0 };
		double Stands[2] = { 0.0, 0.0 };
	};

	/** Chooses the pair and loads it in the background. False when the build has no animals. */
	bool Fetch(const ABCVehicle& Vehicle);
	void Harness();
	void Unharness();
	/** The tongue and the singletrees of the wagon that is on show now. */
	bool FindTongue(const UBCVehicleVisualsComponent& Visuals);
	void LetGoOfTongue();
	void Show(bool bShow);
	void ListenForBangs(float DeltaSeconds);
	void Hear(const FVector& Where, float Reach, float Loud, const AActor* Source);

	void ChooseGait(const ABCVehicle& Vehicle, float DeltaSeconds);
	void TickActs(int32 Side, float DeltaSeconds);
	void Place(const ABCVehicle& Vehicle, const UBCVehicleVisualsComponent& Visuals, float Distance, float DeltaSeconds);
	void FindGround(const ABCVehicle& Vehicle, const FVector (&Hooves)[2], FBeast& Beast, bool bTrace) const;
	/** Where the driver holds the reins, or where they lie on the bench. */
	void FindHands(const ABCVehicle& Vehicle, float DeltaSeconds, FVector (&Out)[2]);
	void Pose(int32 Side, const FVector (&Hands)[2]);

	UPROPERTY(Transient) TArray<TObjectPtr<USkeletalMeshComponent>> Bodies;
	/** One for each body. They keep the clips loaded. */
	UPROPERTY(Transient) TArray<TObjectPtr<const UBCAnimalAsset>> Kinds;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> YokeBar;
	TSharedPtr<FStreamableHandle> Loading;
	FString Names[2];
	int32 PairSeed = 0;
	bool bAsked = false;
	bool bShown = false;
	bool bInRays = true;

	TWeakObjectPtr<UStaticMeshComponent> Tongue;
	TWeakObjectPtr<UStaticMeshComponent> Chains;
	/** At rest, in the space of the wagon. */
	FTransform TongueRest;
	FVector Hitches[2] = { FVector::ZeroVector, FVector::ZeroVector };
	FVector Bench = FVector::ZeroVector;

	FBeast Beasts[2];
	FName Gait;
	FName PreviousGait;
	float GaitFor = 0.f;
	float GaitBlend = 1.f;
	float GaitShare = 0.f;
	/** 0 to 1, where in its steps the left one is. */
	float Phase = 0.f;
	/** cm/s over the ground, below zero backwards. */
	float Pace = 0.f;
	/** Degrees, to the right. */
	float TongueYaw = 0.f;
	/** cm/s with which the animals go sideways because the tongue swings. */
	float Sideways = 0.f;
	bool bStands = false;
	FTransform TracedFrom;
	float TracedYaw = 0.f;
	float TraceAgain = 0.f;

	/** In the space of the wagon: the last place of the driver's hands, and how much they hold. */
	FVector HandsAt[2] = { FVector::ZeroVector, FVector::ZeroVector };
	float Held = 0.f;

	FDelegateHandle Ears;
	float EarsTimer = 0.f;
	float Calm = 0.f;
};

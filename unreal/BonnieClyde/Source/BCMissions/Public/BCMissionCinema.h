#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "BCMissionCinema.generated.h"

class ABCMissionRun;
class ACineCameraActor;
class APlayerController;
class APostProcessVolume;
class USpotLightComponent;
struct FBCMissionShot;

/**
 * Films the scenes on this machine. The server says who stands where and which shot runs; this turns the shot data into a camera with a real negative size,
 * a set of prime lenses, an aperture and a focus puller. Nothing here is replicated and nothing here decides anything.
 */
UCLASS()
class BCMISSIONS_API UBCMissionCinema : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Open(APlayerController& Player, const ABCMissionRun& Run);
	void Close(APlayerController* Player);
	/** "GRAPEVINE, TEXAS, 1933", as soon as the first picture can be seen. */
	void ShowTownTitle(APlayerController& Player, const ABCMissionRun& Run);
	void Film(APlayerController& Player, const ABCMissionRun& Run, float DeltaTime);
	void UpdateGrade(FName Grade, float DeltaTime);
	/** Eyes for people, the body of a car, chest height for a place. */
	FVector LookPoint(const FBCMissionShot& Shot) const;
	FVector StandPoint(const FBCMissionShot& Shot) const;

	UPROPERTY(Transient) TObjectPtr<ACineCameraActor> Camera;
	/** Hangs under the lens, as a white board on the road would: it reaches under the brim of a hat. */
	UPROPERTY(Transient) TObjectPtr<USpotLightComponent> Board;
	UPROPERTY(Transient) TObjectPtr<APostProcessVolume> Print;

	/** Serial of the scene on the screen; 0 for none. */
	int32 Showing = 0;
	int32 ShowingRun = 0;
	int32 ShotIndex = INDEX_NONE;
	/** The first scene of a game: soft light on faces near the camera, and the camera goes back slowly. */
	bool bQuietOne = false;
	bool bLastShot = false;
	/** The name of the town has not been shown yet. */
	bool bTitleDue = false;
	/** How long it has been dark before the first scene of a game: once, and never for long. */
	float DueFor = 0.f;
	/** The weapon keys are off: they walk about beside a scene. */
	bool bUnarmed = false;
	bool bBlack = false;
	float BlackFor = 0.f;
	FVector Stand = FVector::ZeroVector;
	FVector Look = FVector::ZeroVector;
	/** Chosen once per shot. */
	float Focal = 35.f;
	float Pull = 1.f;
	float Focus = 200.f;
	FName PrintName;
	float PrintWeight = 0.f;
	double NoiseTime = 0.0;
};

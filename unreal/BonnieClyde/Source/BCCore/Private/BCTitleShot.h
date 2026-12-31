#pragma once

#include "BCGameFramework.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCTitleShot.generated.h"

class ACameraActor;
class APlayerController;

/**
 * What one sees behind the title page: a slow shot of Main Street an hour after sunrise. Somebody comes along the pavement and opens a shop, now and then a car
 * passes. Everything is the living town, only the clock, the camera and these few people are ours. Numbers: Content/Data/Look/title.json.
 * The world behind the title is left as soon as a game begins; should it stay, everything is put back.
 */
UCLASS()
class UBCTitleShot : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FPlan
	{
		FVector2D From = FVector2D::ZeroVector;
		FVector2D To = FVector2D::ZeroVector;
		FVector2D Body = FVector2D::ZeroVector;
		FVector2D KeeperFrom = FVector2D::ZeroVector;
		FVector2D CarFrom = FVector2D::ZeroVector;
		FVector2D CarTo = FVector2D::ZeroVector;
		double Up = 150.0;
		double UpTo = 160.0;
		double Yaw = 0.0;
		double Pitch = 0.0;
		double Fov = 45.0;
		double Seconds = 90.0;
		double AfterSunrise = 0.6;
		double Clock = 3.0;
		double Stop = 0.0;
		double Focus = 2000.0;
		double KeeperAfter = 8.0;
		double CarSpeed = 600.0;
		double CarAfter = 14.0;
		double CarEvery = 45.0;
		int32 Day = 89;
		FName Opens;
		FName Keeper;
		TArray<FName> Cars;
	};
	enum class EKeeper : uint8 { NotYet, Coming, AtDoor, Inside, Done };

	bool Read();
	bool Begin(APlayerController& Player);
	void End();
	void MoveCamera();
	void TickKeeper();
	void TickCar();
	void RemoveCar();

	FPlan Plan;
	UPROPERTY(Transient) TObjectPtr<ACameraActor> Camera;
	TWeakObjectPtr<APlayerController> Viewer;
	TWeakObjectPtr<APawn> Hidden;
	TWeakObjectPtr<APawn> Shopkeeper;
	TWeakObjectPtr<APawn> Car;
	FVector HiddenAt = FVector::ZeroVector;
	double Age = 0.0;
	double KeeperSince = 0.0;
	double NextCar = 0.0;
	float HourWas = 9.f;
	float ScaleWas = 60.f;
	int32 DayWas = 0;
	TArray<FBCDateMark> DatesWere;
	int32 CarsMade = 0;
	EKeeper Keeper = EKeeper::NotYet;
	bool bRunning = false;
	bool bRefused = false;
};

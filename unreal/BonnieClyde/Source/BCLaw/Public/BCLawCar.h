#pragma once

#include "BCLawTypes.h"
#include "GameFramework/Pawn.h"
#include "BCLawCar.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/**
 * Stand-in police car, used only while CarClasses in the settings has no real vehicle for an agency.
 * A simple bicycle model moved by the server and smoothed on clients: enough for every pursuit to work. Players cannot drive it.
 */
UCLASS()
class BCLAW_API ABCLawCar : public APawn, public IBCLawVehicleInterface
{
	GENERATED_BODY()

public:
	ABCLawCar();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual float TakeDamage(float Damage, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	virtual FVector GetVelocity() const override { return Motion; }
	virtual void PostNetReceiveLocationAndRotation() override;
	virtual void PostNetReceiveVelocity(const FVector& NewVelocity) override;

	virtual void GetVehicleLook(FBCLawLook& Look) const override;
	virtual bool IsVehicleDriveable() const override { return Health > 0.f; }
	virtual APawn* GetVehicleDriver() const override;
	virtual void GetVehicleOccupants(TArray<APawn*>& Out) const override;
	virtual int32 GetSeatCount() const override { return 4; }
	virtual bool SeatLawPawn(APawn* InPawn, int32 Seat) override;
	virtual void UnseatLawPawn(APawn* InPawn) override;
	virtual void SetLawDriveInput(float InThrottle, float InSteer, float InBrake, bool bInHandbrake) override;
	virtual void SetSiren(bool bOn) override;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Law") bool bSiren = false;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Law") float Health = 700.f;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Law") TObjectPtr<UBoxComponent> Hull;
	UPROPERTY(VisibleAnywhere, Category = "Law") TObjectPtr<UStaticMeshComponent> Body;

private:
	void Drive(float DeltaSeconds);

	TWeakObjectPtr<APawn> Seats[4];
	FVector Motion = FVector::ZeroVector;
	float Speed = 0.f;
	float Throttle = 0.f;
	float Steer = 0.f;
	float Brake = 1.f;
	bool bHandbrake = false;
	FVector NetLocation = FVector::ZeroVector;
	FRotator NetRotation = FRotator::ZeroRotator;
	bool bHasNet = false;
};

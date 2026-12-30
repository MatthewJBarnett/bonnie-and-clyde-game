#pragma once

#include "BCLawTypes.h"
#include "GameFramework/Character.h"
#include "BCLawOfficer.generated.h"

/** The last shot, enough for every client to draw flash and tracer. */
USTRUCT()
struct FBCLawShot
{
	GENERATED_BODY()

	UPROPERTY() FVector_NetQuantize End = FVector::ZeroVector;
	UPROPERTY() uint8 Count = 0;
};

/**
 * One lawman on foot or in a car. The server's BCLawOfficerController thinks for him; clients see replicated movement, pose, weapon and shots.
 * Blueprint children per agency supply the mesh and animation Blueprint, which read Pose, Weapon, bIsCrouched and GetBaseAimRotation.
 */
UCLASS()
class BCLAW_API ABCLawOfficer : public ACharacter, public IBCLawWitnessInterface
{
	GENERATED_BODY()

public:
	ABCLawOfficer(const FObjectInitializer& ObjectInitializer);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual float TakeDamage(float Damage, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	virtual bool CanWitness() const override { return !bDead && Pose != EBCOfficerPose::HandsUp; }
	virtual bool IsLawman() const override { return true; }

	/** Server, before FinishSpawning. */
	void Setup(EBCLawAgency InAgency, FName InWeapon, const FString& InName, bool bInEssential);
	void SetPose(EBCOfficerPose NewPose);
	/** Server. One trigger pull at a point, spread inside Cone radians. */
	void Shoot(const FVector& Target, float Cone);
	void Say(const FString& Line);
	FVector GetMuzzle() const;
	bool IsUp() const { return !bDead; }
	bool IsActive() const { return !bDead && Pose != EBCOfficerPose::HandsUp; }
	/** In a car seat. */
	AActor* GetCar() const { return Car.Get(); }
	void EnterCar(AActor* InCar, int32 Seat);
	void LeaveCar();

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Law") EBCLawAgency Agency = EBCLawAgency::Marshal;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Law") FName Weapon;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Law") FString OfficerName;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Law") EBCOfficerPose Pose = EBCOfficerPose::Easy;
	UPROPERTY(ReplicatedUsing = OnRep_Dead, BlueprintReadOnly, Category = "Law") bool bDead = false;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Law") bool bSeated = false;

	// Server only
	int32 UnitId = 0;
	int32 SeatIndex = 0;
	float Health = 80.f;
	float MaxHealth = 80.f;
	float Stun = 0.f;
	bool bEssential = false;
	/** Hamer's own men recognise people whatever they wear. */
	bool bHunterMan = false;
	/** Hurt badly enough to leave. Used for men who may not be killed. */
	bool bWithdrawn = false;
	bool bBroke = false;
	double DiedAt = 0.0;
	/** When this officer last had each outlaw in view. */
	TMap<FName, double> Saw;

protected:
	UPROPERTY(ReplicatedUsing = OnRep_Shot) FBCLawShot Shot;

	UFUNCTION() void OnRep_Shot();
	UFUNCTION() void OnRep_Dead();
	UFUNCTION(NetMulticast, Unreliable) void MulticastBark(const FString& Line);

private:
	void Die(const FVector& Push);
	TWeakObjectPtr<AActor> Car;
};

#pragma once

#include "AIController.h"
#include "BCLawTypes.h"
#include "BCLawOfficerController.generated.h"

class UBCLawSubsystem;
struct FBCLawUnit;

/** How one officer on foot moves, shouts, takes cover, shoots and arrests. Server only. */
UCLASS()
class BCLAW_API ABCLawOfficerController : public AAIController
{
	GENERATED_BODY()

public:
	ABCLawOfficerController();
	virtual void Tick(float DeltaSeconds) override;

	/** Set by the carload: go back to the car. */
	bool bBoarding = false;
	/** Lying in wait in the brush. */
	bool bLurking = false;

private:
	void Fight(ABCLawOfficer& Me, FBCLawUnit& Unit, FBCOutlaw& Target, float DeltaSeconds);
	void Arrest(ABCLawOfficer& Me, FBCOutlaw& Target, float DeltaSeconds);
	void Search(ABCLawOfficer& Me, FBCOutlaw& Target, float DeltaSeconds);
	void Board(ABCLawOfficer& Me, FBCLawUnit& Unit);
	void OffDuty(ABCLawOfficer& Me, FBCLawUnit& Unit, float DeltaSeconds);
	bool Gunfire(ABCLawOfficer& Me, FBCOutlaw& Target, float DeltaSeconds);
	FVector ChoosePosition(ABCLawOfficer& Me, FBCLawUnit& Unit, const FVector& Threat);
	void GoTo(const FVector& Where, bool bRun, float Acceptance);
	void Halt();
	void Shout(ABCLawOfficer& Me, const TArray<FString>& Lines, float Gap);
	bool AtGoal() const;

	UBCLawSubsystem* Law = nullptr;
	FVector Goal = FVector::ZeroVector;
	float GoalRadius = 60.f;
	bool bHasGoal = false;
	/** No navigation mesh here: walk straight at it. */
	bool bDirect = false;
	float RepathIn = 0.f;

	float FireIn = 1.f;
	int32 BurstLeft = 0;
	double FirstSaw = 0.0;
	double LastSaw = -100.0;
	float CoverFor = 0.f;
	bool bBehindCar = false;
	bool bTriedCar = false;
	int32 BlockedShots = 0;
	int32 Flank = 0;
	float WanderIn = 0.f;
	bool bCheckedLast = false;
	double LastShout = -100.0;
	FVector LeaveDirection = FVector::ZeroVector;
};

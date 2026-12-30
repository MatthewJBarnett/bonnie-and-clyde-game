#pragma once

#include "BCLawTypes.h"
#include <initializer_list>

class IBCAIPerson;
class IBCCombatantInterface;
class UBCLawSubsystem;
struct FBCLawUnit;

enum class EBCManTask : uint8
{
	None,
	/** Stands and watches the focus. Never shoots. */
	Hold,
	Walk,
	Run,
	/** The shared combat brain takes over: cover, bursts, flanks. */
	Fight,
	HandsUp,
	Sit
};

/**
 * One lawman. The body, its looks and animation, the fighting and the walking belong to BCAI and BCCombat; this is what the law knows about him and
 * what it tells him to do. As long as the law gives him an order he does not fight on his own account.
 */
struct FBCLawMan
{
	TWeakObjectPtr<APawn> Pawn;
	FString Name;
	EBCLawAgency Agency = EBCLawAgency::Marshal;
	int32 UnitId = 0;
	int32 SeatIndex = 0;
	int32 Place = 0;
	float Stun = 0.f;
	bool bHunterMan = false;
	/** Hamer: may be hurt, never killed. */
	bool bEssential = false;
	bool bWithdrawn = false;
	bool bBroke = false;
	bool bBoarding = false;
	bool bLurking = false;
	double DownSince = 0.0;

	IBCAIPerson* GetPerson() const;
	IBCCombatantInterface* GetCombatant() const;
	/** On his feet, or at least conscious. */
	bool IsUp() const;
	/** Up and not surrendered or held. */
	bool IsActive() const;
	float GetHealthShare() const;
	FVector GetActorLocation() const;
	AActor* GetCar() const { return Car.Get(); }
	void EnterCar(AActor* InCar, int32 Seat);
	void LeaveCar();
	void Say(const TCHAR* Line) const;
	void Order(EBCManTask NewTask, const FVector& Where, AActor* Focus);
	/** Five times a second. */
	void Think(UBCLawSubsystem& Law, FBCLawUnit& Unit, float DeltaTime);

private:
	void Arrest(UBCLawSubsystem& Law, FBCOutlaw& Target, float DeltaTime);
	void Search(FBCOutlaw& Target, double Time);
	void Board(FBCLawUnit& Unit);
	void OffDuty(FBCLawUnit& Unit, double Time);
	void Shout(std::initializer_list<const TCHAR*> Lines, double Time, double Gap);
	bool Arrived(double Metres) const;

	TWeakObjectPtr<AActor> Car;
	EBCManTask Task = EBCManTask::None;
	FVector Goal = FVector::ZeroVector;
	TWeakObjectPtr<AActor> TaskFocus;
	double TaskTime = -100.0;
	double WanderAt = 0.0;
	double LastShout = -100.0;
	bool bCheckedLast = false;
	FVector LeaveDirection = FVector::ZeroVector;
};

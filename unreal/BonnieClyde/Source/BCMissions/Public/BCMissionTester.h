#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "BCMissionTester.generated.h"

class ABCMissionRun;
class UBCMissionsComponent;
struct FBCMissionDef;

/**
 * Plays every mission and encounter by itself, stage by stage, with each answer of every choice, and writes Saved/MissionTest.json.
 * Start the game with -BCMissionTest (it quits with 0 or 1 when done; -BCMissionFilter=st_ takes only ids that contain st_), or use BC.Mission.Test.
 * Does nothing otherwise.
 */
UCLASS()
class BCMISSIONS_API UBCMissionTester : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	void Start(const FString& Filter, bool bInQuit);

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override { return bRunning; }
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FJob
	{
		const FBCMissionDef* Def = nullptr;
		/** Which answer to give at every choice. */
		int32 Option = 0;
	};
	struct FReport
	{
		FString Id;
		int32 Option = 0;
		int32 Stages = 0;
		/** People, cars and things that did not appear in time. */
		int32 Missing = 0;
		float Seconds = 0.f;
		FString Problem;
	};

	void Next();
	void EndJob(const FString& Problem);
	void Finish();

	bool bRunning = false;
	bool bQuit = false;
	bool bFilled = false;
	FString Only;
	TArray<FJob> Jobs;
	int32 Job = 0;
	TArray<FReport> Reports;
	TWeakObjectPtr<ABCMissionRun> Run;
	FReport Report;
	int32 SeenStage = INDEX_NONE;
	double StageSince = 0.0;
	double JobSince = 0.0;
	double WaitUntil = 0.0;
	TSet<int32> Visited;
};

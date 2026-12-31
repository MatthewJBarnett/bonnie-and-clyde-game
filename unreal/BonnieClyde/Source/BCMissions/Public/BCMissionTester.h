#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "BCMissionTester.generated.h"

class ABCMissionRun;
class FBCStoryPlayer;
class UBCMissionsComponent;
struct FBCMissionDef;

/**
 * Plays every mission and encounter by itself, stage by stage, with each answer of every choice, and writes Saved/MissionTest.json.
 * Start the game with -BCMissionTest (it quits with 0 or 1 when done; -BCMissionFilter=st_ takes only ids that contain st_), or use BC.Mission.Test.
 * That test finishes stages without doing them. With -BCStoryTest=story (or side, or part of an id), or BC.Story.Test, FBCStoryPlayer plays them instead.
 * Does nothing otherwise.
 */
UCLASS()
class BCMISSIONS_API UBCMissionTester : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	void Start(const FString& Filter, bool bInQuit);
	/** story, side, or part of an id. */
	void StartStory(const FString& What, bool bResume, bool bInQuit);

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override { return bRunning || Story.IsValid(); }
	/** A page stops the game of somebody who plays alone, and the test has to go on to close it. */
	virtual bool IsTickableWhenPaused() const override { return Story.IsValid(); }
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

	void EndJob(const FString& Problem);
	void Finish();

	bool bRunning = false;
	TSharedPtr<FBCStoryPlayer> Story;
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

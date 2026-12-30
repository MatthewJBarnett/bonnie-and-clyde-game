#pragma once

#include "CoreMinimal.h"

class APawn;
class UBCLifeSubsystem;
struct FBCLifePlayer;
struct FBCSceneForm;

/**
 * Small scenes in the street that nobody asked for: a newsboy, an eviction, two men and one cigarette. Made out of sight, played when a player comes close,
 * and left to walk away afterwards. The people are ordinary ones from BCAI: they can be robbed, helped or frightened like anybody. Server only.
 */
class FBCLifeScenes
{
public:
	explicit FBCLifeScenes(UBCLifeSubsystem& InLife) : Life(InLife) {}

	void Tick(float DeltaTime);
	/** Shots: the play is over. */
	void Alarm(const FVector& Where, float Radius);
	/** For the console: this one, next to the first player. */
	bool Force(FName Id);

private:
	struct FRunning
	{
		const FBCSceneForm* Form = nullptr;
		FVector Position = FVector::ZeroVector;
		TArray<TWeakObjectPtr<APawn>> Cast;
		int32 NextLine = 0;
		double NextAt = 0.0;
		double MadeAt = 0.0;
		bool bStarted = false;
	};

	void TryStart(const FBCLifePlayer& Player);
	bool Fits(const FBCSceneForm& Form, FName PlaceType, FName Town, float Hour) const;
	bool Make(const FBCSceneForm& Form, const FTransform& Where);
	bool Step(FRunning& Scene);
	void LetGo(FRunning& Scene, bool bDestroy);
	FString Fill(const TCHAR* Text) const;
	void Funerals();

	UBCLifeSubsystem& Life;
	TArray<FRunning> Running;
	/** Scene id to the game hour at which it may be seen again. */
	TMap<FName, float> Rest;
	/** Cast id to the world second of the last scene near them. */
	TMap<FName, double> LastNear;
	float StartIn = 6.f;
	uint32 Rolls = 0;
};

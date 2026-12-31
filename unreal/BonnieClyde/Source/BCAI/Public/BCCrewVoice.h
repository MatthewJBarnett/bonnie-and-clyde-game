#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCCrewVoice.generated.h"

class APawn;
struct FBCEvent;

/**
 * What the ten playable characters say by themselves: down, paid, rain, a new town, nothing for minutes. Server only.
 * The lines are in Content/Data/dialogue_barks.json under the ids of the cast; UBCAIWorldComponent carries the last one to everybody.
 * Quiet by design: one line for the whole crew in twelve seconds, one a person in forty, none during scenes.
 */
UCLASS()
class BCAI_API UBCCrewVoice : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Server. False when it was not the moment, or this person has nothing to say about it. */
	bool Say(APawn* Person, FName Event, float Chance = 1.f);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void OnEvent(const FBCEvent& Event);
	/** The player or partner behind an event: a pawn of the crew, or a player state. */
	APawn* FindCrew(AActor* Actor) const;
	APawn* FindCast(FName CastId) const;
	void GetCrew(TArray<APawn*>& Out) const;
	/** Every two seconds: has the place, the weather or the hour changed? */
	void Notice(APawn* Person, double Now);

	struct FPerson
	{
		double SpokeAt = -100.0;
		double IdleAt = 0.0;
		/** They have seen somebody die in the street. */
		double ShockedUntil = 0.0;
		FName Town;
		FName Weather;
		bool bNight = false;
		bool bKnown = false;
	};
	TMap<TWeakObjectPtr<APawn>, FPerson> People;
	FDelegateHandle EventHandle;
	double LastLine = -100.0;
	float Timer = 0.f;
};

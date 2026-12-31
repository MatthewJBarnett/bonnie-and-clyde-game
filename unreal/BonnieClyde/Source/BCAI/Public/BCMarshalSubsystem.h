#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "BCMarshalSubsystem.generated.h"

class APawn;
struct FBCEvent;

/**
 * The town marshal of the small game: one policeman who walks up and down Main Street, always by the same stops, so that a player can learn where he will be.
 * What he does when he sees a gun, hears a shot or is attacked is the business of his brain (BCBrainComponent) and of BCLaw; here is only his beat, his manners,
 * and that he goes to a bell. Stops, name and hours: [TownGame] in Config/DefaultGame.ini. Server only.
 */
UCLASS()
class BCAI_API UBCMarshalSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

private:
	struct FStop
	{
		FName Building;
		float Seconds = 30.f;
		/** Left out at the lowest difficulty. */
		bool bNearBank = false;
		/** Said on arrival, to whoever is there. */
		FString Line;
		FVector Place = FVector::ZeroVector;
		bool bFound = false;
	};

	void ReadBeat();
	bool FindStops();
	void Begin();
	void Walk();
	void Greet();
	/** A gun in the hand of a player: he says so at once, whatever else he was going to say. */
	void Warn();
	void OnAlarm(const FBCEvent& Event);

	TArray<FStop> Stops;
	FString Name;
	float FromHour = 7.f;
	float ToHour = 21.f;
	bool bHere = false;
	bool bWalking = false;
	int32 At = 0;
	float Stay = 0.f;
	float Wait = 5.f;
	float SaidFor = 0.f;
	float WarnedFor = 0.f;
	float LookIn = 0.f;
	int32 Said = 0;
	/** Days lived on which he was last killed or taken away; INDEX_NONE for never. */
	int32 LostOn = INDEX_NONE;
	TWeakObjectPtr<APawn> Marshal;
	FDelegateHandle AlarmHandle;
};

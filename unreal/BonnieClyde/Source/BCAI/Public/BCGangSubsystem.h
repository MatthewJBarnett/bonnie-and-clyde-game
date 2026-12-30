#pragma once

#include "BCAITypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCGangSubsystem.generated.h"

class ABCNPCCharacter;
struct FBCEvent;

/** Companions: who follows whom, what they were told, and how long they will put up with it. Server only; the roster replicates through UBCAIWorldComponent. */
UCLASS()
class BCAI_API UBCGangSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** At most this many companions ride with the whole party. */
	static constexpr int32 MaxCompanions = 4;

	bool Join(ABCNPCCharacter* Person, APawn* Leader);
	/** The person stays in the world but no longer follows. */
	void Dismiss(FName CompanionId);
	/** Target null and a companion standing near Position means that one; otherwise everybody who follows Leader. */
	bool GiveOrder(APawn* Leader, EBCAIOrder Order, AActor* Target, const FVector& Position);

	/** 0 to 100. Remembered after a companion has gone. */
	float GetLoyalty(FName CompanionId) const;
	void AddLoyalty(FName CompanionId, float Delta);
	/** One line per companion ever met: id, loyalty, and for those riding along also look, weapon, seed, whom they follow and their name. */
	FString WriteSave() const;
	void ReadSave(const FString& Text);

	void OnPersonDied(ABCNPCCharacter* Person, AActor* By);

private:
	struct FMember
	{
		TWeakObjectPtr<ABCNPCCharacter> Person;
		TWeakObjectPtr<APawn> Leader;
		/** Whose companion this is, also while that player is away. */
		FName LeaderCast;
		EBCAIOrder Order = EBCAIOrder::Follow;
		float LeftBehind = 0.f;
		bool bWarned = false;
	};

	/** Somebody who rode along in the saved game and waits for a player to follow. */
	struct FSaved
	{
		FName Id;
		FName Look;
		FName Weapon;
		int32 Seed = 0;
		FName LeaderCast;
		FString Name;
	};

	void Return();
	void OnGameEvent(const FBCEvent& Event);
	void Leave(int32 Index, bool bBetrays);
	void Publish();
	APawn* FindNewLeader(const FVector& Near) const;

	TArray<FMember> Members;
	TMap<FName, float> Loyalty;
	TArray<FSaved> Waiting;
	float WaitingSince = 0.f;
	FDelegateHandle EventHandle;
	float Timer = 0.f;
};

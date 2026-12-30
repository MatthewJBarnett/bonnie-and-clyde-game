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
	/** For saved games: Id and loyalty. */
	const TMap<FName, float>& GetAllLoyalty() const { return Loyalty; }
	void SetAllLoyalty(const TMap<FName, float>& Saved) { Loyalty = Saved; }

	void OnPersonDied(ABCNPCCharacter* Person, AActor* By);

private:
	struct FMember
	{
		TWeakObjectPtr<ABCNPCCharacter> Person;
		TWeakObjectPtr<APawn> Leader;
		EBCAIOrder Order = EBCAIOrder::Follow;
		float LeftBehind = 0.f;
		bool bWarned = false;
	};

	void OnGameEvent(const FBCEvent& Event);
	void Leave(int32 Index, bool bBetrays);
	void Publish();
	APawn* FindNewLeader(const FVector& Near) const;

	TArray<FMember> Members;
	TMap<FName, float> Loyalty;
	FDelegateHandle EventHandle;
	float Timer = 0.f;
};

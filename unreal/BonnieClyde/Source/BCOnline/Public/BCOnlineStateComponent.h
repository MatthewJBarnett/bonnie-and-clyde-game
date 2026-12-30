#pragma once

#include "BCOnlineTypes.h"
#include "Components/ActorComponent.h"
#include "BCOnlineStateComponent.generated.h"

/** On the game state: the crew and the invite code, for everybody. */
UCLASS()
class BCONLINE_API UBCOnlineStateComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBCOnlineStateComponent();

	static UBCOnlineStateComponent* Get(const UObject* WorldContext);

	/** In the order in which they joined; the host comes first. */
	const TArray<FBCCrewMember>& GetCrew() const { return Crew; }
	const FBCCrewMember* FindMember(int32 PlayerId) const;
	const FString& GetCode() const { return Code; }
	EBCJoinAccess GetAccess() const { return Access; }

	/** Server. Only a difference is sent. */
	void SetCrew(const TArray<FBCCrewMember>& NewCrew);
	void SetGame(const FString& NewCode, EBCJoinAccess NewAccess);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION() void OnRep_Crew(const TArray<FBCCrewMember>& Old);
	UFUNCTION() void OnRep_Game();
	void Tell(const TArray<FBCCrewMember>& Old);

	UPROPERTY(ReplicatedUsing = OnRep_Crew) TArray<FBCCrewMember> Crew;
	UPROPERTY(ReplicatedUsing = OnRep_Game) FString Code;
	UPROPERTY(ReplicatedUsing = OnRep_Game) EBCJoinAccess Access = EBCJoinAccess::Solo;
	bool bKnown = false;
};

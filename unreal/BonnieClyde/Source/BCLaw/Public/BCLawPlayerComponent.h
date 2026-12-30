#pragma once

#include "BCLawTypes.h"
#include "Components/ActorComponent.h"
#include "BCLawPlayerComponent.generated.h"

class ABCLawOfficer;
class ABCLawPhoneBox;
class UBCLawSubsystem;

DECLARE_MULTICAST_DELEGATE(FBCLawPlayerChanged);

/**
 * One player's standing with the law, on their player state. The first group is seen by everyone, so that friends know who is wanted and where the
 * search is; the second only by the player. The server functions are requests: the server checks distance, money and state before anything happens.
 */
UCLASS()
class BCLAW_API UBCLawPlayerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBCLawPlayerComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** For the HUD: called on every machine whenever something here changes. */
	FBCLawPlayerChanged OnChanged;

	// ---- Everyone
	/** Tenths of a star, 0 .. 50. */
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") uint8 Heat10 = 0;
	/** Shared by the people the law connects with them. */
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") uint8 CrewHeat10 = 0;
	/** Same number: same crew file. 0 for none. */
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") int32 CrewId = 0;
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") bool bSeen = false;
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") bool bShootOnSight = false;
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") FBCLawZone Zone;
	UPROPERTY(ReplicatedUsing = OnRep_Custody, BlueprintReadOnly, Category = "Law") EBCCustody Custody = EBCCustody::Free;
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") int32 Bounty = 0;

	// ---- Owner
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") FBCLawBulletin Bulletin;
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") TArray<FBCLawRegionMemory> Memory;
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") FName Region;
	/** 0 .. 100: how close somebody is to placing the face. */
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") uint8 Recognition = 0;
	/** 0 .. 100 while an officer has hold of them. */
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") uint8 ArrestProgress = 0;
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") FBCArrestPrompt Prompt;
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") FBCJailState Jail;
	/** Metres to the nearest lawman who is out for them, in fives; 0 for none within earshot. Blanche hears them from further off. */
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") uint8 LawNear5 = 0;
	/** Compass bearing of that lawman, 0 .. 255 for a full turn from north through east. */
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") uint8 LawBearing = 0;
	/** Cents an ordinary officer would take right now. 0 when none would. */
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") int32 BribePrice = 0;
	/** The pawn has been moved far away and must wait for the ground to load. */
	UPROPERTY(ReplicatedUsing = OnRep_Custody, BlueprintReadOnly, Category = "Law") bool bInTransit = false;

	// ---- Requests from the owner
	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Law") void ServerSurrender();
	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Law") void ServerArrestChoice(EBCArrestChoice Choice);
	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Law") void ServerJailChoice(EBCJailChoice Choice);
	/** To the officer in front of them, before any handcuffs. */
	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Law") void ServerBribe(ABCLawOfficer* Officer);
	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Law") void ServerGreaseDesk(FName StationId);
	/** Hold for CutSeconds. Start and stop; the server keeps the time. */
	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Law") void ServerSetCutting(ABCLawPhoneBox* Box);
	/** Hold to work on a friend's cuffs or cell door. Null to stop. */
	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Law") void ServerSetFreeing(APlayerState* Prisoner);

	static constexpr float CutSeconds = 1.8f;

	// ---- Server
	void Publish(UBCLawSubsystem& Law, const FBCOutlaw& Outlaw);
	/** Server: hold the pawn still until its owner has the ground under it, at most ten seconds. */
	void BeginTransit();

protected:
	UFUNCTION() void OnRep_Any();
	UFUNCTION() void OnRep_Custody();
	UFUNCTION(Server, Reliable) void ServerTransitDone();

private:
	UBCLawSubsystem* GetLaw() const;
	FBCOutlaw* GetMe() const;
	bool IsLocal() const;
	void ApplyFreeze();
	void EndTransit();
	/** At most eight requests a second from one person. */
	bool Allow();

	TWeakObjectPtr<ABCLawPhoneBox> CuttingBox;
	float CuttingFor = 0.f;
	float TransitFor = 0.f;
	float PollIn = 0.f;
	bool bAskedDone = false;
	bool bFrozen = false;
	double AllowWindow = 0.0;
	int32 AllowCount = 0;
};

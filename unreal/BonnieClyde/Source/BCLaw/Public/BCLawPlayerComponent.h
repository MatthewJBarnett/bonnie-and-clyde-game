#pragma once

#include "BCLawTypes.h"
#include "Components/ActorComponent.h"
#include "BCLawPlayerComponent.generated.h"

class ACameraActor;
class UBCLawSubsystem;

/**
 * One player's standing with the law, on their player state. The first group is seen by everyone, so that friends know who is wanted and where the
 * search is; the second only by the player. The server functions are requests: the server checks distance, money and state before anything happens.
 */
UCLASS()
class BCLAW_API UBCLawPlayerComponent : public UActorComponent, public IBCLawPlayerInterface
{
	GENERATED_BODY()

public:
	UBCLawPlayerComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	// ---- IBCLawPlayerInterface
	virtual FBCLawChanged& OnLawChanged() override { return OnChanged; }
	virtual float GetStars() const override { return Heat10 / 10.f; }
	virtual float GetCrewStars() const override { return CrewHeat10 / 10.f; }
	virtual int32 GetCrewId() const override { return CrewId; }
	virtual bool IsSeen() const override { return bSeen; }
	virtual bool IsShootOnSight() const override { return bShootOnSight; }
	virtual const FBCLawZone& GetZone() const override { return Zone; }
	virtual EBCCustody GetCustodyState() const override { return Custody; }
	virtual int32 GetBounty() const override { return Bounty; }
	virtual const FBCLawBulletin& GetBulletin() const override { return Bulletin; }
	virtual const TArray<FBCLawRegionMemory>& GetMemory() const override { return Memory; }
	virtual float GetRecognition() const override { return Recognition / 100.f; }
	virtual float GetArrestProgress() const override { return ArrestProgress / 100.f; }
	virtual const FBCArrestPrompt& GetArrestPrompt() const override { return Prompt; }
	virtual const FBCJailState& GetJail() const override { return Jail; }
	virtual bool GetLawWarning(float& OutMetres, float& OutBearing) const override;
	virtual void RequestSurrender() override { ServerSurrender(); }
	virtual void RequestArrestChoice(EBCArrestChoice Choice) override { ServerArrestChoice(Choice); }
	virtual void RequestJailChoice(EBCJailChoice Choice) override { ServerJailChoice(Choice); }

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
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") EBCCustody Custody = EBCCustody::Free;
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") int32 Bounty = 0;
	/** The door of the cell they sit in, so that friends get a prompt on it. 0 when free. */
	UPROPERTY(ReplicatedUsing = OnRep_Any) uint32 CellDoor = 0;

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
	/** Cents the desk sergeant wants for losing the file this state keeps. 0 when there is none. */
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") int32 GreasePrice = 0;
	/** Where the sack with their things lies. Zero when the police have nothing of theirs. */
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") FVector_NetQuantize Kept = FVector_NetQuantize(ForceInitToZero);
	/** Cents a friend would have to pay at the desk to get them out. 0 when they are not in a cell. */
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") int32 Bail = 0;

	// ---- Requests from the owner
	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Law") void ServerSurrender();
	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Law") void ServerArrestChoice(EBCArrestChoice Choice);
	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Law") void ServerJailChoice(EBCJailChoice Choice);

	// ---- Server
	void Publish(UBCLawSubsystem& Law, const FBCOutlaw& Outlaw);

protected:
	UFUNCTION() void OnRep_Any();

private:
	UBCLawSubsystem* GetLaw() const;
	FBCOutlaw* GetMe() const;
	/** At most eight requests a second from one person. */
	bool Allow();
	/** Local: the view from the cell's window, and back. */
	void ShowWindow();

	UPROPERTY(Transient) TObjectPtr<ACameraActor> WindowView = nullptr;

	FBCLawChanged OnChanged;
	double AllowWindow = 0.0;
	int32 AllowCount = 0;
};

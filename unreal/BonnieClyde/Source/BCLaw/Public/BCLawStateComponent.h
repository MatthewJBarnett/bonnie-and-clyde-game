#pragma once

#include "BCLawTypes.h"
#include "Components/ActorComponent.h"
#include "BCLawStateComponent.generated.h"

class UBCLawSubsystem;

DECLARE_MULTICAST_DELEGATE(FBCLawStateChanged);
DECLARE_MULTICAST_DELEGATE_OneParam(FBCLawNoticeAdded, const FBCLawNotice&);

/** What the law shares with everyone, on the game state: dead lines, people running to telephones, town verdicts, Hamer, and the service other modules call. */
UCLASS()
class BCLAW_API UBCLawStateComponent : public UActorComponent, public IBCLawInterface
{
	GENERATED_BODY()

public:
	UBCLawStateComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	FBCLawStateChanged OnChanged;
	/** Each new line of the dispatcher and so on, once, on every machine. Lines from before joining are not repeated. */
	FBCLawNoticeAdded OnNotice;

	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") TArray<FBCLawCutLine> CutLines;
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") TArray<FBCLawCall> Calls;
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") TArray<FBCTownVerdict> Verdicts;
	UPROPERTY(ReplicatedUsing = OnRep_Notices, BlueprintReadOnly, Category = "Law") TArray<FBCLawNotice> Notices;
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") uint8 HunterStage = 0;
	/** Where Hamer expects somebody. Only filled once he is that close, and only a map marker away from being ignored. */
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") FName HunterExpects;

	// ---- Server
	void AddNotice(const FString& Speaker, const FString& Text, FName About);
	void SetCutLines(const TArray<FBCLawCutLine>& Lines);
	void SetCalls(const TArray<FBCLawCall>& NewCalls);
	void SetVerdicts(const TArray<FBCTownVerdict>& NewVerdicts);
	void SetHunter(int32 Stage, FName Expects);

	// ---- IBCLawInterface
	virtual void ReportCrime(const FBCCrimeReport& Report) override;
	virtual void ReportHelp(AActor* Helper, AActor* Helped, EBCLawHelp Help) override;
	virtual void SpreadRumour(FName OutlawId, FName Deed, float Sympathy, float Weight, const FVector& Where) override;
	virtual bool SilenceWitness(AActor* Witness) override;
	virtual bool CutPhoneLine(AActor* By, FName LineKey) override;
	virtual void NotifySleep(const APlayerState* Player, FName LocationId) override;
	virtual void SetHeat(const APlayerState* Player, float Stars) override;
	virtual void ClearHeat(const APlayerState* Player) override;
	virtual void SetSuppressed(FName Reason, bool bSuppressed) override;
	virtual void SpawnPolice(FName Agency, const FVector& Near, int32 Cars) override;
	virtual void RegisterCrowd(UObject* Crowd) override;
	virtual void RegisterRoad(const TArray<FVector>& Points, float Width, bool bDirt) override;
	virtual void FinishRoads() override;
	virtual FString ExportSave() const override;
	virtual bool ImportSave(const FString& Json) override;
	virtual float GetHeat(const APlayerState* Player) const override;
	virtual EBCCustody GetCustody(const APlayerState* Player) const override;
	virtual bool IsWanted(const AActor* Actor) const override;
	virtual bool IsPhoneWorking(FName LocationId) const override;
	virtual float GetOpinion(FName OutlawId, FName TownId) const override;
	virtual int32 GetHunterStage() const override { return HunterStage; }
	virtual FName GetRegion(const FVector& Location) const override;

protected:
	UFUNCTION() void OnRep_Any();
	UFUNCTION() void OnRep_Notices();

private:
	UBCLawSubsystem* GetServer() const;
	int32 LastNoticeId = 0;
};

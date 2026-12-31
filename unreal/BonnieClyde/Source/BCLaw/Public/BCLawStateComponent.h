#pragma once

#include "BCLawTypes.h"
#include "Components/ActorComponent.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "BCLawStateComponent.generated.h"

class UBCLawPlayerComponent;
class UBCLawSubsystem;

/** What the law shares with everyone, on the game state: dead lines, people running to telephones, town verdicts, Hamer, and the service other modules call. */
UCLASS()
class BCLAW_API UBCLawStateComponent : public UActorComponent, public IBCLawInterface, public IBCInteractionProviderInterface, public IBCUIProvider
{
	GENERATED_BODY()

public:
	UBCLawStateComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	FBCLawChanged OnChanged;
	/** Each new line of the dispatcher and so on, once, on every machine. Lines from before joining are not repeated. */
	FBCLawNoticeAdded OnNotice;

	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") TArray<FBCLawCutLine> CutLines;
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") TArray<FBCLawCall> Calls;
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") TArray<FBCTownVerdict> Verdicts;
	/** The last three. */
	UPROPERTY(ReplicatedUsing = OnRep_Any, BlueprintReadOnly, Category = "Law") TArray<FBCLawAlarm> Alarms;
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
	void RingAlarm(FName Place, const FVector& Location, float Seconds);

	// ---- IBCLawInterface
	virtual void ReportCrime(const FBCCrimeReport& Report) override;
	virtual void ReportHelp(AActor* Helper, AActor* Helped, EBCLawHelp Help) override;
	virtual void SpreadRumour(FName OutlawId, FName Deed, float Sympathy, float Weight, const FVector& Where) override;
	virtual void HearRumour(FName Town, FName OutlawId, FName Deed, float Sympathy, float Weight, bool bHome) override;
	virtual void Misdirect(FName OutlawId, const FVector& Where, float Trust) override;
	virtual bool SilenceWitness(AActor* Witness) override;
	virtual bool CutPhoneLine(AActor* By, FName LineKey) override;
	virtual void NotifySleep(const APlayerState* Player, FName LocationId) override;
	virtual void SetHeat(const APlayerState* Player, float Stars) override;
	virtual void ClearHeat(const APlayerState* Player) override;
	virtual void SetSuppressed(FName Reason, bool bSuppressed, const APlayerState* Who = nullptr) override;
	virtual bool CarryToCell(APawn* Helpless) override;
	virtual void SpawnPolice(FName Agency, const FVector& Near, int32 Cars) override;
	virtual FString ExportSave() const override;
	virtual bool ImportSave(const FString& Json) override;
	virtual float GetHeat(const APlayerState* Player) const override;
	virtual EBCCustody GetCustody(const APlayerState* Player) const override;
	virtual bool IsWanted(const AActor* Actor) const override;
	virtual bool IsPhoneWorking(FName LocationId) const override;
	virtual float GetOpinion(FName OutlawId, FName TownId) const override;
	virtual int32 GetHunterStage() const override { return HunterStage; }
	virtual FName GetRegion(const FVector& Location) const override;
	virtual FName GetHunterExpects() const override { return HunterExpects; }
	virtual const TArray<FBCLawCall>& GetCalls() const override { return Calls; }
	virtual const TArray<FBCLawCutLine>& GetCutLines() const override { return CutLines; }
	virtual const TArray<FBCLawAlarm>& GetAlarms() const override { return Alarms; }
	virtual const TArray<FBCTownVerdict>& GetVerdicts() const override { return Verdicts; }
	virtual FBCLawChanged& OnWorldLawChanged() override { return OnChanged; }
	virtual FBCLawNoticeAdded& OnLawNotice() override { return OnNotice; }

	// ---- IBCInteractionProviderInterface: money for officers, cuffs and cell doors for friends, the desk sergeant
	/** Whose fine is paid at this desk. */
	const UBCLawPlayerComponent* PrisonerNear(const FVector& Where, const UBCLawPlayerComponent* Except) const;
	virtual void AddOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const override;
	virtual bool RunAction(const FBCInteractTarget& Target, APawn* By, FName Action, int32 Payload, FText& OutMessage, bool& bOutWorked) override;

	// ---- IBCUIProvider (BCLawView.cpp): search areas, people running to a telephone, and the questions of somebody in cuffs or behind bars
	virtual void GetUIPrompts(const APlayerController* Player, TArray<FBCUIPrompt>& Out) const override;
	virtual void GetUIMarkers(const APlayerController* Player, TArray<FBCUIMarker>& Out) const override;
	virtual bool GetUIChoice(const APlayerController* Player, FBCUIChoice& Out) const override;
	virtual bool RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount) override;

protected:
	UFUNCTION() void OnRep_Any();
	UFUNCTION() void OnRep_Notices();

private:
	UBCLawSubsystem* GetServer() const;
	/** The player whose character this is, on any machine. */
	const UBCLawPlayerComponent* FindPlayer(const AActor* Character) const;
	/** This machine: the dispatcher, the turnkey and so on, in words. */
	void ShowNotice(const FBCLawNotice& Notice) const;
	int32 LastNoticeId = 0;
};

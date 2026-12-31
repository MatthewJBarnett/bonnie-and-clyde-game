#pragma once

#include "BCLifeTypes.h"
#include "Components/ActorComponent.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "BCLifeStateComponent.generated.h"

class FBCLifeData;
class FJsonObject;
struct FBCPaper;
struct FBCInteractTarget;
class UBCLifeSubsystem;

/** What everybody may know about the residents and their places, on the game state, and the service other modules call. */
UCLASS()
class BCLIFE_API UBCLifeStateComponent : public UActorComponent, public IBCLifeInterface, public IBCInteractionProviderInterface, public IBCUIProvider
{
	GENERATED_BODY()

public:
	UBCLifeStateComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** Read from files the first time it is asked for. */
	const FBCLifeData& GetData() const;
	/** Server. Spots from RegisterSpot; null when nobody has told of any. */
	const TArray<FBCLifeSpot>* GetSpots(FName Place) const { return Spots.Find(Place); }
	/** Gives residents without a named home a house, once the buildings are known. Cheap to call again. */
	void PrepareHouses() const;
	const TArray<FBCPlaceState>& GetPlaces() const { return Places; }

	// ---- Server
	void SetPlaces(const TArray<FBCPlaceState>& NewPlaces);
	void SetFacts(const TArray<FBCPublicFact>& NewFacts);
	void SetDead(const TArray<FName>& NewDead);
	/** Residents whose life has changed after a mission, as "resident>mission". */
	void SetMoved(const TArray<FName>& NewMoved);

	/** What this paper prints about it. Empty when it has nothing to say; the first paper of a town always has. */
	FBCNewsStory Compose(const FBCPublicFact& Fact, const FBCPaper& Paper, bool bFirstPaper, bool bHere) const;
	FString ComposeRadio(const FBCPublicFact& Fact) const;
	/** Whether an entry of missions.json has a story for the papers. */
	static bool HasNews(const FJsonObject& Mission);

	// ---- IBCLifeInterface
	virtual FBCLifeChanged& OnWorldChanged() override { return WorldChanged; }
	virtual bool GetPlaceState(FName PlaceId, FBCPlaceState& Out) const override;
	virtual bool IsPlaceOpen(FName PlaceId) const override;
	virtual float GetPriceFactor(FName PlaceId) const override;
	virtual bool IsResident(FName ResidentId) const override;
	virtual bool IsResidentDead(FName ResidentId) const override;
	virtual FString GetResidentName(FName ResidentId) const override;
	virtual APawn* FindResident(FName ResidentId) const override;
	virtual FName GetKeeper(FName PlaceId) const override;
	virtual FString GetSecretText(FName SecretId) const override;
	virtual void GetNews(FName PaperTown, int32 Max, TArray<FBCNewsStory>& Out) const override;
	virtual void GetRadioLines(int32 Max, TArray<FString>& Out) const override;
	virtual bool TalkTo(APawn* Person, APawn* By) override;
	virtual APawn* BorrowResident(FName ResidentId, FName Reason, const FTransform& At) override;
	virtual void ReturnResident(FName ResidentId, FName Reason) override;
	virtual void BringBack(FName ResidentId) override;
	virtual float GetOpinion(FName ResidentId, FName CastId) const override;
	virtual void AddOpinion(FName ResidentId, FName CastId, float Delta) override;
	virtual bool SetAway(FName ResidentId, float Hours, FName Why) override;
	virtual FName GetAway(FName ResidentId) const override;
	virtual void ReportDeed(const FBCDeedReport& Report) override;
	virtual void NotifyLodging(const APlayerState* Player, FName PlaceId) override;
	virtual void NotifyMissionDone(FName MissionId, FName CastId) override;
	virtual void ShutPlace(FName PlaceId, float Hours) override;
	virtual void BoardPlace(FName PlaceId, float Hours) override;
	virtual void GuardPlace(FName PlaceId, float Hours) override;
	virtual void BurnPlace(FName PlaceId, float Hours) override;
	virtual void RestorePlace(FName PlaceId) override;
	virtual void SetPriceFactor(FName PlaceId, float Factor, FName Source) override;
	virtual void RegisterSpot(FName PlaceId, FName Activity, const FTransform& Spot) override;
	virtual void PublishStory(const FString& Headline, const FString& Body, FName PaperTown, int32 Importance) override;
	virtual FString ExportSave() const override;
	virtual bool ImportSave(const FString& Json) override;

	// ---- IBCInteractionProviderInterface: knock at a home
	virtual void AddOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const override;
	virtual bool RunAction(const FBCInteractTarget& Target, APawn* By, FName Action, int32 Payload, FText& OutMessage, bool& bOutWorked) override;

	// ---- IBCUIProvider
	virtual void GetUIArticles(const APlayerController* Player, TArray<FBCUIArticle>& Out) const override;

protected:
	UFUNCTION() void OnRep_Places(const TArray<FBCPlaceState>& OldPlaces);
	UFUNCTION() void OnRep_Facts();
	UFUNCTION() void OnRep_People();

private:
	/** The simulation, on the server once it has started; else null. */
	UBCLifeSubsystem* GetServer() const;
	void AnnounceFacts();
	double Now() const;
	FString WhoText(const FBCPublicFact& Fact) const;
	FBCNewsStory MissionStory(const FBCPublicFact& Fact) const;
	/** A story from news.json that fits, or an empty one. */
	FBCNewsStory FromBook(const FBCPublicFact& Fact, FName Event, FName Paper, bool bHere) const;
	void ReadPaper(const FBCPaper& Paper, bool bFirstPaper, TArray<FBCNewsStory>& Out) const;

	UPROPERTY(ReplicatedUsing = OnRep_Places) TArray<FBCPlaceState> Places;
	UPROPERTY(ReplicatedUsing = OnRep_Facts) TArray<FBCPublicFact> Facts;
	UPROPERTY(ReplicatedUsing = OnRep_People) TArray<FName> Dead;
	UPROPERTY(ReplicatedUsing = OnRep_People) TArray<FName> Moved;

	mutable TSharedPtr<FBCLifeData> Data;
	TMap<FName, TArray<FBCLifeSpot>> Spots;
	FBCLifeChanged WorldChanged;
	/** Entry of residents.json as it is lived now. */
	FName StageOf(FName ResidentId) const;

	int32 LastFactAnnounced = 0;
	int32 LastDayAnnounced = -1;
};

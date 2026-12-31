#pragma once

#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "BCLegendPoster.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLegendInterface.h"
#include "Interfaces/BCOnlineInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "Interfaces/BCWordInterface.h"
#include "BCLegendStateComponent.generated.h"

class AActor;
class ABCLegendLookScene;
class FBCLegendBook;
class UBCLifeSubsystem;

/** On the game state: what everybody may see of the word and the legend, the words for it, and the service other modules call. The work is done by FBCWord and FBCLegend on the server. */
UCLASS()
class BCLIFE_API UBCLegendStateComponent : public UActorComponent, public IBCLegendInterface, public IBCWordInterface, public IBCUIProvider, public IBCInteractionProviderInterface, public IBCSaveable
{
	GENERATED_BODY()

public:
	UBCLegendStateComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	const FBCLegendBook& GetBook() const;

	// ---- Server
	void SetLegend(const TArray<FBCLegendStanding>& NewStandings, const TArray<FBCLegendTale>& NewTales, const TArray<FBCLegendTruth>& NewTruth, const TArray<FBCLegendDead>& NewDead);
	void SetLook(const FBCLegendLook& NewLook);
	void SetDesk(const FBCWordDesk& NewDesk);
	/** The words on a poster, as this office has the story. Picture: cast id of a photograph it holds, or none. */
	FBCLegendBill MakeBill(const FBCWordNote& Note, const FString& Office, FName Picture) const;

	// ---- IBCLegendInterface
	virtual FBCLegendStanding GetStanding(FName Id) const override;
	virtual FBCLegendStanding GetReputation(FName CastId) const override;
	virtual const TArray<FBCLegendTale>& GetTales() const override { return Tales; }
	virtual const TArray<FBCLegendTruth>& GetTruth() const override { return Truth; }
	virtual const TArray<FBCLegendDead>& GetDead() const override { return Dead; }
	virtual const FBCLegendLook& GetLook() const override { return Look; }
	virtual void GetPublicMood(float& OutFame, float& OutSympathy) const override;
	virtual void GetNerves(FName CastId, float& OutFear, float& OutFight) const override;
	virtual float GetFaceKnown(FName CastId) const override { return GetStanding(CastId).Face / 100.f; }
	virtual FString GetGreeting(FName CastId, int32 Seed) const override;
	virtual FString GetRumour(FName Town, int32 Seed) const override;
	virtual void GetBallad(TArray<FString>& OutVerses) const override;
	virtual FString GetRhyme() const override;
	virtual FString GetPosterText(FName CastId, int32 BountyDollars) const override;
	virtual FString GetSignText(int32 Seed) const override;
	virtual FBCLegendChanged& OnLegendChanged() override { return LegendChanged; }
	virtual void SetPhotograph(FName CastId, bool bOut) override;

	// ---- IBCWordInterface
	virtual int32 Learn(const FBCWordNote& Note, FName Node, EBCWordChannel Channel) override;
	virtual void Book(const FBCWordBooking& Booking) override;
	virtual void CopyFile(FName From, FName To) override;
	virtual void SetNotebook(const TArray<FBCWordLine>& Lines, FName Lodging) override;
	virtual bool Listen(APawn* By, FName Town) override;
	virtual FName OfficeAt(const FVector& Where) const override;
	virtual float OfficeStars(FName Office, FName CastId) const override;
	virtual float OfficeFit(FName Office, FName CastId, const FBCLawLook& InLook) const override;
	virtual bool OfficeNames(FName Office, FName CastId) const override;
	virtual bool TownKnows(FName Town, FName CastId) const override;
	virtual FName TownAt(const FVector& Where) const override;
	virtual void GetFile(FName Node, TArray<FBCWordNote>& Out) const override;
	virtual FString Explain(const FVector& Where, FName CastId) const override;
	virtual void Remember(FName CastId, const FVector& Where) override;
	virtual const FBCWordDesk& GetDesk() const override { return Desk; }
	virtual bool GetDeskPlace(FName Office, FVector& Out) const override;
	/** The newest pages of the file that was read last, in words. */
	FString GetDeskText(int32 Most) const;
	virtual FBCWordChanged& OnWordChanged() override { return WordChanged; }

	// ---- IBCUIProvider: the file and the notebook as last read, the song, what they say beside what happened
	virtual void GetUIJournal(const APlayerController* Player, TArray<FBCUIJournalEntry>& Out) const override;
	virtual void GetUIArticles(const APlayerController* Player, TArray<FBCUIArticle>& Out) const override;
	virtual void GetUIMarkers(const APlayerController* Player, TArray<FBCUIMarker>& Out) const override;
	virtual bool RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount) override;

	// ---- IBCInteractionProviderInterface: pen and paper, a false story over the telephone, something left behind, a word to those who are let go
	virtual void AddOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const override;
	virtual bool RunAction(const FBCInteractTarget& Target, APawn* By, FName Action, int32 Payload, FText& OutMessage, bool& bOutWorked) override;

	// ---- IBCSaveable
	virtual FName GetSaveName() const override { return TEXT("legend"); }
	virtual FString WriteSave() const override;
	virtual void ReadSave(const FString& Text, int32 Version) override;

protected:
	UFUNCTION() void OnRep_Legend();
	UFUNCTION() void OnRep_Look();
	UFUNCTION() void OnRep_Desk();

private:
	UBCLifeSubsystem* GetServer() const;
	/** "Clyde Barrow", "Clyde Barrow and Bonnie Parker", "the Barrow gang", "somebody". */
	FString WhoText(const TArray<FName>& Names, bool bRivals) const;
	FString Fill(FString Text, const FBCLegendTale& Tale, bool bCapitals = false) const;
	FName PlaceBeingRobbed(const APawn* By) const;
	FString NoteText(const FBCWordNote& Note) const;
	FString LineText(const FBCWordLine& Line) const;
	/** On every machine: in the afternoon somebody skips rope behind a house and sings what the town sings. Heard, never seen. */
	void StepYard();
	const FBCLegendTale* FindTale(int32 Id) const { return Tales.FindByPredicate([Id](const FBCLegendTale& Tale) { return Tale.Id == Id; }); }

	UPROPERTY(ReplicatedUsing = OnRep_Legend) TArray<FBCLegendStanding> Standings;
	UPROPERTY(ReplicatedUsing = OnRep_Legend) TArray<FBCLegendTale> Tales;
	UPROPERTY(ReplicatedUsing = OnRep_Legend) TArray<FBCLegendTruth> Truth;
	UPROPERTY(ReplicatedUsing = OnRep_Legend) TArray<FBCLegendDead> Dead;
	UPROPERTY(ReplicatedUsing = OnRep_Look) FBCLegendLook Look;
	UPROPERTY(ReplicatedUsing = OnRep_Desk) FBCWordDesk Desk;

	mutable TSharedPtr<FBCLegendBook> Texts;
	FBCLegendChanged LegendChanged;
	FBCWordChanged WordChanged;
	UPROPERTY(Transient) TObjectPtr<ABCLegendLookScene> Showing;
	UPROPERTY(Transient) TObjectPtr<AActor> Yard;
	FTimerHandle YardTimer;
	/** Lines still to come, and the yard and hour they belong to. */
	TArray<FString> YardLines;
	uint32 YardDone = 0;
	double YardNext = 0.0;
};

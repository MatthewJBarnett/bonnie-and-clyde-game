#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Interfaces/BCOnlineInterface.h"
#include "Interfaces/BCRippleInterface.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCRippleSubsystem.generated.h"

class ABCGameState;
class AActor;
class FBCRippleData;
class FBCRippleWeb;
class UBCRippleStateComponent;
struct FBCEvent;
struct FBCRippleAct;
struct FBCRippleOrder;

/** Bank notes whose numbers somebody has written down. */
struct FBCNumberedNotes
{
	FName Doer;
	/** In IBCRecordInterface. */
	int32 Deed = 0;
	int32 Hour = 0;
};

/**
 * Ripples on the server (docs/RIPPLES.md): hears what was done, lets the web of FBCRippleWeb do its sums, and carries out what comes of it through the interfaces other modules already have.
 * Works in steps of one second and one game hour; nothing here runs every frame. Clients only have UBCRippleStateComponent.
 */
UCLASS()
class BCLIFE_API UBCRippleSubsystem : public UTickableWorldSubsystem, public IBCSaveable
{
	GENERATED_BODY()

public:
	UBCRippleSubsystem();
	/** Kept for the linker: FBCRippleWeb is only known in the source file. */
	virtual ~UBCRippleSubsystem() override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	void Report(const FBCRippleReport& What);
	float TakeOf(FName Place) const;
	bool NameVictim(const FVector& At, FString& OutName, FString& OutWork);

	// ---- IBCSaveable
	virtual FName GetSaveName() const override { return FName(TEXT("ripples")); }
	virtual FString WriteSave() const override;
	virtual void ReadSave(const FString& Text, int32 Version) override;

	// ---- For the console
	bool IsReady() const { return bReady; }
	FString Describe() const;
	/** The next thing that comes back is this one, whatever the reasons against it. */
	bool Bring(FName Return);
	/** Plays the worst crew of all against a copy of the web and says what is left. */
	FString Trial(int32 Days) const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void StartUp();
	void Listen(const TCHAR* Tag, void (UBCRippleSubsystem::*Function)(const FBCEvent&));
	void Raise(const TCHAR* Tag, AActor* Instigator, const FVector& At, FName Name, float Amount) const;

	// What was done
	void OnRecord(int32 Id, bool bNew);
	void OnBooks(const FBCEvent& Event);
	void OnResidentDied(const FBCEvent& Event);
	void OnBought(const FBCEvent& Event);
	void OnGoods(const FBCEvent& Event);
	void OnCar(const FBCEvent& Event);
	void OnMission(const FBCEvent& Event);
	void Give(const FVector& At, FName Place, int32 Cents, FName Item);
	/** Fills in place, district and hour, and hands it to the web. */
	void Act(FBCRippleAct& Deed, FName Place, const FVector& At);
	bool IsCrew(const AActor* Actor) const;
	int32 AreaAt(const FVector& At) const;

	// The clock
	void StepHours(int32 Now);
	void KeepFloors(int32 Now);
	/** Somebody near a player says what the district talks about. */
	void Speak();
	double MetresTo(int32 Return) const;
	void CarryOut();
	/** False: not now, somebody is standing there. Tried again in an hour. */
	bool Do(const FBCRippleOrder& Order);
	bool IsBusy(FName Place) const;
	void Publish();
	void PrintOwner(int32 Place);
	FName PaperOf(int32 Area) const;
	ABCGameState* Clock() const;

	TSharedPtr<FBCRippleWeb> Web;
	const FBCRippleData* Data = nullptr;
	TWeakObjectPtr<UBCRippleStateComponent> StateComponent;
	/** World positions of the places of the web. */
	TArray<FVector> Where;
	/** Places that were a black shell an hour ago. */
	TArray<bool> Burnt;
	TArray<bool> Shut;
	TArray<FBCNumberedNotes> Numbered;
	/** Places taken over by somebody who already lives here: the name. */
	TMap<FName, FString> Heirs;
	int32 LastNoteFound = -1000;
	/** Seconds of play until somebody says something, and how many have. */
	float VoiceIn = 150.f;
	int32 Spoken = 0;
	/** Whose turn it is to hear something. */
	int32 EarTurn = 0;
	/** Deeds of the record and how many of their dead have been counted. Not saved: old deeds do not grow. */
	TMap<int32, int32> Counted;

	struct FListener
	{
		FGameplayTag Tag;
		FDelegateHandle Handle;
	};
	TArray<FListener> Handles;
	FDelegateHandle RecordHandle;

	bool bReady = false;
	/** The scene of this return is being played. */
	int32 Playing = INDEX_NONE;
	bool bSeen = false;
	int32 LastHour = -1;
	double LastGift = -10.0;
	int32 LastPrintedOwner = -1000;
	float SecondsLeft = 0.f;
};

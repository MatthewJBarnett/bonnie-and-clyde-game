#pragma once

#include "BCFilmTypes.h"
#include "BCTypes.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Interfaces/BCFilmInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCOnlineInterface.h"
#include "Interfaces/BCWordInterface.h"
#include "BCFilmComponent.generated.h"

class ABCPlayerState;
class APawn;
class IBCWalletInterface;
class UBCFilmPlayerComponent;

/** Who develops pictures at a place. From Content/Data/film.json. */
struct FBCFilmLab
{
	FName Keeper;
	/** 0: in by ten, out by five. */
	float Hours = 0.f;
	int32 Price = 0;
	int32 Print = 0;
	/** Opinion they must have of whoever asks. Below 0: anybody may. */
	float Trust = -1.f;
	bool bMail = false;
};

/**
 * On the game state: what is on every roll of film, who has developed it, who has seen it. The things themselves are items of the economy.
 * The server decides everything. Guests receive the facts of what has been developed, never what is still in the dark.
 */
UCLASS()
class BCMINIGAMES_API UBCFilmComponent : public UActorComponent, public IBCFilmInterface, public IBCInteractionProviderInterface, public IBCSaveable
{
	GENERATED_BODY()

public:
	UBCFilmComponent();
	static UBCFilmComponent* Find(const UObject* WorldContext);

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// ---- IBCFilmInterface
	virtual bool IsFilm(FName Item) const override;
	virtual FString Describe(FName Item) const override;
	virtual bool UseItem(APlayerState* Player, FName Item, FString& OutText) override;
	virtual void Seized(FName Item, const FVector& Shelf, FName Found) override;
	virtual void SearchWalls(FName Place, TArray<FName>& Out) override;

	// ---- IBCInteractionProviderInterface: counters, clerks, and people with a camera
	virtual void AddOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const override;
	virtual bool RunAction(const FBCInteractTarget& Target, APawn* By, FName Action, int32 Payload, FText& OutMessage, bool& bOutWorked) override;

	// ---- IBCSaveable
	virtual FName GetSaveName() const override { return TEXT("film"); }
	virtual FString WriteSave() const override;
	virtual void ReadSave(const FString& Text, int32 Version) override;

	// ---- For the camera and the tray. Server
	/** The roll in this player's camera with room on it, a new one from the pocket if need be. 0 and a reason when there is none. */
	int32 LoadCamera(ABCPlayerState* Player, FString& OutWhy);
	/** The pictures of the quarry, which the story loses in Joplin. */
	int32 LoadStoryRoll(ABCPlayerState* Player);
	int32 GetLeft(int32 Roll) const;
	/** Everybody and every car the lens really had in view. Focus in metres; 0: everything is sharp, as in a box camera. */
	void Compose(const AActor* Taker, const FVector& Eye, const FVector& Direction, float Focus, int32 Score, FBCFilmFrame& Out) const;
	/** Returns the number of the picture on the roll, or -1. */
	int32 Expose(int32 Roll, const FBCFilmFrame& Frame);
	/** Out of the last tray: negatives and one print of each into this pocket. */
	void Develop(int32 Roll, int32 Fog, ABCPlayerState* For, int32 Missing = -1);
	/** This player has taken it, and nobody has sent it yet. */
	bool MayStore(const ABCPlayerState* Player, int32 Print) const;
	/** The small picture for friends: raw grey points of one fixed size. Kept in memory and beside the host's saved game. */
	void StoreSmall(const ABCPlayerState* Player, int32 Print, const TArray<uint8>& Bytes);
	/** False before the film has been developed, and when there is none. */
	bool FindSmall(int32 Print, TArray<uint8>& Out) const;
	/** Dark enough for an open film: a room without a window, or any room at night. */
	bool IsDark(const APawn* Person) const;

	/** An answer to the choice that UseItem opened. */
	void Choose(ABCPlayerState* Player, FName Item, FName Option);

	// ---- Any machine
	const FBCFilmRoll* FindRoll(int32 Id) const;
	const FString& GetStamp() const { return Stamp; }
	/** Where pictures lie on this computer; empty when the stamp could not be a file name. */
	FString GetFolder() const;
	static FString NameOf(const UObject* WorldContext, FName Person);
	static constexpr int32 Exposures = 8;
	/** For the console. Server. */
	FString Report(bool bHurry);

	static const TCHAR* const FilmItem;
	static const TCHAR* const NegativeItem;
	static const TCHAR* const PrintItem;

private:
	struct FNature
	{
		float Call = 0.f;
		float Talk = 0.f;
		float Keep = 0.f;
	};
	/** An office and the paper of its town. */
	struct FDesk
	{
		FName Office;
		FName Paper;
		FName PaperTown;
	};

	void LoadContent();
	float Hours() const;
	FBCFilmRoll* EditRoll(int32 Id);
	int32 NewRoll(FName By);
	void Publish();
	void MarkOrders();
	void MarkSnappers();
	static ABCPlayerState* PlayerOf(const APawn* Pawn);
	static IBCWalletInterface* WalletOf(const APawn* Pawn);
	UBCFilmPlayerComponent* HandsOf(const APlayerState* Player) const;
	bool Give(ABCPlayerState* Player, FName Item, int32 Count) const;
	bool Take(ABCPlayerState* Player, FName Item, int32 Count) const;
	/** Item: its number, if somebody has it in the pocket; -1 otherwise. Owner and server. */
	static int32 InPocket(const APawn* By, const TCHAR* Base);
	void Notify(const APlayerState* Player, const FString& Text, bool bBad) const;

	// Counters
	const FBCFilmLab* LabAt(const FBCPlace& Place) const;
	/** The place whose counter or clerk this is, if pictures are taken in there. */
	const FBCPlace* CounterOf(const FBCInteractTarget& Target) const;
	FBCFilmOrder* OrderAt(FName Place, bool bShort);
	const FBCFilmOrder* OrderAt(FName Place, bool bShort) const;
	void SayLine(const FBCPlace& Place, const TCHAR* Event) const;
	FString PickLine(const TCHAR* Event) const;
	/** Whoever developed them has looked at them, and makes up his mind. */
	void Look(FBCFilmOrder& Order);
	void TickOrders(float Now);
	bool HandIn(const FBCPlace& Place, APawn* By, FString& OutText);
	bool Fetch(const FBCPlace& Place, APawn* By, FString& OutText);

	// The law and the papers
	FDesk DeskAt(const FVector& Where) const;
	/** Members of the cast whose faces are on it, and the best picture of them. Only >= 0: one picture. */
	void FacesOf(const FBCFilmRoll& Roll, int32 Only, TArray<FName>& Out, int32& OutBest) const;
	/** Files the pictures at a node of the word. bSigned: whoever sent them wrote down who they are. Returns the note, or 0 when nobody is on them. */
	int32 Tell(const FBCFilmRoll& Roll, int32 Only, FName Node, EBCWordChannel Channel, const FString& Who, bool bSigned, TArray<FName>& OutNames);
	void Write(const TCHAR* Event, const FBCFilmRoll& Roll, int32 Only, const TArray<FName>& Named, FName Found, const FDesk& Desk, int32 AfterNote);
	void TickEvidence(float Now);
	void TickNews(float Now);
	void TickPlaced(float Now);
	void TickStory();
	void PutDown(ABCPlayerState* Player, FName Item, bool bPin);
	void Show(FBCFilmPlaced& Placed);

	// Passers-by with a camera
	void OnRobbery(const FBCEvent& Event);
	void TickSnappers(float Now);
	void TakeSnapshot();

	// What can be done with a thing in the hand
	void OptionsFor(const ABCPlayerState* Player, FName Item, TArray<FName>& OutIds, TArray<FString>& OutLabels) const;
	APawn* SubjectNear(const APawn* By, FName Item) const;
	bool Blackmail(ABCPlayerState* Player, FName Item);

	/** Developed rolls: facts for everybody. */
	UPROPERTY(Replicated) TArray<FBCFilmRoll> Shown;
	UPROPERTY(Replicated) TArray<FBCFilmOrder> Orders;
	UPROPERTY(Replicated) TArray<FBCFilmSnapper> Snappers;
	UPROPERTY(Replicated) FString Stamp;
	/** Server. Orders, Snappers and Stamp above are the living copies; they are put in only to be saved. */
	UPROPERTY() FBCFilmArchive Archive;

	TMap<FName, FBCFilmLab> Labs;
	TMap<FName, FBCFilmLab> LabsByUse;
	TMap<FName, FNature> Natures;
	TMap<FName, TArray<FString>> Lines;
	struct FStory { FName Event; FString Headline; FString Body; };
	TArray<FStory> Stories;
	mutable FRandomStream Dice;
	mutable TMap<int32, TArray<uint8>> Smalls;

	FGameplayTag RobberyTag;
	FDelegateHandle RobberyHandle;
	FVector WatchAt = FVector::ZeroVector;
	double WatchUntil = 0.0;
	float SlowIn = 0.f;
};

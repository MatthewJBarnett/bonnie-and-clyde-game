#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Interfaces/BCUIInterface.h"
#include "BCFilmPlayerComponent.generated.h"

class APlayerController;
class SBCFilmSheet;
class SWidget;
class UBCFilmComponent;
class UPointLightComponent;
class UPostProcessComponent;
class UTexture2D;
namespace BCDarkroom { struct FNegative; struct FPrint; }

/** What one could do with the thing in the hand. Sent to its owner only. */
USTRUCT()
struct FBCFilmChoice
{
	GENERATED_BODY()

	/** None: nothing is open. */
	UPROPERTY() FName Item;
	UPROPERTY() TArray<FName> Ids;
	UPROPERTY() TArray<FString> Labels;
	UPROPERTY() uint8 Serial = 0;
};

/**
 * On each player controller, added by the server. The photographer's own machine keeps the real pictures: the frame the game itself has drawn at the moment of the shutter, up to
 * 1920 x 1280, as a compressed negative on this disk only. Prints are made from it when somebody looks. Friends receive a small one of fixed size, and only once the film is developed.
 */
UCLASS()
class BCMINIGAMES_API UBCFilmPlayerComponent : public UActorComponent, public IBCUIProvider
{
	GENERATED_BODY()

public:
	UBCFilmPlayerComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	// ---- Server
	void OpenChoice(FName Item, const TArray<FName>& Ids, const TArray<FString>& Labels);
	/** Holds it before this player's eyes. */
	UFUNCTION(Client, Reliable) void ClientLook(FName Item);
	/** An envelope with these pictures in it: one after the other. */
	UFUNCTION(Client, Reliable) void ClientEnvelope(const TArray<int32>& Prints);

	// ---- Local
	/** The shutter closes, and the picture is taken behind it. Focus in metres. */
	void Capture(float Focus, bool bFlash);
	/** The server has said which picture it was. */
	void Keep(int32 Roll, int32 Frame);
	/** Nothing is to be seen through the finder now. */
	bool IsShutterClosed() const { return bClosed; }
	/** Degrees across the screen, so that its middle, 3 by 2 and as high as the screen, is what the bright frame of the finder showed. */
	static constexpr float ShutterView = 29.5f;
	/**
	 * Makes the print, in the background, and calls Done with it; with null when this machine cannot have it. Smaller 1 is full size. False: the facts are not here yet, ask again.
	 */
	bool Want(int32 Print, int32 Smaller, TFunction<void(UTexture2D*)> Done);

	// ---- For the sheet
	void Turn(int32 Step);
	void CloseSheet();
	/** Writes the print that is shown into Saved/Photographs. */
	void SaveCopy();

	// ---- IBCUIProvider
	virtual bool GetUIChoice(const APlayerController* Player, FBCUIChoice& Out) const override;
	virtual void GetUIJournal(const APlayerController* Player, TArray<FBCUIJournalEntry>& Out) const override;
	virtual bool RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount) override;

protected:
	UFUNCTION() void OnRep_Choice();
	UFUNCTION(Server, Reliable) void ServerChoose(uint8 Serial, FName Option);
	/** One of twelve parts of the small picture. The server knows the roll, the number and the only size there is. */
	UFUNCTION(Server, Reliable) void ServerPart(int32 Print, uint8 Part, const TArray<uint8>& Bytes);
	UFUNCTION(Server, Reliable) void ServerWant(int32 Print);
	/** Part 255: there is none. */
	UFUNCTION(Client, Reliable) void ClientPart(int32 Print, uint8 Part, const TArray<uint8>& Bytes);

private:
	static constexpr int32 PartBytes = 1024;
	static constexpr int32 Parts = 12;

	struct FWish
	{
		int32 Print = 0;
		int32 Smaller = 1;
		TFunction<void(UTexture2D*)> Done;
	};
	struct FParcel
	{
		int32 Print = 0;
		int32 Next = 0;
		TArray<uint8> Bytes;
	};

	APlayerController* GetLocal() const;
	const UBCFilmComponent* GetFilm() const;
	void OnScreen(int32 ScreenWide, int32 ScreenHigh, const TArray<FColor>& Colours);
	void OpenShutter();
	/** Both are known: what it shows and which one it is. */
	void Store();
	void TickShutter();
	void TickParcels();
	void MakePrint(const FWish& Wish, const FString& File, const TArray<uint8>& Small);
	void ShowCard();
	UTexture2D* MakeTexture(const BCDarkroom::FPrint& Print);

	UPROPERTY(ReplicatedUsing = OnRep_Choice) FBCFilmChoice Choice;
	double LastAsked = 0.0;
	bool bPageOpen = false;

	// The shutter
	UPROPERTY(Transient) TObjectPtr<UPostProcessComponent> Glass;
	UPROPERTY(Transient) TObjectPtr<UPointLightComponent> Powder;
	TArray<TWeakObjectPtr<AActor>> Hidden;
	FDelegateHandle ScreenHandle;
	bool bClosed = false;
	bool bAskedScreen = false;
	int32 ClosedFrames = 0;
	double ClosedAt = 0.0;
	/** Counts exposures, so that a slow one never ends up under the number of the next. */
	int32 Exposure = 0;
	TSharedPtr<BCDarkroom::FNegative> Latent;
	int32 LatentPrint = 0;

	// Small pictures on their way, and those this machine has received
	TArray<FParcel> Sending;
	FParcel Receiving;
	TMap<int32, TArray<uint8>> Received;
	TArray<FWish> Waiting;
	TSet<int32> Asked;
	double NextPart = 0.0;
	double NextWant = 0.0;

	// The sheet
	UPROPERTY(Transient) TObjectPtr<UTexture2D> Picture;
	TSharedPtr<SBCFilmSheet> Sheet;
	TWeakPtr<SWidget> FocusBefore;
	TSharedPtr<BCDarkroom::FPrint> LastPrint;
	TArray<int32> Deck;
	int32 DeckAt = 0;
	bool bDeckWaits = false;
	double DeckSince = 0.0;
	bool bMouseWasDown = false;
};

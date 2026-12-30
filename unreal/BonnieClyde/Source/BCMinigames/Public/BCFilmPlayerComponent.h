#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Interfaces/BCUIInterface.h"
#include "BCFilmPlayerComponent.generated.h"

class APlayerController;
class SWidget;
class UBCFilmComponent;
class USceneCaptureComponent2D;
class UTexture2D;
class UTextureRenderTarget2D;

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
 * On each player controller, added by the server. Keeps the real pictures this player has taken: small, grey, on this computer's disk only. Nothing of them is ever sent;
 * the others get the facts. They cannot be looked at before the film has been developed.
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

	// ---- Local
	/** The shutter: one look through the lens, kept until Keep says which picture it was. */
	void Capture(const FVector& Eye, const FRotator& View, float Angle);
	/** Score 0 to 100 decides how soft it is. */
	void Keep(int32 Roll, int32 Frame, int32 Score);

	// ---- IBCUIProvider
	virtual bool GetUIChoice(const APlayerController* Player, FBCUIChoice& Out) const override;
	virtual void GetUIJournal(const APlayerController* Player, TArray<FBCUIJournalEntry>& Out) const override;
	virtual bool RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount) override;

protected:
	UFUNCTION() void OnRep_Choice();
	UFUNCTION(Server, Reliable) void ServerChoose(uint8 Serial, FName Option);

private:
	static constexpr int32 Wide = 192;
	static constexpr int32 High = 128;

	APlayerController* GetLocal() const;
	const UBCFilmComponent* GetFilm() const;
	FString FileOf(int32 Print) const;
	void ShowSheet(FName Item);
	void HideSheet();

	UPROPERTY(ReplicatedUsing = OnRep_Choice) FBCFilmChoice Choice;
	double LastAsked = 0.0;
	bool bPageOpen = false;

	UPROPERTY(Transient) TObjectPtr<USceneCaptureComponent2D> Lens;
	UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> Plate;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> Picture;
	/** Grey values of the last exposure, not yet on the disk. */
	TArray<uint8> Latent;
	bool bExposed = false;
	TSharedPtr<SWidget> Sheet;
	double SheetUntil = 0.0;
	double SheetSince = 0.0;
};

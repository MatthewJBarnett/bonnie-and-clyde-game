#pragma once

#include "Async/Future.h"
#include "Interfaces/BCSignInterface.h"
#include "Templates/SharedPointer.h"
#include "BCSignSubsystem.generated.h"

class ABCBuildingPart;
class UInstancedStaticMeshComponent;
struct FBCSignBook;
struct FBCSignState;
struct FBCSignWhen;
struct FStreamableHandle;

/**
 * Shows on every sign near the camera what it says today: by the calendar, by what the town has heard (IBCSignInterface), by finished missions. Nothing is sent from here:
 * all of that is the same on every machine, so everybody reads the same sign, and whoever joins late reads it at once.
 * Which sign hangs where and what it can say: Content/Data/brand_placements.json, format in docs/unreal/brands.md.
 */
UCLASS()
class BCWORLDGEN_API UBCSignSubsystem : public UBCSignServiceBase
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** A part of the map has loaded. It is forgotten by itself when it goes. */
	void AddPart(ABCBuildingPart* Part);
	virtual void GetPress(const FString& Paper, int32 Day, int32 MaxAds, TArray<FBCSignPicture>& Out) const override;

	virtual UInstancedStaticMeshComponent* AddLettering(USceneComponent& Parent, const FTransform& Middle, const FVector2D& Room, EBCLettering Kind, int32 Seed) override;

	/** For the console. */
	FString Describe(float Radius) const;

private:
	struct FHung
	{
		TWeakObjectPtr<UInstancedStaticMeshComponent> Piece;
		FVector Where = FVector::ZeroVector;
		/** Of the book; -1 for the leaves of wall calendars. */
		int32 Sign = INDEX_NONE;
		/** The state that shows, -1 for an empty wall, or the month. Unset: not looked at since it was loaded. */
		TOptional<int32> Shown;
	};
	struct FTube
	{
		TWeakObjectPtr<ABCBuildingPart> Part;
		TWeakObjectPtr<UInstancedStaticMeshComponent> Piece;
		FVector Where = FVector::ZeroVector;
		uint32 Seed = 0;
		bool bFails = false;
		bool bBright = true;
	};

	/** A name on a vehicle that waits for its page. */
	struct FLetter
	{
		TWeakObjectPtr<UInstancedStaticMeshComponent> Piece;
		FVector2D Room = FVector2D::ZeroVector;
		EBCLettering Kind = EBCLettering::VanDoor;
		int32 Seed = 0;
	};

	bool HasBook();
	/** True when it is painted or cannot be. */
	bool Paint(const FLetter& Letter);
	void Read(ABCBuildingPart& Part);
	bool Holds(const FBCSignWhen& When, const FVector& Where, int32 Day, float Hour) const;
	int32 Choose(const TArray<FBCSignState>& States, int32 Rotate, bool bSober, const FVector& Where, int32 Day, float Hour) const;
	/** False while the page is still being loaded. */
	bool Show(UInstancedStaticMeshComponent& Piece, FName Art, const FVector* Scale);
	void Flicker(const FVector& Eye);

	mutable TFuture<TSharedPtr<FBCSignBook, ESPMode::ThreadSafe>> Loading;
	TSharedPtr<FBCSignBook, ESPMode::ThreadSafe> Book;
	TArray<TWeakObjectPtr<ABCBuildingPart>> Waiting;
	TArray<FHung> Hung;
	TArray<FTube> Tubes;
	TArray<FLetter> Letters;
	/** Pages on their way, by name; a null handle is a page that does not exist here. */
	TMap<FName, TSharedPtr<FStreamableHandle>> Pages;
	int32 Cursor = 0;
	int32 LetterCursor = 0;
	float LookIn = 0.f;
	float FlickerIn = 0.f;
};

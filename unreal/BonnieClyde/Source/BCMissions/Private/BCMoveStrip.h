#pragma once

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

class ACameraActor;
class APlayerController;

/** Rows of small pictures of one person, seen from the side: Saved/CheckNext/moves.jpg. For the step "moves" of BCNextCheck. */
class FBCMoveStrip
{
public:
	static constexpr int32 Columns = 6;

	FBCMoveStrip(int32 InRows, const FString& InFile);
	~FBCMoveStrip();

	/** The camera goes to the side of this person that has room. Called at the beginning of every row. */
	void Aim(APlayerController& Player, const AActor& Body, double Distance);
	/** Every frame: it goes along with them, without turning. */
	void Follow(const AActor& Body);
	/** The next frame that is drawn becomes this picture. */
	void Take(int32 InRow, int32 InColumn);
	int32 CountTaken() const { return Taken; }
	bool Save() const;

private:
	static constexpr int32 PictureWidth = 320;
	static constexpr int32 PictureHeight = 240;
	static constexpr int32 Gap = 4;

	void OnPicture(int32 Width, int32 Height, const TArray<FColor>& Colours);

	int32 Rows = 0;
	int32 Row = 0;
	int32 Column = 0;
	int32 Taken = 0;
	bool bWaiting = false;
	FString File;
	TArray<FColor> Sheet;
	FVector Side = FVector::RightVector;
	double Away = 340.0;
	FDelegateHandle Captured;
	TWeakObjectPtr<ACameraActor> Camera;
	TWeakObjectPtr<APlayerController> Watcher;
};

#endif

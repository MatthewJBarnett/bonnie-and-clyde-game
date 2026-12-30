#pragma once

#include "GameFramework/Actor.h"
#include "Interfaces/BCLegendInterface.h"
#include "BCLegendLook.generated.h"

class ACameraActor;
class ACharacter;
class APlayerController;

/** One Last Look, on this machine only: the place as it is now, the crew as they stood, through the eyes of the people who saw them. Nothing in the world changes, and it ends at once when there is trouble. */
UCLASS(NotPlaceable, Transient)
class ABCLegendLookScene : public AActor
{
	GENERATED_BODY()

public:
	ABCLegendLookScene();
	/** Lines: what each witness says, in the order of the views. */
	void Begin(APlayerController* Player, const FBCLegendLook& What, const TArray<FString>& Lines);
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void Show(int32 Index);
	void ClearFigures();
	void Finish();
	bool MayGoOn() const;

	UPROPERTY(Transient) TObjectPtr<APlayerController> Viewer;
	UPROPERTY(Transient) TObjectPtr<ACameraActor> Camera;
	UPROPERTY(Transient) TArray<TObjectPtr<ACharacter>> Figures;
	FBCLegendLook Scene;
	TArray<FString> Said;
	FVector StoodAt = FVector::ZeroVector;
	int32 Current = INDEX_NONE;
	float Left = 0.f;
	bool bOver = false;
};

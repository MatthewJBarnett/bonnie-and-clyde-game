#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BCStandInBody.generated.h"

class ACharacter;
class UBlendSpace;
class UMeshComponent;
class UStaticMesh;

/**
 * A visible body for a person whose model does not exist yet: the engine's tutorial figure, or plain shapes when that is missing too.
 * The hat tells people apart. Cosmetic, made on each machine by itself, never replicated. Nothing in here can fail: what is missing is left out.
 */
UCLASS()
class BCCORE_API UBCStandInBody : public UActorComponent
{
	GENERATED_BODY()

public:
	UBCStandInBody();

	/** Gives the person a stand-in, or returns the one they have. */
	static UBCStandInBody* Show(ACharacter* Person, const FLinearColor& HatColour);
	/** The real body has come. Puts the mesh component back as the class made it. */
	void Remove();

	/** Lies on the ground: down, knocked out or dead. */
	void SetLying(bool bNewLying);
	/** The owner does not see it. */
	void SetHiddenFromOwner(bool bHide);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	enum class EPose : uint8 { None, Standing, Lying, Seated };

	void Build(const FLinearColor& HatColour);
	void AddShape(const TCHAR* MeshPath, const FTransform& World, const FLinearColor& Colour);
	void SetPose(EPose NewPose);
	ACharacter* GetPerson() const;

	UPROPERTY(Transient) TArray<TObjectPtr<UMeshComponent>> Shapes;
	UPROPERTY(Transient) TObjectPtr<UBlendSpace> StandToWalk;
	/** What the mesh component ran before. */
	UPROPERTY(Transient) TObjectPtr<UClass> RealAnimation;
	EPose Pose = EPose::None;
	bool bFigure = false;
	bool bLying = false;
	bool bWasCrouched = false;
};

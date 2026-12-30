#pragma once

#include "GameFramework/Actor.h"
#include "BCLegendPoster.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTextureRenderTarget2D;

/** What is printed on one bill: what that office believes on the day it is hung, mistakes included. */
USTRUCT()
struct FBCLegendBill
{
	GENERATED_BODY()

	/** The note it was printed from. 0: a bare wall. */
	UPROPERTY() int32 Note = 0;
	UPROPERTY() FString Head;
	UPROPERTY() FString Name;
	/** Cast id of the photograph, none when that office has no picture. */
	UPROPERTY() FName Picture;
	UPROPERTY() TArray<FString> Lines;
	UPROPERTY() FString Reward;
	/** What somebody has written underneath, in pencil. */
	UPROPERTY() FString Pencil;
	/** Which county had it printed. */
	UPROPERTY() FString Office;
	/** Only the strip under the nails is left. */
	UPROPERTY() bool bTorn = false;
};

/** A wanted poster on a wall. The server hangs it near players (FBCWord); every machine prints the sheet for itself from the words. X points away from the wall. */
UCLASS(NotPlaceable, Transient)
class BCLIFE_API ABCLegendPoster : public AActor
{
	GENERATED_BODY()

public:
	ABCLegendPoster();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server. */
	void Show(const FBCLegendBill& NewBill);
	/** Server. */
	void Tear();
	const FBCLegendBill& GetBill() const { return Bill; }

protected:
	virtual void BeginPlay() override;
	UFUNCTION() void OnRep_Bill();

private:
	void Print();

	UPROPERTY() TObjectPtr<UStaticMeshComponent> Sheet;
	UPROPERTY(ReplicatedUsing = OnRep_Bill) FBCLegendBill Bill;
	UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> Paper;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Ink;
	int32 Printed = 0;
};

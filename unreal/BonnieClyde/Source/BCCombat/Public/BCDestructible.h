#pragma once

#include "BCFracture.h"
#include "Engine/NetSerialization.h"
#include "GameFramework/Actor.h"
#include "Interfaces/BCCombatInterface.h"
#include "BCDestructible.generated.h"

class UDynamicMeshComponent;
class UMaterialInterface;
class UPrimitiveComponent;
class UStaticMesh;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EBCBreakKind : uint8
{
	Window,
	Door,
	Crate,
	Wall
};

/** One blow that knocked pieces out. */
USTRUCT()
struct FBCBreak
{
	GENERATED_BODY()

	/** In the space of the thing, centimetres. */
	UPROPERTY() FVector_NetQuantize10 Point = FVector::ZeroVector;
	UPROPERTY() float Radius = 0.f;
	UPROPERTY() FVector_NetQuantize Push = FVector::ZeroVector;
	/** Server clock: old blows are applied without flying pieces. */
	UPROPERTY() float Time = 0.f;
};

/**
 * A window, door panel, crate or stretch of wall that breaks into real pieces, where it was hit. The server decides the blows; each machine works out
 * the same pieces from them, so a late joiner sees the same hole. The flying pieces are Chaos rigid bodies and only for show.
 *
 * World builders do not have to place one per window: give an instanced or ordinary static mesh component the tag BCBreak.Window, BCBreak.Door,
 * BCBreak.Crate or BCBreak.Wall and the server swaps the piece for one of these when it is first hit hard enough.
 */
UCLASS()
class BCCOMBAT_API ABCDestructible : public AActor, public IBCDamageableInterface
{
	GENERATED_BODY()

public:
	ABCDestructible();

	/** Server. Material None uses a plain one. */
	static ABCDestructible* Make(UWorld* World, EBCBreakKind Kind, const FTransform& Transform, const FVector& HalfExtent, UStaticMesh* Mesh, UMaterialInterface* Material);
	/** Server. Breaks tagged pieces of this component inside the sphere. */
	static void BreakInstances(UPrimitiveComponent* Component, const FVector& Location, float Radius, AActor* By);
	/** Server. A hit on a tagged component; Item is the instance. Returns the breakable thing that now stands in its place, or null when it is not one. */
	static ABCDestructible* FromHit(UPrimitiveComponent* Component, int32 Item, const FVector& Location);

	virtual float ReceiveCombatDamage(const FBCDamageInfo& Info) override;

	/** Server: kicked in, driven through, blown out. */
	void Smash(const FVector& WorldPoint, float Radius, const FVector& Push, AActor* By);
	/** Server: a new pane, a mended door. */
	UFUNCTION(BlueprintCallable, Category = "BC") void Repair();

	UFUNCTION(BlueprintPure, Category = "BC") bool IsBroken() const { return Breaks.Num() > 0; }
	UFUNCTION(BlueprintPure, Category = "BC") EBCBreakKind GetKind() const { return Kind; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION() void OnRep_Shape();
	UFUNCTION() void OnRep_Breaks();

private:
	void ApplyShape();
	void ApplyBreaks();
	void Rebuild();
	void Throw(const FBCShard& Shard, const FBCBreak& Blow);
	void FindSource();
	void SetSourceHidden(bool bHide);
	FName Matter() const;
	UMaterialInterface* InnerMaterial() const;

	UPROPERTY(VisibleAnywhere, Category = "BC") TObjectPtr<UStaticMeshComponent> Whole;
	UPROPERTY(VisibleAnywhere, Category = "BC") TObjectPtr<UDynamicMeshComponent> Remains;

	UPROPERTY(EditAnywhere, Replicated, Category = "BC") EBCBreakKind Kind = EBCBreakKind::Window;
	/** The unbroken box, centimetres. */
	UPROPERTY(EditAnywhere, ReplicatedUsing = OnRep_Shape, Category = "BC") FVector HalfExtent = FVector(1.f, 45.f, 60.f);
	UPROPERTY(EditAnywhere, ReplicatedUsing = OnRep_Shape, Category = "BC") TObjectPtr<UStaticMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, ReplicatedUsing = OnRep_Shape, Category = "BC") TObjectPtr<UMaterialInterface> Surface = nullptr;
	/** Stands in for a piece of a larger mesh, which has to be hidden. */
	UPROPERTY(Replicated) bool bReplaces = false;
	UPROPERTY(ReplicatedUsing = OnRep_Breaks) TArray<FBCBreak> Breaks;

	float Health = 60.f;
	int32 Applied = 0;
	TArray<FBCShard> Shards;
	TArray<bool> Gone;
	TWeakObjectPtr<UPrimitiveComponent> Source;
	int32 SourceItem = INDEX_NONE;
	FTransform SourceTransform;
	bool bSourceHidden = false;
	FTimerHandle SourceTimer;
};

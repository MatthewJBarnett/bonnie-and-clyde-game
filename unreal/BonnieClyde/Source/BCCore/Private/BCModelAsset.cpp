#include "BCModelAsset.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "UObject/UObjectGlobals.h"

FSoftObjectPath UBCModelAsset::MakePath(const FString& Area, const FString& Model)
{
	return FSoftObjectPath(FString::Printf(TEXT("/Game/Generated/Art/%s/DA_%s.DA_%s"), *Area, *Model, *Model));
}

const FBCModelPart* UBCModelAsset::FindPart(FName Name) const
{
	return Parts.FindByPredicate([Name](const FBCModelPart& Part) { return Part.Name == Name; });
}

FTransform UBCModelAsset::GetPartTransform(FName Name) const
{
	FTransform Result = FTransform::Identity;
	// The limit only matters if somebody edits a loop into the asset.
	int32 Limit = Parts.Num();
	for (const FBCModelPart* Part = FindPart(Name); Part && Limit-- > 0; Part = Part->Parent.IsNone() ? nullptr : FindPart(Part->Parent))
	{
		Result = Result * Part->Transform;
	}
	return Result;
}

bool UBCModelAsset::GetSocketTransform(FName Name, FTransform& OutTransform) const
{
	const FBCModelSocket* Socket = Sockets.FindByPredicate([Name](const FBCModelSocket& Item) { return Item.Name == Name; });
	if (!Socket)
	{
		OutTransform = FTransform::Identity;
		return false;
	}
	OutTransform = Socket->Transform * GetPartTransform(Socket->Part);
	return true;
}

TMap<FName, UStaticMeshComponent*> UBCModelAsset::CreateComponents(AActor* Owner, USceneComponent* Root, FName CollisionProfile) const
{
	TMap<FName, UStaticMeshComponent*> Result;
	if (!Owner)
	{
		return Result;
	}
	for (const FBCModelPart& Part : Parts)
	{
		UStaticMeshComponent* const* ParentPart = Result.Find(Part.Parent);
		USceneComponent* Parent = ParentPart ? static_cast<USceneComponent*>(*ParentPart) : Root;

		// The plain name is the same on every machine, which is what lets the network refer to the component.
		const bool bNameFree = StaticFindObjectFast(UObject::StaticClass(), Owner, Part.Name) == nullptr;
		UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(Owner, bNameFree ? Part.Name : MakeUniqueObjectName(Owner, UStaticMeshComponent::StaticClass(), Part.Name));
		if (bNameFree)
		{
			Component->SetNetAddressable();
		}
		Component->SetStaticMesh(Part.Mesh);
		Component->SetMobility(Root ? Root->Mobility.GetValue() : EComponentMobility::Movable);
		Component->SetCollisionProfileName(Part.Mesh ? CollisionProfile : UCollisionProfile::NoCollision_ProfileName);
		Component->SetRelativeTransform(Part.Transform);
		if (Part.bTransparent)
		{
			Component->SetCastShadow(false);
		}
		if (Parent)
		{
			Component->SetupAttachment(Parent);
		}
		else
		{
			Owner->SetRootComponent(Component);
		}
		Owner->AddInstanceComponent(Component);
		Component->RegisterComponent();
		Result.Add(Part.Name, Component);
	}
	return Result;
}

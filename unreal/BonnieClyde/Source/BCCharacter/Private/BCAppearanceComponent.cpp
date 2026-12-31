#include "BCAppearanceComponent.h"

#include "BCCharacter.h"
#include "BCGameUserSettings.h"
#include "BCLog.h"
#include "BCPlayStyle.h"
#include "BCReady.h"
#include "BCStandInBody.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "GroomAsset.h"
#include "Misc/PackageName.h"
#include "GroomBindingAsset.h"
#include "GroomComponent.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "ReferenceSkeleton.h"

namespace
{
	const FName HeadBone(TEXT("head"));
	const FName HatSocket(TEXT("hat"));
	const FName DefaultMask(TEXT("bandana"));
	const FName FallbackBody(TEXT("default"));

	/** Places where people get hurt. Which three show, and in what order, follows from the name, so everybody sees the same. */
	const FName WoundBones[] = { TEXT("chest"), TEXT("spine"), TEXT("upper_arm_l"), TEXT("upper_arm_r"), TEXT("upper_leg_l"), TEXT("upper_leg_r"), TEXT("shoulder_r") };

	template <typename T>
	void Want(TArray<FSoftObjectPath>& Paths, const TSoftObjectPtr<T>& Pointer)
	{
		if (!Pointer.IsNull())
		{
			Paths.AddUnique(Pointer.ToSoftObjectPath());
		}
	}

	/** Teeth only have the shape of the open jaw. */
	bool HasFace(const USkeletalMesh* Asset)
	{
		return Asset && (Asset->FindMorphTarget(TEXT("jaw_open")) || Asset->FindMorphTarget(TEXT("blink")) || Asset->FindMorphTarget(TEXT("brow_up")));
	}
}

UBCAppearanceComponent::UBCAppearanceComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.2f;
	for (float& Value : LastData)
	{
		Value = -1.f;
	}
}

ABCCharacter* UBCAppearanceComponent::GetPerson() const
{
	return Cast<ABCCharacter>(GetOwner());
}

USkeletalMeshComponent* UBCAppearanceComponent::GetFaceMesh() const
{
	const ABCCharacter* Person = GetPerson();
	return HeadMesh ? HeadMesh.Get() : (Person ? Person->GetMesh() : nullptr);
}

void UBCAppearanceComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UBCGameUserSettings* Settings = GetNetMode() != NM_DedicatedServer ? UBCGameUserSettings::Get() : nullptr)
	{
		// Strands or cards may have changed.
		GraphicsChanged = Settings->OnGraphicsChanged.AddWeakLambda(this, [this]()
		{
			++Current;
			LoadParts();
		});
	}
}

void UBCAppearanceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UBCGameUserSettings* Settings = GraphicsChanged.IsValid() ? UBCGameUserSettings::Get() : nullptr)
	{
		Settings->OnGraphicsChanged.Remove(GraphicsChanged);
	}
	++Current;
	if (Loading.IsValid())
	{
		Loading->CancelHandle();
		Loading.Reset();
	}
	Super::EndPlay(EndPlayReason);
}

void UBCAppearanceComponent::ApplyLook(const FBCLook& NewLook)
{
	const bool bNewPerson = NewLook.CastId != CastId || !Body;
	if (!bNewPerson && NewLook.Outfit == Outfit && NewLook.Hat == Hat && NewLook.Mask == Mask && NewLook.bMaskOn == bMaskOn)
	{
		return;
	}
	CastId = NewLook.CastId;
	Outfit = NewLook.Outfit;
	Hat = NewLook.Hat;
	Mask = NewLook.Mask;
	bMaskOn = NewLook.bMaskOn;
	++Current;
	if (bNewPerson)
	{
		LoadBody(CastId, false);
	}
	else
	{
		LoadParts();
	}
}

void UBCAppearanceComponent::LoadBody(FName Id, bool bFallback)
{
	const UBCPlayStyleSubsystem* Styles = UBCPlayStyleSubsystem::Get(this);
	if (!Styles || Id.IsNone())
	{
		return;
	}
	const FSoftObjectPath Path = Styles->GetBody(Id).ToSoftObjectPath();
	const int32 Request = Current;
	if (!Path.ResolveObject() && !FPackageName::DoesPackageExist(Path.GetLongPackageName()))
	{
		Body = nullptr;
		OnBodyAsset(Request, bFallback);
		return;
	}
	Loading = UAssetManager::GetStreamableManager().RequestAsyncLoad(Path, FStreamableDelegate::CreateWeakLambda(this, [this, Request, bFallback, Path]()
	{
		if (Request == Current)
		{
			Body = Cast<UBCCharacterBody>(Path.ResolveObject());
			OnBodyAsset(Request, bFallback);
		}
	}), FStreamableManager::AsyncLoadHighPriority);
}

void UBCAppearanceComponent::OnBodyAsset(int32 Request, bool bFallback)
{
	if (Body)
	{
		LoadParts();
	}
	else if (!bFallback)
	{
		UE_LOG(LogBC, Warning, TEXT("No body for %s yet. Run Content/Python/build_all.py; using the default body."), *CastId.ToString());
		LoadBody(FallbackBody, true);
	}
	else
	{
		ShowStandIn();
	}
}

void UBCAppearanceComponent::ShowStandIn()
{
	ABCCharacter* Person = GetPerson();
	if (StandIn || !Person)
	{
		return;
	}
	int32 Number = INDEX_NONE;
	if (const UBCPlayStyleSubsystem* Styles = UBCPlayStyleSubsystem::Get(this))
	{
		Number = Styles->GetCastIds().IndexOfByKey(CastId);
	}
	// Ten hats that differ at a glance. Grey for somebody without a name.
	const FLinearColor Colour = Number == INDEX_NONE ? FLinearColor(0.2f, 0.2f, 0.2f) : FLinearColor::MakeFromHSV8(static_cast<uint8>(Number * 77 % 256), 220, Number % 2 == 0 ? 200 : 110);
	StandIn = UBCStandInBody::Show(Person, Colour);
	UE_LOG(LogBC, Warning, TEXT("%s plays with a stand-in body: there are no models yet."), CastId.IsNone() ? TEXT("Somebody") : *CastId.ToString());
	if (StandIn)
	{
		StandIn->SetHiddenFromOwner(bHeadHidden);
	}
}

void UBCAppearanceComponent::LoadParts()
{
	if (!Body)
	{
		return;
	}
	TArray<FSoftObjectPath> Paths;
	Want(Paths, Body->Body);
	Want(Paths, Body->Physics);
	Want(Paths, Body->AnimSet);
	if (GetNetMode() != NM_DedicatedServer)
	{
		Want(Paths, Body->Head);
		for (const TSoftObjectPtr<UGroomAsset>& Groom : Body->Grooms) { Want(Paths, Groom); }
		for (const TSoftObjectPtr<UGroomBindingAsset>& Binding : Body->GroomBindings) { Want(Paths, Binding); }
		Want(Paths, Body->HairMesh);
		for (const TSoftObjectPtr<USkeletalMesh>& Thin : Body->HairLevels) { Want(Paths, Thin); }
		if (const FBCOutfit* Clothes = Body->Outfits.Find(Outfit.IsNone() ? Body->DefaultOutfit : Outfit))
		{
			for (const TSoftObjectPtr<USkeletalMesh>& Piece : Clothes->Pieces) { Want(Paths, Piece); }
		}
		if (const TSoftObjectPtr<UStaticMesh>* HatMesh = Body->Hats.Find(Hat.IsNone() ? Body->DefaultHat : Hat))
		{
			Want(Paths, *HatMesh);
		}
		if (bMaskOn)
		{
			const TSoftObjectPtr<USkeletalMesh>* MaskMesh = Body->Masks.Find(Mask);
			MaskMesh = MaskMesh ? MaskMesh : Body->Masks.Find(DefaultMask);
			if (MaskMesh)
			{
				Want(Paths, *MaskMesh);
			}
		}
	}
	if (Paths.Num() == 0)
	{
		return;
	}
	const int32 Request = Current;
	Loading = UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths, FStreamableDelegate::CreateWeakLambda(this, [this, Request]()
	{
		OnParts(Request);
	}), FStreamableManager::AsyncLoadHighPriority);
}

void UBCAppearanceComponent::Clear()
{
	for (UMeshComponent* Part : Parts)
	{
		if (Part)
		{
			Part->DestroyComponent();
		}
	}
	Parts.Reset();
	HeadParts.Reset();
	HairParts.Reset();
	HeadMesh = nullptr;
	FaceParts.Reset();
	for (float& Value : LastData)
	{
		Value = -1.f;
	}
}

void UBCAppearanceComponent::OnParts(int32 Request)
{
	ABCCharacter* Person = GetPerson();
	if (Request != Current || !Body || !Person)
	{
		return;
	}
	USkeletalMeshComponent* Main = Person->GetMesh();
	USkeletalMesh* BodyMesh = Body->Body.Get();
	if (!BodyMesh)
	{
		// Somebody without a body is still somebody: seen, and with a line in the log.
		BCReady::Silent(FName(*(TEXT("body of ") + CastId.ToString())), TEXT("The model did not load: this person is a stand-in. build_all.py, step characters."));
		ShowStandIn();
		return;
	}
	Clear();
	if (StandIn)
	{
		StandIn->Remove();
		StandIn = nullptr;
	}
	AnimSet = Body->AnimSet.Get();
	if (!AnimSet)
	{
		BCReady::Silent(FName(*(TEXT("movements of ") + CastId.ToString())), TEXT("This person glides about without moving arms and legs. build_all.py, step characters."));
	}

	const bool bNewMesh = Main->GetSkeletalMeshAsset() != BodyMesh;
	if (bNewMesh)
	{
		Main->SetSkeletalMeshAsset(BodyMesh);
		Main->SetRelativeScale3D(FVector(FMath::Clamp(Body->Scale, 0.8f, 1.2f)));
	}
	if (UPhysicsAsset* Physics = Body->Physics.Get())
	{
		Main->SetPhysicsAsset(Physics);
	}
	else
	{
		BCReady::Silent(FName(*(TEXT("physics of ") + CastId.ToString())), TEXT("This person does not fall over when hit. build_all.py, step characters."));
	}

	if (GetNetMode() != NM_DedicatedServer)
	{
		if (USkeletalMesh* Head = Body->Head.Get())
		{
			HeadMesh = AddFollower(Head, true);
		}
		for (int32 Slot = 0; Slot < Main->GetNumMaterials(); ++Slot)
		{
			for (int32 Lod = 0; Lod < Main->GetNumLODs(); ++Lod)
			{
				Main->ShowMaterialSection(Slot, Slot, true, Lod);
			}
		}
		if (const FBCOutfit* Clothes = Body->Outfits.Find(Outfit.IsNone() ? Body->DefaultOutfit : Outfit))
		{
			for (const TSoftObjectPtr<USkeletalMesh>& Piece : Clothes->Pieces)
			{
				// Brows and lashes come with the clothes, so that everybody who dresses a body has them; for the owner they belong to the head.
				AddFollower(Piece.Get(), Piece.Get() && Piece.Get()->GetName().Contains(TEXT("facehair")));
			}
			for (const FName& SlotName : Clothes->HiddenBodySlots)
			{
				const int32 Slot = Main->GetMaterialIndex(SlotName);
				for (int32 Lod = 0; Slot != INDEX_NONE && Lod < Main->GetNumLODs(); ++Lod)
				{
					Main->ShowMaterialSection(Slot, Slot, false, Lod);
				}
			}
		}
		AddHair();
		AddHat();
		if (bMaskOn)
		{
			const TSoftObjectPtr<USkeletalMesh>* MaskMesh = Body->Masks.Find(Mask);
			MaskMesh = MaskMesh ? MaskMesh : Body->Masks.Find(DefaultMask);
			if (MaskMesh)
			{
				AddFollower(MaskMesh->Get(), true);
			}
		}
		SetFirstPerson(bHeadHidden);
		UpdateSurface(0.f);
		if (HasFace(BodyMesh))
		{
			FaceParts.AddUnique(Main);
		}
	}
	Person->OnBodyReady();
}

USkeletalMeshComponent* UBCAppearanceComponent::AddFollower(USkeletalMesh* Asset, bool bHeadPart)
{
	ABCCharacter* Person = GetPerson();
	if (!Asset || !Person)
	{
		return nullptr;
	}
	USkeletalMeshComponent* Part = NewObject<USkeletalMeshComponent>(Person, NAME_None, RF_Transient);
	Part->SetupAttachment(Person->GetMesh());
	Part->SetSkeletalMeshAsset(Asset);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetGenerateOverlapEvents(false);
	Part->SetCanEverAffectNavigation(false);
	// Not those of the body: under a suit that is only a pair of hands, and everything would vanish when they leave the picture.
	Part->bUseBoundsFromLeaderPoseComponent = false;
	Part->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	Part->RegisterComponent();
	Part->SetLeaderPoseComponent(Person->GetMesh());
	Parts.Add(Part);
	if (bHeadPart)
	{
		HeadParts.Add(Part);
	}
	if (HasFace(Asset))
	{
		FaceParts.Add(Part);
	}
	return Part;
}

void UBCAppearanceComponent::AddHair()
{
	ABCCharacter* Person = GetPerson();
	USkeletalMeshComponent* OnMesh = GetFaceMesh();
	const UBCGameUserSettings* Settings = UBCGameUserSettings::Get();
	const bool bStrands = Body->Grooms.Num() > 0 && Settings && Settings->UsesStrandHair();
	bool bAny = false;
	if (bStrands && Person && OnMesh)
	{
		for (int32 Index = 0; Index < Body->Grooms.Num(); ++Index)
		{
			UGroomAsset* Asset = Body->Grooms[Index].Get();
			if (!Asset)
			{
				continue;
			}
			UGroomComponent* Groom = NewObject<UGroomComponent>(Person, NAME_None, RF_Transient);
			Groom->SetupAttachment(OnMesh);
			Groom->SetGroomAsset(Asset);
			if (Body->GroomBindings.IsValidIndex(Index) && Body->GroomBindings[Index].Get())
			{
				Groom->SetBindingAsset(Body->GroomBindings[Index].Get());
			}
			Groom->RegisterComponent();
			Parts.Add(Groom);
			HeadParts.Add(Groom);
			bAny = true;
		}
	}
	if (!bAny)
	{
		if (USkeletalMeshComponent* Full = AddFollower(Body->HairMesh.Get(), true))
		{
			HairParts.Add(Full);
			for (const TSoftObjectPtr<USkeletalMesh>& Thin : Body->HairLevels)
			{
				if (USkeletalMeshComponent* Part = AddFollower(Thin.Get(), true))
				{
					HairParts.Add(Part);
				}
			}
			PickHair();
		}
	}
}

void UBCAppearanceComponent::PickHair()
{
	const ABCCharacter* Person = GetPerson();
	if (!Person || HairParts.Num() < 2)
	{
		return;
	}
	const int32 Shown = FMath::Clamp(Person->GetMesh()->GetPredictedLODLevel(), 0, HairParts.Num() - 1);
	for (int32 Index = 0; Index < HairParts.Num(); ++Index)
	{
		if (HairParts[Index] && HairParts[Index]->GetVisibleFlag() != (Index == Shown))
		{
			HairParts[Index]->SetVisibility(Index == Shown);
		}
	}
}

void UBCAppearanceComponent::AddHat()
{
	ABCCharacter* Person = GetPerson();
	const TSoftObjectPtr<UStaticMesh>* Found = Body->Hats.Find(Hat.IsNone() ? Body->DefaultHat : Hat);
	UStaticMesh* Asset = Found ? Found->Get() : nullptr;
	if (!Asset || !Person)
	{
		return;
	}
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(Person, NAME_None, RF_Transient);
	Part->SetupAttachment(Person->GetMesh(), Person->GetMesh()->DoesSocketExist(HatSocket) ? HatSocket : HeadBone);
	Part->SetStaticMesh(Asset);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetCanEverAffectNavigation(false);
	Part->RegisterComponent();
	Parts.Add(Part);
	HeadParts.Add(Part);
	HatPart = Part;
	Part->SetVisibility(!bHatOff);
}

void UBCAppearanceComponent::SetHatOff(bool bOff)
{
	if (bHatOff != bOff)
	{
		bHatOff = bOff;
		if (UStaticMeshComponent* Part = HatPart.Get())
		{
			Part->SetVisibility(!bOff);
		}
	}
}

void UBCAppearanceComponent::SetFirstPerson(bool bFirstPerson)
{
	bHeadHidden = bFirstPerson;
	if (StandIn)
	{
		StandIn->SetHiddenFromOwner(bFirstPerson);
	}
	for (UMeshComponent* Part : HeadParts)
	{
		if (Part)
		{
			Part->SetOwnerNoSee(bFirstPerson);
			Part->SetCastHiddenShadow(bFirstPerson);
		}
	}
}

void UBCAppearanceComponent::SetData(int32 Index, float Value)
{
	if (FMath::IsNearlyEqual(LastData[Index], Value, 0.01f))
	{
		return;
	}
	LastData[Index] = Value;
	if (const ABCCharacter* Person = GetPerson())
	{
		Person->GetMesh()->SetCustomPrimitiveDataFloat(Index, Value);
	}
	for (UMeshComponent* Part : Parts)
	{
		if (Part)
		{
			Part->SetCustomPrimitiveDataFloat(Index, Value);
		}
	}
}

void UBCAppearanceComponent::UpdateSurface(float DeltaTime)
{
	const ABCCharacter* Person = GetPerson();
	if (!Person || !Body)
	{
		return;
	}
	const IBCCombatantInterface* Combatant = Person->GetCombatant();
	const float Wounds = Combatant ? FMath::Clamp(Combatant->GetWoundLevel(), 0.f, 1.f) : 0.f;
	Wet = Person->GetBCMovement()->IsBCMode(EBCMoveMode::Swim) ? 1.f : FMath::Max(0.f, Wet - DeltaTime / 150.f);

	SetData(0, 0.04f + 0.45f * Wounds + (Person->IsDowned() ? 0.25f : 0.f));
	SetData(1, Wounds);
	SetData(2, Wet);
	SetData(3, Person->IsDowned() ? 0.7f : Wounds * 0.5f);

	const USkeletalMesh* Asset = Person->GetMesh()->GetSkeletalMeshAsset();
	if (!Asset)
	{
		return;
	}
	const FReferenceSkeleton& Skeleton = Asset->GetRefSkeleton();
	const uint32 Hash = GetTypeHash(CastId.ToString());
	constexpr int32 NumBones = UE_ARRAY_COUNT(WoundBones);
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const float Radius = FMath::Clamp(Wounds * 3.f - Index, 0.f, 1.f) * 9.f;
		FVector Position = FVector::ZeroVector;
		int32 Bone = Skeleton.FindBoneIndex(WoundBones[(Hash + Index * 3) % NumBones]);
		for (; Radius > 0.f && Bone != INDEX_NONE; Bone = Skeleton.GetParentIndex(Bone))
		{
			Position = Skeleton.GetRefBonePose()[Bone].TransformPosition(Position);
		}
		SetData(4 + Index * 4, static_cast<float>(Position.X));
		SetData(5 + Index * 4, static_cast<float>(Position.Y));
		SetData(6 + Index * 4, static_cast<float>(Position.Z));
		SetData(7 + Index * 4, Radius);
	}
}

void UBCAppearanceComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const ABCCharacter* Person = GetPerson();
	if (StandIn && Person)
	{
		const EBCCondition Condition = Person->GetCondition();
		StandIn->SetLying(Condition == EBCCondition::Down || Condition == EBCCondition::Dead || Condition == EBCCondition::KnockedOut);
	}
	else if (!Body && CastId.IsNone())
	{
		// Nobody said who this is.
		Bare += DeltaTime;
		if (Bare > 1.5f)
		{
			// Once. The dummy comes only when that body is missing too.
			Bare = -1.e9f;
			LoadBody(FallbackBody, true);
		}
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		UpdateSurface(DeltaTime);
		PickHair();
	}
}

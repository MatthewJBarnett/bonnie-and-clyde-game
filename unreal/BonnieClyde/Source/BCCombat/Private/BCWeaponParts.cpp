#include "BCWeaponParts.h"

#include "BCCombatVisuals.h"
#include "BCModelAsset.h"
#include "BCWeaponTypes.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"

namespace
{
	/** How the pieces of one gun move. Numbers from the notes in assets-src/weapons, in centimetres and degrees; barrel along +X, right is +Y. */
	struct FBCGunMotion
	{
		/** How far slide, bolt and pump travel backwards. */
		float Travel = 0.f;
		/** The handle of a bolt action is lifted first. */
		float BoltLift = 0.f;
		/** How far the loop of a lever action swings down and forward. */
		float LeverSwing = 0.f;
		float HammerBack = 25.f;
		/** Which way the magazine leaves the gun, and how far. */
		FVector Magazine = FVector::ZeroVector;
	};

	FBCGunMotion BCMotionOf(FName Weapon)
	{
		static const FName Colt(TEXT("colt45"));
		static const FName Shotgun(TEXT("shotgun"));
		static const FName Rifle(TEXT("rifle"));
		static const FName LeverRifle(TEXT("lever_rifle"));
		static const FName Bar(TEXT("bar"));
		static const FName Thompson(TEXT("thompson"));
		FBCGunMotion Motion;
		if (Weapon == Colt)
		{
			Motion.Travel = 4.5f;
			// Along the rake of the grip, 18 degrees.
			Motion.Magazine = FVector(-3.7, 0.0, -11.4);
		}
		else if (Weapon == Shotgun)
		{
			Motion.Travel = 8.5f;
		}
		else if (Weapon == Rifle)
		{
			Motion.Travel = 9.5f;
			Motion.BoltLift = 63.f;
		}
		else if (Weapon == LeverRifle)
		{
			// Lever, bolt and hammer are one movement: the bolt rides back over the hammer and cocks it.
			Motion.Travel = 8.f;
			Motion.LeverSwing = 54.4f;
			Motion.HammerBack = 55.f;
		}
		else if (Weapon == Bar)
		{
			Motion.Travel = 7.f;
			Motion.Magazine = FVector(0.0, 0.0, -16.0);
		}
		else if (Weapon == Thompson)
		{
			Motion.Travel = 8.f;
			// The drum slides out to the left.
			Motion.Magazine = FVector(0.0, -14.0, 0.0);
		}
		return Motion;
	}

	EBCGunPart BCKindOf(const FString& Name)
	{
		return Name == TEXT("slide") ? EBCGunPart::Slide
			: Name == TEXT("bolt") ? EBCGunPart::Bolt
			: Name == TEXT("pump") ? EBCGunPart::Pump
			: Name == TEXT("cylinder") ? EBCGunPart::Cylinder
			: Name == TEXT("hammer") ? EBCGunPart::Hammer
			: Name.StartsWith(TEXT("trigger")) ? EBCGunPart::Trigger
			: Name == TEXT("magazine") ? EBCGunPart::Magazine
			: Name == TEXT("barrels") ? EBCGunPart::Barrels
			: Name == TEXT("barrel") ? EBCGunPart::Barrel
			: Name == TEXT("hammer_l") ? EBCGunPart::HammerLeft
			: Name == TEXT("hammer_r") ? EBCGunPart::HammerRight
			: Name == TEXT("lever") ? EBCGunPart::Lever
			: Name == TEXT("charging_handle") ? EBCGunPart::ChargingHandle : EBCGunPart::Fixed;
	}

	/** 0 before From, 1 after To, smooth in between. */
	float BCRamp(float Value, float From, float To)
	{
		return FMath::SmoothStep(From, To, Value);
	}
}

const UBCModelAsset* FBCWeaponParts::FindModel(const UBCCombatVisuals* Visuals, FName Weapon)
{
	const TObjectPtr<UBCModelAsset>* Found = Visuals ? Visuals->WeaponModels.Find(Weapon) : nullptr;
	return Found ? Found->Get() : nullptr;
}

void FBCWeaponParts::Clear()
{
	for (const FPiece& Piece : Pieces)
	{
		if (UStaticMeshComponent* Component = Piece.Component.Get())
		{
			Component->DestroyComponent();
		}
	}
	Pieces.Reset();
	bAtRest = true;
}

void FBCWeaponParts::Show(UStaticMeshComponent* Body, const UBCCombatVisuals* Visuals, FName Weapon)
{
	Clear();
	const UBCModelAsset* Model = FindModel(Visuals, Weapon);
	if (!Body || !Body->GetOwner() || !Model)
	{
		return;
	}
	static const FName BodyName(TEXT("body"));
	TMap<FName, USceneComponent*> Made;
	// Parents come before their children in the asset.
	for (const FBCModelPart& Source : Model->Parts)
	{
		if (Source.Name == BodyName)
		{
			Made.Add(Source.Name, Body);
			continue;
		}
		if (!Source.Mesh)
		{
			continue;
		}
		USceneComponent* const* Parent = Made.Find(Source.Parent);
		UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(Body->GetOwner());
		Component->SetStaticMesh(Source.Mesh.Get());
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCanEverAffectNavigation(false);
		Component->SetupAttachment(Parent ? *Parent : Body);
		Component->SetRelativeTransform(Source.Transform);
		Component->RegisterComponent();
		Made.Add(Source.Name, Component);

		FPiece& Piece = Pieces.AddDefaulted_GetRef();
		Piece.Component = Component;
		Piece.Rest = Source.Transform;
		Piece.Kind = BCKindOf(Source.Name.ToString().ToLower());
	}
	// Some pieces rest elsewhere than in the model: a loaded double gun is carried cocked.
	bAtRest = false;
}

UStaticMeshComponent* FBCWeaponParts::FindPump(FTransform& OutRest) const
{
	for (const FPiece& Piece : Pieces)
	{
		if (Piece.Kind == EBCGunPart::Pump && Piece.Component.IsValid())
		{
			OutRest = Piece.Rest;
			return Piece.Component.Get();
		}
	}
	return nullptr;
}

void FBCWeaponParts::Pose(const FBCWeaponDef& Weapon, float SinceShot, float ReloadShare, int32 Rounds)
{
	const bool bEmpty = Rounds == 0;
	if (Pieces.Num() == 0)
	{
		return;
	}
	const float Cycle = Weapon.bCycled ? Weapon.Rate : FMath::Min(Weapon.Rate, 0.11f);
	const bool bReloading = ReloadShare >= 0.f && ReloadShare < 1.f;
	const bool bIdle = !bReloading && !bEmpty && SinceShot > Cycle + 0.2f;
	if (bIdle && bAtRest)
	{
		return;
	}
	bAtRest = bIdle;

	const FBCGunMotion Motion = BCMotionOf(Weapon.Id);
	const float Shot = SinceShot / FMath::Max(0.01f, Cycle);
	// 0 closed, 1 all the way back. A pump or bolt is worked by hand after the recoil; the others are thrown back by the shot.
	float Back = Weapon.bCycled ? BCRamp(Shot, 0.22f, 0.42f) - BCRamp(Shot, 0.55f, 0.82f) : BCRamp(Shot, 0.f, 0.35f) - BCRamp(Shot, 0.35f, 1.f);
	float Lift = BCRamp(Shot, 0.12f, 0.22f) - BCRamp(Shot, 0.82f, 0.92f);
	float Charge = 0.f;
	float Out = 0.f;
	float Open = 0.f;
	bool bMagazineGone = false;
	if (bReloading)
	{
		switch (Weapon.ReloadStyle)
		{
		case EBCReloadStyle::Clip:
			Back = FMath::Max(Back, BCRamp(ReloadShare, 0.08f, 0.16f) - BCRamp(ReloadShare, 0.84f, 0.92f));
			Lift = FMath::Max(Lift, BCRamp(ReloadShare, 0.f, 0.08f) - BCRamp(ReloadShare, 0.92f, 1.f));
			break;
		case EBCReloadStyle::Magazine:
			Out = BCRamp(ReloadShare, 0.12f, 0.3f) - BCRamp(ReloadShare, 0.55f, 0.75f);
			bMagazineGone = ReloadShare > 0.3f && ReloadShare < 0.55f;
			Charge = BCRamp(ReloadShare, 0.82f, 0.88f) - BCRamp(ReloadShare, 0.9f, 0.95f);
			Back = FMath::Max(Back, Charge);
			break;
		case EBCReloadStyle::Break:
			Open = BCRamp(ReloadShare, 0.08f, 0.22f) - BCRamp(ReloadShare, 0.82f, 0.95f);
			break;
		default:
			break;
		}
	}
	// Locked open on an empty magazine, until the new one is in.
	const float SlideBack = bEmpty && (!bReloading || ReloadShare < 0.88f) ? 1.f : Back;
	// Both are drawn back by the thumb once the barrels are shut. Whoever does not know the rounds left sees them drawn again after each shot.
	const float Drawn = bReloading ? BCRamp(ReloadShare, 0.94f, 1.f) : Rounds < 0 ? BCRamp(SinceShot, 0.15f, 0.3f) : 1.f;
	const float CockedLeft = bEmpty && !bReloading ? 0.f : Drawn;
	const float CockedRight = (Rounds == 0 || Rounds == 1) && !bReloading ? 0.f : Drawn;
	const float Pull = 1.f - BCRamp(SinceShot, 0.07f, 0.16f);

	for (const FPiece& Piece : Pieces)
	{
		UStaticMeshComponent* Component = Piece.Component.Get();
		if (!Component || Piece.Kind == EBCGunPart::Fixed)
		{
			continue;
		}
		FVector Offset = FVector::ZeroVector;
		FRotator Turn = FRotator::ZeroRotator;
		switch (Piece.Kind)
		{
		case EBCGunPart::Slide:
			Offset.X = -Motion.Travel * SlideBack;
			break;
		case EBCGunPart::Bolt:
			Offset.X = -Motion.Travel * Back;
			Turn.Roll = -Motion.BoltLift * Lift;
			break;
		case EBCGunPart::Pump:
			Offset.X = -Motion.Travel * Back;
			break;
		case EBCGunPart::Cylinder:
			// One chamber on. Six chambers look alike, so afterwards it may start from zero again.
			Turn.Roll = SinceShot < 0.12f ? 60.f * BCRamp(SinceShot, 0.f, 0.12f) : 0.f;
			break;
		case EBCGunPart::Hammer:
			Turn.Pitch = Motion.HammerBack * Back;
			break;
		case EBCGunPart::Trigger:
			Turn.Pitch = -14.f * Pull;
			break;
		case EBCGunPart::Magazine:
			Offset = Motion.Magazine * Out;
			Component->SetHiddenInGame(bMagazineGone);
			break;
		case EBCGunPart::Barrels:
			Turn.Pitch = -34.f * Open;
			break;
		case EBCGunPart::Barrel:
		{
			// Back a few millimetres with the slide, then the breech drops.
			const float Unlocked = FMath::Min(1.f, SlideBack * 5.f);
			Offset = FVector(-0.3, 0.0, -0.12) * Unlocked;
			Turn.Pitch = 1.f * Unlocked;
			break;
		}
		case EBCGunPart::HammerLeft:
			Turn.Pitch = 42.f * CockedLeft;
			break;
		case EBCGunPart::HammerRight:
			Turn.Pitch = 42.f * CockedRight;
			break;
		case EBCGunPart::Lever:
			// The loop lies behind the pivot: muzzle up means loop down.
			Turn.Pitch = Motion.LeverSwing * Back;
			break;
		case EBCGunPart::ChargingHandle:
			Offset.X = -Motion.Travel * Charge;
			break;
		default:
			break;
		}
		Component->SetRelativeLocationAndRotation(Piece.Rest.GetLocation() + Offset, Turn.Quaternion() * Piece.Rest.GetRotation());
	}
}

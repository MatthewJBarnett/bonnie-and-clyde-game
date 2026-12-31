#include "BCWeaponGrip.h"

#include "ReferenceSkeleton.h"

namespace
{
	FBCGrip MakeGrip(const FVector& Shift, float Pitch, float Stock, const FVector& Fore, const FBCFingers& Fingers)
	{
		FBCGrip Grip;
		Grip.Shift = Shift;
		Grip.Pitch = Pitch;
		Grip.Stock = Stock;
		Grip.Fore = Fore;
		Grip.Fingers = Fingers;
		return Grip;
	}

	/** Measured on the models in SourceArt/weapons: where the trigger and the handle lie, and how long the stock is. */
	TMap<FName, FBCGrip> MakeGrips()
	{
		const FBCFingers Pistol{ { 26.f, 40.f, 60.f, 62.f, 62.f } };
		const FBCFingers StockWrist{ { 34.f, 36.f, 52.f, 54.f, 54.f } };
		// The receiver of the automatic rifle stands high above the wrist, so the thumb lies along its side instead of over it.
		const FBCFingers WristSide{ { 20.f, 36.f, 54.f, 56.f, 56.f } };
		const FBCFingers Fist{ { 40.f, 62.f, 62.f, 62.f, 60.f } };
		TMap<FName, FBCGrip> Out;
		Out.Add(TEXT("revolver"), MakeGrip(FVector(0.6, 0.0, 0.0), 6.f, 0.f, FVector(1.5, -2.5, -2.5), Pistol));
		Out.Add(TEXT("colt45"), MakeGrip(FVector(0.7, 0.0, -0.4), 6.f, 0.f, FVector(1.5, -2.5, -2.5), Pistol));
		Out.Add(TEXT("sawed_off"), MakeGrip(FVector(-0.5, 0.0, 1.0), 22.f, 0.f, FVector(23.2, 0.0, 0.4), StockWrist));
		Out.Add(TEXT("shotgun"), MakeGrip(FVector(-1.5, 0.0, 1.0), 28.f, 32.4f, FVector(43.2, 0.0, -0.2), StockWrist));
		Out.Add(TEXT("rifle"), MakeGrip(FVector(3.0, 0.0, 1.0), 28.f, 31.2f, FVector(29.5, 0.0, 0.0), StockWrist));
		Out.Add(TEXT("lever_rifle"), MakeGrip(FVector(-2.0, 0.0, 1.0), 26.f, 26.7f, FVector(30.0, 0.0, 1.0), StockWrist));
		Out.Add(TEXT("bar"), MakeGrip(FVector(1.2, 0.0, -0.5), 28.f, 35.8f, FVector(32.6, 0.0, 1.6), WristSide));
		Out.Add(TEXT("thompson"), MakeGrip(FVector(0.4, 0.0, 0.3), 14.f, 35.7f, FVector(26.8, 0.0, 1.0), Pistol));
		// The pump is wood from 34 to 52 cm: its rear half, not its middle, but the whole hand on the wood.
		Out[FName(TEXT("shotgun"))].ForeBack = 4.f;
		Out[FName(TEXT("bar"))].ForeBack = 2.5f;
		Out[FName(TEXT("thompson"))].bFrontGrip = true;
		Out.Add(TEXT("knife"), MakeGrip(FVector::ZeroVector, 70.f, 0.f, FVector::ZeroVector, Fist));
		Out.Add(TEXT("bat"), MakeGrip(FVector::ZeroVector, 78.f, 0.f, FVector::ZeroVector, Fist));
		return Out;
	}
}

const FBCGrip* FBCGrip::Find(FName Weapon, EBCHoldStance Stance)
{
	static const TMap<FName, FBCGrip> Grips = MakeGrips();
	static const FBCGrip Other = MakeGrip(FVector::ZeroVector, 0.f, 0.f, FVector::ZeroVector, FBCFingers{ { 34.f, 48.f, 50.f, 52.f, 52.f } });
	if (const FBCGrip* Found = Grips.Find(Weapon))
	{
		return Found;
	}
	switch (Stance)
	{
	case EBCHoldStance::Pistol: return &Grips[FName(TEXT("revolver"))];
	case EBCHoldStance::LongGun: return &Grips[FName(TEXT("rifle"))];
	case EBCHoldStance::Melee: return &Grips[FName(TEXT("bat"))];
	default: return &Other;
	}
}

FQuat FBCHandShape::FrameOf(bool bRight, const FTransform& Hand, const FVector& Middle, const FVector& First, const FVector& Last)
{
	const FVector Along = (Middle - Hand.GetLocation()).GetSafeNormal();
	const FVector Across = (bRight ? First - Last : Last - First).GetSafeNormal();
	if (Along.IsNearlyZero() || Across.IsNearlyZero())
	{
		return FQuat::Identity;
	}
	return (Hand.GetRotation().Inverse() * FRotationMatrix::MakeFromZX(Along, Across).ToQuat()).GetNormalized();
}

void FBCHandShape::Read(const FReferenceSkeleton& Skeleton)
{
	*this = FBCHandShape();
	const TArray<FTransform>& Rest = Skeleton.GetRefBonePose();
	const auto Place = [&Skeleton, &Rest](int32 Bone)
	{
		FTransform Out = FTransform::Identity;
		for (; Bone != INDEX_NONE; Bone = Skeleton.GetParentIndex(Bone))
		{
			Out = Out * Rest[Bone];
		}
		return Out;
	};
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const TCHAR* Suffix = Side == 0 ? TEXT("_l") : TEXT("_r");
		const auto Bone = [&Skeleton, Suffix](const TCHAR* Name) { return Skeleton.FindBoneIndex(FName(*(FString(Name) + Suffix))); };
		const int32 HandBone = Bone(TEXT("hand"));
		const int32 Index = Bone(TEXT("finger1"));
		const int32 Middle = Bone(TEXT("finger2"));
		const int32 Little = Bone(TEXT("finger4"));
		if (HandBone == INDEX_NONE)
		{
			continue;
		}
		const FTransform Hand = Place(HandBone);
		if (Index != INDEX_NONE && Middle != INDEX_NONE && Little != INDEX_NONE)
		{
			const FVector Knuckle = Place(Middle).GetLocation();
			Frame[Side] = FrameOf(Side == 1, Hand, Knuckle, Place(Index).GetLocation(), Place(Little).GetLocation());
			Scale[Side] = FMath::Clamp(static_cast<float>(FVector::Dist(Hand.GetLocation(), Knuckle)) / 10.9f, 0.6f, 1.4f);
		}
	}
	const int32 Holder = Skeleton.FindBoneIndex(TEXT("weapon"));
	if (Holder != INDEX_NONE)
	{
		WeaponBone = Rest[Holder];
	}
}

FTransform FBCHandShape::Hold(const FBCGrip& Grip) const
{
	float Sin = 0.f;
	float Cos = 1.f;
	FMath::SinCos(&Sin, &Cos, FMath::DegreesToRadians(Grip.Pitch));
	const FQuat InHand = (Frame[1] * FRotationMatrix::MakeFromXZ(FVector(Sin, 0.0, Cos), FVector(Cos, 0.0, -Sin)).ToQuat()).GetNormalized();
	return FTransform(InHand, Palm(1) + InHand.RotateVector(Grip.Shift));
}

FQuat FBCHandShape::Turn(int32 Side, const FVector& Fingers, const FVector& PalmWay) const
{
	return (FRotationMatrix::MakeFromZY(Fingers, PalmWay).ToQuat() * Frame[Side].Inverse()).GetNormalized();
}

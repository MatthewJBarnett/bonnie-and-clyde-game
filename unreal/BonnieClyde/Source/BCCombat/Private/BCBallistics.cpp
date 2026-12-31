#include "BCBallistics.h"

#include "BCCollision.h"
#include "BCCombatComponent.h"
#include "BCCombatSubsystem.h"
#include "BCDestructible.h"
#include "CollisionQueryParams.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInterface.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

namespace
{
	struct FBCMatter
	{
		const TCHAR* Name;
		/** Per centimetre, pine is 1. Zero stops every round in the game. */
		float Resistance;
		/** Centimetres assumed when the far side cannot be found. */
		float Thickness;
	};

	// Same order as EBCSurface.
	const FBCMatter GMatter[] = {
		{ TEXT("dirt"), 0.f, 0.f }, { TEXT("sand"), 0.f, 0.f }, { TEXT("grass"), 0.f, 0.f }, { TEXT("asphalt"), 0.f, 0.f },
		{ TEXT("stone"), 0.f, 0.f }, { TEXT("brick"), 5.f, 22.f }, { TEXT("plaster"), 0.7f, 5.f }, { TEXT("wood"), 1.f, 4.f },
		{ TEXT("metal"), 15.f, 0.3f }, { TEXT("glass"), 0.3f, 1.f }, { TEXT("rubber"), 1.5f, 6.f }, { TEXT("cloth"), 0.1f, 1.f },
		{ TEXT("hay"), 0.12f, 60.f }, { TEXT("foliage"), 0.02f, 10.f }, { TEXT("paper"), 0.1f, 1.f }, { TEXT("water"), 0.f, 0.f }, { TEXT("flesh"), 1.f, 22.f }
	};
	static_assert(UE_ARRAY_COUNT(GMatter) == static_cast<int32>(EBCSurface::Count), "One row per surface");

	EBCSurface BCSurfaceFromName(const FString& Name, bool& bFound)
	{
		struct FWord
		{
			const TCHAR* Text;
			EBCSurface Surface;
		};
		// The first match wins, so the more particular words come first.
		static const FWord Words[] = {
			{ TEXT("glass"), EBCSurface::Glass }, { TEXT("window"), EBCSurface::Glass }, { TEXT("water"), EBCSurface::Water },
			{ TEXT("hay"), EBCSurface::Hay }, { TEXT("straw"), EBCSurface::Hay }, { TEXT("cotton"), EBCSurface::Hay },
			{ TEXT("leaf"), EBCSurface::Foliage }, { TEXT("leaves"), EBCSurface::Foliage }, { TEXT("foliage"), EBCSurface::Foliage }, { TEXT("crop"), EBCSurface::Foliage },
			{ TEXT("corn"), EBCSurface::Foliage }, { TEXT("bark"), EBCSurface::Wood }, { TEXT("wood"), EBCSurface::Wood }, { TEXT("plank"), EBCSurface::Wood },
			{ TEXT("oak"), EBCSurface::Wood }, { TEXT("pine"), EBCSurface::Wood }, { TEXT("walnut"), EBCSurface::Wood }, { TEXT("crate"), EBCSurface::Wood },
			{ TEXT("shingle"), EBCSurface::Wood }, { TEXT("clapboard"), EBCSurface::Wood }, { TEXT("brick"), EBCSurface::Brick }, { TEXT("asphalt"), EBCSurface::Asphalt },
			{ TEXT("tarmac"), EBCSurface::Asphalt }, { TEXT("concrete"), EBCSurface::Stone }, { TEXT("cement"), EBCSurface::Stone }, { TEXT("stone"), EBCSurface::Stone },
			{ TEXT("rock"), EBCSurface::Stone }, { TEXT("marble"), EBCSurface::Stone }, { TEXT("tile"), EBCSurface::Stone }, { TEXT("plaster"), EBCSurface::Plaster },
			{ TEXT("stucco"), EBCSurface::Plaster }, { TEXT("paint"), EBCSurface::Metal }, { TEXT("metal"), EBCSurface::Metal }, { TEXT("steel"), EBCSurface::Metal },
			{ TEXT("iron"), EBCSurface::Metal }, { TEXT("tin"), EBCSurface::Metal }, { TEXT("chrome"), EBCSurface::Metal }, { TEXT("brass"), EBCSurface::Metal },
			{ TEXT("rubber"), EBCSurface::Rubber }, { TEXT("tyre"), EBCSurface::Rubber }, { TEXT("tire"), EBCSurface::Rubber }, { TEXT("cloth"), EBCSurface::Cloth },
			{ TEXT("fabric"), EBCSurface::Cloth }, { TEXT("leather"), EBCSurface::Cloth }, { TEXT("canvas"), EBCSurface::Cloth }, { TEXT("paper"), EBCSurface::Paper },
			{ TEXT("flesh"), EBCSurface::Flesh }, { TEXT("skin"), EBCSurface::Flesh }, { TEXT("sand"), EBCSurface::Sand }, { TEXT("dust"), EBCSurface::Sand },
			{ TEXT("grass"), EBCSurface::Grass }, { TEXT("dirt"), EBCSurface::Dirt }, { TEXT("mud"), EBCSurface::Dirt }, { TEXT("soil"), EBCSurface::Dirt },
			{ TEXT("gravel"), EBCSurface::Dirt }
		};
		for (const FWord& Word : Words)
		{
			if (Name.Contains(Word.Text))
			{
				bFound = true;
				return Word.Surface;
			}
		}
		bFound = false;
		return EBCSurface::Dirt;
	}

	/** Centimetres of solid behind the entry, or below zero when the round stays inside. */
	float BCFindExit(const FHitResult& Hit, const FVector& Direction, float MaxDepth, const FBCMatter& Matter, FVector& ExitNormal)
	{
		UPrimitiveComponent* Component = Hit.GetComponent();
		if (!Component || MaxDepth <= 0.f)
		{
			return -1.f;
		}
		FCollisionQueryParams Params(FName(TEXT("BCExit")), true);
		const FVector Entry = Hit.ImpactPoint;
		static const float Steps[] = { 3.f, 8.f, 16.f, 30.f, 55.f, 90.f };
		for (const float Step : Steps)
		{
			FHitResult Back;
			if (Component->LineTraceComponent(Back, Entry + Direction * Step, Entry + Direction * 0.2f, Params) && !Back.bStartPenetrating)
			{
				const float Depth = Step - static_cast<float>((Back.ImpactPoint - (Entry + Direction * Step)).Size());
				if (Depth > 0.15f)
				{
					ExitNormal = Back.ImpactNormal;
					return Depth <= MaxDepth ? Depth : -1.f;
				}
			}
			if (Step > MaxDepth)
			{
				break;
			}
		}
		ExitNormal = Direction;
		return Matter.Thickness <= MaxDepth ? Matter.Thickness : -1.f;
	}
}

EBCSurface FBCBallistics::Classify(const FHitResult& Hit)
{
	// Names never change while the game runs, so every material is looked at once.
	static TMap<TWeakObjectPtr<const UObject>, EBCSurface> Known;
	bool bFound = false;
	const UPrimitiveComponent* Component = Hit.GetComponent();
	if (const ABCDestructible* Breakable = Cast<ABCDestructible>(Hit.GetActor()))
	{
		return Breakable->GetKind() == EBCBreakKind::Window ? EBCSurface::Glass : Breakable->GetKind() == EBCBreakKind::Wall ? EBCSurface::Brick : EBCSurface::Wood;
	}

	// The project's physical surfaces come first, in the order of BCSurface in BCCollision.h.
	if (const UPhysicalMaterial* Physical = Hit.PhysMaterial.Get())
	{
		const int32 Type = static_cast<int32>(Physical->SurfaceType.GetValue());
		if (Type >= 1 && Type <= static_cast<int32>(EBCSurface::Count))
		{
			return static_cast<EBCSurface>(Type - 1);
		}
		if (Type == static_cast<int32>(BCSurface::Mud) || Type == static_cast<int32>(BCSurface::Gravel))
		{
			return EBCSurface::Dirt;
		}
		if (Type == static_cast<int32>(BCSurface::Leather))
		{
			return EBCSurface::Cloth;
		}
	}

	const UObject* Sources[2] = { nullptr, nullptr };
	if (const UPhysicalMaterial* Physical = Hit.PhysMaterial.Get())
	{
		Sources[0] = Physical;
	}
	if (Component)
	{
		int32 Section = 0;
		const UMaterialInterface* Material = Hit.FaceIndex != INDEX_NONE ? Component->GetMaterialFromCollisionFaceIndex(Hit.FaceIndex, Section) : nullptr;
		Sources[1] = Material ? Material : Component->GetMaterial(0);
	}
	for (const UObject* Source : Sources)
	{
		if (!Source)
		{
			continue;
		}
		if (const EBCSurface* Cached = Known.Find(Source))
		{
			// Count stands for "this name says nothing".
			if (*Cached != EBCSurface::Count)
			{
				return *Cached;
			}
			continue;
		}
		const EBCSurface Surface = BCSurfaceFromName(Source->GetName(), bFound);
		if (Known.Num() >= 2000)
		{
			// Materials come and go with the pieces of the map.
			for (auto It = Known.CreateIterator(); It; ++It)
			{
				if (!It.Key().IsValid())
				{
					It.RemoveCurrent();
				}
			}
		}
		Known.Add(Source, bFound ? Surface : EBCSurface::Count);
		if (bFound)
		{
			return Surface;
		}
	}
	if (const AActor* Actor = Hit.GetActor())
	{
		if (Actor->IsA<APawn>() && !Actor->IsA<ACharacter>())
		{
			return EBCSurface::Metal;
		}
	}
	return EBCSurface::Dirt;
}

FName FBCBallistics::SurfaceName(EBCSurface Surface)
{
	const int32 Index = FMath::Clamp(static_cast<int32>(Surface), 0, static_cast<int32>(EBCSurface::Count) - 1);
	return FName(GMatter[Index].Name);
}

bool FBCBallistics::IsFlammable(EBCSurface Surface)
{
	switch (Surface)
	{
	case EBCSurface::Wood:
	case EBCSurface::Hay:
	case EBCSurface::Foliage:
	case EBCSurface::Grass:
	case EBCSurface::Cloth:
	case EBCSurface::Paper:
		return true;
	default:
		return false;
	}
}

float FBCBallistics::Falloff(const FBCWeaponDef& Weapon, float Distance)
{
	if (Distance <= Weapon.FalloffStart)
	{
		return 1.f;
	}
	return FMath::Clamp(1.f - 0.5f * (Distance - Weapon.FalloffStart) / FMath::Max(1.f, Weapon.FalloffHalf - Weapon.FalloffStart), 0.22f, 1.f);
}

FVector FBCBallistics::Scatter(const FVector& Direction, float HalfAngle, FRandomStream& Random)
{
	const double Radius = FMath::Sqrt(Random.GetFraction()) * FMath::Tan(FMath::DegreesToRadians(HalfAngle));
	const double Turn = Random.GetFraction() * UE_DOUBLE_TWO_PI;
	FVector Right;
	FVector Up;
	Direction.FindBestAxisVectors(Right, Up);
	return (Direction + Right * (FMath::Cos(Turn) * Radius) + Up * (FMath::Sin(Turn) * Radius)).GetSafeNormal();
}

void FBCBallistics::Trace(const UBCCombatSubsystem& World, const FVector& Start, const FVector& Direction, const FBCWeaponDef& Weapon, double Time, const TArray<AActor*>& IgnoreActors, FBCBulletPath& Out, bool bForgiving)
{
	Out.Start = Start;
	Out.Hits.Reset();
	TArray<AActor*> Ignore = IgnoreActors;
	FVector Position = Start;
	float Left = Weapon.Range;
	float Travelled = 0.f;
	float Scale = 1.f;
	float Penetration = Weapon.Penetration;

	for (int32 Segment = 0; Segment < 8 && Left > 1.f && Penetration > 0.f; ++Segment)
	{
		const FVector End = Position + Direction * Left;
		FHitResult Solid;
		FVector SolidPoint;
		const bool bSolid = World.TraceSolid(Position, End, Time, Ignore, Solid, SolidPoint);
		FBCPersonHit Body;
		bool bBody = World.TracePeople(Position, bSolid ? SolidPoint : End, Time, Ignore, Body, true);
		if (!bBody && bForgiving && Segment == 0)
		{
			const FVector Close = Position + Direction * FMath::Min(600.f, Left);
			bBody = World.TraceNear(Position, bSolid && FVector::DistSquared(Position, SolidPoint) < FMath::Square(600.0) ? SolidPoint : Close, 0.f, Ignore, Body);
		}

		if (bBody)
		{
			Travelled += Body.Distance;
			FBCBulletHit& Hit = Out.Hits.AddDefaulted_GetRef();
			Hit.Location = Body.Location;
			Hit.Normal = -Direction;
			Hit.Surface = EBCSurface::Flesh;
			Hit.Person = Body.Person;
			Hit.Actor = Body.Person->GetOwner();
			Hit.Part = Body.Part;
			Hit.Bone = Body.Bone;
			Hit.Distance = Travelled;
			Hit.Scale = Scale * Falloff(Weapon, Travelled);
			Out.End = Body.Location;
			if (Penetration < 30.f)
			{
				return;
			}
			Penetration -= 22.f;
			Scale *= 0.62f;
			Left -= Body.Distance;
			Position = Body.Location;
			Ignore.Add(Body.Person->GetOwner());
			continue;
		}
		if (!bSolid)
		{
			Out.End = End;
			return;
		}

		const float Step = static_cast<float>((SolidPoint - Position).Size());
		Travelled += Step;
		Left -= Step;
		Out.End = SolidPoint;
		const EBCSurface Surface = Classify(Solid);
		{
			FBCBulletHit& Hit = Out.Hits.AddDefaulted_GetRef();
			Hit.Location = Solid.ImpactPoint;
			Hit.Normal = Solid.ImpactNormal;
			Hit.Surface = Surface;
			Hit.Actor = Solid.GetActor();
			Hit.Component = Solid.GetComponent();
			Hit.Item = Solid.Item;
			Hit.Distance = Travelled;
			Hit.Scale = Scale * Falloff(Weapon, Travelled);
			const float Facing = static_cast<float>(-FVector::DotProduct(Direction, Solid.ImpactNormal));
			Hit.bRicochet = Facing < 0.3f && (Surface == EBCSurface::Metal || Surface == EBCSurface::Stone || Surface == EBCSurface::Brick || Surface == EBCSurface::Asphalt);
			if (Hit.bRicochet)
			{
				return;
			}
		}
		if (Surface == EBCSurface::Glass)
		{
			Scale *= 0.94f;
			Penetration -= 1.f;
			Position = SolidPoint + Direction * 1.5f;
			Left -= 1.5f;
			continue;
		}
		const AActor* Struck = Solid.GetActor();
		if (Struck && Struck->IsA<APawn>())
		{
			// Car bodies are thin sheet: a pistol gets through one panel, a rifle through the whole car.
			if (Surface == EBCSurface::Rubber)
			{
				return;
			}
			Penetration -= 5.f;
			Scale *= 0.6f;
			Position = SolidPoint + Direction * 4.f;
			Left -= 4.f;
			continue;
		}
		const FBCMatter& Matter = GMatter[static_cast<int32>(Surface)];
		if (Matter.Resistance <= 0.f)
		{
			return;
		}
		FVector ExitNormal = Direction;
		const float Depth = BCFindExit(Solid, Direction, FMath::Min(90.f, Penetration / Matter.Resistance), Matter, ExitNormal);
		if (Depth < 0.f)
		{
			return;
		}
		const float Cost = Depth * Matter.Resistance;
		Scale *= FMath::Clamp(1.f - Cost / Weapon.Penetration * 0.75f, 0.2f, 1.f);
		Penetration -= Cost;
		Position = SolidPoint + Direction * (Depth + 0.5f);
		Left -= Depth + 0.5f;
		Travelled += Depth;
		FBCBulletHit& Exit = Out.Hits.AddDefaulted_GetRef();
		Exit.Location = Solid.ImpactPoint + Direction * Depth;
		Exit.Normal = ExitNormal;
		Exit.Surface = Surface;
		Exit.Component = Solid.GetComponent();
		Exit.Actor = Solid.GetActor();
		Exit.bExit = true;
		Exit.Distance = Travelled;
		Exit.Scale = 0.f;
	}
}

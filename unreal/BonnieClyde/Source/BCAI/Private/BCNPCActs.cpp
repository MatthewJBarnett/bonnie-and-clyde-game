#include "BCNPCActs.h"

#include "BCModelAsset.h"
#include "BCNPCCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace
{
	const TCHAR* const NoAct = TEXT("");
	const TCHAR* const OurThings = TEXT("people");

	const FBCActForm ActForms[] = {
		{ TEXT("sweep"), TEXT("sweep"), NoAct, OurThings, TEXT("act_broom"), EBCActHold::Stick },
		{ TEXT("read"), TEXT("read"), TEXT("read_sit"), OurThings, TEXT("act_paper"), EBCActHold::Page },
		{ TEXT("fan"), NoAct, TEXT("fan_sit"), OurThings, TEXT("act_fan"), EBCActHold::Fist },
		{ TEXT("rest"), TEXT("lean_wall"), TEXT("doze_sit"), NoAct, NoAct, EBCActHold::None },
		{ TEXT("play"), NoAct, TEXT("play_sit"), OurThings, TEXT("act_tile"), EBCActHold::Fist },
		{ TEXT("sew"), NoAct, TEXT("sew_sit"), OurThings, TEXT("act_needlework"), EBCActHold::Lap },
		{ TEXT("wash"), TEXT("wash_board"), NoAct, OurThings, TEXT("act_tub"), EBCActHold::Ground },
		{ TEXT("hang"), TEXT("hang_line"), NoAct, OurThings, TEXT("act_line"), EBCActHold::Line },
		{ TEXT("tyre"), TEXT("fix_wheel"), NoAct, OurThings, TEXT("act_spanner"), EBCActHold::Fist },
		{ TEXT("wrench"), TEXT("repair"), NoAct, OurThings, TEXT("act_spanner"), EBCActHold::Fist },
		{ TEXT("weld"), TEXT("repair"), NoAct, NoAct, NoAct, EBCActHold::None },
		{ TEXT("drill"), TEXT("crank"), NoAct, NoAct, NoAct, EBCActHold::None },
		{ TEXT("pump"), TEXT("crank"), NoAct, NoAct, NoAct, EBCActHold::None },
		{ TEXT("cook"), TEXT("stir"), NoAct, OurThings, TEXT("act_spoon"), EBCActHold::Fist },
		{ TEXT("stir"), TEXT("stir"), NoAct, OurThings, TEXT("act_spoon"), EBCActHold::Fist },
		{ TEXT("haul"), TEXT("carry"), NoAct, TEXT("props"), TEXT("crate_small"), EBCActHold::Box },
		{ TEXT("load"), TEXT("carry"), NoAct, TEXT("props"), TEXT("crate_small"), EBCActHold::Box },
		{ TEXT("skip"), TEXT("skip_rope"), NoAct, OurThings, TEXT("act_rope"), EBCActHold::Rope },
		{ TEXT("lean"), TEXT("lean_wall"), NoAct, NoAct, NoAct, EBCActHold::None },
		{ TEXT("porch"), NoAct, TEXT("fan_sit"), OurThings, TEXT("act_fan"), EBCActHold::Fist },
		{ TEXT("unlock"), TEXT("unlock"), NoAct, NoAct, NoAct, EBCActHold::None },
		{ TEXT("serve"), TEXT("wipe"), NoAct, NoAct, NoAct, EBCActHold::None },
		{ TEXT("count"), TEXT("count"), NoAct, NoAct, NoAct, EBCActHold::None },
		{ TEXT("sketch"), TEXT("sketch"), NoAct, NoAct, NoAct, EBCActHold::None },
		{ TEXT("cuffed"), TEXT("cuffed"), TEXT("cuffed_sit"), NoAct, NoAct, EBCActHold::None },
		{ TEXT("write"), TEXT("write"), NoAct, NoAct, NoAct, EBCActHold::None },
		{ TEXT("eat"), NoAct, TEXT("eat"), NoAct, NoAct, EBCActHold::None },
		{ TEXT("drink"), TEXT("drink"), NoAct, NoAct, NoAct, EBCActHold::None },
		{ TEXT("pray"), TEXT("pray"), NoAct, NoAct, NoAct, EBCActHold::None },
		{ TEXT("preach"), TEXT("talk_2"), NoAct, NoAct, NoAct, EBCActHold::None },
		{ TEXT("sax"), TEXT("sax"), NoAct, NoAct, NoAct, EBCActHold::None },
		{ TEXT("dance"), TEXT("dance"), NoAct, NoAct, NoAct, EBCActHold::None },
		{ TEXT("dig"), TEXT("dig"), NoAct, NoAct, NoAct, EBCActHold::None },
		{ TEXT("plow"), TEXT("dig"), NoAct, NoAct, NoAct, EBCActHold::None },
		// At its head on its left side, facing its neck, at the rail.
		{ TEXT("horse_hold"), TEXT("hold_horse"), NoAct, NoAct, NoAct, EBCActHold::None },
		{ TEXT("horse_pet"), TEXT("pet_horse"), NoAct, NoAct, NoAct, EBCActHold::None },
		{ TEXT("hitch"), TEXT("hitch_horse"), NoAct, NoAct, NoAct, EBCActHold::None },
		// Has recognised somebody and does not want to show it.
		{ TEXT("know_him"), TEXT("fear_hide"), NoAct, NoAct, NoAct, EBCActHold::None },
		{ TEXT("guard"), TEXT("guard"), NoAct, NoAct, NoAct, EBCActHold::None },
		{ TEXT("beg"), TEXT("beg_"), NoAct, NoAct, NoAct, EBCActHold::None },
	};

	struct FActPalm
	{
		FVector At = FVector::ZeroVector;
		/** The way of the fingers, and of a stick in the fist, to the thumb. */
		FVector Fingers = FVector::ForwardVector;
		FVector Thumb = FVector::UpVector;
	};

	FActPalm PalmOf(const USkeletalMeshComponent& Body, bool bRight)
	{
		static const FName Bones[2][3] = { { TEXT("hand_l"), TEXT("finger1_l"), TEXT("finger4_l") }, { TEXT("hand_r"), TEXT("finger1_r"), TEXT("finger4_r") } };
		const FName* Names = Bones[bRight ? 1 : 0];
		const FVector Wrist = Body.GetSocketLocation(Names[0]);
		const FVector First = Body.GetSocketLocation(Names[1]);
		const FVector Last = Body.GetSocketLocation(Names[2]);
		FActPalm Palm;
		Palm.Fingers = ((First + Last) * 0.5 - Wrist).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
		Palm.Thumb = (First - Last).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		const FVector Inside = FVector::CrossProduct(Palm.Fingers, Palm.Thumb) * (bRight ? 1.0 : -1.0);
		Palm.At = Wrist + Palm.Fingers * 7.5 + Inside * 3.0;
		return Palm;
	}
}

const FBCActForm* BCNPCActs::Find(FName Word)
{
	static const TMap<FName, const FBCActForm*> Known = []
	{
		TMap<FName, const FBCActForm*> Map;
		for (const FBCActForm& Form : ActForms)
		{
			Map.Add(FName(Form.Word), &Form);
		}
		return Map;
	}();
	return Word.IsNone() ? nullptr : Known.FindRef(Word);
}

const BCNPCActs::FStaged* BCNPCActs::FindStaged(FName Word)
{
	static const FStaged StagedActs[] = {
		{ TEXT("seat_up"), TEXT("sit_up"), 1.f, true }, { TEXT("seat_rise"), TEXT("sit_rise"), 1.25f, true }, { TEXT("seat_drop"), TEXT("sit_drop"), 1.15f, true }, { TEXT("seat_fear"), TEXT("sit_fear"), 0.f, true },
		{ TEXT("car_freeze"), TEXT("fear_start"), 1.f, true }, { TEXT("car_dive"), TEXT("dive_aside"), 1.f, true }, { TEXT("car_up"), TEXT("get_up_front"), 1.f, true },
		{ TEXT("counter_alarm"), TEXT("counter_alarm"), 1.f, false }, { TEXT("counter_drawer"), TEXT("counter_drawer"), 1.f, false }, { TEXT("counter_bag"), TEXT("counter_bag"), 1.f, false }, { TEXT("counter_notes"), TEXT("counter_notes"), 0.f, false }
	};
	if (Word.IsNone())
	{
		return nullptr;
	}
	for (const FStaged& Entry : StagedActs)
	{
		if (Word == Entry.Word)
		{
			return &Entry;
		}
	}
	return nullptr;
}

const FBCActForm* BCNPCActs::FindByClip(FName Clip)
{
	static const TMap<FName, const FBCActForm*> Known = []
	{
		TMap<FName, const FBCActForm*> Map;
		for (const FBCActForm& Form : ActForms)
		{
			for (const TCHAR* Name : { Form.Stand, Form.Sit })
			{
				if (*Name && !Map.Contains(FName(Name)))
				{
					Map.Add(FName(Name), &Form);
				}
			}
		}
		return Map;
	}();
	return Clip.IsNone() ? nullptr : Known.FindRef(Clip);
}

void BCNPCActs::GetModels(TArray<FSoftObjectPath>& Out)
{
	for (const FBCActForm& Form : ActForms)
	{
		if (Form.Hold != EBCActHold::None)
		{
			Out.AddUnique(UBCModelAsset::MakePath(Form.Area, Form.Model));
		}
	}
}

void FBCNPCProp::Show(ABCNPCCharacter& Me, const FBCActForm* Form, float Turn)
{
	UStaticMeshComponent* Mine = Thing.Get();
	if (Form && Form->Hold == EBCActHold::None)
	{
		Form = nullptr;
	}
	const auto Stands = [](const FBCActForm* Some) { return Some && (Some->Hold == EBCActHold::Ground || Some->Hold == EBCActHold::Line); };
	if (UStaticMeshComponent* Old = Waits.Get(); Old && !Old->WasRecentlyRendered(3.f))
	{
		Old->DestroyComponent();
		Waits = nullptr;
	}
	if (Held != Form)
	{
		if (Mine && Stands(Held))
		{
			if (UStaticMeshComponent* Old = Waits.Get())
			{
				Old->DestroyComponent();
			}
			Waits = Mine;
			WaitsFor = Held;
			Mine = nullptr;
			Thing = nullptr;
		}
		Held = Form;
		if (Form && Waits.IsValid() && WaitsFor == Form && FVector::DistSquared2D(Waits->GetComponentLocation(), Me.GetActorLocation()) < FMath::Square(120.0))
		{
			// Back at the same tub.
			Thing = Waits;
			Waits = nullptr;
			return;
		}
		if (Mine)
		{
			Mine->DestroyComponent();
			Mine = nullptr;
			Thing = nullptr;
		}
		// In memory since the start of the map; what is not there has not been made yet, and nobody waits for the disk.
		const UBCModelAsset* Model = Form ? Cast<UBCModelAsset>(UBCModelAsset::MakePath(Form->Area, Form->Model).ResolveObject()) : nullptr;
		if (Model && Model->Whole)
		{
			Mine = NewObject<UStaticMeshComponent>(&Me);
			Mine->SetStaticMesh(Model->Whole);
			Mine->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Mine->SetCanEverAffectNavigation(false);
			Mine->SetGenerateOverlapEvents(false);
			Mine->SetUsingAbsoluteLocation(true);
			Mine->SetUsingAbsoluteRotation(true);
			Mine->SetUsingAbsoluteScale(true);
			Mine->SetupAttachment(Me.GetRootComponent());
			Mine->RegisterComponent();
			Thing = Mine;
		}
	}
	if (!Mine || !Form || (Stands(Form) && Mine->ComponentHasTag(TEXT("placed"))))
	{
		return;
	}

	const USkeletalMeshComponent& Body = *Me.GetMesh();
	const FActPalm Left = PalmOf(Body, false);
	const FActPalm Right = PalmOf(Body, true);
	const double Floor = Body.GetComponentLocation().Z;
	const FVector Middle = (Left.At + Right.At) * 0.5;
	const FVector Across = (Left.At - Right.At).GetSafeNormal(UE_SMALL_NUMBER, Me.GetActorRightVector() * -1.0);
	FVector Place = Middle;
	FQuat Rotation = FQuat::Identity;
	FVector Scale = FVector::OneVector;
	switch (Form->Hold)
	{
	case EBCActHold::Stick:
	{
		// The model runs 1.32 m down from the upper hand.
		const FVector Up = (Left.At - Right.At).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		Place = Left.At;
		Rotation = FRotationMatrix::MakeFromZY(Up, Me.GetActorForwardVector()).ToQuat();
		Scale.Z = FMath::Clamp((Left.At.Z - Floor) / FMath::Max(0.3, Up.Z) / 131.0, 0.7, 1.35);
		break;
	}
	case EBCActHold::Page:
	{
		const FVector Eyes = Body.GetSocketLocation(TEXT("head")) + FVector(0.0, 0.0, 8.0);
		const FVector Up = FVector::CrossProduct(Across, Eyes - Middle).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		Rotation = FRotationMatrix::MakeFromXZ(Across, Up.Z < 0.0 ? Up * -1.0 : Up).ToQuat();
		Place = Middle + Rotation.GetAxisZ() * 9.0;
		// Opened as wide as the hands are apart; folded small when they are close together.
		Scale.X = FMath::Clamp(FVector::Dist(Left.At, Right.At) / 43.0, 0.35, 1.1);
		Scale.Z = Scale.X < 0.65 ? 0.62 : 1.0;
		break;
	}
	case EBCActHold::Box:
	{
		const FBoxSphereBounds Bounds = Mine->GetStaticMesh()->GetBounds();
		Rotation = FQuat(FVector::UpVector, FMath::Atan2(Across.Y, Across.X));
		// The hands hold it a little below its middle.
		Place = Middle - Rotation.RotateVector(Bounds.Origin) + FVector(0.0, 0.0, Bounds.BoxExtent.Z * 0.3) + Me.GetActorForwardVector() * 4.0;
		Scale.X = FMath::Clamp(FVector::Dist(Left.At, Right.At) / FMath::Max(1.0, Bounds.BoxExtent.X * 2.0), 0.4, 1.1);
		break;
	}
	case EBCActHold::Fist:
		Place = Right.At;
		Rotation = FRotationMatrix::MakeFromZX(Right.Thumb, Right.Fingers).ToQuat();
		break;
	case EBCActHold::Lap:
		Place = Left.At + FVector(0.0, 0.0, 3.0);
		Rotation = FRotationMatrix::MakeFromXZ(Across, FVector::UpVector).ToQuat();
		break;
	case EBCActHold::Ground:
	case EBCActHold::Line:
		// Once, where they stand now.
		Mine->ComponentTags.Add(TEXT("placed"));
		Place = Me.GetActorLocation() + Me.GetActorForwardVector() * (Form->Hold == EBCActHold::Line ? 25.0 : 47.0);
		Place.Z = Floor + (Form->Hold == EBCActHold::Line ? 0.0 : 10.0);
		Scale.Z = Form->Hold == EBCActHold::Line ? Body.GetComponentScale().Z : 1.0;
		Rotation = FQuat(FVector::UpVector, FMath::DegreesToRadians(Me.GetActorRotation().Yaw - 90.0));
		break;
	case EBCActHold::Rope:
	{
		// Over the head when the feet are down, under them when they are up; the clip has two jumps.
		Rotation = FQuat(Across, UE_DOUBLE_PI * (-1.0 - 4.0 * Turn)) * FRotationMatrix::MakeFromXZ(Across, FVector::UpVector).ToQuat();
		const double Wide = FVector::Dist(Left.At, Right.At);
		Scale = FVector(Wide / 80.0, 1.0, FMath::Clamp((Middle.Z - Floor) / 97.0, 0.5, 1.15));
		break;
	}
	default: break;
	}
	Mine->SetWorldTransform(FTransform(Rotation, Place, Scale));
}

#include "BCTeamComponent.h"

#include "Animation/AnimSequence.h"
#include "BCAnimalAsset.h"
#include "BCModelAsset.h"
#include "BCTeamAnimInstance.h"
#include "BCVehicle.h"
#include "BCVehicleSubsystem.h"
#include "BCVehicleVisualsComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/HitResult.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Interfaces/BCAIInterface.h"
#include "Misc/PackageName.h"

namespace
{
	// Distances from the camera in cm. The last one lies behind the third model of the wagon and before the end of its own updates.
	constexpr float TeamGroundWithin = 7000.f;
	constexpr float TeamRaysWithin = 4000.f;
	constexpr float TeamSeenWithin = 36000.f;

	// Measures of assets-src/animals/README.md, cm. The wagon looks along +X, its left is -Y.
	constexpr double TraceApart = 39.0;
	const FVector YokeBarAt(412.0, 0.0, 72.5);
	constexpr double YokeRingAbove = 10.0;
	/** Fore and hind hooves from the origin of an animal. */
	constexpr double HoofAt[2] = { 55.0, -70.0 };

	/** The second animal is so much of a cycle behind, or the two would march in step. */
	constexpr float OutOfStep = 0.4f;
	/** Faster or slower than this a clip looks wrong; slower than the least the steps get shorter instead. */
	constexpr float LeastRate = 0.6f;
	constexpr float MostRate = 1.9f;

	const FName GaitWalk(TEXT("walk"));
	const FName GaitTrot(TEXT("trot"));
	const FName GaitPull(TEXT("pull"));
	const FName ActToss(TEXT("head_toss"));
	const FName ActShy(TEXT("shy"));
	const FName TeamIdle(TEXT("idle"));

	FSoftObjectPath AnimalPath(const FString& Name)
	{
		return UBCModelAsset::MakePath(TEXT("animals"), Name);
	}

	bool IsAnimalThere(const TCHAR* Name)
	{
		return FPackageName::DoesPackageExist(AnimalPath(Name).GetLongPackageName());
	}
}

UBCTeamComponent::UBCTeamComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// After physics has moved the wagon. A clock of its own: a parked wagon ticks ten times a second on the host, and a breathing horse would jerk.
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
	SetIsReplicatedByDefault(false);
}

void UBCTeamComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Loading.IsValid())
	{
		Loading->CancelHandle();
		Loading.Reset();
	}
	if (Ears.IsValid())
	{
		IBCAIService* Service = IBCAIService::Get(this);
		if (FBCBangHeard* Bangs = Service ? Service->GetBangs() : nullptr)
		{
			Bangs->Remove(Ears);
		}
		Ears.Reset();
	}
	if (EndPlayReason == EEndPlayReason::Destroyed && GetOwner() && !GetOwner()->IsActorBeingDestroyed())
	{
		// Only the team goes; with the wagon its parts go by themselves.
		Unharness();
	}
	Super::EndPlay(EndPlayReason);
}

// ---------------------------------------------------------------------------------------------------------------- the pair

bool UBCTeamComponent::Fetch(const ABCVehicle& Vehicle)
{
	bAsked = true;
	PairSeed = Vehicle.GetLook().Seed;
	if (Loading.IsValid())
	{
		Loading->CancelHandle();
		Loading.Reset();
	}

	// The seed is the same on every machine, so everybody sees the same animals.
	const uint32 Seed = static_cast<uint32>(PairSeed);
	const bool bBay = IsAnimalThere(TEXT("horse_bay"));
	const bool bGrey = IsAnimalThere(TEXT("horse_grey"));
	const bool bMule = IsAnimalThere(TEXT("mule_brown"));
	if (bMule && (Seed % 2 == 1 || (!bBay && !bGrey)))
	{
		Names[0] = Names[1] = TEXT("mule_brown");
	}
	else if (bBay || bGrey)
	{
		const int32 Left = static_cast<int32>((Seed / 2) % 2);
		Names[Left] = bBay ? TEXT("horse_bay") : TEXT("horse_grey");
		Names[1 - Left] = bGrey ? TEXT("horse_grey") : TEXT("horse_bay");
	}
	else
	{
		return false;
	}

	TArray<FSoftObjectPath> Paths;
	Paths.Add(AnimalPath(Names[0]));
	Paths.AddUnique(AnimalPath(Names[1]));
	if (IsAnimalThere(TEXT("neck_yoke")))
	{
		Paths.Add(AnimalPath(TEXT("neck_yoke")));
	}
	TWeakObjectPtr<UBCTeamComponent> Weak(this);
	const int32 ForSeed = PairSeed;
	Loading = UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths, FStreamableDelegate::CreateLambda([Weak, ForSeed]()
	{
		UBCTeamComponent* This = Weak.Get();
		if (This && This->IsRegistered() && This->PairSeed == ForSeed)
		{
			This->Harness();
		}
	}));
	return true;
}

void UBCTeamComponent::Harness()
{
	Unharness();
	const ABCVehicle* Vehicle = Cast<ABCVehicle>(GetOwner());
	const UBCAnimalAsset* Found[2] = { Cast<UBCAnimalAsset>(AnimalPath(Names[0]).ResolveObject()), Cast<UBCAnimalAsset>(AnimalPath(Names[1]).ResolveObject()) };
	for (const UBCAnimalAsset* Kind : Found)
	{
		if (!Vehicle || !Kind || !Kind->Mesh || !Kind->FindClip(TeamIdle) || !Kind->FindClip(GaitWalk))
		{
			// Said once, and the wagon drives as it did without them.
			UE_LOG(LogBCVehicles, Log, TEXT("The team %s, %s is not complete (mesh, idle, walk): the wagon goes without. Import the animals again."), *Names[0], *Names[1]);
			SetComponentTickEnabled(false);
			return;
		}
	}
	for (int32 Side = 0; Side < 2; ++Side)
	{
		USkeletalMeshComponent* Body = NewObject<USkeletalMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		Body->SetupAttachment(Vehicle->GetVisualRoot());
		Body->SetMobility(EComponentMobility::Movable);
		Body->SetSkeletalMeshAsset(Found[Side]->Mesh);
		Body->SetAnimInstanceClass(UBCTeamAnimInstance::StaticClass());
		// Scenery: each machine has them a little elsewhere, so nobody may stand on them or be stopped by them.
		Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Body->SetGenerateOverlapEvents(false);
		Body->SetCanEverAffectNavigation(false);
		Body->SetReceivesDecals(false);
		Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
		Body->bEnableUpdateRateOptimizations = true;
		// The reins reach far behind the body.
		Body->BoundsScale = 1.3f;
		Body->SetVisibility(false, false);
		Body->RegisterComponent();
		Bodies.Add(Body);
		Kinds.Add(Found[Side]);

		FBeast& Beast = Beasts[Side];
		Beast = FBeast();
		const FBCAnimalClip* Idle = Found[Side]->FindClip(TeamIdle);
		Beast.IdleTime = Side * OutOfStep * Idle->Animation->GetPlayLength();
		Beast.NextToss = FMath::FRandRange(6.f, 30.f);
	}
	if (const UBCModelAsset* Model = Cast<UBCModelAsset>(AnimalPath(TEXT("neck_yoke")).ResolveObject()))
	{
		UStaticMesh* Mesh = Model->Whole ? Model->Whole.Get() : Model->Parts.Num() > 0 ? Model->Parts[0].Mesh.Get() : nullptr;
		if (Mesh)
		{
			YokeBar = NewObject<UStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
			YokeBar->SetStaticMesh(Mesh);
			YokeBar->SetMobility(EComponentMobility::Movable);
			YokeBar->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			YokeBar->SetCanEverAffectNavigation(false);
			YokeBar->SetReceivesDecals(false);
			YokeBar->SetupAttachment(Vehicle->GetVisualRoot());
			YokeBar->SetVisibility(false, false);
			YokeBar->RegisterComponent();
		}
	}
	Gait = GaitWalk;
	PreviousGait = NAME_None;
	GaitShare = 0.f;
	GaitBlend = 1.f;
	bShown = false;
	bInRays = true;
	bStands = false;
	SetComponentTickInterval(0.f);
}

void UBCTeamComponent::Unharness()
{
	LetGoOfTongue();
	for (const TObjectPtr<USkeletalMeshComponent>& Body : Bodies)
	{
		if (Body)
		{
			Body->DestroyComponent();
		}
	}
	Bodies.Reset();
	Kinds.Reset();
	if (YokeBar)
	{
		YokeBar->DestroyComponent();
		YokeBar = nullptr;
	}
	bShown = false;
}

bool UBCTeamComponent::FindTongue(const UBCVehicleVisualsComponent& Visuals)
{
	if (Tongue.IsValid())
	{
		return true;
	}
	// The model comes in the background, and a repaired wagon is built anew.
	UStaticMeshComponent* Found = Visuals.FindNamedPart(TEXT("tongue"));
	FTransform Left;
	FTransform Right;
	if (!Found || !Visuals.GetMark(TEXT("hitch_l"), Left) || !Visuals.GetMark(TEXT("hitch_r"), Right))
	{
		return false;
	}
	Tongue = Found;
	// The wagon's own chains hang there only while nobody pulls. Older models have them in the tongue: then there is no such part.
	// Hidden and not invisible, because the wagon itself makes its parts visible again when somebody comes closer.
	Chains = Visuals.FindNamedPart(TEXT("chains"));
	if (UStaticMeshComponent* Own = Chains.Get())
	{
		Own->SetHiddenInGame(true, false);
	}
	TongueRest = Found->GetRelativeTransform();
	Hitches[0] = Left.GetLocation();
	Hitches[1] = Right.GetLocation();
	FTransform Seat;
	const ABCVehicle* Vehicle = CastChecked<ABCVehicle>(GetOwner());
	// Without a driver the reins lie on the front edge of the bench.
	Bench = (Visuals.GetMark(TEXT("seat_0"), Seat) ? Seat.GetLocation() : Vehicle->GetSpec().Seats[0].Hip) + FVector(16.0, 0.0, 5.0);
	if (YokeBar)
	{
		YokeBar->AttachToComponent(Found, FAttachmentTransformRules::KeepRelativeTransform);
		YokeBar->SetRelativeTransform(FTransform(TongueRest.InverseTransformPosition(YokeBarAt)));
	}
	return true;
}

void UBCTeamComponent::LetGoOfTongue()
{
	if (UStaticMeshComponent* Bar = Tongue.Get())
	{
		Bar->SetRelativeTransform(TongueRest);
	}
	Tongue.Reset();
	if (UStaticMeshComponent* Own = Chains.Get())
	{
		Own->SetHiddenInGame(false, false);
	}
	Chains.Reset();
	TongueYaw = 0.f;
	Sideways = 0.f;
}

void UBCTeamComponent::Show(bool bShow)
{
	if (bShow == bShown)
	{
		return;
	}
	bShown = bShow;
	// From nothing: where they stand is not where they stood.
	bStands = false;
	for (const TObjectPtr<USkeletalMeshComponent>& Body : Bodies)
	{
		if (Body)
		{
			Body->SetVisibility(bShow, false);
		}
	}
	if (YokeBar)
	{
		YokeBar->SetVisibility(bShow, false);
	}
	if (!bShow)
	{
		LetGoOfTongue();
	}
}

// ---------------------------------------------------------------------------------------------------------------- every frame

void UBCTeamComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const ABCVehicle* Vehicle = Cast<ABCVehicle>(GetOwner());
	const UBCVehicleVisualsComponent* Visuals = Vehicle ? Vehicle->GetVisuals() : nullptr;
	if (!Visuals || GetNetMode() == NM_DedicatedServer)
	{
		SetComponentTickEnabled(false);
		return;
	}
	if ((!bAsked || PairSeed != Vehicle->GetLook().Seed) && !Fetch(*Vehicle))
	{
		// No animals in this build: the wagon is as it always was, and this costs nothing more.
		SetComponentTickEnabled(false);
		return;
	}
	if (Bodies.Num() != 2)
	{
		return;
	}

	const UBCVehicleSubsystem* Service = UBCVehicleSubsystem::Get(this);
	const float Distance = Service ? Service->GetViewDistance(Vehicle->GetActorLocation()) : 0.f;
	// When the wagon has burnt or lies on its side, they have torn loose and are gone.
	const bool bUpright = Vehicle->GetActorUpVector().Z > 0.4;
	const bool bShow = !Vehicle->IsWrecked() && bUpright && Distance < TeamSeenWithin * (bShown ? 1.f : 0.95f) && FindTongue(*Visuals);
	Show(bShow);
	if (!bShow)
	{
		SetComponentTickInterval(0.5f);
		return;
	}
	// Between two updates they ride along with the wagon, which nobody sees from there.
	SetComponentTickInterval(Distance < 8000.f ? 0.f : Distance < 16000.f ? 0.03f : 0.15f);

	const float Step = FMath::Min(DeltaTime, 0.25f);
	ListenForBangs(Step);
	Place(*Vehicle, *Visuals, Distance, Step);
	ChooseGait(*Vehicle, Step);
	FVector Hands[2];
	FindHands(*Vehicle, Step, Hands);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		TickActs(Side, Step);
		Pose(Side, Hands);
	}

	const bool bRays = Distance < TeamRaysWithin * (bInRays ? 1.1f : 1.f);
	if (bRays != bInRays)
	{
		bInRays = bRays;
		for (const TObjectPtr<USkeletalMeshComponent>& Body : Bodies)
		{
			Body->SetVisibleInRayTracing(bRays);
		}
	}
}

void UBCTeamComponent::Place(const ABCVehicle& Vehicle, const UBCVehicleVisualsComponent& Visuals, float Distance, float DeltaSeconds)
{
	const FTransform Wagon = Vehicle.GetVisualRoot()->GetComponentTransform();
	const float Speed = Vehicle.GetForwardSpeed();
	const FVector Pivot = TongueRest.GetLocation();

	// The tongue turns with the front axle. Standing they have to step aside for that, so it takes them a while. The far models have a straight tongue.
	const float Before = TongueYaw;
	const float Wanted = Visuals.IsFar() ? 0.f : Vehicle.GetShownSteer() * Vehicle.GetSpec().SteerDegrees;
	TongueYaw = FMath::FInterpConstantTo(TongueYaw, Wanted, DeltaSeconds, 14.f + FMath::Abs(Speed) * 0.25f);
	const double Reach = Hitches[0].X + Kinds[0]->AheadOfHitch - Pivot.X;
	Sideways = DeltaSeconds > UE_SMALL_NUMBER ? static_cast<float>(FMath::DegreesToRadians(FMath::Abs(TongueYaw - Before)) * Reach) / DeltaSeconds : 0.f;
	const FQuat Turn(FVector::UpVector, FMath::DegreesToRadians(static_cast<double>(TongueYaw)));

	// The ground is looked for again when the wagon has moved, and now and then because a road may have been loaded since.
	TraceAgain -= DeltaSeconds;
	const bool bMoved = !bStands || FVector::DistSquared(Wagon.GetLocation(), TracedFrom.GetLocation()) > 0.04 || Wagon.GetRotation().AngularDistance(TracedFrom.GetRotation()) > 0.002 || !FMath::IsNearlyEqual(TongueYaw, TracedYaw, 0.1f) || TraceAgain <= 0.f;
	const bool bTrace = bMoved && Distance < TeamGroundWithin;
	if (bMoved)
	{
		TracedFrom = Wagon;
		TracedYaw = TongueYaw;
		TraceAgain = 1.f;
	}

	FVector Ahead = Wagon.GetRotation().RotateVector(Turn.GetForwardVector());
	Ahead.Z = 0.0;
	Ahead = Ahead.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
	const float Yaw = static_cast<float>(Ahead.Rotation().Yaw);
	double Rise = 0.0;
	for (int32 Side = 0; Side < 2; ++Side)
	{
		FBeast& Beast = Beasts[Side];
		const FVector Flat = Pivot + Turn.RotateVector(Hitches[Side] + FVector(Kinds[Side]->AheadOfHitch, 0.0, 0.0) - Pivot);
		FVector Hooves[2];
		for (int32 End = 0; End < 2; ++End)
		{
			const FVector Local = Flat + Turn.RotateVector(FVector(HoofAt[End], 0.0, 0.0));
			Hooves[End] = Wagon.TransformPosition(FVector(Local.X, Local.Y, 0.0));
		}
		if (bMoved)
		{
			FindGround(Vehicle, Hooves, Beast, bTrace);
		}
		for (int32 End = 0; End < 2; ++End)
		{
			// In the world and not against the wagon, which bounces on its springs. A wagon that was put elsewhere takes them along at once.
			const bool bJump = !bStands || FMath::Abs(Beast.Ground[End] - Beast.Stands[End]) > 120.0;
			Beast.Stands[End] = bJump ? Beast.Ground[End] : FMath::FInterpTo(Beast.Stands[End], Beast.Ground[End], static_cast<double>(DeltaSeconds), 16.0);
		}
		const double Slope = (Beast.Stands[0] - Beast.Stands[1]) / (HoofAt[0] - HoofAt[1]);
		const FVector Middle = Wagon.TransformPosition(FVector(Flat.X, Flat.Y, 0.0));
		const FVector Stand(Middle.X, Middle.Y, Beast.Stands[1] - HoofAt[1] * Slope);
		const float Pitch = static_cast<float>(FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan(Slope)), -22.0, 22.0));
		// The front of the mesh lies along +Y.
		const FQuat Facing = FRotator(Pitch, Yaw, 0.f).Quaternion() * FRotator(0.f, -90.f, 0.f).Quaternion();
		Bodies[Side]->SetWorldLocationAndRotation(Stand, Facing);
		Rise += (Beast.Stands[0] - Hooves[0].Z) * 0.5;
	}
	bStands = true;

	// Its end hangs on their necks: where the road goes up, so does the tongue.
	if (UStaticMeshComponent* Bar = Tongue.Get())
	{
		const float Lift = static_cast<float>(FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Rise, Reach + HoofAt[0])), -14.0, 14.0));
		Bar->SetRelativeRotation(Turn * FRotator(Lift, 0.f, 0.f).Quaternion() * TongueRest.GetRotation());
	}
}

void UBCTeamComponent::FindGround(const ABCVehicle& Vehicle, const FVector (&Hooves)[2], FBeast& Beast, bool bTrace) const
{
	for (int32 End = 0; End < 2; ++End)
	{
		// The plane on which the wagon stands, when nothing better is known.
		Beast.Ground[End] = Hooves[End].Z;
		if (!bTrace)
		{
			continue;
		}
		FHitResult Hit;
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(BCTeamHoof), false, &Vehicle);
		// From below their bellies, so that they stand on no fence and no porch roof.
		if (GetWorld()->LineTraceSingleByObjectType(Hit, Hooves[End] + FVector(0.0, 0.0, 80.0), Hooves[End] - FVector(0.0, 0.0, 180.0), FCollisionObjectQueryParams(ECC_WorldStatic), Params) && !Hit.bStartPenetrating && Hit.ImpactNormal.Z > 0.5)
		{
			Beast.Ground[End] = Hit.ImpactPoint.Z;
		}
	}
}

void UBCTeamComponent::ChooseGait(const ABCVehicle& Vehicle, float DeltaSeconds)
{
	const float Speed = Vehicle.GetForwardSpeed();
	const float Whole = FMath::Sqrt(FMath::Square(Speed) + FMath::Square(Sideways)) * (Speed < -5.f ? -1.f : 1.f);
	Pace = FMath::FInterpTo(Pace, Whole, DeltaSeconds, 12.f);
	const float Fast = FMath::Abs(Pace);

	int32 Riders = 0;
	for (int32 Seat = 0; Seat < Vehicle.GetNumSeats(); ++Seat)
	{
		Riders += Vehicle.GetOccupant(Seat) ? 1 : 0;
	}
	// Into the collar: getting the wagon rolling, uphill, or with the bed full of people.
	const bool bHard = Vehicle.GetShownThrottle() > 0.3f && (Fast < 110.f || Vehicle.GetActorForwardVector().Z > 0.07 || Riders >= 5);
	FName Next = Gait;
	if (Speed > 0.f && Fast > (Gait == GaitTrot ? 200.f : 240.f))
	{
		Next = GaitTrot;
	}
	else
	{
		Next = bHard && Fast < 190.f ? GaitPull : GaitWalk;
	}
	if (!Kinds[0]->FindClip(Next) || !Kinds[1]->FindClip(Next))
	{
		Next = GaitWalk;
	}
	GaitFor += DeltaSeconds;
	GaitBlend = FMath::Min(1.f, GaitBlend + DeltaSeconds / 0.4f);
	// Never back and forth, and never away from a change that is not finished: that would be a jump.
	if (Next != Gait && (GaitShare < 0.02f || (GaitFor > 0.8f && GaitBlend >= 1.f)))
	{
		PreviousGait = GaitShare < 0.02f ? FName() : Gait;
		GaitBlend = PreviousGait.IsNone() ? 1.f : 0.f;
		Gait = Next;
		GaitFor = 0.f;
	}

	// The hooves cover exactly the ground that goes by under them: length of the step times number of steps.
	const FBCAnimalClip* Clip = Kinds[0]->FindClip(Gait);
	const float Times = Fast / FMath::Max(Clip->Speed, 40.f);
	const float Rate = FMath::Clamp(Times, LeastRate, MostRate);
	const float Goal = Fast > 5.f ? FMath::Min(1.f, Times / Rate) : 0.f;
	GaitShare = FMath::FInterpTo(GaitShare, Goal, DeltaSeconds, 9.f);
	// All gaits begin with the same hoof, so one place in the cycle serves them all.
	Phase = FMath::Frac(Phase + DeltaSeconds * Rate * (Pace < 0.f ? -1.f : 1.f) / FMath::Max(Clip->Animation->GetPlayLength(), 0.1f));
}

void UBCTeamComponent::TickActs(int32 Side, float DeltaSeconds)
{
	FBeast& Beast = Beasts[Side];
	const UBCAnimalAsset& Kind = *Kinds[Side];
	Beast.IdleTime = FMath::Fmod(Beast.IdleTime + DeltaSeconds, FMath::Max(Kind.FindClip(TeamIdle)->Animation->GetPlayLength(), 0.1f));
	if (const FBCAnimalClip* Act = Kind.FindClip(Beast.Act))
	{
		Beast.ActTime += DeltaSeconds;
		if (Beast.ActTime >= Act->Animation->GetPlayLength())
		{
			Beast.Act = NAME_None;
		}
	}
	const auto Begin = [&Beast, &Kind](FName Name)
	{
		if (Kind.FindClip(Name))
		{
			Beast.Act = Name;
			Beast.ActTime = 0.f;
		}
	};
	if (Beast.FrightIn >= 0.f)
	{
		Beast.FrightIn -= DeltaSeconds;
		// Whoever tosses its head already goes on with that: to break it off would be a jump.
		if (Beast.FrightIn < 0.f && Beast.Act.IsNone())
		{
			Begin(Kind.FindClip(ActShy) ? ActShy : ActToss);
		}
	}
	Beast.NextToss -= DeltaSeconds;
	if (Beast.NextToss <= 0.f)
	{
		Beast.NextToss = FMath::FRandRange(14.f, 48.f);
		if (Beast.Act.IsNone() && GaitShare < 0.05f)
		{
			Begin(ActToss);
		}
	}
}

void UBCTeamComponent::FindHands(const ABCVehicle& Vehicle, float DeltaSeconds, FVector (&Out)[2])
{
	static const FName Bones[2] = { FName(TEXT("hand_l")), FName(TEXT("hand_r")) };
	const FTransform Wagon = Vehicle.GetVisualRoot()->GetComponentTransform();
	const ACharacter* Driver = Cast<ACharacter>(Vehicle.GetOccupant(0));
	const USkeletalMeshComponent* Body = Driver ? Driver->GetMesh() : nullptr;
	bool bHolds = Body && Body->DoesSocketExist(Bones[0]) && Body->DoesSocketExist(Bones[1]);
	if (bHolds)
	{
		FVector Now[2];
		for (int32 Hand = 0; Hand < 2; ++Hand)
		{
			Now[Hand] = Wagon.InverseTransformPosition(Body->GetSocketLocation(Bones[Hand]));
			// Still climbing up, or thrown off.
			bHolds &= FVector::DistSquared(Now[Hand], Bench) < FMath::Square(110.0);
		}
		if (bHolds)
		{
			HandsAt[0] = Now[0];
			HandsAt[1] = Now[1];
		}
	}
	Held = FMath::FInterpConstantTo(Held, bHolds ? 1.f : 0.f, DeltaSeconds, 2.5f);
	for (int32 Hand = 0; Hand < 2; ++Hand)
	{
		const FVector Lies = Bench + FVector(0.0, Hand == 0 ? -5.0 : 5.0, 0.0);
		Out[Hand] = Wagon.TransformPosition(FMath::Lerp(Lies, HandsAt[Hand], static_cast<double>(FMath::SmoothStep(0.f, 1.f, Held))));
	}
}

void UBCTeamComponent::Pose(int32 Side, const FVector (&Hands)[2])
{
	USkeletalMeshComponent* Body = Bodies[Side];
	UBCTeamAnimInstance* Anim = Cast<UBCTeamAnimInstance>(Body->GetAnimInstance());
	const UStaticMeshComponent* Bar = Tongue.Get();
	if (!Anim || !Bar)
	{
		return;
	}
	const UBCAnimalAsset& Kind = *Kinds[Side];
	const float Own = FMath::Frac(Phase + Side * OutOfStep);
	FBCTeamFrame& Frame = Anim->Frame;
	Frame.Idle = Kind.FindClip(TeamIdle)->Animation;
	Frame.IdleTime = Beasts[Side].IdleTime;
	Frame.Gait = Kind.FindClip(Gait)->Animation;
	Frame.GaitTime = Own * Frame.Gait->GetPlayLength();
	const FBCAnimalClip* Old = Kind.FindClip(PreviousGait);
	Frame.PreviousGait = Old ? Old->Animation.Get() : nullptr;
	Frame.PreviousGaitTime = Old ? Own * Old->Animation->GetPlayLength() : 0.f;
	Frame.GaitBlend = GaitBlend;
	Frame.GaitShare = GaitShare;
	const FBCAnimalClip* Act = Kind.FindClip(Beasts[Side].Act);
	Frame.Act = Act ? Act->Animation.Get() : nullptr;
	Frame.ActTime = Beasts[Side].ActTime;
	// Comes and goes softly, whatever the clip begins with.
	Frame.ActWeight = Act ? FMath::SmoothStep(0.f, 1.f, FMath::Min(Frame.ActTime / 0.2f, (Act->Animation->GetPlayLength() - Frame.ActTime) / 0.3f)) : 0.f;

	const FTransform InWorld = Bar->GetComponentTransform();
	const FTransform Mesh = Body->GetComponentTransform();
	const FVector HitchOnBar = TongueRest.InverseTransformPosition(Hitches[Side]);
	const FVector YokeOnBar = TongueRest.InverseTransformPosition(YokeBarAt) + FVector(0.0, Hitches[Side].Y, YokeRingAbove);
	Frame.bHitched = true;
	Frame.Yoke = Mesh.InverseTransformPosition(InWorld.TransformPosition(YokeOnBar));
	Frame.Traces[0] = Mesh.InverseTransformPosition(InWorld.TransformPosition(HitchOnBar - FVector(0.0, TraceApart, 0.0)));
	Frame.Traces[1] = Mesh.InverseTransformPosition(InWorld.TransformPosition(HitchOnBar + FVector(0.0, TraceApart, 0.0)));
	Frame.Hands[0] = Mesh.InverseTransformPosition(Hands[0]);
	Frame.Hands[1] = Mesh.InverseTransformPosition(Hands[1]);
}

// ---------------------------------------------------------------------------------------------------------------- bangs

void UBCTeamComponent::ListenForBangs(float DeltaSeconds)
{
	Calm = FMath::Max(0.f, Calm - DeltaSeconds);
	EarsTimer -= DeltaSeconds;
	if (Ears.IsValid() || EarsTimer > 0.f)
	{
		return;
	}
	// The service lives on the game state, which reaches a guest a little later than the first wagon.
	EarsTimer = 1.f;
	IBCAIService* Service = IBCAIService::Get(this);
	if (FBCBangHeard* Bangs = Service ? Service->GetBangs() : nullptr)
	{
		Ears = Bangs->AddUObject(this, &UBCTeamComponent::Hear);
	}
}

void UBCTeamComponent::Hear(const FVector& Where, float Reach, float Loud, const AActor* Source)
{
	if (!bShown || Calm > 0.f || Reach <= 0.f)
	{
		return;
	}
	const float Away = static_cast<float>(FVector::Dist(Where, GetOwner()->GetActorLocation()));
	const float Fright = Away < Reach ? Loud * FMath::Square(1.f - Away / Reach) : 0.f;
	if (Fright < 0.15f)
	{
		return;
	}
	// In a long fight they get used to it a little.
	Calm = FMath::FRandRange(3.f, 6.f);
	for (FBeast& Beast : Beasts)
	{
		Beast.FrightIn = FMath::FRandRange(0.04f, 0.3f);
	}
}

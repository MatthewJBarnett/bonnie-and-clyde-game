#include "BCCombatSubsystem.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "BCAbilitySystemComponent.h"
#include "BCCollision.h"
#include "BCCombatComponent.h"
#include "BCCombatFXSubsystem.h"
#include "BCCombatVisuals.h"
#include "BCCombatWorldComponent.h"
#include "BCReady.h"
#include "BCWeaponTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"

namespace
{
	TAutoConsoleVariable<int32> CVarWatchedOnly(TEXT("bc.Net.WatchedOnly"), 1, TEXT("1: with guests in the game the host keeps past poses only of people a guest could shoot at: within 60 m, 150 m for somebody who aims. 0: of everybody, 45 times a second."), ECVF_Default);

	/** Capsules between joints: radius in centimetres. */
	struct FBCZone
	{
		BCJoint::Type A;
		BCJoint::Type B;
		float Radius;
		EBCBodyPart Part;
		const TCHAR* Bone;
	};

	const FBCZone GZones[] = {
		{ BCJoint::HeadTop, BCJoint::Neck, 10.5f, EBCBodyPart::Head, TEXT("head") },
		{ BCJoint::Neck, BCJoint::Chest, 15.f, EBCBodyPart::Torso, TEXT("chest") },
		{ BCJoint::Chest, BCJoint::Pelvis, 17.f, EBCBodyPart::Torso, TEXT("spine") },
		{ BCJoint::ShoulderL, BCJoint::ElbowL, 7.f, EBCBodyPart::Arm, TEXT("upper_arm_l") },
		{ BCJoint::ElbowL, BCJoint::HandL, 6.f, EBCBodyPart::Arm, TEXT("lower_arm_l") },
		{ BCJoint::ShoulderR, BCJoint::ElbowR, 7.f, EBCBodyPart::Arm, TEXT("upper_arm_r") },
		{ BCJoint::ElbowR, BCJoint::HandR, 6.f, EBCBodyPart::Arm, TEXT("lower_arm_r") },
		{ BCJoint::HipL, BCJoint::KneeL, 10.f, EBCBodyPart::Leg, TEXT("upper_leg_l") },
		{ BCJoint::KneeL, BCJoint::FootL, 7.5f, EBCBodyPart::Leg, TEXT("lower_leg_l") },
		{ BCJoint::HipR, BCJoint::KneeR, 10.f, EBCBodyPart::Leg, TEXT("upper_leg_r") },
		{ BCJoint::KneeR, BCJoint::FootR, 7.5f, EBCBodyPart::Leg, TEXT("lower_leg_r") }
	};

	bool BCIsCar(const AActor* Actor)
	{
		return Actor && Actor->IsA<APawn>() && !Actor->IsA<ACharacter>();
	}
}

bool UBCCombatSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UBCCombatSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	BCReady::Watch(TEXT("gun"), this, [this](FString& Words)
	{
		const IBCPlayerInterface* Player = Cast<IBCPlayerInterface>(GetWorld()->GetFirstPlayerController());
		const APawn* Person = Player ? Player->GetPlayerCharacter() : nullptr;
		const IBCCombatantInterface* Fighter = IBCCombatantInterface::Get(Person);
		if (!Fighter)
		{
			Words = Person ? TEXT("the player has no hands: the combat component is missing") : TEXT("there is no player");
			return BCReady::EAnswer::No;
		}
		TArray<FBCLoadoutEntry> Guns;
		Fighter->GetLoadout(Guns);
		const UBCCombatFXSubsystem* FX = UBCCombatFXSubsystem::Get(this);
		const UBCCombatVisuals* Visuals = FX ? FX->GetVisuals() : nullptr;
		bool bModels = true;
		int32 Count = 0;
		for (const FBCLoadoutEntry& Gun : Guns)
		{
			const int32 Index = FBCWeapons::Find(Gun.Weapon);
			if (Index <= 0 || Index == FBCWeapons::Fists)
			{
				continue;
			}
			const TObjectPtr<UStaticMesh>* Model = Visuals ? Visuals->WeaponMeshes.Find(Gun.Weapon) : nullptr;
			const bool bModel = Model && *Model;
			bModels &= bModel;
			++Count;
			Words += FString::Printf(TEXT("%s%s %d+%d%s"), Count > 1 ? TEXT(", ") : TEXT(""), *Gun.Weapon.ToString(), Gun.Clip, Gun.Reserve, bModel ? TEXT("") : TEXT(" without a model"));
		}
		if (Count == 0)
		{
			Words = TEXT("the player has none");
			return BCReady::EAnswer::NotNow;
		}
		return bModels ? BCReady::EAnswer::Yes : BCReady::EAnswer::No;
	});
	BCReady::Watch(TEXT("people can be shot"), this, [this](FString& Words)
	{
		// A line through the chest of whoever is near, as a bullet takes it.
		const APlayerController* Player = GetWorld()->GetFirstPlayerController();
		if (!Player || !Player->PlayerCameraManager)
		{
			Words = TEXT("there is no player");
			return BCReady::EAnswer::No;
		}
		const FVector Eye = Player->PlayerCameraManager->GetCameraLocation();
		int32 Tried = 0;
		int32 Struck = 0;
		int32 Without = 0;
		for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
		{
			if (FVector::DistSquared(It->GetActorLocation(), Eye) > FMath::Square(6000.0) || It->IsHidden())
			{
				continue;
			}
			const UBCCombatComponent* Person = It->FindComponentByClass<UBCCombatComponent>();
			if (!Person)
			{
				++Without;
				continue;
			}
			if (Tried >= 12 || Person->GetCondition() == EBCCondition::Dead)
			{
				continue;
			}
			++Tried;
			const FVector Chest = GetChest(Person, -1.0);
			const FVector Side = It->GetActorForwardVector() * 60.0;
			FBCPersonHit Hit;
			Struck += TracePeople(Chest + Side, Chest - Side, -1.0, TArray<AActor*>(), Hit) ? 1 : 0;
		}
		Words = FString::Printf(TEXT("%d of %d near ones would be hit, %d have no combat component"), Struck, Tried, Without);
		return Tried == 0 && Without == 0 ? BCReady::EAnswer::NotNow : Struck == Tried && Without == 0 ? BCReady::EAnswer::Yes : BCReady::EAnswer::No;
	});
	if (InWorld.GetNetMode() == NM_Client)
	{
		return;
	}
	if (AGameStateBase* State = InWorld.GetGameState())
	{
		if (!State->FindComponentByClass<UBCCombatWorldComponent>())
		{
			UBCCombatWorldComponent* Component = NewObject<UBCCombatWorldComponent>(State, TEXT("BCCombatWorld"));
			Component->SetIsReplicated(true);
			Component->RegisterComponent();
		}
	}
	SpawnHandle = InWorld.AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateUObject(this, &UBCCombatSubsystem::OnActorSpawned));
	for (TActorIterator<APawn> It(&InWorld); It; ++It)
	{
		Waiting.AddUnique(*It);
	}
}

void UBCCombatSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		if (SpawnHandle.IsValid())
		{
			World->RemoveOnActorSpawnedHandler(SpawnHandle);
		}
	}
	People.Reset();
	Waiting.Reset();
	Rigid.Reset();
	Watched.Reset();
	Poses.Reset();
	Super::Deinitialize();
}

TStatId UBCCombatSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCCombatSubsystem, STATGROUP_Tickables);
}

void UBCCombatSubsystem::OnActorSpawned(AActor* Actor)
{
	if (Actor && Actor->IsA<APawn>())
	{
		Waiting.AddUnique(Actor);
	}
}

void UBCCombatSubsystem::Consider(AActor* Actor)
{
	if (ACharacter* Character = Cast<ACharacter>(Actor))
	{
		Equip(Character);
	}
	else if (BCIsCar(Actor))
	{
		Rigid.FindOrAdd(Actor);
	}
}

UBCCombatComponent* UBCCombatSubsystem::Equip(ACharacter* Character)
{
	if (!IsValid(Character) || !Character->HasAuthority())
	{
		return nullptr;
	}
	UAbilitySystemComponent* System = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Character, true);
	if (!System)
	{
		UBCAbilitySystemComponent* Made = NewObject<UBCAbilitySystemComponent>(Character, TEXT("BCAbilities"));
		Made->SetIsReplicated(true);
		Made->SetReplicationMode(Character->IsPlayerControlled() ? EGameplayEffectReplicationMode::Mixed : EGameplayEffectReplicationMode::Minimal);
		Made->RegisterComponent();
		Made->InitAbilityActorInfo(Character, Character);
		System = Made;
	}
	UBCAbilitySystemComponent::Prepare(System);

	UBCCombatComponent* Combat = Character->FindComponentByClass<UBCCombatComponent>();
	if (!Combat)
	{
		Combat = NewObject<UBCCombatComponent>(Character, TEXT("BCCombat"));
		Combat->SetIsReplicated(true);
		Combat->RegisterComponent();
		if (IBCAIPerson* Person = Cast<IBCAIPerson>(Character))
		{
			// Whoever is made real by a bullet is hit in this very moment. Set up a frame later, they were healed again and nobody had listened to the blow.
			Person->CombatReady();
		}
	}
	return Combat;
}

double UBCCombatSubsystem::GetServerTime() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	return State ? State->GetServerWorldTimeSeconds() : (World ? World->GetTimeSeconds() : 0.0);
}

void UBCCombatSubsystem::Register(UBCCombatComponent* Person)
{
	People.AddUnique(Person);
}

void UBCCombatSubsystem::Unregister(UBCCombatComponent* Person)
{
	People.RemoveSwap(Person);
	Poses.Remove(Person);
}

void UBCCombatSubsystem::GatherPeople(const FVector& Location, float Radius, TArray<UBCCombatComponent*>& Out) const
{
	for (const TWeakObjectPtr<UBCCombatComponent>& Weak : People)
	{
		UBCCombatComponent* Person = Weak.Get();
		if (Person && Person->GetOwner() && FVector::DistSquared(Person->GetOwner()->GetActorLocation(), Location) < FMath::Square(Radius))
		{
			Out.Add(Person);
		}
	}
}

void UBCCombatSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client)
	{
		return;
	}
	if (Waiting.Num() > 0)
	{
		const TArray<TWeakObjectPtr<AActor>> Now = MoveTemp(Waiting);
		Waiting.Reset();
		for (const TWeakObjectPtr<AActor>& Weak : Now)
		{
			AActor* Actor = Weak.Get();
			if (!Actor)
			{
				continue;
			}
			if (Actor->HasActorBegunPlay())
			{
				Consider(Actor);
			}
			else
			{
				// Spawned deferred: its maker has not finished it yet.
				Waiting.Add(Weak);
			}
		}
	}

	const double Time = GetServerTime();
	if (Time < NextRecord)
	{
		return;
	}
	NextRecord = Time + 1.0 / 45.0;
	const double Oldest = Time - MaxRewind - 0.1;

	// A game without guests never looks back. Playing alone is a listen server too, so count the guests and not the mode.
	bool bGuests = false;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Controller = It->Get();
		bGuests |= Controller && !Controller->IsLocalController();
	}
	if (!bGuests && Poses.Num() > 0)
	{
		Poses.Reset();
	}
	if (bGuests)
	{
		for (const TWeakObjectPtr<UBCCombatComponent>& Weak : People)
		{
			UBCCombatComponent* Person = Weak.Get();
			if (!Person || (CVarWatchedOnly.GetValueOnGameThread() != 0 && !Watched.Contains(Weak)))
			{
				continue;
			}
			TArray<FBCPose>& History = Poses.FindOrAdd(Person);
			while (History.Num() > 0 && History[0].Time < Oldest)
			{
				History.RemoveAt(0, 1, EAllowShrinking::No);
			}
			FBCPose& Pose = History.AddDefaulted_GetRef();
			Person->BuildPose(Pose);
			Pose.Time = Time;
		}
		for (auto It = Rigid.CreateIterator(); It; ++It)
		{
			const AActor* Actor = It.Key().Get();
			if (!Actor)
			{
				It.RemoveCurrent();
				continue;
			}
			TArray<FBCRigidFrame>& History = It.Value();
			while (History.Num() > 0 && History[0].Time < Oldest)
			{
				History.RemoveAt(0, 1, EAllowShrinking::No);
			}
			FBCRigidFrame& Frame = History.AddDefaulted_GetRef();
			Frame.Time = Time;
			Frame.Transform = Actor->GetActorTransform();
		}
	}

	if (Time > NextTidy)
	{
		NextTidy = Time + 0.25;
		People.RemoveAllSwap([](const TWeakObjectPtr<UBCCombatComponent>& Weak) { return !Weak.IsValid(); });
		for (auto It = Poses.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid())
			{
				It.RemoveCurrent();
			}
		}
		for (auto It = Rigid.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid())
			{
				It.RemoveCurrent();
			}
		}
		// Bones only move on the server for people a player could be shooting at: close by, or further off for somebody who takes aim.
		TArray<TPair<FVector, double>, TInlineAllocator<8>> Eyes;
		TArray<TPair<FVector, double>, TInlineAllocator<8>> GuestEyes;
		const bool bWatchedOnly = CVarWatchedOnly.GetValueOnGameThread() != 0;
		Watched.Reset();
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			const APlayerController* Controller = It->Get();
			if (Controller && Controller->GetPawn())
			{
				const IBCCombatantInterface* Shooter = IBCCombatantInterface::Get(Controller->GetPawn());
				Eyes.Emplace(Controller->GetPawn()->GetActorLocation(), FMath::Square(Shooter && Shooter->IsAimingWeapon() ? 15000.0 : 6000.0));
				if (!Controller->IsLocalController())
				{
					GuestEyes.Add(Eyes.Last());
				}
			}
		}
		for (const TWeakObjectPtr<UBCCombatComponent>& Weak : People)
		{
			const ACharacter* Character = Weak.IsValid() ? Cast<ACharacter>(Weak->GetOwner()) : nullptr;
			USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
			if (!Mesh)
			{
				continue;
			}
			const FVector Location = Character->GetActorLocation();
			// Without guests only the own screen counts, and there the engine moves whoever is seen. The crew always: their guns fire from their hands.
			const auto IsSeenBy = [&Location](const TPair<FVector, double>& Eye) { return FVector::DistSquared(Eye.Key, Location) < Eye.Value; };
			// The host shoots at what is on the own screen, without any delay: only the eyes of guests ask for bones that nobody sees here, and for looking back.
			const bool bByGuest = bGuests && GuestEyes.ContainsByPredicate(IsSeenBy);
			if (bByGuest)
			{
				Watched.Add(Weak);
			}
			else if (bWatchedOnly)
			{
				Poses.Remove(Weak);
			}
			const bool bNear = bByGuest || ((Weak->IsPlayerSide() || (bGuests && !bWatchedOnly)) && Eyes.ContainsByPredicate(IsSeenBy));
			Mesh->VisibilityBasedAnimTickOption = bNear ? EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones : EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
		}
	}
}

bool UBCCombatSubsystem::FindPose(const UBCCombatComponent* Person, double Time, FBCPose& Out) const
{
	const TArray<FBCPose>* History = Time >= 0.0 ? Poses.Find(Person) : nullptr;
	if (History && Person->IsInCar())
	{
		Time = FMath::Max(0.0, Time - CarsSeenLater);
	}
	if (!History || History->Num() == 0 || Time >= History->Last().Time)
	{
		Person->BuildPose(Out);
		return true;
	}
	for (int32 Index = History->Num() - 1; Index > 0; --Index)
	{
		const FBCPose& Older = (*History)[Index - 1];
		const FBCPose& Newer = (*History)[Index];
		if (Older.Time <= Time)
		{
			const double Span = Newer.Time - Older.Time;
			const float Alpha = Span > UE_SMALL_NUMBER ? static_cast<float>((Time - Older.Time) / Span) : 1.f;
			// A jump this large is a teleport, not movement.
			if (FVector::DistSquared(Older.Center, Newer.Center) > FMath::Square(300.0))
			{
				Out = Newer;
				return true;
			}
			Out.Time = Time;
			Out.Center = FMath::Lerp(Older.Center, Newer.Center, static_cast<double>(Alpha));
			for (int32 Joint = 0; Joint < BCJoint::Count; ++Joint)
			{
				Out.Joints[Joint] = FMath::Lerp(Older.Joints[Joint], Newer.Joints[Joint], Alpha);
			}
			return true;
		}
	}
	Out = (*History)[0];
	return true;
}

bool UBCCombatSubsystem::FindRigid(const AActor* Actor, double Time, FTransform& Out) const
{
	const TArray<FBCRigidFrame>* History = Rigid.Find(TWeakObjectPtr<AActor>(const_cast<AActor*>(Actor)));
	if (!History || History->Num() == 0 || Time < 0.0)
	{
		return false;
	}
	Time = FMath::Max(0.0, Time - CarsSeenLater);
	if (Time >= History->Last().Time)
	{
		return false;
	}
	for (int32 Index = History->Num() - 1; Index > 0; --Index)
	{
		const FBCRigidFrame& Older = (*History)[Index - 1];
		const FBCRigidFrame& Newer = (*History)[Index];
		if (Older.Time <= Time)
		{
			const double Span = Newer.Time - Older.Time;
			Out.Blend(Older.Transform, Newer.Transform, Span > UE_SMALL_NUMBER ? static_cast<float>((Time - Older.Time) / Span) : 1.f);
			return true;
		}
	}
	Out = (*History)[0].Transform;
	return true;
}

FVector UBCCombatSubsystem::GetChest(const UBCCombatComponent* Person, double Time) const
{
	FBCPose Pose;
	FindPose(Person, Time, Pose);
	return Pose.Center + FVector(Pose.Joints[BCJoint::Chest]);
}

bool UBCCombatSubsystem::TraceNear(const FVector& Start, const FVector& End, float Extra, const TArray<AActor*>& Ignore, FBCPersonHit& Hit) const
{
	double Best = TNumericLimits<double>::Max();
	for (const TWeakObjectPtr<UBCCombatComponent>& Weak : People)
	{
		UBCCombatComponent* Person = Weak.Get();
		const ACharacter* Body = Person ? Cast<ACharacter>(Person->GetOwner()) : nullptr;
		const EBCCondition Condition = Person ? Person->GetCondition() : EBCCondition::Dead;
		// Friends are hit only when the bullet really meets them: the gun must not turn to a partner who stands beside the mark.
		if (!Body || Ignore.Contains(Body) || Person->IsInCar() || Person->IsPlayerSide() || (Condition != EBCCondition::Able && Condition != EBCCondition::Surrendered))
		{
			continue;
		}
		const UCapsuleComponent* Capsule = Body->GetCapsuleComponent();
		const double Radius = Capsule ? Capsule->GetScaledCapsuleRadius() : 34.0;
		const double Half = Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 90.0;
		const FVector Middle = Body->GetActorLocation();
		FVector OnRay;
		FVector OnBody;
		FMath::SegmentDistToSegmentSafe(Start, End, Middle - FVector(0.0, 0.0, Half - 15.0), Middle + FVector(0.0, 0.0, Half - 15.0), OnRay, OnBody);
		const double Distance = (OnRay - Start).Size();
		if (FVector::DistSquared(OnRay, OnBody) < FMath::Square(Radius + Extra) && Distance < Best)
		{
			Best = Distance;
			Hit.Person = Person;
			Hit.Part = EBCBodyPart::Torso;
			Hit.Bone = FName(TEXT("chest"));
			Hit.Distance = static_cast<float>(FMath::Max(0.0, Distance - Radius));
			// In the chest or the belly, on the side from which it came.
			const FVector Trunk(Middle.X, Middle.Y, FMath::Clamp(OnBody.Z, Middle.Z - 5.0, Middle.Z + 50.0));
			Hit.Location = Trunk + (Start - Trunk).GetSafeNormal2D() * 12.0;
		}
	}
	return Best < TNumericLimits<double>::Max();
}

bool UBCCombatSubsystem::TraceSolid(const FVector& Start, const FVector& End, double Time, const TArray<AActor*>& Ignore, FHitResult& Hit, FVector& PathPoint) const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}
	FCollisionQueryParams Params(FName(TEXT("BCBullet")), true);
	Params.bReturnPhysicalMaterial = true;
	Params.bReturnFaceIndex = true;
	Params.AddIgnoredActors(Ignore);
	// People are tested by TracePeople, which can look back in time.
	for (const TWeakObjectPtr<UBCCombatComponent>& Weak : People)
	{
		const AActor* Body = Weak.IsValid() ? Weak->GetOwner() : nullptr;
		if (Body && FMath::PointDistToSegmentSquared(Body->GetActorLocation(), Start, End) < FMath::Square(400.0))
		{
			Params.AddIgnoredActor(Body);
		}
	}

	// Cars that have moved since the shooter saw them are tested where they were.
	struct FMoved
	{
		const AActor* Actor;
		FTransform Past;
	};
	TArray<FMoved, TInlineAllocator<8>> Moved;
	if (Time >= 0.0)
	{
		for (const TPair<TWeakObjectPtr<AActor>, TArray<FBCRigidFrame>>& Pair : Rigid)
		{
			const AActor* Actor = Pair.Key.Get();
			FTransform Past;
			if (!Actor || Ignore.Contains(Actor) || !FindRigid(Actor, Time, Past))
			{
				continue;
			}
			if (FVector::DistSquared(Past.GetLocation(), Actor->GetActorLocation()) < 4.0 && Past.GetRotation().AngularDistance(Actor->GetActorQuat()) < 0.01)
			{
				continue;
			}
			if (FMath::PointDistToSegmentSquared(Past.GetLocation(), Start, End) > FMath::Square(1200.0))
			{
				continue;
			}
			Moved.Add({ Actor, Past });
			Params.AddIgnoredActor(Actor);
		}
	}

	bool bHit = World->LineTraceSingleByChannel(Hit, Start, End, BCCollision::Weapon, Params);
	double Best = bHit ? (Hit.ImpactPoint - Start).Size() : TNumericLimits<double>::Max();
	PathPoint = bHit ? FVector(Hit.ImpactPoint) : End;

	FCollisionQueryParams PartParams(FName(TEXT("BCBulletCar")), true);
	PartParams.bReturnPhysicalMaterial = true;
	PartParams.bReturnFaceIndex = true;
	for (const FMoved& Car : Moved)
	{
		const FTransform Present = Car.Actor->GetActorTransform();
		const FVector A = Present.TransformPosition(Car.Past.InverseTransformPosition(Start));
		const FVector B = Present.TransformPosition(Car.Past.InverseTransformPosition(End));
		TInlineComponentArray<UPrimitiveComponent*> Parts(Car.Actor);
		for (UPrimitiveComponent* Part : Parts)
		{
			if (!Part || !Part->IsQueryCollisionEnabled() || Part->GetCollisionResponseToChannel(BCCollision::Weapon) != ECR_Block)
			{
				continue;
			}
			FHitResult PartHit;
			if (Part->LineTraceComponent(PartHit, A, B, PartParams))
			{
				const double Distance = (PartHit.ImpactPoint - A).Size();
				if (Distance < Best)
				{
					Best = Distance;
					Hit = PartHit;
					bHit = true;
					PathPoint = Start + (End - Start).GetSafeNormal() * Distance;
				}
			}
		}
	}
	return bHit;
}

bool UBCCombatSubsystem::TracePeople(const FVector& Start, const FVector& End, double Time, const TArray<AActor*>& Ignore, FBCPersonHit& Hit, bool bFallen) const
{
	const FVector Direction = (End - Start).GetSafeNormal();
	double Best = TNumericLimits<double>::Max();
	for (const TWeakObjectPtr<UBCCombatComponent>& Weak : People)
	{
		UBCCombatComponent* Person = Weak.Get();
		const AActor* Owner = Person ? Person->GetOwner() : nullptr;
		if (!Owner || Ignore.Contains(Owner) || (!bFallen && Person->GetCondition() == EBCCondition::Dead))
		{
			continue;
		}
		// Even the fastest car covers less than this within the time we look back.
		if (FMath::PointDistToSegmentSquared(Owner->GetActorLocation(), Start, End) > FMath::Square(Time >= 0.0 ? 1200.0 : 200.0))
		{
			continue;
		}
		FBCPose Pose;
		if (!FindPose(Person, Time, Pose))
		{
			continue;
		}
		for (const FBCZone& Zone : GZones)
		{
			const FVector A = Pose.Center + FVector(Pose.Joints[Zone.A]);
			const FVector B = Pose.Center + FVector(Pose.Joints[Zone.B]);
			FVector OnRay;
			FVector OnLimb;
			FMath::SegmentDistToSegmentSafe(Start, End, A, B, OnRay, OnLimb);
			const double GapSquared = FVector::DistSquared(OnRay, OnLimb);
			if (GapSquared > FMath::Square(Zone.Radius))
			{
				continue;
			}
			const double Depth = FMath::Sqrt(FMath::Square(Zone.Radius) - GapSquared);
			const double Distance = FMath::Max(0.0, (OnRay - Start).Size() - Depth);
			if (Distance < Best)
			{
				Best = Distance;
				Hit.Person = Person;
				Hit.Part = Zone.Part;
				Hit.Bone = FName(Zone.Bone);
				Hit.Distance = static_cast<float>(Distance);
				Hit.Location = Start + Direction * Distance;
			}
		}
	}
	return Best < TNumericLimits<double>::Max();
}

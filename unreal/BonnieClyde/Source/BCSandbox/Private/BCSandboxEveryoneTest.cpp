// Needs the real characters; it is left out while they are not in the source.
#if WITH_DEV_AUTOMATION_TESTS && __has_include("BCCharacter.h") && __has_include("BCNPCCharacter.h")

#include "BCCharacter.h"
#include "BCFall.h"
#include "BCCrowdSubsystem.h"
#include "BCNPCCharacter.h"
#include "BCPeopleSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

/**
 * "When I shot someone, nothing happened" (31 December). By key, one of each kind of person on the test map, from the hip at 1, 2 and 5 m and aimed at 1, 2, 5, 20 and 50 m: every one has to show the hit within a tenth of a second.
 * The log says for each who, how far, after how many milliseconds. A bullet that misses is fired again, three times at the most.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBCSandboxEveryoneTest, "BC.Sandbox.ShootEveryone", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
/** The same with passers-by of L_Grapevine who are only figures of the crowd when the trigger is pulled, without aiming first. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBCSandboxCrowdTest, "BC.Sandbox.ShootCrowd", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

namespace BCEveryone
{
	UWorld* World() { return AutomationCommon::GetAnyGameWorld(); }
	APlayerController* Player() { return World() ? World()->GetFirstPlayerController() : nullptr; }
	ABCCharacter* Mine() { return Player() ? Cast<ABCCharacter>(Player()->GetPawn()) : nullptr; }
	IBCCombatantInterface* Arms(const AActor* Person) { return Person ? Person->FindComponentByInterface<IBCCombatantInterface>() : nullptr; }
	void Key(const FKey& Which, bool bDown) { Player()->InputKey(FInputKeyEventArgs::CreateSimulated(Which, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f)); }
	void LookAt(const FVector& Point) { Player()->SetControlRotation((Point - Player()->PlayerCameraManager->GetCameraLocation()).Rotation()); }

	struct FState
	{
		double Started = -1.;
		TWeakObjectPtr<APawn> Target;
		int32 Figure = INDEX_NONE;
		FVector Aim = FVector::ZeroVector;
		/** When the clip went down by one, and when the person showed the hit. */
		double Fired = -1.;
		double Shown = -1.;
		int32 Clip = 0;
		float Before = 0.f;
		int32 Tries = 0;
		int32 Good = 0;
		int32 Bad = 0;
	};
	typedef TSharedRef<FState> FShared;

	struct FKind
	{
		const TCHAR* Name;
		EBCAIRole Role;
		EBCAIFaction Faction;
		const TCHAR* Look;
		bool bEssential;
		/** Damage they take: 0 is what missions give to people who must not die. */
		float Taken;
		bool bNoPhysics;
	};

	void Watch(const FShared& State)
	{
		IBCCombatantInterface* Body = Arms(State->Target.Get());
		State->Before = Body ? Body->GetHealth() : 0.f;
		if (Body)
		{
			Body->OnCombatAction().AddLambda([State](EBCCombatAction Action, FName, float, int32)
			{
				if (State->Shown < 0. && (Action == EBCCombatAction::HitReact || Action == EBCCombatAction::Death || Action == EBCCombatAction::KnockedOut || Action == EBCCombatAction::Down))
				{
					State->Shown = FPlatformTime::Seconds();
				}
			});
		}
	}

	void LookAtTarget(const FShared& State)
	{
		if (State->Shown < 0. && State->Target.IsValid())
		{
			LookAt(State->Target->GetActorLocation() + FVector(0.0, 0.0, 25.0));
		}
	}

	/** One after the other: start something, then wait until it is ready or the time is up. */
	struct FSteps
	{
		FAutomationTestBase& Test;
		FShared State;
		void operator()(double Limit, TFunction<void()> Start, TFunction<bool()> Ready = nullptr, const TCHAR* What = nullptr) const
		{
			FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShareable(new FFunctionLatentCommand([Test = &Test, State = State, Limit, Start, Ready, What]
			{
				const double Now = FPlatformTime::Seconds();
				if (State->Started < 0.)
				{
					State->Started = Now;
					if (Start) { Start(); }
				}
				const bool bReady = Ready && Ready();
				if (!bReady && Now - State->Started < Limit) { return false; }
				if (What && !bReady) { Test->AddError(FString::Printf(TEXT("Did not happen: %s"), What)); }
				State->Started = -1.;
				return true;
			})));
		}
	};
}

bool FBCSandboxEveryoneTest::RunTest(const FString&)
{
	using namespace BCEveryone;
	const FShared State = MakeShared<FState>();
	const FSteps Step{ *this, State };
	Step(0., [] { GEngine->Exec(World(), TEXT("Open /Game/Generated/Sandbox/L_Sandbox?listen?game=/Script/BCOnline.BCOnlineGameMode")); });
	Step(60., nullptr, [] { return World() && World()->GetName() == TEXT("L_Sandbox") && Mine() && Arms(Mine()) && Mine()->GetCharacterMovement()->IsMovingOnGround(); }, TEXT("standing on the test map"));
	Step(3., [] { Key(EKeys::RightMouseButton, true); }, [] { return Mine()->IsAimingNow() && !Arms(Mine())->IsHolstered(); }, TEXT("the gun in the hand"));

	static const FKind Kinds[] = {
		{ TEXT("man of the town"), EBCAIRole::Civilian, EBCAIFaction::Civilian, TEXT("man_town"), false, 1.f, false },
		{ TEXT("woman of the town"), EBCAIRole::Civilian, EBCAIFaction::Civilian, TEXT("woman_town"), false, 1.f, false },
		{ TEXT("clerk"), EBCAIRole::Clerk, EBCAIFaction::Civilian, TEXT("man_town"), false, 1.f, false },
		{ TEXT("guard"), EBCAIRole::Guard, EBCAIFaction::Guard, TEXT("guard"), false, 1.f, false },
		{ TEXT("policeman"), EBCAIRole::Police, EBCAIFaction::Police, TEXT("deputy"), false, 1.f, false },
		{ TEXT("gangster"), EBCAIRole::Gunman, EBCAIFaction::Criminal, TEXT("gangster"), false, 1.f, false },
		{ TEXT("somebody the story needs"), EBCAIRole::Civilian, EBCAIFaction::Civilian, TEXT("banker"), true, 1.f, false },
		{ TEXT("somebody who takes no damage"), EBCAIRole::Civilian, EBCAIFaction::Civilian, TEXT("man_town"), true, 0.f, false },
		{ TEXT("somebody without a physics asset"), EBCAIRole::Civilian, EBCAIFaction::Civilian, TEXT("man_town"), false, 1.f, true },
		{ TEXT("somebody whose body is not imported"), EBCAIRole::Civilian, EBCAIFaction::Civilian, TEXT("not_there_yet"), false, 1.f, false }
	};
	for (const FKind& Kind : Kinds)
	{
		// Below zero: from the hip, as most people shoot first.
		for (const float Way : { -100.f, -200.f, -500.f, 100.f, 200.f, 500.f, 2000.f, 5000.f })
		{
			const float Away = FMath::Abs(Way);
			const bool bHip = Way < 0.f;
			Step(0., [this, State, &Kind, Away, bHip]
			{
				Key(EKeys::RightMouseButton, !bHip);
				if (State->Target.IsValid()) { State->Target->Destroy(); }
				State->Shown = State->Fired = -1.;
				State->Tries = 0;
				Mine()->TeleportCharacter(FVector(-5000.f, -4000.f, 99.f), FRotator(0.f, 180.f, 0.f));
				Arms(Mine())->GiveWeapon(TEXT("revolver"), 60, true);
				FBCAISpawn Spawn;
				Spawn.Transform = FTransform(FRotator::ZeroRotator, FVector(-5000.f - Away, -4000.f, 0.f));
				Spawn.Role = Kind.Role;
				Spawn.Faction = Kind.Faction;
				Spawn.Look = Kind.Look;
				Spawn.bEssential = Kind.bEssential;
				Spawn.Id = TEXT("test_target");
				Spawn.Seed = 77;
				IBCAIService* People = IBCAIService::Get(World());
				State->Target = People ? People->SpawnNPC(Spawn) : nullptr;
				if (!State->Target.IsValid()) { AddError(TEXT("Nobody could be placed")); }
			});
			Step(4., nullptr, [State] { return Arms(State->Target.Get()) != nullptr; }, TEXT("somebody stands there"));
			Step(0.8, [State, &Kind]
			{
				if (IBCCombatantInterface* Body = Arms(State->Target.Get())) { Body->SetDamageTakenScale(TEXT("test"), Kind.Taken); }
				if (USkeletalMeshComponent* Mesh = Kind.bNoPhysics && State->Target.IsValid() ? State->Target->FindComponentByClass<USkeletalMeshComponent>() : nullptr) { Mesh->SetPhysicsAsset(nullptr); }
				Watch(State);
			});
			for (int32 Try = 0; Try < 3; ++Try)
			{
				Step(0.7, nullptr, [State] { LookAtTarget(State); return State->Shown >= 0.; });
				Step(0.6, [State]
				{
					if (State->Shown >= 0.) { return; }
					++State->Tries;
					State->Clip = Arms(Mine())->GetClip();
					State->Fired = -1.;
					Key(EKeys::LeftMouseButton, true);
				}, [State]
				{
					if (State->Fired < 0. && Arms(Mine())->GetClip() < State->Clip) { State->Fired = FPlatformTime::Seconds(); }
					return State->Shown >= 0.;
				});
				Step(0.05, [] { Key(EKeys::LeftMouseButton, false); });
			}
			Step(1.2, [this, State, &Kind, Away, bHip]
			{
				const IBCCombatantInterface* Body = Arms(State->Target.Get());
				const double Late = State->Shown < 0. ? -1. : State->Fired < 0. ? 0. : FMath::Max(0., State->Shown - State->Fired);
				const bool bHurt = Kind.Taken <= 0.f || (Body && (Body->GetHealth() < State->Before || Body->GetCondition() != EBCCondition::Able));
				// At arm's length the first bullet has to do it.
				const bool bGood = State->Shown >= 0. && Late < 0.1 && bHurt && (Away > 250.f || State->Tries <= 1);
				++(bGood ? State->Good : State->Bad);
				const FString Line = FString::Printf(TEXT("SHOOT %s at %.0f m %s: %s, %d shots, shown after %.0f ms, health %.0f to %.0f, %s"), Kind.Name, Away * 0.01f, bHip ? TEXT("from the hip") : TEXT("aimed"),
					bGood ? TEXT("yes") : State->Fired < 0. && State->Shown < 0. ? TEXT("NO, the gun did not fire") : TEXT("NO"), State->Tries, Late * 1000., State->Before, Body ? Body->GetHealth() : -1.f,
					Body ? *UEnum::GetValueAsString(Body->GetCondition()) : TEXT("gone"));
				if (bGood) { AddInfo(Line); } else { AddError(Line); }
			});
			Step(4., nullptr, [this, State, &Kind]
			{
				// Whoever is dead or out cold lies, and lies still.
				const IBCCombatantInterface* Body = Arms(State->Target.Get());
				const bool bLimp = Body && (Body->GetCondition() == EBCCondition::Dead || Body->GetCondition() == EBCCondition::KnockedOut);
				const USkeletalMeshComponent* Mesh = State->Target.IsValid() ? State->Target->FindComponentByClass<USkeletalMeshComponent>() : nullptr;
				if (!bLimp || !Mesh) { return true; }
				const double Hips = Mesh->GetBoneLocation(FName(TEXT("hips"))).Z - Mesh->GetBoneLocation(FName(TEXT("foot_l"))).Z;
				const bool bLies = Mesh->IsSimulatingPhysics() && FMath::Abs(Hips) < 45.0 && Mesh->GetPhysicsLinearVelocity(FName(TEXT("hips"))).Size() < 12.0;
				if (bLies) { AddInfo(FString::Printf(TEXT("SHOOT %s lies still, %.1f m from where they stood"), Kind.Name, BCFall::GetLast().Metres)); }
				return bLies;
			}, TEXT("whoever was shot dead lies still within 4 s"));
		}
	}
	Step(0., [this, State]
	{
		Key(EKeys::RightMouseButton, false);
		AddInfo(FString::Printf(TEXT("SHOOT %d good, %d bad"), State->Good, State->Bad));
	});
	return true;
}

bool FBCSandboxCrowdTest::RunTest(const FString&)
{
	using namespace BCEveryone;
	const FShared State = MakeShared<FState>();
	const FSteps Step{ *this, State };
	Step(0., [] { GEngine->Exec(World(), TEXT("Open /Game/Generated/Slice/L_Grapevine?listen?game=/Script/BCOnline.BCOnlineGameMode")); });
	Step(150., nullptr, [] { return World() && World()->GetName() == TEXT("L_Grapevine") && Mine() && Arms(Mine()) && Mine()->GetCharacterMovement()->IsMovingOnGround(); }, TEXT("standing in Grapevine"));
	Step(12., nullptr);
	Step(3., []
	{
		Arms(Mine())->GiveWeapon(TEXT("revolver"), 60, true);
		Key(EKeys::RightMouseButton, true);
	}, [] { return !Arms(Mine())->IsHolstered(); }, TEXT("the gun in the hand"));
	Step(0.3, [] { Key(EKeys::RightMouseButton, false); });
	// Six shots are wanted. A round without anybody in sight fires none and does not count, so there are more rounds than six.
	for (int32 Round = 0; Round < 12; ++Round)
	{
		// The nearest who is still a figure, with nothing between them and the camera. Closer than about 17 m everybody is real already, so it begins just behind that.
		Step(12., [State] { State->Figure = INDEX_NONE; }, [State, Round]
		{
			if (State->Good + State->Bad >= 6) { return true; }
			const UBCCrowdSubsystem* Crowd = World()->GetSubsystem<UBCCrowdSubsystem>();
			TArray<int32> Near;
			if (Crowd) { Crowd->FindNear(Mine()->GetActorLocation(), Round < 4 ? 2500.f : 4000.f, Near); }
			const FVector Eye = Player()->PlayerCameraManager->GetCameraLocation();
			double Closest = TNumericLimits<double>::Max();
			for (const int32 One : Near)
			{
				FVector Feet;
				FVector Going;
				FHitResult Wall;
				if (Crowd->GetMotion(One, Feet, Going) && FVector::Dist2D(Feet, Eye) > 600.0 && FVector::Dist2D(Feet, Eye) < Closest
					&& !World()->LineTraceSingleByChannel(Wall, Eye, Feet + FVector(0.0, 0.0, 120.0), ECC_Visibility, FCollisionQueryParams(NAME_None, false, Mine())))
				{
					State->Figure = One;
					Closest = FVector::Dist2D(Feet, Eye);
				}
			}
			return State->Figure != INDEX_NONE;
		});
		// The camera moves with the look, so twice.
		for (int32 Look = 0; Look < 2; ++Look)
		{
			Step(0.05, [State]
			{
				const UBCCrowdSubsystem* Crowd = World()->GetSubsystem<UBCCrowdSubsystem>();
				FVector Feet;
				FVector Going;
				if (Crowd && State->Figure != INDEX_NONE && Crowd->GetMotion(State->Figure, Feet, Going))
				{
					State->Aim = Feet + FVector(0.0, 0.0, 120.0) + Going * 0.06;
					LookAt(State->Aim);
				}
			});
		}
		Step(0.35, [State]
		{
			if (State->Figure == INDEX_NONE) { return; }
			State->Clip = Arms(Mine())->GetClip();
			Key(EKeys::LeftMouseButton, true);
		});
		Step(0.05, [] { Key(EKeys::LeftMouseButton, false); });
		Step(1.5, [this, State]
		{
			if (State->Figure == INDEX_NONE) { return; }
			// A third of a second after the bullet: what the next frame has healed again counts as nothing.
			const UBCPeopleSubsystem* People = World()->GetSubsystem<UBCPeopleSubsystem>();
			const ABCNPCCharacter* Real = People ? People->FindByPerson(State->Figure) : nullptr;
			const IBCCombatantInterface* Body = Arms(Real);
			const bool bGood = Body && (Body->GetHealth() < Body->GetMaxHealth() || Body->GetCondition() != EBCCondition::Able);
			++(bGood ? State->Good : State->Bad);
			AddInfo(FString::Printf(TEXT("SHOOT passer-by %d at %.0f m: %s, clip %d to %d, %s, health %.0f"), State->Figure, FVector::Dist(State->Aim, Mine()->GetActorLocation()) * 0.01, bGood ? TEXT("yes") : TEXT("NO"),
				State->Clip, Arms(Mine())->GetClip(), Real ? TEXT("became real") : TEXT("is still a figure"), Body ? Body->GetHealth() : -1.f));
		});
	}
	Step(0., [this, State]
	{
		// From the hip not every bullet hits.
		const int32 Shots = State->Good + State->Bad;
		if (Shots < 3) { AddError(FString::Printf(TEXT("SHOOT passers-by were in sight for only %d shots: too few to judge"), Shots)); }
		else if (State->Good * 3 < Shots) { AddError(FString::Printf(TEXT("SHOOT only %d of %d passers-by showed a hit"), State->Good, Shots)); }
	});
	return true;
}

#endif

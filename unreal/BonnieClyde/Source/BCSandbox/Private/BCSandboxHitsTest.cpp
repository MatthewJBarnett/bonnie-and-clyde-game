// Needs the real characters; it is left out while they are not in the source.
#if WITH_DEV_AUTOMATION_TESTS && __has_include("BCCharacter.h") && __has_include("BCNPCCharacter.h")

#include "BCCharacter.h"
#include "BCBrainComponent.h"
#include "BCNPCCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "EngineUtils.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Tests/AutomationCommon.h"
#include "UnrealClient.h"

/** Does it hurt: a man shot by keys at 8 m, a man hit with the fist, and an armed man who shoots back. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBCSandboxHitsTest, "BC.Sandbox.Hits", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

namespace BCHits
{
	UWorld* World() { return AutomationCommon::GetAnyGameWorld(); }
	APlayerController* Player() { return World() ? World()->GetFirstPlayerController() : nullptr; }
	ABCCharacter* Mine() { return Player() ? Cast<ABCCharacter>(Player()->GetPawn()) : nullptr; }
	IBCCombatantInterface* Arms(const AActor* Person) { return Person ? Person->FindComponentByInterface<IBCCombatantInterface>() : nullptr; }
	void Key(const FKey& Which, bool bDown) { Player()->InputKey(FInputKeyEventArgs::CreateSimulated(Which, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f)); }
	void LookAt(const AActor* Target, float Up)
	{
		if (!Target) { return; }
		// Twice, because the camera moves with the look.
		const FVector Eye = Player()->PlayerCameraManager->GetCameraLocation();
		Player()->SetControlRotation((Target->GetActorLocation() + FVector(0.f, 0.f, Up) - Eye).Rotation());
	}
	struct FState
	{
		double Started = -1.;
		TWeakObjectPtr<APawn> Target;
		float Before = 0.f;
		int32 Presses = 0;
	};
}

bool FBCSandboxHitsTest::RunTest(const FString&)
{
	using namespace BCHits;
	const TSharedRef<FState> State = MakeShared<FState>();
	const auto Step = [this, State](double Limit, TFunction<void()> Start, TFunction<bool()> Ready = nullptr, const TCHAR* What = nullptr)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State, Limit, Start, Ready, What]
		{
			const double Now = FPlatformTime::Seconds();
			if (State->Started < 0.) { State->Started = Now; if (Start) { Start(); } }
			const bool bReady = Ready && Ready();
			if (!bReady && Now - State->Started < Limit) { return false; }
			if (What) { AddInfo(FString::Printf(TEXT("HITS %s: %s after %.1f s"), What, bReady ? TEXT("yes") : TEXT("NO"), Now - State->Started)); if (!bReady) { AddError(FString::Printf(TEXT("Did not happen: %s"), What)); } }
			State->Started = -1.;
			return true;
		}));
	};
	const auto Tell = [this, State, Step](const FString& When)
	{
		Step(0., [this, State, When]
		{
			const IBCCombatantInterface* Theirs = Arms(State->Target.Get());
			const IBCCombatantInterface* Ours = Arms(Mine());
			AddInfo(FString::Printf(TEXT("HITS %s: they have health %.0f, condition %s, %.0f cm away; we have health %.0f, condition %s, clip %d"), *When,
				Theirs ? Theirs->GetHealth() : -1.f, Theirs ? *UEnum::GetValueAsString(Theirs->GetCondition()) : TEXT("gone"), State->Target.IsValid() ? State->Target->GetDistanceTo(Mine()) : -1.f,
				Ours ? Ours->GetHealth() : -1.f, Ours ? *UEnum::GetValueAsString(Ours->GetCondition()) : TEXT("gone"), Ours ? Ours->GetClip() : -1));
			for (TActorIterator<ABCCharacter> It(World()); It; ++It)
			{
				const IBCCombatantInterface* One = Arms(*It);
				const FVector Feet = It->GetActorLocation() - FVector(0.f, 0.f, It->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
				AddInfo(FString::Printf(TEXT("HITS .. %s%s: health %.0f, %s, ragdoll %d, downed %d, hips %.0f and head %.0f above its feet, at %s, equipped %s"), *It->GetLook().CastId.ToString(), *It == Mine() ? TEXT(" (us)") : TEXT(""),
					One ? One->GetHealth() : -1.f, One ? *UEnum::GetValueAsString(One->GetCondition()) : TEXT("?"), It->IsRagdoll(), It->IsDowned(), It->GetMesh()->GetBoneLocation(TEXT("hips")).Z - Feet.Z, It->GetMesh()->GetBoneLocation(TEXT("head")).Z - Feet.Z, *It->GetActorLocation().ToCompactString(), One ? *One->GetEquipped().ToString() : TEXT("?")));
			}
			if (const USkeletalMeshComponent* Body = Mine() ? Mine()->GetMesh() : nullptr)
			{
				const UPhysicsAsset* Asset = Body->GetPhysicsAsset();
				const int32 Root = Body->RootBodyData.BodyIndex;
				AddInfo(FString::Printf(TEXT("HITS .. our body: attached to %s, relative place %s, relative turn %s, %d physics bodies, the root one is %s, simulating %d"), *GetNameSafe(Body->GetAttachParent()), *Body->GetRelativeLocation().ToCompactString(), *Body->GetRelativeRotation().ToCompactString(),
					Body->Bodies.Num(), Asset && Asset->SkeletalBodySetups.IsValidIndex(Root) ? *Asset->SkeletalBodySetups[Root]->BoneName.ToString() : TEXT("none"), Body->IsAnySimulatingPhysics()));
			}
			if (const ABCNPCCharacter* Someone = Cast<ABCNPCCharacter>(State->Target.Get()))
			{
				AddInfo(FString::Printf(TEXT("HITS .. target: does %s, sees an enemy %d, weapon %s holstered %d aiming %d clip %d, facing %.2f to us"), *UEnum::GetValueAsString(Someone->GetBehavior()), Someone->GetBrain() ? Someone->GetBrain()->SeesEnemy() : -1,
					*Someone->GetWeaponId().ToString(), Theirs ? Theirs->IsHolstered() : -1, Theirs ? Theirs->IsAimingWeapon() : -1, Theirs ? Theirs->GetClip() : -1, FVector::DotProduct(Someone->GetActorForwardVector(), (Mine()->GetActorLocation() - Someone->GetActorLocation()).GetSafeNormal2D())));
			}
		});
	};
	const auto Shot = [Step](const TCHAR* Name) { Step(0.3, [Name] { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Hits_%s.png"), Name), false, false); }); };
	const auto Place = [this, State, Step](float Away, EBCAIRole Role, EBCAIFaction Faction, FName Weapon, bool bEnemy)
	{
		Step(0., [this, State, Away, Role, Faction, Weapon, bEnemy]
		{
			if (State->Target.IsValid()) { State->Target->Destroy(); }
			Mine()->TeleportCharacter(FVector(-5000.f, -4000.f, 99.f), FRotator(0.f, 180.f, 0.f));
			Player()->SetControlRotation(FRotator(-4.f, 180.f, 0.f));
			FBCAISpawn Spawn;
			Spawn.Transform = FTransform(FRotator::ZeroRotator, FVector(-5000.f - Away, -4000.f, 99.f));
			Spawn.Role = Role; Spawn.Faction = Faction; Spawn.Weapon = Weapon; Spawn.Bravery = 1.f; Spawn.Id = TEXT("test_target");
			if (bEnemy) { Spawn.Enemy = Mine(); Spawn.Skill = 0.8f; }
			IBCAIService* People = IBCAIService::Get(World());
			State->Target = People ? People->SpawnNPC(Spawn) : nullptr;
			if (!State->Target.IsValid()) { AddError(TEXT("Nobody could be placed")); }
		});
		Step(4., nullptr, [State] { return Arms(State->Target.Get()) != nullptr; }, TEXT("somebody stands there"));
		Step(0.6, nullptr);
	};

	Step(0., [] { GEngine->Exec(World(), TEXT("Open /Game/Generated/Sandbox/L_Sandbox?listen?game=/Script/BCOnline.BCOnlineGameMode")); });
	Step(60., nullptr, [] { return World() && World()->GetName() == TEXT("L_Sandbox") && Mine() && Arms(Mine()) && Mine()->GetCharacterMovement()->IsMovingOnGround(); }, TEXT("standing on the test map"));
	Step(3., [] { GEngine->Exec(World(), TEXT("DisableAllScreenMessages")); });

	const auto Gunman = [Step, State, Place, Tell, Shot]
	{
		// 3. Somebody shoots back.
		Place(1200.f, EBCAIRole::Gunman, EBCAIFaction::Criminal, TEXT("revolver"), true);
		Tell(TEXT("before the gunman shoots"));
		// Counted from here: a partner may end the fight while we look on.
		Step(0., [State] { State->Before = Arms(Mine())->GetHealth(); });
		for (int32 Look = 0; Look < 4; ++Look) { Step(1., nullptr); Tell(FString::Printf(TEXT("gunman after %d s"), Look + 1)); }
		Step(15., nullptr, [State] { return Arms(Mine())->GetHealth() < State->Before; }, TEXT("the gunman hits us"));
		Shot(TEXT("Gunman"));
		Tell(TEXT("after the first hit"));
		Step(12., nullptr, [] { return Arms(Mine())->GetCondition() != EBCCondition::Able; });
		Tell(TEXT("at the end"));
		Shot(TEXT("End"));
	};
	// Before anybody is hurt: -BCGunmanFirst
	const bool bGunmanFirst = FParse::Param(FCommandLine::Get(), TEXT("BCGunmanFirst"));
	if (bGunmanFirst) { Gunman(); return true; }

	// 1. A shot.
	Place(800.f, EBCAIRole::Gunman, EBCAIFaction::Criminal, TEXT("none"), false);
	Tell(TEXT("before the shots"));
	Step(3., [] { Key(EKeys::RightMouseButton, true); }, [] { return Mine()->IsAimingNow() && !Arms(Mine())->IsHolstered(); }, TEXT("aiming"));
	for (int32 Round = 0; Round < 5; ++Round)
	{
		Step(0.5, [State] { LookAt(State->Target.Get(), 25.f); });
		Step(0.1, [State] { LookAt(State->Target.Get(), 25.f); State->Before = Arms(State->Target.Get()) ? Arms(State->Target.Get())->GetHealth() : 0.f; });
		Step(0.6, [] { Key(EKeys::LeftMouseButton, true); });
		Step(0.1, [] { Key(EKeys::LeftMouseButton, false); });
		Tell(FString::Printf(TEXT("after shot %d"), Round + 1));
		if (Round == 1) { Shot(TEXT("Shooting")); }
	}
	Step(3., nullptr, [State] { const IBCCombatantInterface* Theirs = Arms(State->Target.Get()); return !Theirs || Theirs->GetHealth() < 60.f || Theirs->GetCondition() != EBCCondition::Able; }, TEXT("the shots hurt"));
	Step(1.5, [] { Key(EKeys::RightMouseButton, false); });
	Shot(TEXT("Shot"));
	Step(0.15, [] { Key(EKeys::H, true); });
	Step(2., [] { Key(EKeys::H, false); }, [] { return Arms(Mine())->IsHolstered(); }, TEXT("gun away"));

	// 2. The fist.
	Place(110.f, EBCAIRole::Civilian, EBCAIFaction::Civilian, TEXT("none"), false);
	Tell(TEXT("before the blows"));
	for (int32 Blow = 0; Blow < 4; ++Blow)
	{
		Step(0.15, [State] { LookAt(State->Target.Get(), 25.f); Key(EKeys::F, true); });
		Step(1.1, [] { Key(EKeys::F, false); });
		Tell(FString::Printf(TEXT("after blow %d"), Blow + 1));
		if (Blow == 0) { Shot(TEXT("Blow")); }
	}
	Step(0.5, nullptr, [State] { const IBCCombatantInterface* Theirs = Arms(State->Target.Get()); return Theirs && (Theirs->GetHealth() < 100.f || Theirs->GetCondition() != EBCCondition::Able); }, TEXT("the blows hurt"));

	if (!bGunmanFirst) { Gunman(); }
	return true;
}

#endif

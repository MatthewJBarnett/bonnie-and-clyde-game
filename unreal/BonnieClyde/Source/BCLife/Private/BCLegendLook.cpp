#include "BCLegendLook.h"

#include "BCGameFramework.h"
#include "BCStandInBody.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCUIInterface.h"

namespace
{
	const FName LookSource(TEXT("legend_look"));
	/** The place may be a mile away: it is loaded behind the black. */
	constexpr float LoadSeconds = 2.6f;
	constexpr float ViewSeconds = 7.f;
}

ABCLegendLookScene::ABCLegendLookScene()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
}

bool ABCLegendLookScene::MayGoOn() const
{
	const IBCPlayerInterface* Controls = Cast<IBCPlayerInterface>(Viewer);
	const APawn* Person = Controls ? Controls->GetPlayerCharacter() : Viewer ? ToRawPtr(Viewer->GetPawn()) : nullptr;
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	return Person && (!Law || Law->GetHeat(Viewer->PlayerState) < 1.f) && (StoodAt.IsZero() || FVector::DistSquared(Person->GetActorLocation(), StoodAt) < FMath::Square(150.0));
}

void ABCLegendLookScene::Begin(APlayerController* Player, const FBCLegendLook& What, const TArray<FString>& Lines)
{
	Viewer = Player;
	Scene = What;
	Said = Lines;
	if (!MayGoOn() || Scene.Views.IsEmpty())
	{
		Destroy();
		return;
	}
	IBCPlayerInterface* Controls = Cast<IBCPlayerInterface>(Player);
	const APawn* Person = Controls ? Controls->GetPlayerCharacter() : ToRawPtr(Player->GetPawn());
	StoodAt = Person->GetActorLocation();
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.ObjectFlags |= RF_Transient;
	Camera = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, Params);
	if (!Camera)
	{
		Destroy();
		return;
	}
	Camera->GetCameraComponent()->SetFieldOfView(58.f);
	Camera->GetCameraComponent()->bConstrainAspectRatio = false;
	Camera->GetCameraComponent()->PostProcessSettings.bOverride_VignetteIntensity = true;
	Camera->GetCameraComponent()->PostProcessSettings.VignetteIntensity = 0.9f;
	if (Controls)
	{
		Controls->SetInputBlocked(LookSource, true);
		Controls->SetCameraOverride(Camera, 0.f);
	}
	else
	{
		Player->SetViewTarget(Camera);
	}
	if (UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Player))
	{
		Screen->ClosePage(EBCUIPage::None);
		Screen->SetHudHidden(LookSource, true, true);
		Screen->SetFade(1.f, 0.f);
		Screen->ShowTitleCard(TEXT("One Last Look"), FString(), 2.4f);
	}
	// The camera stands there already, so that the place around it is brought in.
	Show(0);
	Left = LoadSeconds + ViewSeconds;
}

void ABCLegendLookScene::ClearFigures()
{
	for (ACharacter* Figure : Figures)
	{
		if (IsValid(Figure))
		{
			Figure->Destroy();
		}
	}
	Figures.Reset();
}

void ABCLegendLookScene::Show(int32 Index)
{
	Current = Index;
	Left = ViewSeconds;
	ClearFigures();
	const FBCLegendView& View = Scene.Views[Index];
	FVector Middle = FVector::ZeroVector;
	for (const FVector_NetQuantize& Where : View.Crew)
	{
		Middle += Where;
	}
	Middle = View.Crew.Num() > 0 ? Middle / View.Crew.Num() : FVector(View.Eye) + FVector(100.0, 0.0, 0.0);
	const FVector Eye = View.Eye;
	Camera->SetActorLocationAndRotation(Eye, (Middle + FVector(0.0, 0.0, 35.0) - Eye).Rotation());
	static const FLinearColor Hats[] = { FLinearColor(0.05f, 0.05f, 0.06f), FLinearColor(0.35f, 0.08f, 0.07f), FLinearColor(0.12f, 0.2f, 0.12f), FLinearColor(0.3f, 0.24f, 0.12f), FLinearColor(0.08f, 0.12f, 0.25f), FLinearColor(0.3f, 0.3f, 0.3f) };
	for (int32 Person = 0; Person < View.Crew.Num() && Person < 6; ++Person)
	{
		const FTransform Where(FRotator(0.0, (Eye - FVector(View.Crew[Person])).Rotation().Yaw, 0.0), View.Crew[Person]);
		ACharacter* Figure = GetWorld()->SpawnActorDeferred<ACharacter>(ACharacter::StaticClass(), Where, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Figure)
		{
			continue;
		}
		// A picture, not a person: it must not reach the other players, block anybody or fall.
		Figure->SetReplicates(false);
		Figure->AutoPossessAI = EAutoPossessAI::Disabled;
		Figure->FinishSpawning(Where);
		Figure->SetActorEnableCollision(false);
		Figure->GetCharacterMovement()->DisableMovement();
		Figure->GetCharacterMovement()->GravityScale = 0.f;
		UBCStandInBody::Show(Figure, Hats[Person % UE_ARRAY_COUNT(Hats)]);
		Figures.Add(Figure);
	}
	if (UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Viewer))
	{
		if (Index > 0)
		{
			Screen->SetFade(0.f, 0.35f);
			Screen->ShowSubtitle(View.Who, Said.IsValidIndex(Index) ? Said[Index] : FString(), ViewSeconds - 0.6f);
		}
	}
}

void ABCLegendLookScene::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bOver || !Camera)
	{
		return;
	}
	if (!MayGoOn())
	{
		Finish();
		return;
	}
	if (IBCPlayerInterface* Controls = Cast<IBCPlayerInterface>(Viewer))
	{
		// Said again in every frame: what is not said again is let go by the controller.
		Controls->SetInputBlocked(LookSource, true);
	}
	const float Before = Left;
	Left -= DeltaSeconds;
	UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Viewer);
	if (Screen)
	{
		// Every frame, see UBCUIServiceBase::SetHudHidden.
		Screen->SetHudHidden(LookSource, true, true);
	}
	if (Current == 0 && Before > ViewSeconds && Left <= ViewSeconds && Screen)
	{
		Screen->SetFade(0.f, 0.8f);
		Screen->ShowSubtitle(Scene.Views[0].Who, Said.Num() > 0 ? Said[0] : FString(), ViewSeconds - 0.6f);
	}
	if (Before > 0.35f && Left <= 0.35f && Screen)
	{
		Screen->SetFade(1.f, 0.3f);
	}
	// A slow breath, as somebody has who tries not to be noticed.
	Camera->AddActorLocalOffset(FVector(0.0, 0.0, FMath::Sin(GetWorld()->GetTimeSeconds() * 1.7) * 0.04));
	if (Left <= 0.f)
	{
		if (Scene.Views.IsValidIndex(Current + 1))
		{
			Show(Current + 1);
		}
		else
		{
			Finish();
		}
	}
}

void ABCLegendLookScene::Finish()
{
	if (!bOver)
	{
		bOver = true;
		Destroy();
	}
}

void ABCLegendLookScene::EndPlay(const EEndPlayReason::Type Reason)
{
	ClearFigures();
	if (IsValid(Viewer) && Camera)
	{
		if (IBCPlayerInterface* Controls = Cast<IBCPlayerInterface>(Viewer))
		{
			Controls->SetCameraOverride(nullptr, 0.f);
			Controls->SetInputBlocked(LookSource, false);
		}
		else if (APawn* Pawn = Viewer->GetPawn())
		{
			Viewer->SetViewTarget(Pawn);
		}
		if (UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Viewer))
		{
			Screen->SetHudHidden(LookSource, false, false);
			Screen->ClearSubtitles();
			Screen->SetFade(0.f, 0.5f);
		}
	}
	if (IsValid(Camera))
	{
		Camera->Destroy();
	}
	Super::EndPlay(Reason);
}

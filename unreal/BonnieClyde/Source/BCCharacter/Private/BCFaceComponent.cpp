#include "BCFaceComponent.h"

#include "BCAppearanceComponent.h"
#include "BCCharacter.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace
{
	const FName MorphNames[] = { TEXT("blink"), TEXT("smile"), TEXT("frown"), TEXT("brow_up"), TEXT("brow_down"), TEXT("eyes_wide"), TEXT("jaw_open"), TEXT("lips_round"), TEXT("lips_wide") };
}

UBCFaceComponent::UBCFaceComponent()
{
	static_assert(UE_ARRAY_COUNT(MorphNames) == Count, "One name for each morph");
	PrimaryComponentTick.bCanEverTick = true;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Values[Index] = 0.f;
		Sent[Index] = -1.f;
	}
}

void UBCFaceComponent::Speak(float Seconds)
{
	Lips.Murmur(Seconds);
}

void UBCFaceComponent::SetVoiceLevel(float Level)
{
	Lips.SetLevel(Level);
}

void UBCFaceComponent::SpeakLine(const FString& Line, float Seconds)
{
	Lips.Say(Line, Seconds);
}

void UBCFaceComponent::Talk(float DeltaTime, float (&Goal)[Count])
{
	SpeakClock += DeltaTime;
	if (!Lips.Tick(DeltaTime, Habit))
	{
		return;
	}
	Goal[JawOpen] += Lips.Open;
	Goal[LipsRound] += Lips.Round;
	Goal[LipsWide] += Lips.Wide;
	// Nobody talks with the mouth alone: brows mark what matters, a smile gives way to the words.
	Goal[BrowUp] += 0.35f * FMath::Max(0.f, FMath::PerlinNoise1D(SpeakClock * 0.9f + Habit * 5.f));
	Goal[Smile] *= 1.f - 0.4f * Lips.Open;
}

void UBCFaceComponent::GetExpression(EBCEmotion Emotion, float (&Out)[Count]) const
{
	for (float& Value : Out)
	{
		Value = 0.f;
	}
	switch (Emotion)
	{
	case EBCEmotion::Happy: Out[Smile] = 0.75f; Out[Blink] = 0.12f; Out[BrowUp] = 0.15f; break;
	case EBCEmotion::Angry: Out[BrowDown] = 0.9f; Out[Frown] = 0.45f; Out[LipsWide] = 0.2f; break;
	case EBCEmotion::Afraid: Out[BrowUp] = 0.8f; Out[EyesWide] = 0.7f; Out[JawOpen] = 0.18f; break;
	case EBCEmotion::Pain: Out[BrowDown] = 0.8f; Out[Blink] = 0.5f; Out[LipsWide] = 0.7f; Out[JawOpen] = 0.22f; break;
	case EBCEmotion::Sad: Out[BrowUp] = 0.45f; Out[Frown] = 0.65f; Out[Blink] = 0.18f; break;
	case EBCEmotion::Determined: Out[BrowDown] = 0.45f; Out[Frown] = 0.12f; break;
	case EBCEmotion::Surprised: Out[BrowUp] = 1.f; Out[EyesWide] = 0.85f; Out[JawOpen] = 0.35f; break;
	default: break;
	}
}

void UBCFaceComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ABCCharacter* Person = Cast<ABCCharacter>(GetOwner());
	USkeletalMeshComponent* Mesh = Person ? Person->GetAppearance()->GetFaceMesh() : nullptr;
	if (!Mesh || GetNetMode() == NM_DedicatedServer || !Mesh->WasRecentlyRendered(0.3f))
	{
		// Unseen, but the line goes on.
		Lips.Tick(DeltaTime, FMath::Max(0.f, Habit));
		return;
	}
	if (Habit < 0.f)
	{
		Habit = FMath::FRand();
		NextBlink = FMath::FRandRange(0.5f, 5.f);
	}

	// A face is a few pixels wide beyond 25 m: often enough is ten times a second.
	const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
	const bool bFar = Viewer && Viewer->PlayerCameraManager && FVector::DistSquared(Viewer->PlayerCameraManager->GetCameraLocation(), Mesh->GetComponentLocation()) > FMath::Square(2500.0);
	SetComponentTickInterval(bFar ? 0.1f : 0.f);

	if (LastMesh.Get() != Mesh)
	{
		LastMesh = Mesh;
		for (float& Value : Sent)
		{
			Value = -1.f;
		}
	}

	const bool bDead = Person->GetCondition() == EBCCondition::Dead;
	const bool bAsleep = Person->GetCondition() == EBCCondition::KnockedOut;
	float Goal[Count];
	EBCEmotion Emotion = Person->GetEmotion();
	if (Emotion == EBCEmotion::Neutral && Person->IsAimingNow())
	{
		Emotion = EBCEmotion::Determined;
	}
	GetExpression(bDead || bAsleep ? EBCEmotion::Neutral : Emotion, Goal);
	if (bAsleep)
	{
		Goal[Blink] = 1.f;
	}
	else if (bDead)
	{
		Goal[Blink] = 0.4f;
		Goal[JawOpen] = 0.15f;
	}
	else
	{
		// No face is quite still or quite even.
		const float Now = static_cast<float>(GetWorld()->GetTimeSeconds());
		Goal[BrowUp] += 0.06f * FMath::Max(0.f, FMath::PerlinNoise1D(Now * 0.31f + Habit * 71.f));
		Goal[Smile] += 0.05f * FMath::Max(0.f, FMath::PerlinNoise1D(Now * 0.17f + Habit * 37.f));
		Goal[Frown] += 0.05f * FMath::Max(0.f, FMath::PerlinNoise1D(Now * 0.23f + Habit * 53.f));
	}

	if (Lips.IsSpeaking() && !bDead && !bAsleep)
	{
		Talk(DeltaTime, Goal);
	}

	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Rate = Index >= JawOpen ? 22.f : 6.f;
		Values[Index] = FMath::FInterpTo(Values[Index], FMath::Clamp(Goal[Index], 0.f, 1.f), DeltaTime, Rate);
	}

	// Blinking: down in 60 ms, up in 130
	float Lid = 0.f;
	if (!bDead && !bAsleep)
	{
		NextBlink -= DeltaTime;
		if (NextBlink <= 0.f)
		{
			// Now and then twice in a row; rarely over the sights of a gun.
			NextBlink = FMath::FRand() < 0.12f ? 0.28f : Person->IsAimingNow() ? FMath::FRandRange(4.f, 9.f) : Lips.IsSpeaking() ? FMath::FRandRange(1.2f, 4.f) : FMath::FRandRange(1.8f, 6.f);
			BlinkTime = 0.f;
		}
		if (BlinkTime >= 0.f)
		{
			BlinkTime += DeltaTime;
			Lid = BlinkTime < 0.06f ? BlinkTime / 0.06f : 1.f - (BlinkTime - 0.06f) / 0.13f;
			if (BlinkTime > 0.19f)
			{
				BlinkTime = -1.f;
				Lid = 0.f;
			}
		}
		NextGlance -= DeltaTime;
		if (NextGlance <= 0.f)
		{
			NextGlance = FMath::FRandRange(0.35f, 2.2f);
			const float Size = Person->IsAimingNow() ? 0.6f : 4.f;
			const FVector2D NewGoal(FMath::FRandRange(-Size, Size), FMath::FRandRange(-Size, Size) * 0.5f);
			if (FVector2D::Distance(NewGoal, EyeGoal) > 5.5 && BlinkTime < 0.f && FMath::FRand() < 0.5f)
			{
				// A wide glance often comes with a blink.
				BlinkTime = 0.f;
			}
			EyeGoal = NewGoal;
		}
		EyeOffset = FMath::Vector2DInterpTo(EyeOffset, EyeGoal, DeltaTime, 40.f);
	}

	// The lids go along with the eyes: down with a look at the ground, up with one at the sky.
	const float LookDown = FMath::Clamp(static_cast<float>(-EyeOffset.Y) * 0.03f, 0.f, 0.25f);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Value = Index == Blink ? FMath::Max(Values[Index] + LookDown * (1.f - Values[Index]), FMath::Clamp(Lid, 0.f, 1.f)) : Values[Index];
		if (!FMath::IsNearlyEqual(Value, Sent[Index], 0.004f))
		{
			Sent[Index] = Value;
			for (USkeletalMeshComponent* Part : Person->GetAppearance()->GetFaceParts())
			{
				if (Part)
				{
					Part->SetMorphTarget(MorphNames[Index], Value);
				}
			}
		}
	}
}

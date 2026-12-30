#include "BCFaceComponent.h"

#include "BCAppearanceComponent.h"
#include "BCCharacter.h"
#include "Components/SkeletalMeshComponent.h"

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
	SpeakLeft = FMath::Clamp(Seconds, 0.f, 60.f);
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
		return;
	}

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

	if (SpeakLeft > 0.f && !bDead && !bAsleep)
	{
		SpeakLeft -= DeltaTime;
		SpeakClock += DeltaTime;
		// Syllables at about four a second, with uneven loudness and the lips changing shape more slowly.
		const float Syllable = FMath::Max(0.f, FMath::Sin(SpeakClock * 25.f)) * (0.55f + 0.45f * FMath::PerlinNoise1D(SpeakClock * 2.3f));
		const float Shape = FMath::PerlinNoise1D(SpeakClock * 3.1f + 40.f);
		Goal[JawOpen] += 0.5f * Syllable;
		Goal[LipsRound] += FMath::Max(0.f, Shape) * 0.6f;
		Goal[LipsWide] += FMath::Max(0.f, -Shape) * 0.5f;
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
			NextBlink = FMath::FRandRange(1.8f, 6.f);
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
			EyeGoal = FVector2D(FMath::FRandRange(-Size, Size), FMath::FRandRange(-Size, Size) * 0.5f);
		}
		EyeOffset = FMath::Vector2DInterpTo(EyeOffset, EyeGoal, DeltaTime, 40.f);
	}

	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Value = Index == Blink ? FMath::Max(Values[Index], FMath::Clamp(Lid, 0.f, 1.f)) : Values[Index];
		if (!FMath::IsNearlyEqual(Value, Sent[Index], 0.004f))
		{
			Sent[Index] = Value;
			Mesh->SetMorphTarget(MorphNames[Index], Value);
		}
	}
}

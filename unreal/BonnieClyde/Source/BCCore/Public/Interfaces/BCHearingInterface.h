#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameStateBase.h"
#include "UObject/Interface.h"
#include "BCHearingInterface.generated.h"

class APlayerState;

/**
 * Ears. A shot beside the head, a blast or a whistle leaves them ringing for seconds, at most for a minute, and always passes. Nothing on the screen says so.
 * Whoever lets a person hear something asks here first. Rules and numbers: docs/unreal/film-and-hearing.md.
 */

namespace BCHearing
{
	/** Seconds from stone deaf to well again. Nothing takes longer. */
	constexpr float LongestSeconds = 55.f;
	/** From here on ordinary speech across a room is lost. */
	constexpr float Deaf = 0.5f;

	/** 0 hears everything, 1 hears nothing. ClearAt: the time at which the ears are well again. The same on every machine, without sending anything meanwhile. */
	inline float LevelAt(double ClearAt, double Now)
	{
		const float Left = static_cast<float>(FMath::Clamp((ClearAt - Now) / LongestSeconds, 0.0, 1.0));
		return FMath::Pow(Left, 0.625f);
	}

	/** Seconds it takes from this level until all is well. */
	inline float SecondsFrom(float Level)
	{
		return LongestSeconds * FMath::Pow(FMath::Clamp(Level, 0.f, 1.f), 1.6f);
	}

	/**
	 * What ringing ears catch of a line: "Look out, the back door!" becomes "...out, the ba... d...". Whole below 0.15, only dots from 0.95.
	 * The same line at the same level breaks in the same way.
	 */
	inline FString Broken(const FString& Line, float Level)
	{
		if (Level < 0.15f || Line.IsEmpty())
		{
			return Line;
		}
		if (Level >= 0.95f)
		{
			return TEXT("...");
		}
		const float Lost = FMath::Clamp((Level - 0.05f) / 0.9f, 0.f, 1.f);
		TArray<FString> Words;
		Line.ParseIntoArray(Words, TEXT(" "));
		uint32 Seed = 2166136261u;
		FString Out;
		bool bGap = false;
		for (const FString& Word : Words)
		{
			for (const TCHAR Letter : Word)
			{
				Seed = (Seed ^ static_cast<uint32>(Letter)) * 16777619u;
			}
			const float Roll = static_cast<float>((Seed >> 8) % 1000u) / 1000.f;
			if (Roll < Lost * 0.8f)
			{
				bGap = true;
				continue;
			}
			// The beginning of a word is heard, its end is not.
			const bool bCut = Roll < Lost && Word.Len() > 3;
			if (bGap)
			{
				Out += TEXT("...");
			}
			else if (!Out.IsEmpty())
			{
				Out += TEXT(" ");
			}
			Out += bCut ? Word.Left(1 + Word.Len() / 3) : Word;
			bGap = bCut;
		}
		return Out.IsEmpty() ? FString(TEXT("...")) : bGap ? Out + TEXT("...") : Out;
	}
}

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCHearingInterface : public UInterface
{
	GENERATED_BODY()
};

/** On the game state, implemented by BCCharacter. */
class IBCHearingInterface
{
	GENERATED_BODY()

public:
	/** Null before the world has started: then everybody hears well. */
	static IBCHearingInterface* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const AGameStateBase* State = World ? World->GetGameState() : nullptr;
		return State ? Cast<IBCHearingInterface>(State->FindComponentByInterface(UBCHearingInterface::StaticClass())) : nullptr;
	}

	// ---- Any machine for players, the server for everybody else, who are 0 on guests
	/** 0 hears everything to 1 hears nothing, with whatever is in the ears or held over them. */
	virtual float GetDeafness(const AActor* Person) const = 0;
	/** Only what the noise has done: how loud it rings. */
	virtual float GetRinging(const AActor* Person) const = 0;
	/** This player has cotton in the ears. */
	virtual bool HasCotton(const APlayerState* Player) const = 0;

	// ---- Server
	/** False when somebody is too deaf for speech, steps, horns and shots further off. A noise does not deafen for itself: the one that happens in this very moment is heard. */
	virtual bool CanHear(const AActor* Person) const = 0;
	/**
	 * A noise that is not a shot of BCCombat, an explosion or a train whistle: those arrive by themselves. Decibels: the peak one metre away, a revolver has 155.
	 * bBlast: falls off faster, as blasts do.
	 */
	virtual void Bang(const FVector& At, float Decibels, AActor* By, bool bBlast) = 0;
	/** Stuffs cotton into the ears or takes it out. Returns whether it is in now. */
	virtual bool ToggleCotton(APlayerState* Player) = 0;
};

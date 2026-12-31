#include "BCLipSync.h"

void FBCLipSync::Say(const FString& Line, float Seconds)
{
	Left = FMath::Clamp(Seconds, 0.f, 60.f);
	Mouths.Reset();
	At = 0;
	LineTime = 0.f;
	LevelAge = 10.f;

	// Letters stand for sounds well enough at the distance of a camera: vowels open, o and w round, e and i wide, m b p shut the lips.
	float Time = 0.f;
	const int32 Letters = FMath::Min(Line.Len(), 600);
	for (int32 Index = 0; Index < Letters; ++Index)
	{
		FMouth Mouth;
		Mouth.Time = Time;
		float Length = 1.f;
		switch (FChar::ToLower(Line[Index]))
		{
		case TEXT('a'): Mouth.Open = 0.62f; Mouth.Wide = 0.15f; Length = 1.7f; break;
		case TEXT('e'): Mouth.Open = 0.36f; Mouth.Wide = 0.45f; Length = 1.4f; break;
		case TEXT('i'): case TEXT('y'): Mouth.Open = 0.24f; Mouth.Wide = 0.6f; Length = 1.3f; break;
		case TEXT('o'): Mouth.Open = 0.48f; Mouth.Round = 0.65f; Length = 1.6f; break;
		case TEXT('u'): case TEXT('w'): Mouth.Open = 0.24f; Mouth.Round = 0.8f; Length = 1.3f; break;
		case TEXT('m'): case TEXT('b'): case TEXT('p'): break;
		case TEXT('f'): case TEXT('v'): Mouth.Open = 0.06f; Mouth.Wide = 0.2f; break;
		case TEXT(' '): Mouth.Open = 0.08f; Length = 0.7f; break;
		case TEXT(','): case TEXT(';'): case TEXT(':'): Length = 3.f; break;
		case TEXT('.'): case TEXT('!'): case TEXT('?'): Length = 4.5f; break;
		case TEXT('\''): case TEXT('"'): case TEXT('h'): continue;
		default: Mouth.Open = 0.16f; Mouth.Wide = 0.12f; Length = 0.8f; break;
		}
		Time += Length;
		Mouths.Add(Mouth);
	}
	if (Time > 0.f)
	{
		const float Scale = Left / Time;
		for (FMouth& Mouth : Mouths)
		{
			Mouth.Time *= Scale;
		}
	}
}

void FBCLipSync::Murmur(float Seconds)
{
	const float New = FMath::Clamp(Seconds, 0.f, 60.f);
	if (Left <= 0.f || New > Left + 0.5f)
	{
		// Somebody new, not a report that it still goes on
		Mouths.Reset();
	}
	Left = FMath::Max(Left, New);
}

void FBCLipSync::SetLevel(float NewLevel)
{
	Level = FMath::Clamp(NewLevel, 0.f, 1.f);
	LevelAge = 0.f;
}

bool FBCLipSync::Tick(float DeltaTime, float Habit)
{
	if (Left <= 0.f)
	{
		Open = Round = Wide = 0.f;
		return false;
	}
	Left -= DeltaTime;
	Clock += DeltaTime;
	LineTime += DeltaTime;
	LevelAge += DeltaTime;
	if (Mouths.Num() > 0)
	{
		while (At + 1 < Mouths.Num() && Mouths[At + 1].Time <= LineTime)
		{
			++At;
		}
		// Words of weight are said with a wider mouth.
		const float Stress = 0.85f + 0.35f * FMath::PerlinNoise1D(LineTime * 1.6f + Habit * 13.f);
		Open = Mouths[At].Open * Stress;
		Round = Mouths[At].Round;
		Wide = Mouths[At].Wide;
	}
	else
	{
		// Only the length is known: syllables at about four and a half a second, uneven, in phrases with a breath between them.
		const float Phrase = FMath::SmoothStep(-0.55f, -0.25f, FMath::PerlinNoise1D(Clock * 0.55f + Habit * 9.f));
		const float Shape = FMath::PerlinNoise1D(Clock * 3.1f + 40.f);
		Open = 0.62f * Phrase * FMath::Max(0.f, FMath::Sin(Clock * 28.f + 3.f * FMath::PerlinNoise1D(Clock * 1.7f))) * (0.6f + 0.4f * FMath::PerlinNoise1D(Clock * 2.3f));
		Round = FMath::Max(0.f, Shape) * 0.7f * Phrase;
		Wide = FMath::Max(0.f, -Shape) * 0.6f * Phrase;
	}
	if (LevelAge < 0.25f)
	{
		// The real voice knows better how far the mouth opens. The letters still say in which shape.
		Open = Level * (0.45f + 0.55f * FMath::Clamp(Open * 1.6f, 0.f, 1.f));
		if (Level < 0.04f)
		{
			Round = Wide = 0.f;
		}
	}
	return true;
}

#include "BCDarkroom.h"

#include "Math/RandomStream.h"

namespace BCDarkroom
{
	/** Mean over what each new point covers: a picture made smaller this way is also sharper and cleaner. */
	static TArray<uint8> Resize(const TArray<uint8>& From, int32 Wide, int32 High, int32 NewWide, int32 NewHigh)
	{
		TArray<uint8> Out;
		Out.SetNumUninitialized(NewWide * NewHigh);
		for (int32 Y = 0; Y < NewHigh; ++Y)
		{
			const int32 Top = static_cast<int32>(static_cast<int64>(Y) * High / NewHigh);
			const int32 Bottom = FMath::Max(Top + 1, static_cast<int32>(static_cast<int64>(Y + 1) * High / NewHigh));
			for (int32 X = 0; X < NewWide; ++X)
			{
				const int32 Left = static_cast<int32>(static_cast<int64>(X) * Wide / NewWide);
				const int32 Right = FMath::Max(Left + 1, static_cast<int32>(static_cast<int64>(X + 1) * Wide / NewWide));
				int32 Sum = 0;
				for (int32 V = Top; V < Bottom; ++V)
				{
					for (int32 U = Left; U < Right; ++U)
					{
						Sum += From[V * Wide + U];
					}
				}
				Out[Y * NewWide + X] = static_cast<uint8>(Sum / ((Bottom - Top) * (Right - Left)));
			}
		}
		return Out;
	}

	/** A box, run over rows and columns twice: near enough to a lens. The cost does not depend on the radius. */
	static void Blur(TArray<float>& Values, int32 Wide, int32 High, int32 Radius)
	{
		if (Radius < 1)
		{
			return;
		}
		TArray<float> Line;
		Line.SetNumUninitialized(FMath::Max(Wide, High));
		const auto Run = [&](int32 Start, int32 Step, int32 Count)
		{
			float Sum = 0.f;
			for (int32 At = -Radius; At <= Radius; ++At)
			{
				Sum += Values[Start + Step * FMath::Clamp(At, 0, Count - 1)];
			}
			for (int32 At = 0; At < Count; ++At)
			{
				Line[At] = Sum / static_cast<float>(2 * Radius + 1);
				Sum += Values[Start + Step * FMath::Min(At + Radius + 1, Count - 1)] - Values[Start + Step * FMath::Max(At - Radius, 0)];
			}
			for (int32 At = 0; At < Count; ++At)
			{
				Values[Start + Step * At] = Line[At];
			}
		};
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			for (int32 Y = 0; Y < High; ++Y)
			{
				Run(Y * Wide, 1, Wide);
			}
			for (int32 X = 0; X < Wide; ++X)
			{
				Run(X, Wide, High);
			}
		}
	}

	/** Quick noise, -1 to 1, most of it near 0. */
	static float Speck(uint32& State)
	{
		State = State * 1664525u + 1013904223u;
		const float A = static_cast<float>(State >> 16) / 65535.f;
		State = State * 1664525u + 1013904223u;
		const float B = static_cast<float>(State >> 16) / 65535.f;
		return A - B;
	}

	FNegative Expose(const TArray<FColor>& Screen, int32 ScreenWide, int32 ScreenHigh)
	{
		FNegative Out;
		if (ScreenWide < 96 || ScreenHigh < 64 || Screen.Num() < ScreenWide * ScreenHigh)
		{
			return Out;
		}
		const int32 CutWide = FMath::Min(ScreenWide, ScreenHigh * 3 / 2);
		const int32 CutHigh = FMath::Min(ScreenHigh, CutWide * 2 / 3);
		const int32 Left = (ScreenWide - CutWide) / 2;
		const int32 Top = (ScreenHigh - CutHigh) / 2;
		TArray<uint8> Grey;
		Grey.SetNumUninitialized(CutWide * CutHigh);
		for (int32 Y = 0; Y < CutHigh; ++Y)
		{
			for (int32 X = 0; X < CutWide; ++X)
			{
				// Lips and brick come out dark, skies white.
				const FColor& One = Screen[(Top + Y) * ScreenWide + Left + X];
				Grey[Y * CutWide + X] = static_cast<uint8>((One.R * 31 + One.G * 128 + One.B * 97) >> 8);
			}
		}
		Out.Wide = FMath::Min(CutWide, MostWide);
		Out.High = Out.Wide * 2 / 3;
		Out.Grey = Out.Wide == CutWide && Out.High == CutHigh ? MoveTemp(Grey) : Resize(Grey, CutWide, CutHigh, Out.Wide, Out.High);
		return Out;
	}

	TArray<uint8> Shrink(const FNegative& Negative)
	{
		TArray<uint8> Out;
		if (!Negative.IsValid())
		{
			return Out;
		}
		const TArray<uint8> Grey = Resize(Negative.Grey, Negative.Wide, Negative.High, SmallWide, SmallHigh);
		Out.SetNumUninitialized(SmallBytes);
		// The rounding error goes to the next point, or skies would show steps.
		int32 Rest = 0;
		for (int32 Index = 0; Index < SmallBytes; ++Index)
		{
			uint8 Pair = 0;
			for (int32 Half = 0; Half < 2; ++Half)
			{
				const int32 Value = Grey[Index * 2 + Half] + Rest;
				const int32 Step = FMath::Clamp((Value + 8) / 17, 0, 15);
				Rest = FMath::Clamp(Value - Step * 17, -12, 12);
				Pair = static_cast<uint8>((Pair << 4) | Step);
			}
			Out[Index] = Pair;
		}
		return Out;
	}

	FNegative Enlarge(const TArray<uint8>& Small)
	{
		FNegative Out;
		if (Small.Num() != SmallBytes)
		{
			return Out;
		}
		constexpr int32 Times = 5;
		TArray<float> Values;
		Out.Wide = SmallWide * Times;
		Out.High = SmallHigh * Times;
		Values.SetNumUninitialized(Out.Wide * Out.High);
		for (int32 Y = 0; Y < Out.High; ++Y)
		{
			for (int32 X = 0; X < Out.Wide; ++X)
			{
				const int32 Point = (Y / Times) * SmallWide + X / Times;
				const uint8 Pair = Small[Point / 2];
				Values[Y * Out.Wide + X] = static_cast<float>(Point % 2 == 0 ? Pair >> 4 : Pair & 15) * 17.f;
			}
		}
		Blur(Values, Out.Wide, Out.High, Times / 2 + 1);
		Out.Grey.SetNumUninitialized(Values.Num());
		for (int32 Index = 0; Index < Values.Num(); ++Index)
		{
			Out.Grey[Index] = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Values[Index]), 0, 255));
		}
		return Out;
	}

	FPrint Print(const FNegative& Negative, int32 Fog, int32 Number, int32 Smaller)
	{
		FPrint Out;
		if (!Negative.IsValid())
		{
			return Out;
		}
		const int32 Part = FMath::Clamp(Smaller, 1, 6);
		const int32 Wide = Negative.Wide / Part;
		const int32 High = Negative.High / Part;
		const TArray<uint8> Source = Part == 1 ? Negative.Grey : Resize(Negative.Grey, Negative.Wide, Negative.High, Wide, High);
		// Everything below is measured on the full picture and shrinks with it.
		const float Scale = static_cast<float>(Wide) / 1920.f;
		const float Veil = FMath::Clamp(static_cast<float>(Fog) / 100.f, 0.f, 1.f);
		FRandomStream Dice(Number * 7919 + 1933);
		uint32 Noise = static_cast<uint32>(Number) * 2654435761u + 97u;

		TArray<float> Sharp;
		Sharp.SetNumUninitialized(Wide * High);
		for (int32 Index = 0; Index < Sharp.Num(); ++Index)
		{
			Sharp[Index] = static_cast<float>(Source[Index]) / 255.f;
		}
		TArray<float> Soft = Sharp;
		Blur(Soft, Wide, High, FMath::RoundToInt32(5.f * Scale));
		// Bright windows and skies run over into what stands before them: the light goes through the film and comes back from behind.
		TArray<float> Glow = Sharp;
		for (float& Value : Glow)
		{
			Value = FMath::Max(0.f, Value - 0.72f) * 3.f;
		}
		Blur(Glow, Wide, High, FMath::Max(1, FMath::RoundToInt32(22.f * Scale)));
		// Silver lies in clumps, not in points.
		TArray<float> Grain;
		Grain.SetNumUninitialized(Wide * High);
		for (float& Value : Grain)
		{
			Value = Speck(Noise);
		}
		if (Scale > 0.6f)
		{
			Blur(Grain, Wide, High, 1);
		}
		const float GrainForce = (Scale > 0.6f ? 0.42f : 0.11f) * (1.f + 1.3f * Veil);

		// Where light got at it: one side, uneven. And streaks from a tray that nobody rocked.
		const bool bLeft = Dice.FRand() < 0.5f;
		const float Reach = 0.25f + 0.5f * Dice.FRand();
		const float Wave = Dice.FRandRange(1.5f, 4.f);
		const float Start = Dice.FRand() * 6.f;
		TArray<float> Streak;
		Streak.SetNumUninitialized(Wide);
		for (int32 X = 0; X < Wide; ++X)
		{
			const float U = static_cast<float>(X) / static_cast<float>(Wide);
			Streak[X] = 0.5f * FMath::Sin(U * 41.f + Start) + 0.3f * FMath::Sin(U * 97.f + Start * 2.f) + 0.2f * FMath::Sin(U * 223.f);
		}

		TArray<float> Paper;
		Paper.SetNumUninitialized(Wide * High);
		for (int32 Y = 0; Y < High; ++Y)
		{
			const float V = (static_cast<float>(Y) + 0.5f) / static_cast<float>(High) * 2.f - 1.f;
			for (int32 X = 0; X < Wide; ++X)
			{
				const int32 At = Y * Wide + X;
				const float U = (static_cast<float>(X) + 0.5f) / static_cast<float>(Wide) * 2.f - 1.f;
				// 0 in the middle, 1 in the corners. A lens of four glasses is good in the middle.
				const float Out2 = FMath::Clamp((U * U * 0.62f + V * V * 0.38f - 0.22f) / 0.78f, 0.f, 1.f);
				float Value = FMath::Lerp(Sharp[At], Soft[At], 0.1f + 0.85f * Out2) + 0.35f * Glow[At];
				Value *= 1.f - 0.3f * Out2;
				// Long in the shoulders, quick in the middle: ordinary paper, grade two.
				Value = FMath::Clamp(Value, 0.f, 1.f);
				Value = FMath::Lerp(Value, Value * Value * (3.f - 2.f * Value), 0.55f);
				if (Veil > 0.f)
				{
					const float Side = bLeft ? (U + 1.f) * 0.5f : (1.f - U) * 0.5f;
					const float Leak = FMath::Clamp(1.f - Side / (Reach * (0.8f + 0.25f * FMath::Sin(V * Wave + Start))), 0.f, 1.f);
					Value = FMath::Lerp(Value, 0.58f, Veil * 0.8f);
					Value += Veil * (0.4f * Leak * Leak + 0.05f * Streak[X]);
				}
				// Most of it shows in the greys.
				Value += Grain[At] * GrainForce * (0.35f + 2.6f * FMath::Clamp(Value, 0.f, 1.f) * FMath::Clamp(1.f - Value, 0.f, 1.f)) * 0.5f;
				Paper[At] = FMath::Clamp(Value, 0.f, 1.f);
			}
		}

		// Dust lay on the negative: white on the print. Hairs, and one scratch in three.
		const auto Mark = [&](float X, float Y, float Radius, float Force)
		{
			const int32 Round = FMath::CeilToInt32(Radius + 0.5f);
			for (int32 V = -Round; V <= Round; ++V)
			{
				for (int32 U = -Round; U <= Round; ++U)
				{
					const int32 AtX = FMath::RoundToInt32(X) + U;
					const int32 AtY = FMath::RoundToInt32(Y) + V;
					const float Cover = FMath::Clamp(Radius + 0.5f - FMath::Sqrt(static_cast<float>(U * U + V * V)), 0.f, 1.f) * Force;
					if (Cover > 0.f && AtX >= 0 && AtY >= 0 && AtX < Wide && AtY < High)
					{
						float& Value = Paper[AtY * Wide + AtX];
						Value = FMath::Lerp(Value, 0.96f, Cover);
					}
				}
			}
		};
		const int32 Specks = Dice.RandRange(14, 34);
		for (int32 Index = 0; Index < Specks; ++Index)
		{
			const float Size = Dice.FRand();
			Mark(Dice.FRand() * Wide, Dice.FRand() * High, (0.5f + 2.f * Size * Size * Size) * Scale, 0.35f + 0.45f * Dice.FRand());
		}
		const int32 Hairs = Dice.RandRange(0, 3);
		for (int32 Index = 0; Index < Hairs; ++Index)
		{
			float X = Dice.FRand() * Wide;
			float Y = Dice.FRand() * High;
			float Way = Dice.FRand() * 6.283f;
			float Bend = Dice.FRandRange(-0.03f, 0.03f);
			const int32 Steps = Dice.RandRange(30, 110);
			for (int32 Step = 0; Step < Steps; ++Step)
			{
				Mark(X, Y, 0.75f * Scale, 0.4f);
				X += FMath::Cos(Way) * Scale;
				Y += FMath::Sin(Way) * Scale;
				Way += Bend;
				Bend = FMath::Clamp(Bend + Dice.FRandRange(-0.006f, 0.006f), -0.06f, 0.06f);
			}
		}
		if (Dice.FRand() < 0.34f)
		{
			float X = Dice.FRand() * Wide;
			const float Lean = Dice.FRandRange(-0.03f, 0.03f);
			const int32 From = Dice.RandRange(0, High / 2);
			const int32 To = Dice.RandRange(High / 2, High);
			for (int32 Y = From; Y < To; ++Y)
			{
				Mark(X, static_cast<float>(Y), 0.4f * Scale, 0.28f);
				X += Lean;
			}
		}

		// Black is never quite black and white is the paper, which has yellowed a little.
		const int32 Edge = FMath::Max(4, FMath::RoundToInt32(96.f * Scale));
		Out.Wide = Wide + 2 * Edge;
		Out.High = High + 2 * Edge;
		Out.Pixels.SetNumUninitialized(Out.Wide * Out.High);
		const auto Tone = [](float Value, float Age)
		{
			const auto Mix = [Value](float Dark, float Light) { return static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Dark + (Light - Dark) * Value), 0, 255)); };
			return FColor(Mix(27.f, 234.f - 3.f * Age), Mix(24.f, 227.f - 5.f * Age), Mix(22.f, 213.f - 10.f * Age), 255);
		};
		for (int32 Y = 0; Y < Out.High; ++Y)
		{
			for (int32 X = 0; X < Out.Wide; ++X)
			{
				const int32 InX = X - Edge;
				const int32 InY = Y - Edge;
				const int32 Rim = FMath::Min(FMath::Min(X, Y), FMath::Min(Out.Wide - 1 - X, Out.High - 1 - Y));
				// Fingers and air come from outside.
				const float Age = FMath::Clamp(1.f - static_cast<float>(Rim) / (1.4f * static_cast<float>(Edge)), 0.f, 1.f);
				const bool bPicture = InX >= 0 && InY >= 0 && InX < Wide && InY < High;
				const float Value = bPicture ? Paper[InY * Wide + InX] : 0.985f + 0.015f * Speck(Noise);
				Out.Pixels[Y * Out.Wide + X] = Tone(Value, Age);
			}
		}
		return Out;
	}
}

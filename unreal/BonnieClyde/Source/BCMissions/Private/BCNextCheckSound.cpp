// The step "sound" of Scripts/check_next.sh: the game records what comes out of it and measures it. Six short recordings lie beside the results: Saved/CheckNext/sound_1_talk.wav to sound_6_cafe.wav.
// The numbers are the loudness of the finished mix, in dB below the loudest a file can hold. The program needs its sound: no -nosound.

#include "BCNextCheck.h"

#if !UE_BUILD_SHIPPING

#include "AudioMixerBlueprintLibrary.h"
#include "BCGameFramework.h"
#include "BCLog.h"
#include "BCMissionRun.h"
#include "BCMissionWorld.h"
#include "BCMissionsComponent.h"
#include "BCVoiceLines.h"
#include "CollisionQueryParams.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/Engine.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/FileManager.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCAudioInterface.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCHearingInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "UObject/UObjectIterator.h"

#include <cmath>

namespace BCSoundCheck
{
	const TCHAR* const Files[] = { TEXT("sound_1_talk"), TEXT("sound_2_car"), TEXT("sound_3_pass"), TEXT("sound_4_shot"), TEXT("sound_5_street"), TEXT("sound_6_cafe"), TEXT("sound_7_after"), TEXT("sound_8_crash") };
	/** km/h against a wall */
	constexpr double CrashSpeeds[] = { 10.0, 20.0, 40.0, 70.0 };
	/** Said by a passer-by before and after the ride. Every kind of voice has it. */
	const TCHAR* const ByStreet = TEXT("Somebody call the police!");
	const FName Job(TEXT("bk_grapevine"));
	/** Said after the shot. Three seconds, and recorded. */
	const TCHAR* const AfterShot = TEXT("I've got a bank for you two. Have you ever robbed one?");
	const FName AfterShotBy(TEXT("knuckles"));
	constexpr float Silence = -120.f;

	/** One recording: two bytes a sample, the channels side by side. */
	struct FTake
	{
		TArray<int16> Samples;
		int32 Channels = 0;
		int32 Rate = 0;

		double GetSeconds() const
		{
			return Rate > 0 && Channels > 0 ? static_cast<double>(Samples.Num() / Channels) / Rate : 0.0;
		}
		int32 FrameAt(double Second) const
		{
			return FMath::Clamp(static_cast<int32>(Second * Rate), 0, Samples.Num() / FMath::Max(1, Channels));
		}
		/** Mean power between two moments, 0 to 1. */
		double Power(double Begin, double End) const
		{
			const int32 First = FrameAt(Begin) * Channels;
			const int32 Last = FrameAt(End) * Channels;
			double Sum = 0.0;
			for (int32 Index = First; Index < Last; ++Index)
			{
				const double One = Samples[Index] / 32768.0;
				Sum += One * One;
			}
			return Last > First ? Sum / (Last - First) : 0.0;
		}
	};

	float Decibels(double Power)
	{
		return Power > 1.0e-12 ? static_cast<float>(10.0 * std::log10(Power)) : Silence;
	}

	uint32 Little(const TArray<uint8>& Bytes, int32 At, int32 Count)
	{
		uint32 Value = 0;
		for (int32 Index = 0; Index < Count && At + Index < Bytes.Num(); ++Index)
		{
			Value |= static_cast<uint32>(Bytes[At + Index]) << (8 * Index);
		}
		return Value;
	}

	/** A wave file as the engine writes it. False while it is not whole yet. */
	bool Read(const TArray<uint8>& Bytes, FTake& Out)
	{
		if (Bytes.Num() < 44 || Little(Bytes, 0, 4) != 0x46464952u || Little(Bytes, 8, 4) != 0x45564157u)
		{
			return false;
		}
		int32 Bits = 0;
		int64 At = 12;
		while (At + 8 <= Bytes.Num())
		{
			const uint32 Name = Little(Bytes, static_cast<int32>(At), 4);
			const int64 Size = Little(Bytes, static_cast<int32>(At) + 4, 4);
			At += 8;
			if (Name == 0x20746d66u)
			{
				Out.Channels = static_cast<int32>(Little(Bytes, static_cast<int32>(At) + 2, 2));
				Out.Rate = static_cast<int32>(Little(Bytes, static_cast<int32>(At) + 4, 4));
				Bits = static_cast<int32>(Little(Bytes, static_cast<int32>(At) + 14, 2));
			}
			else if (Name == 0x61746164u)
			{
				if (Bits != 16 || Out.Channels < 1 || Out.Rate < 8000 || Size < 2 || At + Size > Bytes.Num())
				{
					return false;
				}
				const int32 Count = static_cast<int32>(Size / 2 / Out.Channels) * Out.Channels;
				Out.Samples.SetNumUninitialized(Count);
				for (int32 Index = 0; Index < Count; ++Index)
				{
					Out.Samples[Index] = static_cast<int16>(static_cast<uint16>(Little(Bytes, static_cast<int32>(At) + Index * 2, 2)));
				}
				return true;
			}
			At += Size + (Size & 1);
		}
		return false;
	}

	void Put(TArray<uint8>& Out, uint32 Value, int32 Count)
	{
		for (int32 Index = 0; Index < Count; ++Index)
		{
			Out.Add(static_cast<uint8>((Value >> (8 * Index)) & 0xffu));
		}
	}

	/** The part between two moments, one channel and half the rate: a third of a megabyte for ten seconds. */
	void Pack(const FTake& Take, double Begin, double End, TArray<uint8>& Out)
	{
		const int32 Step = Take.Rate >= 44100 ? 2 : 1;
		const int32 First = Take.FrameAt(Begin);
		const int32 Frames = FMath::Max(0, (Take.FrameAt(End) - First) / Step);
		const uint32 Rate = static_cast<uint32>(Take.Rate / Step);
		Out.Reset();
		Put(Out, 0x46464952u, 4);
		Put(Out, 36u + static_cast<uint32>(Frames) * 2u, 4);
		Put(Out, 0x45564157u, 4);
		Put(Out, 0x20746d66u, 4);
		Put(Out, 16u, 4);
		Put(Out, 1u, 2);
		Put(Out, 1u, 2);
		Put(Out, Rate, 4);
		Put(Out, Rate * 2u, 4);
		Put(Out, 2u, 2);
		Put(Out, 16u, 2);
		Put(Out, 0x61746164u, 4);
		Put(Out, static_cast<uint32>(Frames) * 2u, 4);
		for (int32 Frame = 0; Frame < Frames; ++Frame)
		{
			int32 Sum = 0;
			for (int32 Index = 0; Index < Step * Take.Channels; ++Index)
			{
				Sum += Take.Samples[(First + Frame * Step) * Take.Channels + Index];
			}
			Put(Out, static_cast<uint16>(static_cast<int16>(Sum / (Step * Take.Channels))), 2);
		}
	}

	/** The loudness of pieces of this length, in dB. */
	void Pieces(const FTake& Take, double Begin, double End, double Length, TArray<float>& Out)
	{
		Out.Reset();
		for (double At = Begin; At + Length <= End + 1.0e-6; At += Length)
		{
			Out.Add(Decibels(Take.Power(At, At + Length)));
		}
	}

	/** Share 0 is the quietest, 0.5 the middle, 1 the loudest. */
	float Rank(TArray<float> Values, float Share)
	{
		if (Values.Num() == 0)
		{
			return Silence;
		}
		Values.Sort();
		return Values[FMath::Clamp(static_cast<int32>(Share * (Values.Num() - 1) + 0.5f), 0, Values.Num() - 1)];
	}

	/** Seconds in which it is 20 dB below its own middle: holes in something that goes on. */
	float Holes(const FTake& Take, double Begin, double End)
	{
		TArray<float> All;
		Pieces(Take, Begin, End, 0.02, All);
		const float Middle = Rank(All, 0.5f);
		int32 Count = 0;
		for (const float One : All)
		{
			Count += One < Middle - 20.f ? 1 : 0;
		}
		return Count * 0.02f;
	}

	/** Jumps in the wave, as a loop makes them whose end does not fit its beginning. Whole loops of our engines stay below 7 times their surroundings, cut ones reach 30. */
	int32 Clicks(const FTake& Take, double Begin, double End)
	{
		constexpr int32 Half = 240;
		constexpr int32 Gap = 6;
		const int32 First = Take.FrameAt(Begin);
		const int32 Num = Take.FrameAt(End) - First - 2;
		if (Num < Half * 3)
		{
			return 0;
		}
		TArray<double> Bend;
		TArray<double> Sum;
		Bend.SetNumZeroed(Num);
		Sum.SetNumZeroed(Num + 1);
		for (int32 Index = 0; Index < Num; ++Index)
		{
			// The left channel: a click is in both.
			const int32 At = (First + Index) * Take.Channels;
			Bend[Index] = FMath::Abs(static_cast<double>(Take.Samples[At]) - 2.0 * Take.Samples[At + Take.Channels] + Take.Samples[At + 2 * Take.Channels]);
			Sum[Index + 1] = Sum[Index] + Bend[Index] * Bend[Index];
		}
		int32 Count = 0;
		int32 Last = -Take.Rate;
		for (int32 Index = Half; Index < Num - Half; ++Index)
		{
			const double Around = (Sum[Index + Half] - Sum[Index - Half]) - (Sum[Index + Gap + 1] - Sum[Index - Gap]);
			const double Usual = FMath::Sqrt(FMath::Max(0.0, Around) / (2 * Half - 2 * Gap - 1)) + 8.0;
			if (Bend[Index] > 22.0 * Usual && Index - Last > Take.Rate / 50)
			{
				++Count;
				Last = Index;
			}
		}
		return Count;
	}

	/** Milliseconds at the very end of the scale, three samples or more in a row. */
	float Clipped(const FTake& Take, double Begin, double End)
	{
		int32 Count = 0;
		for (int32 Channel = 0; Channel < Take.Channels; ++Channel)
		{
			int32 Run = 0;
			for (int32 Frame = Take.FrameAt(Begin); Frame < Take.FrameAt(End); ++Frame)
			{
				const int32 One = Take.Samples[Frame * Take.Channels + Channel];
				Run = One >= 32760 || One <= -32760 ? Run + 1 : 0;
				Count += Run == 3 ? 3 : Run > 3 ? 1 : 0;
			}
		}
		return Take.Rate > 0 ? 1000.f * Count / Take.Rate : 0.f;
	}

	struct FSpoken
	{
		/** 1: the loudness goes exactly as in the recording of this line. */
		float Likeness = 0.f;
		/** Seconds after the moment it was looked for. */
		float Late = 0.f;
		float Loud = Silence;
		/** In the pauses between its words. */
		float Around = Silence;
		/** The last word is there. */
		bool bWhole = false;
	};

	/** Looks for a recorded line by its loudness, 25 values a second. */
	template <typename LineType>
	FSpoken FindVoice(const FTake& Take, double Said, const LineType& Line)
	{
		constexpr double Length = 0.04;
		FSpoken Best;
		const int32 Num = static_cast<int32>(Line.Seconds / Length);
		double BestLag = 0.0;
		for (double Lag = -0.4; Lag <= 1.6; Lag += 0.02)
		{
			if (Said + Lag < 0.0 || Said + Lag + Num * Length > Take.GetSeconds())
			{
				continue;
			}
			double X = 0.0, Y = 0.0, XX = 0.0, YY = 0.0, XY = 0.0;
			for (int32 Index = 0; Index < Num; ++Index)
			{
				const double Wanted = Line.GetLevel(static_cast<float>((Index + 0.5) * Length));
				const double Heard = FMath::Sqrt(Take.Power(Said + Lag + Index * Length, Said + Lag + (Index + 1) * Length));
				X += Wanted;
				Y += Heard;
				XX += Wanted * Wanted;
				YY += Heard * Heard;
				XY += Wanted * Heard;
			}
			const double Spread = FMath::Sqrt(FMath::Max(0.0, Num * XX - X * X) * FMath::Max(0.0, Num * YY - Y * Y));
			const float Like = Spread > 1.0e-9 ? static_cast<float>((Num * XY - X * Y) / Spread) : 0.f;
			if (Like > Best.Likeness)
			{
				Best.Likeness = Like;
				BestLag = Lag;
			}
		}
		Best.Late = static_cast<float>(BestLag);
		TArray<float> Loud;
		TArray<float> Pauses;
		float LastWord = Silence;
		for (int32 Index = 0; Index < Num; ++Index)
		{
			const float Wanted = Line.GetLevel(static_cast<float>((Index + 0.5) * Length));
			const double At = Said + BestLag + Index * Length;
			const float Heard = Decibels(Take.Power(At, At + Length));
			if (Wanted > 0.35f)
			{
				Loud.Add(Heard);
				LastWord = Heard;
			}
			else if (Wanted < 0.05f)
			{
				Pauses.Add(Heard);
			}
		}
		Best.Loud = Rank(Loud, 0.5f);
		Best.Around = Rank(Pauses, 0.3f);
		Best.bWhole = LastWord > Best.Loud - 14.f;
		return Best;
	}


	/** What music and trains play now, and how loud: with a place, as much as distance leaves of it. */
	void HearNames(const UWorld* Here, const FVector& Ears, TMap<FString, float>& Out)
	{
		for (TObjectIterator<UAudioComponent> It; It; ++It)
		{
			const UAudioComponent* Voice = *It;
			if (!IsValid(Voice) || Voice->GetWorld() != Here || !Voice->Sound || !Voice->IsPlaying())
			{
				continue;
			}
			FString Name = Voice->Sound->GetName();
			Name.RemoveFromStart(TEXT("S_"));
			const bool bMusic = Name.StartsWith(TEXT("mus_"));
			if (!bMusic && !Name.StartsWith(TEXT("train_")) && !Name.StartsWith(TEXT("whistle_far")))
			{
				continue;
			}
			float Heard = Voice->VolumeMultiplier;
			if (Voice->bAllowSpatialization && Voice->AttenuationSettings)
			{
				Heard *= Voice->AttenuationSettings->Attenuation.Evaluate(FTransform(Voice->GetComponentLocation()), Ears);
			}
			else if (bMusic)
			{
				// In the ears, wherever one stands.
				Name += TEXT(" (without a place)");
			}
			float& Most = Out.FindOrAdd(Name);
			Most = FMath::Max(Most, Heard);
		}
	}
}

void FBCNextCheck::Hear(const FString& Line, bool bGood)
{
	const FString Whole = (bGood ? TEXT("  yes  ") : TEXT("  NO   ")) + Line;
	UE_LOG(LogBC, Display, TEXT("CHECK SOUND %s"), *Whole);
	FFileHelper::SaveStringToFile(Whole + TEXT("\n"), *(FPaths::ProjectSavedDir() / TEXT("CheckNext/sound.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
	if (!bGood)
	{
		SoundFaults += (SoundFaults.IsEmpty() ? TEXT("") : TEXT("; ")) + Line;
	}
	++SoundLines;
}

void FBCNextCheck::Record()
{
	// A name that no older file has: the engine writes in the background, and an old file would be taken for the new one.
	SoundFile = FString::Printf(TEXT("bc_check_%lld_%d"), FDateTime::UtcNow().ToUnixTimestamp(), SoundPart);
	SoundBegan = FPlatformTime::Seconds();
	for (double& One : SoundMark)
	{
		One = -1.0;
	}
	SoundNames.Reset();
	bSoundOn = true;
	UAudioMixerBlueprintLibrary::StartRecordingOutput(World(), 70.f, nullptr);
}

void FBCNextCheck::StopRecord()
{
	SoundLength = Tape();
	bSoundOn = false;
	UAudioMixerBlueprintLibrary::StopRecordingOutput(World(), EAudioRecordingExportType::WavFile, SoundFile, FString(), nullptr, nullptr);
	AllUp();
	Part = 90;
	PartSince = FPlatformTime::Seconds();
}

double FBCNextCheck::Tape() const
{
	return FPlatformTime::Seconds() - SoundBegan;
}

void FBCNextCheck::NextSound()
{
	if (bSoundOn)
	{
		StopRecord();
	}
	AllUp();
	if (IBCVehicleInterface* Ride = Cast<IBCVehicleInterface>(BCMissionWorld::VehicleOf(Me())))
	{
		Ride->TryExit(Me(), true);
	}
	if (SoundPart == 2 && Car.IsValid())
	{
		// This one came for the recording, with its driver.
		if (Clerk.IsValid())
		{
			Clerk->Destroy();
		}
		Car->Destroy();
	}
	else if (SoundPart == 3 && Clerk.IsValid())
	{
		Clerk->Destroy();
	}
	else if (SoundPart == 6)
	{
		if (Clerk.IsValid())
		{
			Clerk->Destroy();
		}
		for (const TWeakObjectPtr<APawn>& One : SoundCars)
		{
			if (APawn* Motor = One.Get())
			{
				Motor->Destroy();
			}
		}
		SoundCars.Reset();
	}
	else if (SoundPart == 7)
	{
		if (Car.IsValid())
		{
			Car->Destroy();
		}
		if (CrashWall.IsValid())
		{
			CrashWall->Destroy();
		}
	}
	Clerk = nullptr;
	Car = nullptr;
	++SoundPart;
	// The next one begins like a step of its own: in the street before the store, without a job.
	bClean = false;
	CleanPart = 0;
	Count = 0;
	Part = 0;
	PartSince = FPlatformTime::Seconds();
}

/** The longest straight piece of road near here, up to 120 m, with nothing standing on it. */
double FBCNextCheck::FindRoad(FVector& OutStart, FVector& OutWay) const
{
	const IBCAIService* People = IBCAIService::Get(World());
	FTransform Road;
	if (!People || !People->FindRoadPoint(Me()->GetActorLocation(), 8000.f, Road))
	{
		return 0.0;
	}
	const FVector Along = Road.GetRotation().GetForwardVector().GetSafeNormal2D();
	FCollisionQueryParams Query(SCENE_QUERY_STAT(BCSoundRoad), false, Me());
	Query.AddIgnoredActor(Car.Get());
	double Best = 0.0;
	for (int32 Step = -4; Step <= 4; ++Step)
	{
		FTransform Lane;
		if (!People->FindRoadPoint(Road.GetLocation() + Along * (Step * 2500.0), 2000.f, Lane))
		{
			continue;
		}
		const FVector Way = Lane.GetRotation().GetForwardVector().GetSafeNormal2D();
		const FVector Low = Lane.GetLocation() + FVector(0.0, 0.0, 70.0);
		FHitResult Hit;
		const double Free = World()->LineTraceSingleByChannel(Hit, Low, Low + Way * 12000.0, ECC_Visibility, Query) ? static_cast<double>(Hit.Distance) : 12000.0;
		if (Free > Best)
		{
			Best = Free;
			OutStart = Lane.GetLocation();
			OutWay = Way;
		}
	}
	return Best;
}

FBCNextCheck::EResult FBCNextCheck::Sound()
{
	UBCAudioServiceBase* Audio = UBCAudioServiceBase::Get(World());
	if (SoundPart == 0 && Part == 0 && SoundLines == 0)
	{
		// Another window in front of the game makes it silent. That is right for people and wrong for this.
		FApp::SetUnfocusedVolumeMultiplier(1.f);
		if (!Audio || !World()->GetAudioDeviceRaw())
		{
			Note = TEXT("the program runs without sound");
			return EResult::No;
		}
	}
	if (SoundPart >= static_cast<int32>(UE_ARRAY_COUNT(BCSoundCheck::Files)))
	{
		Note = SoundFaults.IsEmpty() ? FString(TEXT("voice, car, shot, street, cafe and crashes are heard as they should be. Numbers: sound.txt")) : SoundFaults;
		return SoundFaults.IsEmpty() ? EResult::Yes : EResult::No;
	}
	if (Part == 90)
	{
		TArray<FString> Found;
		IFileManager::Get().FindFilesRecursive(Found, *FPaths::ProjectSavedDir(), *(SoundFile + TEXT("*.wav")), true, false);
		TArray<uint8> Bytes;
		BCSoundCheck::FTake Take;
		if (Found.Num() > 0 && T() > 0.5 && FFileHelper::LoadFileToArray(Bytes, *Found[0], FILEREAD_Silent) && BCSoundCheck::Read(Bytes, Take))
		{
			Judge(Take);
			IFileManager::Get().Delete(*Found[0], false, true, true);
			NextSound();
		}
		else if (T() > 15.0)
		{
			Hear(FString(BCSoundCheck::Files[SoundPart]) + TEXT(": the engine did not write the recording"), false);
			NextSound();
		}
		return EResult::Going;
	}
	if (Part == 0 && !Clean())
	{
		PartSince = FPlatformTime::Seconds();
		return EResult::Going;
	}
	switch (SoundPart)
	{
	case 0: SoundTalk(); break;
	case 1: SoundCar(); break;
	case 2: SoundPass(); break;
	case 3: SoundShot(); break;
	case 4: SoundStreet(); break;
	case 5: SoundCafe(); break;
	case 6: SoundAfter(); break;
	default: SoundCrash(); break;
	}
	return EResult::Going;
}

namespace BCHeardCheck
{
	/** What has to be heard after each event (docs/unreal/VOICES_IN_THE_STREET.md): voices and people at least, the first within Soon seconds, listened to for Length. */
	struct FRow
	{
		const TCHAR* Name;
		int32 Voices;
		int32 People;
		double Soon;
		double Length;
	};
	const FRow Rows[] = {
		{ TEXT("a crash"), 1, 1, 4.0, 8.0 }, { TEXT("a gun is drawn"), 2, 2, 2.5, 8.0 }, { TEXT("a question with E"), 1, 1, 1.5, 6.0 }, { TEXT("three shots"), 5, 3, 1.5, 10.0 },
		{ TEXT("somebody lies dead"), 1, 1, 3.0, 8.0 }, { TEXT("a fire"), 2, 2, 3.0, 8.0 }, { TEXT("a quiet street"), 1, 0, 30.0, 30.0 }
	};
}

FBCNextCheck::EResult FBCNextCheck::HeardVoices()
{
	using namespace BCHeardCheck;
	const UBCAudioServiceBase* Audio = UBCAudioServiceBase::Get(World());
	IBCAIService* People = IBCAIService::Get(World());
	IBCCombatantInterface* Arms = IBCCombatantInterface::Get(Me());
	if (HeardPart == 0 && Part == 0)
	{
		FApp::SetUnfocusedVolumeMultiplier(1.f);
		if (!Audio || !World()->GetAudioDeviceRaw())
		{
			Note = TEXT("the program runs without sound");
			return EResult::No;
		}
	}
	if (!Audio || !People || !Arms)
	{
		return EResult::Going;
	}
	if (HeardPart >= static_cast<int32>(UE_ARRAY_COUNT(Rows)))
	{
		Note = HeardFaults.IsEmpty() ? FString(TEXT("every event in the street is heard. Numbers: heard.txt")) : HeardFaults;
		return HeardFaults.IsEmpty() ? EResult::Yes : EResult::No;
	}
	const FRow& Row = Rows[HeardPart];
	const bool bQuietStreet = Row.People == 0;
	if (Part == 0)
	{
		if (!Clean())
		{
			PartSince = FPlatformTime::Seconds();
			return EResult::Going;
		}
		for (const TWeakObjectPtr<APawn>& Old : Asked)
		{
			if (Old.IsValid())
			{
				Old->Destroy();
			}
		}
		Asked.Reset();
		Arms->SetHolstered(true);
		// Ten people of several kinds, four to thirteen metres away on all sides. The quiet street has only its own.
		static const TCHAR* const Looks[] = { TEXT("man_town"), TEXT("woman_town"), TEXT("farmer"), TEXT("woman_country"), TEXT("worker") };
		for (int32 Index = 0; Index < 10 && !bQuietStreet; ++Index)
		{
			FVector Spot = Me()->GetActorLocation() + FRotator(0.0, Index * 36.0, 0.0).Vector() * (400.0 + 90.0 * Index);
			if (!BCMissionWorld::HasFloor(World(), Spot))
			{
				continue;
			}
			FBCAISpawn One;
			One.Look = Looks[Index % UE_ARRAY_COUNT(Looks)];
			One.Seed = 9100 + HeardPart * 20 + Index;
			One.Bravery = 0.3f;
			One.bPersistent = false;
			One.Transform = FTransform(FRotator(0.0, Index * 36.0 + 180.0, 0.0), Spot);
			if (APawn* Person = People->SpawnNPC(One))
			{
				Asked.Add(Person);
			}
		}
		Next();
	}
	else if (Part == 1 && T() > 3.0)
	{
		HeardFrom = World()->GetTimeSeconds();
		FBCAIStimulus Event;
		Event.Position = Me()->GetActorLocation() + Me()->GetActorForwardVector() * 300.0;
		if (HeardPart == 0 || HeardPart == 4 || HeardPart == 5)
		{
			Event.Type = HeardPart == 0 ? EBCAIStimulus::Noise : HeardPart == 4 ? EBCAIStimulus::Body : EBCAIStimulus::Fire;
			Event.Radius = 2500.f;
			Event.Severity = HeardPart == 5 ? 0.7f : 0.4f;
			People->ReportStimulus(Event);
		}
		else if (HeardPart == 1)
		{
			Arms->GiveWeapon(TEXT("revolver"), 24, true);
			Arms->SetHolstered(false);
		}
		else if (HeardPart == 2)
		{
			for (const TWeakObjectPtr<APawn>& Weak : Asked)
			{
				IBCAIPerson* Person = Cast<IBCAIPerson>(Weak.Get());
				if (Person && Person->IsAliveAndUp())
				{
					Put(Weak->GetActorLocation() + Weak->GetActorForwardVector() * 150.0 - FVector(0.0, 0.0, 90.0), Weak->GetActorLocation());
					Person->DoAction(TEXT("talk"), Me());
					break;
				}
			}
		}
		Count = 0;
		Next();
	}
	else if (Part == 2)
	{
		if (HeardPart == 3 && Count < 3 && T() > Count * 1.5)
		{
			// The crime itself is no part of this: no police.
			FBCAIStimulus Shot;
			Shot.Type = EBCAIStimulus::Gunshot;
			Shot.Position = Me()->GetActorLocation();
			Shot.Source = Me();
			People->ReportStimulus(Shot);
			++Count;
		}
		if (T() < Row.Length)
		{
			return EResult::Going;
		}
		TArray<FBCHeardVoice> Heard;
		Audio->GetHeard(HeardFrom, Heard);
		TSet<const AActor*> Speakers;
		TSet<FString> Lines;
		FString Fault;
		int32 Together = 0;
		for (int32 Index = 0; Index < Heard.Num(); ++Index)
		{
			if (Heard[Index].Speaker.IsValid())
			{
				Speakers.Add(Heard[Index].Speaker.Get());
			}
			if (!Heard[Index].Line.IsEmpty() && Lines.Contains(Heard[Index].Line))
			{
				Fault += FString::Printf(TEXT(", twice \"%s\""), *Heard[Index].Line);
			}
			Lines.Add(Heard[Index].Line);
			Together += Index > 0 && Heard[Index].Time - Heard[Index - 1].Time < 0.05 ? 1 : 0;
		}
		const double First = Heard.Num() > 0 ? Heard[0].Time - HeardFrom : -1.0;
		Fault += Heard.Num() < Row.Voices ? TEXT(", too few voices") : TEXT("");
		Fault += Speakers.Num() < Row.People ? TEXT(", too few people") : TEXT("");
		Fault += First > Row.Soon ? TEXT(", too late") : TEXT("");
		Fault += Together > 1 ? TEXT(", several begin together") : TEXT("");
		const FString Whole = FString::Printf(TEXT("%s: %d voices of %d people in %.0f s, the first after %.1f s, %d in the same moment as another%s"), Row.Name, Heard.Num(), Speakers.Num(), Row.Length, First, Together, *Fault);
		UE_LOG(LogBC, Display, TEXT("CHECK HEARD %s"), *Whole);
		FString Page = (Fault.IsEmpty() ? TEXT("  yes  ") : TEXT("  NO   ")) + Whole + TEXT("\n");
		for (const FBCHeardVoice& One : Heard)
		{
			Page += FString::Printf(TEXT("         %.1f s, %.0f m: %s\n"), One.Time - HeardFrom, One.Metres, One.Line.IsEmpty() ? TEXT("(without words)") : *One.Line);
		}
		FFileHelper::SaveStringToFile(Page, *(FPaths::ProjectSavedDir() / TEXT("CheckNext/heard.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
		if (!Fault.IsEmpty())
		{
			HeardFaults += (HeardFaults.IsEmpty() ? TEXT("") : TEXT("; ")) + Whole;
		}
		if (HeardPart == static_cast<int32>(UE_ARRAY_COUNT(Rows)) - 1)
		{
			Arms->SetHolstered(true);
		}
		++HeardPart;
		Part = 0;
		PartSince = FPlatformTime::Seconds();
	}
	return EResult::Going;
}

void FBCNextCheck::SoundTalk()
{
	UBCMissionsComponent* Work = UBCMissionsComponent::Get(World());
	const ABCMissionRun* Run = Work ? Work->FindRunOf(Player()->PlayerState) : nullptr;
	// FindSpeaker looks for Knuckles.
	TalkKind = 4;
	APawn* Other = Talker.IsValid() ? Talker.Get() : FindSpeaker();
	if (Other && !Talker.IsValid())
	{
		Talker = Other;
		Put(Other->GetActorLocation() + Other->GetActorForwardVector() * 180.0 - FVector(0.0, 0.0, 90.0), Other->GetActorLocation());
		TalkSince = FPlatformTime::Seconds();
	}
	else if (Part == 2 && Other && FVector::Dist2D(Other->GetActorLocation(), Me()->GetActorLocation()) > 500.0)
	{
		// The job has put him somewhere else.
		Put(Other->GetActorLocation() + Other->GetActorForwardVector() * 180.0 - FVector(0.0, 0.0, 90.0), Other->GetActorLocation());
		TalkSince = FPlatformTime::Seconds();
	}
	if (Part == 0 && T() > 2.0)
	{
		Record();
		Next();
	}
	else if (Part == 1 && T() > 3.0)
	{
		GEngine->Exec(World(), *(TEXT("BC.Mission.Start ") + BCSoundCheck::Job.ToString()));
		TalkLine.Reset();
		Next();
	}
	else if (Part == 2)
	{
		const bool bNew = Run && !Run->Speech.Text.IsEmpty() && Run->Speech.Text != TalkLine;
		if (bNew)
		{
			TalkLine = Run->Speech.Text;
			// The first line that Knuckles begins while the player already stands there.
			if (Other && Run->Speech.Actor.Get() == Other && FPlatformTime::Seconds() - TalkSince > 1.0)
			{
				SoundBy = Run->Speech.Speaker;
				bSoundVoiced = Run->Speech.bVoiced;
				SoundMark[0] = Tape() + FMath::Max(0.0, static_cast<double>(Run->Speech.Start) - Run->GetServerTime());
				SoundMark[1] = SoundMark[0] + Run->Speech.Duration;
				Moment();
				Next();
			}
		}
		else if (T() > 35.0)
		{
			Hear(Other ? TEXT("talk: Knuckles says nothing") : TEXT("talk: Knuckles is not there"), false);
			NextSound();
		}
	}
	else if (Part == 3)
	{
		if (Other)
		{
			LookAt(Other->GetActorLocation() + FVector(0.0, 0.0, 55.0));
		}
		if (Tape() > SoundMark[1] + 0.7)
		{
			StopRecord();
		}
	}
}

void FBCNextCheck::SoundCar()
{
	IBCVehicleInterface* Motor = Cast<IBCVehicleInterface>(Car.Get());
	if (Part == 0)
	{
		TArray<APawn*> All;
		if (const UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(World()))
		{
			Vehicles->GetVehicles(All);
		}
		double Near = 9000.0;
		for (APawn* One : All)
		{
			const IBCVehicleInterface* Free = Cast<IBCVehicleInterface>(One);
			const double Away = Free ? FVector::Dist2D(One->GetActorLocation(), Me()->GetActorLocation()) : Near;
			if (Free && Away < Near && !Free->IsTeam() && !Free->GetOccupant(0) && Free->GetSeatPhase(0) == EBCSeatPhase::Free && !BCMissionWorld::IsWrecked(One))
			{
				Near = Away;
				Car = One;
			}
		}
		Motor = Cast<IBCVehicleInterface>(Car.Get());
		if (!Motor)
		{
			Hear(TEXT("car: no empty car within 90 m"), false);
			NextSound();
			return;
		}
		const FVector Door = Motor->GetDoorTransform(0).GetLocation();
		Put(Door + (Door - Car->GetActorLocation()).GetSafeNormal2D() * 60.0, Car->GetActorLocation());
		Next();
		return;
	}
	UPrimitiveComponent* Hull = Car.IsValid() ? Cast<UPrimitiveComponent>(Car->GetRootComponent()) : nullptr;
	if (!Motor || !Hull)
	{
		Hear(TEXT("car: it is gone"), false);
		NextSound();
		return;
	}
	const double Speed = Car->GetVelocity().Size2D();
	if (Part == 1 && T() > 2.0)
	{
		Record();
		Next();
	}
	else if (Part == 2 && T() > 3.0)
	{
		Motor->TryEnter(Me(), 0);
		Next();
	}
	else if (Part == 3)
	{
		FBCVehicleReadout State;
		Motor->GetReadout(State);
		if (State.bEngineOn && BCMissionWorld::VehicleOf(Me()) == Car.Get())
		{
			SoundMark[0] = Tape();
			Next();
		}
		else if (T() > 15.0)
		{
			Hear(TEXT("car: the engine does not start"), false);
			NextSound();
		}
	}
	else if (Part == 4 && T() > 4.5 && Hull->IsSimulatingPhysics())
	{
		FVector Start;
		FVector Way;
		if (FindRoad(Start, Way) > 5000.0)
		{
			Car->SetActorLocationAndRotation(Start + FVector(0.0, 0.0, 30.0), Way.Rotation(), false, nullptr, ETeleportType::TeleportPhysics);
			Hull->SetPhysicsLinearVelocity(FVector::ZeroVector);
			Hull->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		}
		SoundMark[1] = Tape();
		Next();
	}
	else if (Part == 5 && T() > 0.8)
	{
		Key(EKeys::W, true);
		if (Speed > 1111.0 || T() > 14.0)
		{
			Measured[0] = Speed;
			SoundMark[2] = Tape();
			Moment();
			Next();
		}
	}
	else if (Part == 6 && T() > 2.5)
	{
		StopRecord();
	}
	else if (Part == 4 && T() > 12.0)
	{
		Hear(TEXT("car: it does not wake up with somebody at the wheel"), false);
		NextSound();
	}
}

void FBCNextCheck::SoundPass()
{
	constexpr double Speed = 1111.0;
	if (Part == 0)
	{
		const double Free = FindRoad(RunSpot, RunWay);
		if (Free < 6000.0)
		{
			Hear(TEXT("pass: no free road of 60 m"), false);
			NextSound();
			return;
		}
		// Halfway, five metres to the side.
		RunBegan = FMath::Min(Free * 0.5, 4500.0);
		const FVector Side(-RunWay.Y, RunWay.X, 0.0);
		Put(RunSpot + RunWay * RunBegan + Side * 500.0, RunSpot + RunWay * RunBegan);
		Next();
		return;
	}
	if (Part == 1 && T() > 2.0)
	{
		Record();
		Next();
		return;
	}
	if (Part == 2 && T() > 3.0)
	{
		IBCAIService* People = IBCAIService::Get(World());
		FBCAISpawn One;
		One.Seed = 7302;
		One.bPersistent = false;
		Car = People ? People->SpawnDrivenVehicle(TEXT("ford_model_a"), FTransform(RunWay.Rotation(), RunSpot), One) : nullptr;
		const IBCVehicleInterface* Motor = Cast<IBCVehicleInterface>(Car.Get());
		Clerk = Motor ? Motor->GetOccupant(0) : nullptr;
		Next();
		return;
	}
	UPrimitiveComponent* Hull = Car.IsValid() ? Cast<UPrimitiveComponent>(Car->GetRootComponent()) : nullptr;
	if (Part == 3)
	{
		if (Hull && Hull->IsSimulatingPhysics() && T() > 1.0)
		{
			SoundMark[0] = Tape();
			Measured[1] = 1.0e6;
			Next();
		}
		else if (T() > 8.0)
		{
			Hear(TEXT("pass: no car with a driver can be put on the road"), false);
			NextSound();
		}
	}
	else if (Part == 4)
	{
		if (!Hull)
		{
			Hear(TEXT("pass: the car is gone"), false);
			NextSound();
			return;
		}
		Hull->SetPhysicsLinearVelocity(RunWay * Speed + FVector(0.0, 0.0, FMath::Min(Hull->GetPhysicsLinearVelocity().Z, 0.0)));
		LookAt(Car->GetActorLocation());
		const double Away = FVector::Dist2D(Car->GetActorLocation(), Me()->GetActorLocation());
		if (Away < Measured[1])
		{
			Measured[1] = Away;
			SoundMark[1] = Tape();
		}
		else if (Away < 1200.0)
		{
			Moment();
		}
		if (Tape() > SoundMark[1] + 3.0 || T() > 12.0)
		{
			StopRecord();
		}
	}
}

void FBCNextCheck::SoundShot()
{
	IBCCombatantInterface* Arms = IBCCombatantInterface::Get(Me());
	UBCAudioServiceBase* Audio = UBCAudioServiceBase::Get(World());
	if (!Arms || !Audio)
	{
		return;
	}
	if (bSoundOn && SoundMark[0] >= 0.0)
	{
		for (TObjectIterator<UAudioComponent> It; It; ++It)
		{
			if (IsValid(*It) && It->GetWorld() == World() && It->Sound && It->IsPlaying() && It->VolumeMultiplier > 0.01f && It->Sound->GetName().StartsWith(TEXT("S_tinnitus")))
			{
				Measured[2] = Tape() - SoundMark[0];
			}
		}
	}
	if (Part == 0)
	{
		Arms->GiveWeapon(TEXT("revolver"), 24, true);
		Player()->SetControlRotation(FRotator(28.0, Player()->GetControlRotation().Yaw, 0.0));
		Measured[2] = 0.0;
		Next();
	}
	else if (Part == 1 && T() > 2.0)
	{
		Key(EKeys::RightMouseButton, true);
		Record();
		Next();
	}
	else if (Part == 2 && T() > 2.5)
	{
		Before = Arms->GetClip();
		Key(EKeys::LeftMouseButton, true);
		Next();
	}
	else if (Part == 3)
	{
		if (Arms->GetClip() < Before)
		{
			SoundMark[0] = Tape();
			AllUp();
			Moment();
			Next();
		}
		else if (T() > 4.0)
		{
			Hear(TEXT("shot: the gun does not fire"), false);
			NextSound();
		}
	}
	else if (Part == 4 && T() > 1.5)
	{
		// Somebody three metres away speaks, with the words of Knuckles.
		Player()->SetControlRotation(FRotator(0.0, Player()->GetControlRotation().Yaw, 0.0));
		Clerk = MakeStranger(300.0);
		const FBCVoiceLine* Known = BCVoiceLines::Find(BCSoundCheck::AfterShot, BCSoundCheck::AfterShotBy);
		if (Clerk.IsValid() && Known)
		{
			FBCStoryLine Line;
			Line.Speaker = Clerk.Get();
			Line.SpeakerId = BCSoundCheck::AfterShotBy;
			Line.Text = BCSoundCheck::AfterShot;
			Line.bVoiced = true;
			Line.Seconds = Known->Seconds;
			Audio->SpeakStory(Line);
			SoundMark[1] = Tape();
		}
		Next();
	}
	else if (Part == 5 && T() > 8.0)
	{
		Audio->StopStory();
		Arms->SetHolstered(true);
		StopRecord();
	}
}

void FBCNextCheck::SoundStreet()
{
	if (Part == 0)
	{
		Next();
	}
	else if (Part == 1 && T() > 3.0)
	{
		Record();
		Next();
	}
	else if (Part == 2)
	{
		BCSoundCheck::HearNames(World(), Me()->GetActorLocation(), SoundNames);
		if (T() > 60.0)
		{
			Moment();
			StopRecord();
		}
	}
}

void FBCNextCheck::SoundCafe()
{
	const UBCBuildingService* Houses = UBCBuildingService::Get(World());
	if (Part == 0)
	{
		TArray<const FBCBuildingInfo*> Near;
		if (Houses)
		{
			Houses->GetBuildingsNear(Me()->GetActorLocation(), 40000.f, Near);
		}
		double Best = 1.0e9;
		for (const FBCBuildingInfo* House : Near)
		{
			TArray<FBCBuildingMarker> Marks;
			if (!House || House->Use != TEXT("cafe") || !House->bEnterable || !House->bPower || House->bDerelict || !Houses->IsOpen(House->Id))
			{
				continue;
			}
			Houses->GetMarkers(House->Id, TEXT("radio"), Marks);
			const double Away = FVector::Dist2D(House->Transform.GetLocation(), Me()->GetActorLocation());
			if (Marks.Num() > 0 && Away < Best)
			{
				Best = Away;
				// Two metres from the horn, and five metres before the door.
				const FVector Horn = Marks[0].Transform.GetLocation();
				RunSpot = Horn + (House->Transform.GetLocation() - Horn).GetSafeNormal2D() * 200.0;
				RunHitAt = Horn;
				RunWay = House->Entrance.GetLocation();
				From = RunWay - House->Entrance.GetRotation().GetForwardVector().GetSafeNormal2D() * 500.0;
			}
		}
		if (Best > 1.0e8)
		{
			Hear(TEXT("cafe: none with a phonograph is open"), false);
			NextSound();
			return;
		}
		Put(RunSpot, RunHitAt);
		Next();
	}
	else if (Part == 1 && T() > 3.0)
	{
		TMap<FString, float> Now;
		BCSoundCheck::HearNames(World(), Me()->GetActorLocation(), Now);
		bool bPlays = false;
		for (const TPair<FString, float>& One : Now)
		{
			bPlays |= One.Key.StartsWith(TEXT("mus_rec"));
		}
		// Between two records there are 25 seconds.
		if (bPlays || T() > 35.0)
		{
			Record();
			Next();
		}
	}
	else if (Part == 2)
	{
		BCSoundCheck::HearNames(World(), Me()->GetActorLocation(), SoundNames);
		if (T() > 6.0)
		{
			Moment();
			Measured[0] = 0.0;
			for (const TPair<FString, float>& One : SoundNames)
			{
				Measured[0] = FMath::Max(Measured[0], One.Key.StartsWith(TEXT("mus_")) ? static_cast<double>(One.Value) : 0.0);
			}
			SoundMark[0] = Tape();
			Put(From, RunWay);
			Next();
		}
	}
	else if (Part == 3)
	{
		if (T() < 2.0)
		{
			SoundNames.Reset();
			return;
		}
		BCSoundCheck::HearNames(World(), Me()->GetActorLocation(), SoundNames);
		if (T() > 8.0)
		{
			Measured[1] = 0.0;
			for (const TPair<FString, float>& One : SoundNames)
			{
				Measured[1] = FMath::Max(Measured[1], One.Key.StartsWith(TEXT("mus_")) ? static_cast<double>(One.Value) : 0.0);
			}
			StopRecord();
		}
	}
}

/** After a ride everything is as loud as before it. A passer-by calls out, the player takes a police car with its siren on among five running cars, gets out, and the same person calls once more: as loud, and whole. */
void FBCNextCheck::SoundAfter()
{
	UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(World());
	const auto Call = [this]
	{
		IBCAIPerson* Person = Cast<IBCAIPerson>(Clerk.Get());
		if (Person)
		{
			LookAt(Clerk->GetActorLocation() + FVector(0.0, 0.0, 55.0));
			Person->SayOneOf({ FString(BCSoundCheck::ByStreet) }, true, true);
		}
		return Person != nullptr;
	};
	IBCVehicleInterface* Motor = Cast<IBCVehicleInterface>(Car.Get());
	if (Part == 0)
	{
		Clerk = MakeStranger(400.0);
		if (!Vehicles || !Clerk.IsValid())
		{
			Hear(TEXT("after a ride: there is no room for a person"), false);
			NextSound();
			return;
		}
		From = Me()->GetActorLocation();
		SoundVoice = NAME_None;
		Next();
	}
	else if (Part == 1 && T() > 2.0)
	{
		Record();
		Next();
	}
	else if (Part == 2 && T() > 2.5)
	{
		SoundMark[0] = Tape();
		if (!Call())
		{
			Hear(TEXT("after a ride: the person is gone"), false);
			NextSound();
			return;
		}
		SoundVoice = Cast<IBCAIPerson>(Clerk.Get())->GetLastVoice();
		Next();
	}
	else if (Part == 3 && T() > 4.0)
	{
		// A chase in small: engines all around, and one's own with a siren.
		FVector Road = From;
		float Yaw = 0.f;
		BCMissionWorld::Ground(World(), Road, EBCPlaceSlot::Road, Yaw, true);
		const FRotator Way(0.0, Yaw, 0.0);
		for (int32 Index = 0; Index < 6; ++Index)
		{
			FBCVehicleSpawn One;
			One.Model = Index == 0 ? TEXT("ford_police") : Index % 2 == 0 ? TEXT("ford_v8_b400") : TEXT("chevrolet_confederate");
			One.Owner = Index == 0 ? TEXT("police") : TEXT("civilian");
			One.bKeys = true;
			One.bPersistent = false;
			FVector Spot = Road + Way.Vector() * ((Index + 1) / 2 * (Index % 2 == 0 ? 700.0 : -700.0));
			float Turn = Yaw;
			BCMissionWorld::Ground(World(), Spot, EBCPlaceSlot::Road, Turn, true);
			One.Transform = FTransform(FRotator(0.0, Turn, 0.0), Spot + FVector(0.0, 0.0, 10.0));
			APawn* Made = Vehicles->SpawnVehicle(One);
			SoundCars.Add(Made);
			if (IBCVehicleInterface* Running = Cast<IBCVehicleInterface>(Made))
			{
				Running->SetEngineOn(true);
			}
		}
		Car = SoundCars[0];
		if (IBCLawVehicleInterface* Police = Cast<IBCLawVehicleInterface>(Car.Get()))
		{
			Police->SetSiren(true);
		}
		Next();
	}
	else if (Part == 4 && T() > 1.0)
	{
		if (!Motor)
		{
			Hear(TEXT("after a ride: no police car can be made"), false);
			NextSound();
			return;
		}
		const FVector Door = Motor->GetDoorTransform(0).GetLocation();
		Put(Door + (Door - Car->GetActorLocation()).GetSafeNormal2D() * 60.0, Car->GetActorLocation());
		Next();
	}
	else if (Part == 5 && T() > 0.6)
	{
		if (Motor)
		{
			Motor->TryEnter(Me(), 0);
		}
		Next();
	}
	else if (Part == 6)
	{
		if (BCMissionWorld::VehicleOf(Me()) == Car.Get() && Car.IsValid() && T() > 6.0)
		{
			SoundMark[1] = Tape();
			Motor->TryExit(Me(), true);
			Next();
		}
		else if (T() > 16.0)
		{
			Hear(TEXT("after a ride: the player does not get into the police car"), false);
			NextSound();
		}
	}
	else if (Part == 7 && T() > 3.0)
	{
		Put(From - FVector(0.0, 0.0, 90.0), Clerk.IsValid() ? Clerk->GetActorLocation() : From);
		Next();
	}
	else if (Part == 8 && T() > 4.0)
	{
		SoundMark[2] = Tape();
		Call();
		Next();
	}
	else if (Part == 9 && T() > 4.0)
	{
		StopRecord();
	}
}

/** The same car against the same wall, faster each time. It is protected and loses nothing by it: what one hears must not ask for the damage. */
void FBCNextCheck::SoundCrash()
{
	using namespace BCSoundCheck;
	UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(World());
	const UBCAudioServiceBase* Audio = UBCAudioServiceBase::Get(World());
	IBCVehicleInterface* Motor = Cast<IBCVehicleInterface>(Car.Get());
	constexpr int32 Num = static_cast<int32>(UE_ARRAY_COUNT(CrashSpeeds));
	constexpr double Run = 2000.0;
	float Blow = 0.f;
	float Told = 0.f;
	if (Part == 0)
	{
		FVector Start = FVector::ZeroVector;
		FVector Way = FVector::ForwardVector;
		if (!Vehicles || FindRoad(Start, Way) < 3500.0)
		{
			Hear(TEXT("crash: no 35 m of free road near here"), false);
			NextSound();
			return;
		}
		From = Start;
		RunWay = Way;
		FBCVehicleSpawn One;
		One.Model = TEXT("ford_v8_b400");
		One.Owner = TEXT("civilian");
		One.bKeys = true;
		One.bPersistent = false;
		One.Transform = FTransform(Way.Rotation(), Start + FVector(0.0, 0.0, 20.0));
		Car = Vehicles->SpawnVehicle(One);
		AActor* Wall = World()->SpawnActor<AActor>();
		if (Wall)
		{
			UBoxComponent* Box = NewObject<UBoxComponent>(Wall);
			Box->SetBoxExtent(FVector(30.0, 500.0, 200.0), false);
			Box->SetCollisionProfileName(TEXT("BlockAll"));
			Box->SetMobility(EComponentMobility::Movable);
			Wall->SetRootComponent(Box);
			Box->RegisterComponent();
			Wall->SetActorLocationAndRotation(Start + Way * (Run + 230.0) + FVector(0.0, 0.0, 100.0), Way.Rotation());
			CrashWall = Wall;
		}
		Count = 0;
		for (int32 Index = 0; Index < Num; ++Index)
		{
			CrashMark[Index] = -1.0;
			CrashHeard[Index] = 0;
			CrashTold[Index] = 0.f;
		}
		Next();
		return;
	}
	UPrimitiveComponent* Hull = Car.IsValid() ? Cast<UPrimitiveComponent>(Car->GetRootComponent()) : nullptr;
	if (!Motor || !Hull || !Audio || !CrashWall.IsValid())
	{
		Hear(TEXT("crash: no car or no wall can be made"), false);
		NextSound();
		return;
	}
	if (Part == 1 && T() > 1.5)
	{
		Motor->SetProtected(true);
		const FVector Door = Motor->GetDoorTransform(0).GetLocation();
		this->Put(Door + (Door - Car->GetActorLocation()).GetSafeNormal2D() * 60.0, Car->GetActorLocation());
		Motor->TryEnter(Me(), 0);
		Next();
	}
	else if (Part == 2)
	{
		if (BCMissionWorld::VehicleOf(Me()) == Car.Get() && Hull->IsSimulatingPhysics() && T() > 5.0)
		{
			Record();
			Next();
		}
		else if (T() > 16.0)
		{
			Hear(TEXT("crash: the player does not get into the car"), false);
			NextSound();
		}
	}
	else if (Part == 3)
	{
		// Back to the start, and a moment of rest: to be set down and to start are changes of speed too.
		if (Count >= Num)
		{
			if (T() > 1.0)
			{
				StopRecord();
			}
			return;
		}
		Car->SetActorLocationAndRotation(From + FVector(0.0, 0.0, 15.0), RunWay.Rotation(), false, nullptr, ETeleportType::TeleportPhysics);
		Hull->SetPhysicsLinearVelocity(FVector::ZeroVector);
		Hull->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		Next();
	}
	else if (Part == 4 && T() > 1.2)
	{
		// Faster step by step, or the start would be heard as a blow.
		const double Speed = CrashSpeeds[Count] / 0.036;
		const double Now = FMath::Min(Speed, (T() - 1.2) * 1100.0);
		const double Left = Run - FVector::DotProduct(Car->GetActorLocation() - From, RunWay);
		const double Rolls = FVector::DotProduct(Car->GetVelocity(), RunWay);
		if (SoundMark[0] < 0.0)
		{
			SoundMark[0] = Tape();
			CrashesBefore = Audio->GetCrashes(Blow, Told);
		}
		// The nose is 2 to 2.5 m before the middle, and the wall stands 2 m behind the end of the run.
		if (Left > 60.0 && !(Now >= Speed && Rolls < Speed * 0.5 && T() > 3.0))
		{
			Hull->SetPhysicsLinearVelocity(RunWay * Now + FVector(0.0, 0.0, FMath::Min(Hull->GetPhysicsLinearVelocity().Z, 0.0)));
			if (T() < 20.0)
			{
				return;
			}
		}
		CrashMark[Count] = Tape();
		Next();
	}
	else if (Part == 5 && T() > 2.6)
	{
		CrashHeard[Count] = Audio->GetCrashes(Blow, Told) - CrashesBefore;
		CrashTold[Count] = Blow;
		if (Count == Num - 1)
		{
			Moment();
		}
		SoundMark[0] = -1.0;
		++Count;
		Part = 3;
		PartSince = FPlatformTime::Seconds();
	}
}

void FBCNextCheck::Judge(const BCSoundCheck::FTake& Take)
{
	using namespace BCSoundCheck;
	const double End = Take.GetSeconds();
	const auto Loud = [&Take](double First, double Last) { return Decibels(Take.Power(First, Last)); };
	double First = 0.0;
	double Last = End;
	if (End < SoundLength - 1.0)
	{
		Hear(FString::Printf(TEXT("%s: only %.1f of %.1f s were recorded"), Files[SoundPart], End, SoundLength), false);
	}
	else if (Loud(0.0, End) < -90.f)
	{
		Hear(FString::Printf(TEXT("%s: nothing at all is heard"), Files[SoundPart]), false);
	}
	else if (SoundPart == 0)
	{
		const FBCVoiceLine* Line = BCVoiceLines::Find(TalkLine, SoundBy);
		if (!bSoundVoiced || !Line)
		{
			Hear(FString::Printf(TEXT("talk: \"%s\" is not recorded, Knuckles is silent"), *TalkLine), false);
		}
		else
		{
			const FSpoken Voice = FindVoice(Take, SoundMark[0], *Line);
			const float Over = Voice.Loud - Voice.Around;
			Hear(FString::Printf(TEXT("talk: the voice is the recorded one (likeness %.2f, 0.60 wanted), %.0f dB, and %.0f dB over its pauses (12 wanted); the street before it %.0f dB; begins %.2f s after the subtitle (0.25 at most); %s"), Voice.Likeness, Voice.Loud, Over,
				Loud(0.5, 2.5), Voice.Late, Voice.bWhole ? TEXT("whole") : TEXT("its end is cut off")), Voice.Likeness >= 0.6f && Over >= 12.f && FMath::Abs(Voice.Late) <= 0.25f && Voice.bWhole);
		}
		First = SoundMark[0] - 1.5;
		Last = SoundMark[1] + 0.7;
	}
	else if (SoundPart == 1)
	{
		const float Street = Loud(0.5, 2.5);
		const float Idle = Loud(SoundMark[0] + 1.5, SoundMark[1] - 0.1);
		const float Pull = Loud(SoundMark[1] + 1.2, SoundMark[2]);
		const float Fast = Loud(SoundMark[2], SoundMark[2] + 2.4);
		const float Gaps = Holes(Take, SoundMark[0] + 1.5, SoundMark[1] - 0.1) + Holes(Take, SoundMark[1] + 1.2, SoundMark[2] + 2.4);
		const int32 Jumps = Clicks(Take, SoundMark[0] + 1.5, SoundMark[1] - 0.1) + Clicks(Take, SoundMark[1] + 1.2, SoundMark[2] + 2.4);
		Hear(FString::Printf(TEXT("car, at the wheel: street %.0f dB, standing %.0f (6 more wanted), driving off %.0f (10 more), at %.0f km/h %.0f (10 more); gaps %.2f s, clicks %d (1 at most)"), Street, Idle, Pull, Measured[0] * 0.036, Fast, Gaps, Jumps),
			Idle >= Street + 6.f && Pull >= Street + 10.f && Fast >= Street + 10.f && Measured[0] > 1100.0 && Gaps < 0.1f && Jumps <= 1);
		First = FMath::Max(SoundMark[0] - 1.0, SoundMark[2] - 11.0);
	}
	else if (SoundPart == 2)
	{
		const float Street = Loud(0.5, 2.5);
		const float Near = Loud(SoundMark[1] - 0.4, SoundMark[1] + 0.4);
		const float Far = Loud(SoundMark[0], SoundMark[0] + 0.6);
		const float Gaps = Holes(Take, SoundMark[1] - 1.5, SoundMark[1] + 1.5);
		const int32 Jumps = Clicks(Take, SoundMark[1] - 1.5, SoundMark[1] + 1.5);
		Hear(FString::Printf(TEXT("car, passing %.1f m away at 40 km/h: street %.0f dB, far off %.0f, beside the player %.0f (10 over the street wanted, 4 over far off); gaps %.2f s, clicks %d (1 at most)"), Measured[1] * 0.01, Street, Far, Near, Gaps, Jumps),
			Measured[1] < 900.0 && Near >= Street + 10.f && Near >= Far + 4.f && Gaps < 0.1f && Jumps <= 1);
		First = SoundMark[1] - 4.0;
		Last = SoundMark[1] + 3.0;
	}
	else if (SoundPart == 3)
	{
		TArray<float> All;
		Pieces(Take, SoundMark[0] - 0.15, SoundMark[0] + 0.5, 0.02, All);
		const float Street = Loud(0.5, 2.0);
		const float Bang = Rank(All, 1.f);
		const float Cut = Clipped(Take, SoundMark[0] - 0.15, SoundMark[0] + 1.0);
		Hear(FString::Printf(TEXT("shot: street %.0f dB, shot %.0f (20 more wanted), %.1f ms clipped (0.2 at most), the ears ring for %.1f s (6 at most), %.0f dB seven seconds later"), Street, Bang, Cut, Measured[2], Loud(SoundMark[0] + 7.0, SoundMark[0] + 9.0)),
			Bang >= Street + 20.f && Cut <= 0.2f && Measured[2] <= 6.0);
		const FBCVoiceLine* Line = BCVoiceLines::Find(AfterShot, AfterShotBy);
		if (SoundMark[1] < 0.0 || !Line)
		{
			Hear(TEXT("shot: nobody was there to speak after it"), false);
		}
		else
		{
			const FSpoken Voice = FindVoice(Take, SoundMark[1], *Line);
			Hear(FString::Printf(TEXT("voice %.1f s after the shot: likeness %.2f (0.60 wanted), %.0f dB, %.0f dB over its pauses (8 wanted)"), SoundMark[1] - SoundMark[0], Voice.Likeness, Voice.Loud, Voice.Loud - Voice.Around), Voice.Likeness >= 0.6f && Voice.Loud - Voice.Around >= 8.f);
		}
		First = SoundMark[0] - 1.0;
		Last = SoundMark[0] + 8.0;
	}
	else if (SoundPart == 4)
	{
		TArray<float> Quarters;
		TArray<float> Seconds;
		Pieces(Take, 0.0, End, 0.25, Quarters);
		Pieces(Take, 0.0, End, 1.0, Seconds);
		const float Whole = Loud(0.0, End);
		const float Most = Rank(Quarters, 1.f);
		const float Least = Rank(Seconds, 0.05f);
		Hear(FString::Printf(TEXT("street, one minute: %.0f dB (-24 at most), its loudest quarter of a second %.0f (-14 at most), its quietest seconds %.0f (-60 at least)"), Whole, Most, Least), Whole <= -24.f && Most <= -14.f && Least >= -60.f);
		FString Names;
		for (const TPair<FString, float>& One : SoundNames)
		{
			// 26 dB down: nobody notices it.
			if (One.Value > 0.05f)
			{
				Names += FString::Printf(TEXT("%s%s %.0f dB"), Names.IsEmpty() ? TEXT("") : TEXT(", "), *One.Key, Decibels(static_cast<double>(One.Value) * One.Value));
			}
		}
		Hear(Names.IsEmpty() ? FString(TEXT("street: no music and no train")) : TEXT("street: music or a train is heard: ") + Names, Names.IsEmpty());
		// The twelve seconds around the loudest moment.
		const int32 Top = Quarters.IndexOfByKey(Most);
		First = FMath::Clamp(Top * 0.25 - 6.0, 0.0, FMath::Max(0.0, End - 12.0));
		Last = First + 12.0;
	}
	else if (SoundPart == 6)
	{
		const FBCVoiceLine* Line = BCVoiceLines::FindKind(ByStreet, SoundVoice);
		if (!Line)
		{
			Hear(FString::Printf(TEXT("after a ride: \"%s\" is not recorded for %s"), ByStreet, *SoundVoice.ToString()), false);
		}
		else
		{
			const FSpoken Past = FindVoice(Take, SoundMark[0], *Line);
			const FSpoken Now = FindVoice(Take, SoundMark[2], *Line);
			Hear(FString::Printf(TEXT("a passer-by four metres away, before the police car %.0f dB (likeness %.2f), ten seconds after it, among running engines, %.0f dB (likeness %.2f, 0.45 wanted; 4 dB apart at most)"),
				Past.Loud, Past.Likeness, Now.Loud, Now.Likeness), Past.Likeness >= 0.6f && Now.Likeness >= 0.45f && FMath::Abs(Now.Loud - Past.Loud) <= 4.f);
		}
		First = SoundMark[1] - 4.0;
	}
	else if (SoundPart == 7)
	{
		constexpr int32 Num = static_cast<int32>(UE_ARRAY_COUNT(CrashSpeeds));
		FString Line = TEXT("crash against a wall:");
		bool bGood = true;
		float Past = Silence;
		for (int32 Index = 0; Index < Num; ++Index)
		{
			// The loudest fifth of a second around it, and the second before: the car rolls up to the wall.
			TArray<float> Around;
			Pieces(Take, CrashMark[Index] - 0.4, CrashMark[Index] + 1.6, 0.2, Around);
			TArray<float> Rolling;
			Pieces(Take, CrashMark[Index] - 1.4, CrashMark[Index] - 0.4, 0.2, Rolling);
			const float One = Rank(Around, 1.f);
			const float Before0 = Rank(Rolling, 0.5f);
			bGood &= CrashHeard[Index] == 1 && One > Before0 + 6.f && One > Past + 0.5f;
			Line += FString::Printf(TEXT(" %.0f km/h %.0f dB (before it %.0f), %.1f m/s, heard %d times;"), CrashSpeeds[Index], One, Before0, CrashTold[Index], CrashHeard[Index]);
			Past = One;
		}
		Hear(Line + TEXT(" each once, 6 dB over the engine and louder than the one before are wanted"), bGood);
	}
	else
	{
		const float Inside = Loud(0.5, SoundMark[0] - 0.3);
		const float Outside = Loud(SoundMark[0] + 2.0, End);
		const float Less = Decibels(Measured[0] * Measured[0]) - Decibels(FMath::Square(FMath::Max(Measured[1], 1.0e-3)));
		Hear(FString::Printf(TEXT("cafe: %s; inside %.0f dB (between -38 and -16), before the door %.0f; the record is %.0f dB quieter there (8 wanted)"), Measured[0] > 0.0 ? TEXT("the phonograph plays") : TEXT("no phonograph plays"), Inside, Outside, Less),
			Measured[0] > 0.0 && Inside >= -38.f && Inside <= -16.f && Less >= 8.f);
	}
	TArray<uint8> Small;
	Pack(Take, FMath::Max(0.0, First), FMath::Min(End, Last), Small);
	FFileHelper::SaveArrayToFile(Small, *(FPaths::ProjectSavedDir() / TEXT("CheckNext") / FString(Files[SoundPart]) + TEXT(".wav")));
}

#endif

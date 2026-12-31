#include "BCAudioParts.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCMissionsInterface.h"

namespace
{
	bool IsHot(FName Mood)
	{
		return Mood == TEXT("chase") || Mood == TEXT("shootout");
	}

	/** Two takes of the same bars. */
	bool HasTwoTakes(FName Mood)
	{
		return IsHot(Mood) || Mood == TEXT("tension");
	}
}

FName FBCAudioMusic::Choose(UBCAudioSubsystem& Audio, float DeltaTime)
{
	const APlayerController* Player = Audio.GetPlayer();
	const APlayerState* Me = Player ? Player->PlayerState.Get() : nullptr;

	// State first: somebody who joins in the middle of a mission gets its music too. The event only changes it sooner
	FName FromMission = Mission;
	bool bScene = false;
	if (const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(&Audio))
	{
		FBCMissionView View;
		if (Me && Missions->GetMissionView(Me, View))
		{
			bScene = View.bInCutscene;
			Audio.SetMixState(EBCMixState::Cutscene, TEXT("mission"), View.bInCutscene);
			if (!View.Music.IsNone() && View.Music != TEXT("none"))
			{
				FromMission = View.Music;
			}
		}
		else
		{
			Audio.SetMixState(EBCMixState::Cutscene, TEXT("mission"), false);
			FromMission = NAME_None;
			Mission = NAME_None;
		}
	}
	if (!Local.IsNone())
	{
		return Local == TEXT("silence") ? FName() : Local;
	}
	if (!UBCAudioSettings::Get().bScore)
	{
		// In the world music comes from somewhere: FBCAudioRadio, FBCAudioAmbience.
		return bScene && FromMission != TEXT("silence") ? FromMission : FName();
	}
	AskedFor = FromMission == Asked ? AskedFor + DeltaTime : 0.f;
	Asked = FromMission;
	// A job used to have music from its first to its last step. Outside of scenes, chases and shootouts a piece now has 45 seconds.
	const bool bGoesOn = bScene || IsHot(FromMission) || AskedFor < 45.f;
	if (!FromMission.IsNone() && bGoesOn)
	{
		return FromMission == TEXT("silence") ? FName() : FromMission;
	}

	const IBCLawInterface* Law = IBCLawInterface::Get(&Audio);
	const float Stars = Law && Me ? Law->GetHeat(Me) : 0.f;
	const float Guns = Audio.GetGunfire();
	Heat = FMath::Clamp(0.12f + Stars * 0.14f + Guns * 0.06f, 0.f, 1.f);
	const IBCCombatantInterface* Body = IBCCombatantInterface::Get(Audio.GetPerson());
	if (Body && Body->GetCondition() == EBCCondition::Down)
	{
		return TEXT("tension");
	}
	const IBCLawPlayerInterface* Mine = Me ? IBCLawPlayerInterface::Get(Me) : nullptr;
	Unseen = Guns > 0.5f || (Mine && Mine->IsSeen()) ? 0.f : Unseen + DeltaTime;
	if (Stars >= 1.f && Unseen > 12.f)
	{
		// Wanted, but nobody is behind them: no music, so that they hear the police come.
		Calm = NAME_None;
		CalmFor = FMath::Max(CalmFor, 120.f);
		return NAME_None;
	}
	if (!FromMission.IsNone())
	{
		return NAME_None;
	}
	if (Stars >= 1.f)
	{
		return Audio.GetVehicle() ? FName(TEXT("chase")) : Guns > 1.5f || Stars >= 3.f ? FName(TEXT("shootout")) : FName(TEXT("tension"));
	}
	if (Guns > 2.5f)
	{
		return TEXT("shootout");
	}

	// Calm: a piece now and then, and long silences for the world
	CalmFor -= DeltaTime;
	if (Audio.IsRadioHeard() || Audio.IsBandHeard())
	{
		Calm = NAME_None;
		CalmFor = FMath::Max(CalmFor, 30.f);
		return NAME_None;
	}
	if (CalmFor <= 0.f)
	{
		if (!Calm.IsNone())
		{
			Calm = NAME_None;
			const FVector2D Silence = UBCAudioSettings::Get().MusicSilence;
			CalmFor = FMath::FRandRange(static_cast<float>(Silence.X), static_cast<float>(Silence.Y));
		}
		else
		{
			const FBCSpace& Space = Audio.GetSpace();
			const float Dice = FMath::FRand();
			Calm = Space.Town == TEXT("boise_city") || Audio.GetWeather().Dust > 0.3f ? FName(TEXT("sorrow")) : Audio.IsNight() ? (Dice < 0.75f ? FName(TEXT("blues")) : FName(TEXT("romance"))) : Space.Town == TEXT("dallas") && Dice < 0.6f ? FName(TEXT("town")) : FName(TEXT("explore"));
			const FBCSoundEntry* Entry = Audio.Find(FName(*(TEXT("mus_") + Calm.ToString())));
			CalmFor = Entry ? FMath::Max(40.f, Entry->Seconds - 4.f) : 60.f;
		}
	}
	return Calm;
}

void FBCAudioMusic::Update(UBCAudioSubsystem& Audio, float DeltaTime)
{
	const FName Wanted = Choose(Audio, DeltaTime);
	if (Wanted != Mood)
	{
		// Out of the fire only when it stays quiet; between two hot pieces only when it lasts
		Cooling += DeltaTime;
		const float Patience = IsHot(Mood) && Local.IsNone() ? (IsHot(Wanted) ? 3.5f : 7.f) : 0.f;
		if (Cooling >= Patience)
		{
			const float Fade = IsHot(Wanted) ? 0.7f : Mood.IsNone() ? 0.3f : 2.8f;
			Low.Stop(Fade);
			High.Stop(Fade);
			Mood = Wanted;
			Cooling = 0.f;
			Level = 0.f;
			LowName = Mood.IsNone() ? FName() : FName(*(TEXT("mus_") + Mood.ToString() + (HasTwoTakes(Mood) ? TEXT("_lo") : TEXT(""))));
			HighName = HasTwoTakes(Mood) ? FName(*FString::Printf(TEXT("mus_%s_hi"), *Mood.ToString())) : FName();
		}
	}
	else
	{
		Cooling = 0.f;
	}
	if (LowName.IsNone())
	{
		return;
	}
	Level = FMath::FInterpTo(Level, Heat, DeltaTime, 0.8f);
	const bool bScore = !Calm.IsNone() && Mood == Calm;
	const float Whole = bScore ? 0.6f : 1.f;
	FBCDrive How;
	How.Sound = LowName;
	// Both takes go on all the time, never quite silent, so that they stay together
	How.Volume = Whole * (HighName.IsNone() ? 1.f : FMath::Max(0.02f, FMath::Cos(Level * UE_HALF_PI)));
	Low.Drive(Audio, How);
	if (!HighName.IsNone())
	{
		How.Sound = HighName;
		How.Volume = Whole * FMath::Max(0.02f, FMath::Sin(Level * UE_HALF_PI));
		High.Drive(Audio, How);
	}
}

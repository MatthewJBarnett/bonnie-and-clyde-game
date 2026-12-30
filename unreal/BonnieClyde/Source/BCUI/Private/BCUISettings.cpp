#include "BCUISettings.h"

#include "BCGameUserSettings.h"
#include "BCUIStyle.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Engine/Engine.h"
#include "Engine/UserInterfaceSettings.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
	const TCHAR* const OffOn = TEXT("Off|On");
	const FName PresetKey(TEXT("gfx.preset"));
	const FName WindowKey(TEXT("gfx.window"));
	const FName SizeKey(TEXT("gfx.size"));
	const FName VSyncKey(TEXT("gfx.vsync"));
	const FName LimitKey(TEXT("gfx.limit"));
	const FName DynamicKey(TEXT("gfx.dynamic"));
	const FName ScaleKey(TEXT("gfx.scale"));
	const float FrameLimits[] = { 30.f, 60.f, 90.f, 120.f, 0.f };

	const TArray<FIntPoint>& ScreenSizes()
	{
		static const TArray<FIntPoint> Sizes = []()
		{
			TArray<FIntPoint> Found;
			UKismetSystemLibrary::GetSupportedFullscreenResolutions(Found);
			if (Found.IsEmpty())
			{
				Found = { FIntPoint(1280, 720), FIntPoint(1920, 1080), FIntPoint(2560, 1440), FIntPoint(3840, 2160) };
			}
			return Found;
		}();
		return Sizes;
	}

	void SetVariable(const TCHAR* Name, float Value)
	{
		if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			Variable->Set(Value, ECVF_SetByGameSetting);
		}
	}
}

const TArray<FBCSettingDef>& UBCUISettings::Defs()
{
	static const TArray<FBCSettingDef> Table = {
		{ TEXT("gfx.preset"), TEXT("Picture"), TEXT("Quality"), TEXT("Sets everything below to suit. High is made for 60 frames a second at 1440 lines on a good card. Cinematic runs at 30."), 0, 4, 1, 2, TEXT("Low|Medium|High|Ultra|Cinematic") },
		{ TEXT("gfx.window"), TEXT("Picture"), TEXT("Window"), TEXT("Borderless lets you change to other programs at once."), 0, 2, 1, 1, TEXT("Full screen|Borderless|Window") },
		{ TEXT("gfx.size"), TEXT("Picture"), TEXT("Screen size"), TEXT("Used for full screen and for a window."), 0, 0, 1, 0, nullptr },
		{ TEXT("gfx.scale"), TEXT("Picture"), TEXT("Drawing size"), TEXT("The world is drawn at this share of the screen and rebuilt to full size. Lower is faster and softer."), 40, 100, 5, 67, nullptr },
		{ TEXT("gfx.dynamic"), TEXT("Picture"), TEXT("Adjust drawing size"), TEXT("Lowers the drawing size for a moment when the street fills up, to keep the picture smooth."), 0, 1, 1, 1, OffOn },
		{ TEXT("gfx.limit"), TEXT("Picture"), TEXT("Frame limit"), TEXT("A lower limit keeps the computer cooler."), 0, 4, 1, 1, TEXT("30|60|90|120|None") },
		{ TEXT("gfx.vsync"), TEXT("Picture"), TEXT("Wait for the screen"), TEXT("Stops the picture from tearing. Adds a little delay."), 0, 1, 1, 0, OffOn },
		{ TEXT("picture.brightness"), TEXT("Picture"), TEXT("Brightness"), TEXT("Turn it until the faint star on this page can only just be seen."), 70, 130, 2, 100, nullptr },
		{ TEXT("picture.blur"), TEXT("Picture"), TEXT("Motion blur"), TEXT("As a film camera would see it."), 0, 100, 10, 50, nullptr },
		{ TEXT("picture.grain"), TEXT("Picture"), TEXT("Film grain"), TEXT("The grain of the film stock."), 0, 1, 1, 1, OffOn },
		{ TEXT("camera.fov"), TEXT("Picture"), TEXT("Field of view"), TEXT("Wider shows more and feels faster."), 60, 100, 2, 75, nullptr },

		{ TEXT("audio.master"), TEXT("Sound"), TEXT("Everything"), TEXT("All sound together."), 0, 100, 5, 100, nullptr },
		{ TEXT("audio.music"), TEXT("Sound"), TEXT("Music"), TEXT("The score. The radio follows Radio."), 0, 100, 5, 80, nullptr },
		{ TEXT("audio.effects"), TEXT("Sound"), TEXT("Effects"), TEXT("Guns, engines, doors, steps."), 0, 100, 5, 100, nullptr },
		{ TEXT("audio.voices"), TEXT("Sound"), TEXT("Voices"), TEXT("What people say."), 0, 100, 5, 100, nullptr },
		{ TEXT("audio.ambience"), TEXT("Sound"), TEXT("Surroundings"), TEXT("Wind, birds, crowds and rain."), 0, 100, 5, 90, nullptr },
		{ TEXT("audio.radio"), TEXT("Sound"), TEXT("Radio"), TEXT("Sets in cars and houses."), 0, 100, 5, 80, nullptr },
		{ TEXT("audio.friends"), TEXT("Sound"), TEXT("Friends"), TEXT("Voices of the other players."), 0, 100, 5, 100, nullptr },
		{ TEXT("audio.ringing"), TEXT("Sound"), TEXT("Ringing ears"), TEXT("The high tone after explosions and shots close to the head. 0 leaves it out; everything else stays the same."), 0, 100, 10, 40, nullptr },
		{ TEXT("audio.mono"), TEXT("Sound"), TEXT("Same sound in both ears"), TEXT("For hearing with one ear."), 0, 1, 1, 0, OffOn },

		{ TEXT("camera.sensitivity"), TEXT("Controls"), TEXT("Mouse speed"), TEXT("How far the view turns."), 10, 300, 5, 100, nullptr },
		{ TEXT("camera.sensitivity_pad"), TEXT("Controls"), TEXT("Stick speed"), TEXT("How fast the view turns with a gamepad."), 10, 300, 5, 100, nullptr },
		{ TEXT("camera.sensitivity_aim"), TEXT("Controls"), TEXT("Speed while aiming"), TEXT("Part of the ordinary speed."), 20, 150, 5, 70, nullptr },
		{ TEXT("camera.invert"), TEXT("Controls"), TEXT("Turn up and down round"), TEXT("Push forward to look down."), 0, 1, 1, 0, OffOn },
		{ TEXT("input.sprint_toggle"), TEXT("Controls"), TEXT("Run"), TEXT("Hold the key, or press once to start and once to stop."), 0, 1, 1, 0, TEXT("Hold|Press") },
		{ TEXT("input.aim_toggle"), TEXT("Controls"), TEXT("Aim"), TEXT("Hold the key, or press once to start and once to stop."), 0, 1, 1, 0, TEXT("Hold|Press") },
		{ TEXT("input.wheel_toggle"), TEXT("Controls"), TEXT("Weapon wheel"), TEXT("Hold the key, or press once to open and once to choose."), 0, 1, 1, 0, TEXT("Hold|Press") },
		{ TEXT("input.interact_tap"), TEXT("Controls"), TEXT("Long presses"), TEXT("One tap can stand in for holding a key."), 0, 1, 1, 0, TEXT("Hold|Tap") },
		{ TEXT("input.aim_assist"), TEXT("Controls"), TEXT("Aiming help"), TEXT("Only for gamepads. Slows the view over a target."), 0, 100, 10, 50, nullptr },
		{ TEXT("input.vibration"), TEXT("Controls"), TEXT("Vibration"), TEXT("Of the gamepad."), 0, 100, 10, 70, nullptr },

		{ TEXT("hud.size"), TEXT("Screen"), TEXT("Size of everything"), TEXT("Letters, signs and pages together."), 80, 140, 5, 100, nullptr },
		{ TEXT("text.size"), TEXT("Screen"), TEXT("Size of letters"), TEXT("Letters only."), 80, 160, 5, 100, nullptr },
		{ TEXT("hud.map"), TEXT("Screen"), TEXT("Small map"), TEXT("Turning keeps ahead at the top."), 0, 2, 1, 1, TEXT("Off|Turning|North up") },
		{ TEXT("hud.reticle"), TEXT("Screen"), TEXT("Aiming mark"), TEXT("Four strokes that open with the spread of the shot, or one dot."), 0, 2, 1, 1, TEXT("Off|Strokes|Dot") },
		{ TEXT("hud.names"), TEXT("Screen"), TEXT("Names of friends"), TEXT("Over their heads and at the edge of the screen."), 0, 2, 1, 2, TEXT("Off|Near|Always") },
		{ TEXT("hud.hints"), TEXT("Screen"), TEXT("Hints"), TEXT("Short notes the first time something is possible."), 0, 1, 1, 1, OffOn },
		{ TEXT("hud.calm"), TEXT("Screen"), TEXT("Hide what is not needed"), TEXT("Health, ammunition and map leave the screen when nothing happens."), 0, 1, 1, 1, OffOn },
		{ TEXT("map.route"), TEXT("Screen"), TEXT("Red line to the goal"), TEXT("The shortest way along the roads, drawn on the map."), 0, 1, 1, 1, OffOn },
		{ TEXT("game.pause_alone"), TEXT("Screen"), TEXT("Stop time when alone"), TEXT("Pages stop the world only while nobody else is in the game. With friends the world always goes on."), 0, 1, 1, 1, OffOn },

		{ TEXT("subtitles.on"), TEXT("Ease"), TEXT("Subtitles"), TEXT("Everything people say in the story."), 0, 1, 1, 1, OffOn },
		{ TEXT("subtitles.ambient"), TEXT("Ease"), TEXT("Overheard talk"), TEXT("Also what passers-by and policemen say near you."), 0, 1, 1, 1, OffOn },
		{ TEXT("subtitles.size"), TEXT("Ease"), TEXT("Size of subtitles"), TEXT("Letters of the subtitles only."), 80, 200, 10, 100, nullptr },
		{ TEXT("subtitles.back"), TEXT("Ease"), TEXT("Dark behind subtitles"), TEXT("How dark the strip behind the letters is."), 0, 100, 10, 60, nullptr },
		{ TEXT("subtitles.speaker"), TEXT("Ease"), TEXT("Name of the speaker"), TEXT("Before each line, with an arrow when the speaker is out of view."), 0, 1, 1, 1, OffOn },
		{ TEXT("subtitles.time"), TEXT("Ease"), TEXT("Time to read"), TEXT("How long overheard lines and notes stay."), 100, 250, 10, 100, nullptr },
		{ TEXT("access.colour"), TEXT("Ease"), TEXT("Colour sight"), TEXT("Moves colours apart that are hard to tell."), 0, 3, 1, 0, TEXT("Ordinary|Weak green|Weak red|Weak blue") },
		{ TEXT("access.colour_strength"), TEXT("Ease"), TEXT("Strength of that"), TEXT("How far the colours are moved."), 0, 100, 10, 70, nullptr },
		{ TEXT("access.contrast"), TEXT("Ease"), TEXT("Strong contrast"), TEXT("Dark plates behind everything on the screen."), 0, 1, 1, 0, OffOn },
		{ TEXT("camera.shake"), TEXT("Ease"), TEXT("Camera shake"), TEXT("Explosions, crashes and running."), 0, 100, 10, 100, nullptr },
		{ TEXT("access.flash"), TEXT("Ease"), TEXT("Bright flashes"), TEXT("Muzzle flash, lightning, photographs. Turn down if flicker is a danger to you."), 0, 100, 10, 100, nullptr },
		{ TEXT("access.deafness"), TEXT("Ease"), TEXT("Deafness after shots"), TEXT("Loud bangs muffle the world for a while and leave gaps in the subtitles. 0 leaves both out for you. The people in the game still hear badly."), 0, 100, 10, 100, nullptr },
		{ TEXT("access.sound_signs"), TEXT("Ease"), TEXT("Signs for sounds"), TEXT("Shots and explosions are shown at the edge of the screen on the side they come from."), 0, 1, 1, 0, OffOn }
	};
	return Table;
}

const FBCSettingDef* UBCUISettings::FindDef(FName Key)
{
	static const TMap<FName, const FBCSettingDef*> Lookup = []()
	{
		TMap<FName, const FBCSettingDef*> Map;
		for (const FBCSettingDef& Def : Defs())
		{
			Map.Add(FName(Def.Key), &Def);
		}
		return Map;
	}();
	return Lookup.FindRef(Key);
}

float UBCUISettings::GetMax(const FBCSettingDef& Def) const
{
	return FName(Def.Key) == SizeKey ? static_cast<float>(ScreenSizes().Num() - 1) : Def.Max;
}

float UBCUISettings::GetValue(FName Key, float Default) const
{
	const FBCSettingDef* Def = FindDef(Key);
	if (!Def)
	{
		return Default;
	}
	if (const UBCGameUserSettings* Graphics = UBCGameUserSettings::Get())
	{
		if (Key == PresetKey) { return static_cast<float>(Graphics->GetPreset()); }
		if (Key == WindowKey) { return static_cast<float>(EWindowMode::ConvertIntToWindowMode(Graphics->GetFullscreenMode())); }
		if (Key == SizeKey)
		{
			const int32 Index = ScreenSizes().IndexOfByKey(Graphics->GetScreenResolution());
			return static_cast<float>(Index == INDEX_NONE ? ScreenSizes().Num() - 1 : Index);
		}
		if (Key == VSyncKey) { return Graphics->IsVSyncEnabled() ? 1.f : 0.f; }
		if (Key == DynamicKey) { return Graphics->IsDynamicResolutionEnabled() ? 1.f : 0.f; }
		if (Key == LimitKey)
		{
			const float Now = Graphics->GetFrameRateLimit();
			for (int32 Index = 0; Index < UE_ARRAY_COUNT(FrameLimits); ++Index)
			{
				if (FMath::IsNearlyEqual(FrameLimits[Index], Now, 1.f))
				{
					return static_cast<float>(Index);
				}
			}
			return 4.f;
		}
		if (Key == ScaleKey)
		{
			float Normalized = 0.f, Value = 0.f, Low = 0.f, High = 0.f;
			Graphics->GetResolutionScaleInformationEx(Normalized, Value, Low, High);
			return Value;
		}
	}
	const FBCUIValue* Found = Values.FindByPredicate([Key](const FBCUIValue& Item) { return Item.Key == Key; });
	return Found ? Found->Value : Def->Default;
}

void UBCUISettings::SetValue(FName Key, float Value)
{
	const FBCSettingDef* Def = FindDef(Key);
	if (!Def)
	{
		return;
	}
	Value = FMath::Clamp(Value, Def->Min, GetMax(*Def));

	UBCGameUserSettings* Graphics = UBCGameUserSettings::Get();
	if (Key.ToString().StartsWith(TEXT("gfx.")))
	{
		if (!Graphics)
		{
			return;
		}
		const int32 Whole = FMath::RoundToInt32(Value);
		if (Key == PresetKey)
		{
			Graphics->SetPreset(static_cast<EBCGraphicsPreset>(Whole));
			return;
		}
		if (Key == WindowKey || Key == SizeKey)
		{
			// Not saved yet: the page asks whether the picture is all right and then confirms or goes back.
			if (Key == WindowKey) { Graphics->SetFullscreenMode(EWindowMode::ConvertIntToWindowMode(Whole)); }
			else if (ScreenSizes().IsValidIndex(Whole)) { Graphics->SetScreenResolution(ScreenSizes()[Whole]); }
			Graphics->ApplyResolutionSettings(false);
			return;
		}
		if (Key == VSyncKey) { Graphics->SetVSyncEnabled(Whole > 0); }
		if (Key == DynamicKey) { Graphics->SetDynamicResolutionEnabled(Whole > 0); }
		if (Key == LimitKey) { Graphics->SetFrameRateLimit(FrameLimits[FMath::Clamp(Whole, 0, 4)]); }
		if (Key == ScaleKey) { Graphics->SetResolutionScaleValueEx(Value); }
		Graphics->ApplyNonResolutionSettings();
		Graphics->SaveSettings();
		return;
	}

	FBCUIValue* Found = Values.FindByPredicate([Key](const FBCUIValue& Item) { return Item.Key == Key; });
	if (!Found)
	{
		Found = &Values.AddDefaulted_GetRef();
		Found->Key = Key;
	}
	Found->Value = Value;
	SaveConfig();
}

FString UBCUISettings::Describe(const FBCSettingDef& Def) const
{
	const float Value = GetValue(FName(Def.Key), Def.Default);
	if (FName(Def.Key) == SizeKey)
	{
		const int32 Index = FMath::RoundToInt32(Value);
		return ScreenSizes().IsValidIndex(Index) ? FString::Printf(TEXT("%d x %d"), ScreenSizes()[Index].X, ScreenSizes()[Index].Y) : FString();
	}
	if (Def.Options)
	{
		TArray<FString> Names;
		FString(Def.Options).ParseIntoArray(Names, TEXT("|"));
		const int32 Index = FMath::RoundToInt32(Value);
		return Names.IsValidIndex(Index) ? Names[Index] : FString();
	}
	return FString::Printf(TEXT("%d%s"), FMath::RoundToInt32(Value), FName(Def.Key) == FName(TEXT("camera.fov")) ? TEXT("\u00b0") : TEXT(" %"));
}

void UBCUISettings::ResetTab(const FString& Tab)
{
	for (const FBCSettingDef& Def : Defs())
	{
		if (Tab == Def.Tab)
		{
			const FName Key(Def.Key);
			if (Key == PresetKey)
			{
				if (const UBCGameUserSettings* Graphics = UBCGameUserSettings::Get())
				{
					SetValue(Key, static_cast<float>(Graphics->DetectPreset()));
				}
			}
			else if (!Key.ToString().StartsWith(TEXT("gfx.")))
			{
				Values.RemoveAll([Key](const FBCUIValue& Item) { return Item.Key == Key; });
			}
		}
	}
	SaveConfig();
}

void UBCUISettings::Apply(const UObject* WorldContext) const
{
	const auto Read = [this](const TCHAR* Key) { return GetValue(FName(Key), 0.f); };
	BCStyle::SetTextScale(Read(TEXT("text.size")) / 100.f);
	GetMutableDefault<UUserInterfaceSettings>()->ApplicationScale = Read(TEXT("hud.size")) / 100.f;
	SetVariable(TEXT("r.MotionBlur.Scale"), Read(TEXT("picture.blur")) / 100.f);
	SetVariable(TEXT("r.FilmGrain"), Read(TEXT("picture.grain")));
	if (GEngine)
	{
		GEngine->DisplayGamma = 2.2f * Read(TEXT("picture.brightness")) / 100.f;
	}
	const EColorVisionDeficiency Kinds[] = { EColorVisionDeficiency::NormalVision, EColorVisionDeficiency::Deuteranope, EColorVisionDeficiency::Protanope, EColorVisionDeficiency::Tritanope };
	const int32 Kind = FMath::Clamp(FMath::RoundToInt32(Read(TEXT("access.colour"))), 0, 3);
	UWidgetBlueprintLibrary::SetColorVisionDeficiencyType(Kinds[Kind], Read(TEXT("access.colour_strength")) / 100.f, Kind > 0, false);
}

void UBCUISettings::MarkHintSeen(FName Id)
{
	if (!Id.IsNone() && !SeenHints.Contains(Id))
	{
		SeenHints.Add(Id);
		SaveConfig();
	}
}

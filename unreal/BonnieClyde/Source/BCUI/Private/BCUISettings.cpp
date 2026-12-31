#include "BCUISettings.h"

#include "BCGameUserSettings.h"
#include "BCInputSubsystem.h"
#include "BCReady.h"
#include "BCUIStyle.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Engine/Engine.h"
#include "Engine/UserInterfaceSettings.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"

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
		else
		{
			BCReady::Silent(FName(Name), TEXT("This engine has no such setting: the slider in the menu does nothing."));
		}
	}
}

namespace
{
	/** Until something else is noticed (UBCUISettings::NoteMouseWheel): a Mac is a laptop with a trackpad. A test plays with the plain keys. */
	float UsualHands()
	{
		return PLATFORM_MAC && !FApp::IsUnattended() ? 1.f : 0.f;
	}
}

const TArray<FBCSettingDef>& UBCUISettings::Defs()
{
	static const TArray<FBCSettingDef> Table = {
		{ TEXT("gfx.preset"), TEXT("Picture"), TEXT("Quality"), TEXT("Low: for old computers and small laptops. Medium: for newer laptops. High: for a good gaming computer. Ultra: for a very fast one. Cinematic: looks the best, but slow. If the game doesn't run smoothly, choose a lower one."), 0, 4, 1, 2, TEXT("Low, fastest|Medium|High, looks great|Ultra, very fast PC|Cinematic, slow") },
		{ TEXT("gfx.window"), TEXT("Picture"), TEXT("Full screen or window"), TEXT("Borderless also fills the screen, and lets you switch quickly to other programs."), 0, 2, 1, 1, TEXT("Full screen|Borderless|Window") },
		{ TEXT("gfx.size"), TEXT("Picture"), TEXT("Screen size"), TEXT("Used for full screen and for a window."), 0, 0, 1, 0, nullptr },
		{ TEXT("gfx.scale"), TEXT("Picture"), TEXT("Sharpness of the picture"), TEXT("The world is drawn at this percentage of the screen size and then enlarged. Lower is faster, but less sharp."), 40, 100, 5, 67, nullptr },
		{ TEXT("gfx.dynamic"), TEXT("Picture"), TEXT("Adjust sharpness automatically"), TEXT("Makes the picture a little less sharp for a moment when there's a lot to draw, so the game stays smooth."), 0, 1, 1, 1, OffOn },
		{ TEXT("gfx.limit"), TEXT("Picture"), TEXT("Pictures per second, at most"), TEXT("More pictures per second look smoother. Fewer keep the computer cooler and quieter."), 0, 4, 1, 1, TEXT("30|60|90|120|None") },
		{ TEXT("gfx.vsync"), TEXT("Picture"), TEXT("No torn pictures (VSync)"), TEXT("Turn this on if you see lines running across the picture. The mouse will respond a little more slowly."), 0, 1, 1, 0, OffOn },
		{ TEXT("picture.brightness"), TEXT("Picture"), TEXT("Brightness"), TEXT("Adjust it until you can barely see the faint star on this page."), 70, 130, 2, 100, nullptr },
		{ TEXT("picture.blur"), TEXT("Picture"), TEXT("Motion blur"), TEXT("Makes fast movement look blurred, like in a movie. Turn it off if it makes you feel sick."), 0, 100, 10, 50, nullptr },
		{ TEXT("picture.grain"), TEXT("Picture"), TEXT("Film grain"), TEXT("Adds fine grain to the picture, like in an old movie."), 0, 1, 1, 1, OffOn },
		{ TEXT("camera.fov"), TEXT("Picture"), TEXT("How wide you see"), TEXT("A higher number shows more at the sides, and everything looks a little farther away."), 60, 100, 2, 75, nullptr },

		{ TEXT("audio.master"), TEXT("Sound"), TEXT("All sound"), TEXT("Turns all sound up or down together."), 0, 100, 5, 100, nullptr },
		{ TEXT("audio.music"), TEXT("Sound"), TEXT("Music"), TEXT("The game's music. Music from radios has its own setting below."), 0, 100, 5, 80, nullptr },
		{ TEXT("audio.effects"), TEXT("Sound"), TEXT("Effects"), TEXT("Guns, engines, doors, footsteps."), 0, 100, 5, 100, nullptr },
		{ TEXT("audio.voices"), TEXT("Sound"), TEXT("Voices"), TEXT("What the people in the game say."), 0, 100, 5, 100, nullptr },
		{ TEXT("audio.ambience"), TEXT("Sound"), TEXT("Surroundings"), TEXT("Wind, birds, crowds and rain."), 0, 100, 5, 90, nullptr },
		{ TEXT("audio.radio"), TEXT("Sound"), TEXT("Radio"), TEXT("The radio in a car. Its key is off at first: turn it on in the menu, under More keys."), 0, 100, 5, 80, nullptr },
		{ TEXT("audio.friends"), TEXT("Sound"), TEXT("Voice chat"), TEXT("How loud the other players are when they talk to you."), 0, 100, 5, 100, nullptr },
		{ TEXT("audio.ringing"), TEXT("Sound"), TEXT("Ringing ears"), TEXT("The ringing after explosions and shots close to your head. 0 turns it off; everything else stays the same."), 0, 100, 10, 40, nullptr },
		{ TEXT("access.deafness"), TEXT("Sound"), TEXT("Deafness after shots"), TEXT("Loud bangs muffle the world for a while and leave gaps in the subtitles. 0 turns both off for you. People in the game still can't hear well."), 0, 100, 10, 100, nullptr },
		{ TEXT("audio.mono"), TEXT("Sound"), TEXT("Same sound in both ears"), TEXT("For players who hear with one ear."), 0, 1, 1, 0, OffOn },

		{ TEXT("input.play"), TEXT("Controls"), TEXT("How you play"), TEXT("Trackpad or keys only: your right hand looks around, your left hand does everything else. One key starts and stops aiming, and the jump key shoots while you aim. The menu has a list of the keys."), 0, 2, 1, UsualHands(), TEXT("Mouse|Trackpad or keys only|Gamepad") },
		{ TEXT("camera.sensitivity"), TEXT("Controls"), TEXT("Mouse and trackpad speed"), TEXT("How far the view turns when you move the mouse or a finger on the trackpad."), 10, 300, 5, 100, nullptr },
		{ TEXT("camera.sensitivity_pad"), TEXT("Controls"), TEXT("Stick and arrow key speed"), TEXT("How fast the view turns with a gamepad or with the arrow keys."), 10, 300, 5, 100, nullptr },
		{ TEXT("camera.sensitivity_aim"), TEXT("Controls"), TEXT("Speed while aiming"), TEXT("How fast the view turns while you aim, compared to the normal speed."), 20, 150, 5, 70, nullptr },
		{ TEXT("camera.invert"), TEXT("Controls"), TEXT("Invert up and down"), TEXT("When this is on, push the mouse or stick forward to look down."), 0, 1, 1, 0, OffOn },
		{ TEXT("input.sprint_toggle"), TEXT("Controls"), TEXT("Run"), TEXT("Hold the key, or press once to start and once to stop."), 0, 1, 1, 0, TEXT("Hold|Press") },
		{ TEXT("input.aim_toggle"), TEXT("Controls"), TEXT("Aim"), TEXT("Hold the key, or press once to start and once to stop."), 0, 1, 1, UsualHands(), TEXT("Hold|Press") },
		{ TEXT("input.crouch_toggle"), TEXT("Controls"), TEXT("Crouch"), TEXT("Hold the key, or press once to crouch and once to stand up."), 0, 1, 1, 1, TEXT("Hold|Press") },
		{ TEXT("input.wheel_toggle"), TEXT("Controls"), TEXT("Weapon wheel"), TEXT("Hold the key, or press once to open and once to choose."), 0, 1, 1, 0, TEXT("Hold|Press") },
		{ TEXT("input.interact_tap"), TEXT("Controls"), TEXT("Actions that take time"), TEXT("Hold the key until the action is done, or tap it once."), 0, 1, 1, 0, TEXT("Hold|Tap") },
		{ TEXT("input.aim_assist"), TEXT("Controls"), TEXT("Aiming help"), TEXT("For gamepads, trackpads and the arrow keys. Helps you keep the sights on a person."), 0, 100, 10, 50, nullptr },
		{ TEXT("input.vibration"), TEXT("Controls"), TEXT("Vibration"), TEXT("How strongly the gamepad vibrates."), 0, 100, 10, 70, nullptr },

		{ TEXT("camera.distance"), TEXT("Controls"), TEXT("Camera distance"), TEXT("How far the camera stays behind you and behind your car."), 70, 150, 10, 100, nullptr },

		{ TEXT("hud.size"), TEXT("Screen"), TEXT("Size of everything"), TEXT("Text, icons and pages together."), 80, 160, 5, 125, nullptr },
		{ TEXT("text.size"), TEXT("Screen"), TEXT("Size of letters"), TEXT("Letters only."), 80, 160, 5, 100, nullptr },
		{ TEXT("hud.map"), TEXT("Screen"), TEXT("Small map"), TEXT("Turning: what is in front of you is at the top. North up: north is always at the top."), 0, 2, 1, 1, TEXT("Off|Turning|North up") },
		{ TEXT("hud.reticle"), TEXT("Screen"), TEXT("Aiming mark"), TEXT("Four lines that move apart when your aim is less accurate, or one dot."), 0, 2, 1, 1, TEXT("Off|Lines|Dot") },
		{ TEXT("hud.names"), TEXT("Screen"), TEXT("Names of friends"), TEXT("Over their heads and at the edge of the screen."), 0, 2, 1, 2, TEXT("Off|Near|Always") },
		{ TEXT("hud.hints"), TEXT("Screen"), TEXT("Hints"), TEXT("Short messages that explain something when you can do it for the first time."), 0, 1, 1, 1, OffOn },
		// Its name was hud.calm, and it was on. A new name, so that settings files from before hide nothing.
		{ TEXT("hud.quiet"), TEXT("Screen"), TEXT("Hide what you don't need"), TEXT("Health and weapon disappear from the screen when nothing is going on."), 0, 1, 1, 0, OffOn },
		{ TEXT("map.route"), TEXT("Screen"), TEXT("Red line to your destination"), TEXT("The shortest way along the roads, drawn on the map."), 0, 1, 1, 1, OffOn },
		{ TEXT("game.pause_alone"), TEXT("Screen"), TEXT("Pause when playing alone"), TEXT("The game pauses while you read the map, a menu or a question of a job. It never pauses when friends are in the game."), 0, 1, 1, 1, OffOn },

		{ TEXT("subtitles.on"), TEXT("Reading and seeing"), TEXT("Subtitles"), TEXT("Everything people say in the story."), 0, 1, 1, 1, OffOn },
		{ TEXT("subtitles.ambient"), TEXT("Reading and seeing"), TEXT("Overheard talk"), TEXT("Also what passers-by and policemen say near you."), 0, 1, 1, 1, OffOn },
		{ TEXT("subtitles.letters"), TEXT("Reading and seeing"), TEXT("Size of subtitles"), TEXT("How big the subtitles are."), 0, 2, 1, 1, TEXT("Small|Medium|Large") },
		{ TEXT("subtitles.back"), TEXT("Reading and seeing"), TEXT("Dark behind subtitles"), TEXT("How dark the background behind the subtitles is."), 0, 100, 10, 60, nullptr },
		{ TEXT("subtitles.speaker"), TEXT("Reading and seeing"), TEXT("Speaker's name"), TEXT("Shown before each line, with an arrow when you can't see the speaker."), 0, 1, 1, 1, OffOn },
		{ TEXT("subtitles.time"), TEXT("Reading and seeing"), TEXT("Time to read"), TEXT("How long subtitles and notes stay on the screen."), 100, 250, 10, 100, nullptr },
		{ TEXT("access.colour"), TEXT("Reading and seeing"), TEXT("Color blind mode"), TEXT("Changes the colors that are hard for you to tell apart."), 0, 3, 1, 0, TEXT("Off|Green weakness|Red weakness|Blue weakness") },
		{ TEXT("access.colour_strength"), TEXT("Reading and seeing"), TEXT("Color blind mode strength"), TEXT("How much the colors are changed."), 0, 100, 10, 70, nullptr },
		{ TEXT("access.contrast"), TEXT("Reading and seeing"), TEXT("Strong contrast"), TEXT("Puts a dark background behind all text and icons on the screen."), 0, 1, 1, 0, OffOn },
		{ TEXT("camera.shake"), TEXT("Reading and seeing"), TEXT("Camera shake"), TEXT("How much the picture shakes in explosions, crashes and shooting."), 0, 100, 10, 100, nullptr },
		{ TEXT("access.flash"), TEXT("Reading and seeing"), TEXT("Bright flashes"), TEXT("Muzzle flashes, lightning, camera flashes. Turn this down if flashing lights are dangerous for you."), 0, 100, 10, 100, nullptr },
		{ TEXT("access.sound_signs"), TEXT("Reading and seeing"), TEXT("Signs for sounds"), TEXT("Shots and explosions are shown at the edge of the screen on the side they come from."), 0, 1, 1, 0, OffOn }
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
	if (Key == TEXT("input.play"))
	{
		// Goes with it: a key that has to be held is a finger less.
		SetValue(TEXT("input.aim_toggle"), FMath::RoundToInt32(Value) == 1 ? 1.f : 0.f);
	}
	SaveConfig();
}

bool UBCUISettings::NoteMouseWheel()
{
	static const FName Play(TEXT("input.play"));
	if (FMath::RoundToInt32(GetValue(Play, 0.f)) != 1 || Values.ContainsByPredicate([](const FBCUIValue& Item) { return Item.Key == Play; }))
	{
		// Chosen by hand, or right already.
		return false;
	}
	SetValue(Play, 0.f);
	return true;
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
	if (Def.Min <= 0.f && Value < 0.5f)
	{
		return TEXT("Off");
	}
	return FString::Printf(TEXT("%d%s"), FMath::RoundToInt32(Value), FName(Def.Key) == FName(TEXT("camera.fov")) ? TEXT("\u00b0") : TEXT("%"));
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
	if (UBCInputSubsystem* Keys = UBCInputSubsystem::Get(WorldContext))
	{
		Keys->SetOneHand(FMath::RoundToInt32(Read(TEXT("input.play"))) == 1);
	}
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

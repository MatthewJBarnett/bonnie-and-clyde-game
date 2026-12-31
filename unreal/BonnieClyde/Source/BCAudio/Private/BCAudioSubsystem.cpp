#include "BCAudioSubsystem.h"

#include "BCCsv.h"
#include "BCAudioLog.h"
#include "BCAudioParts.h"
#include "BCAudioPlayerComponent.h"
#include "BCAudioWorldComponent.h"
#include "BCEventSubsystem.h"
#include "BCGrowth.h"
#include "BCReady.h"
#include "BCGameFramework.h"
#include "BCSpokenLine.h"
#include "BCVoiceLines.h"
#include "CollisionQueryParams.h"
#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/HitResult.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCHearingInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProperties.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Sound/ReverbEffect.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"

namespace
{
	constexpr float SpeedOfSound = 343.f;
	const TCHAR* const BusNames[] = { TEXT("master"), TEXT("music"), TEXT("effects"), TEXT("ambience"), TEXT("voice"), TEXT("interface"), TEXT("radio"), TEXT("chat") };
	const TCHAR* const SettingNames[] = { TEXT("audio.master"), TEXT("audio.music"), TEXT("audio.effects"), TEXT("audio.ambience"), TEXT("audio.voices"), TEXT("audio.effects"), TEXT("audio.radio"), TEXT("audio.friends") };
	const TCHAR* const StateNames[] = { TEXT("menu"), TEXT("cutscene"), TEXT("focus"), TEXT("underwater"), TEXT("concussed") };
	static_assert(UE_ARRAY_COUNT(BusNames) == static_cast<int32>(EBCVolume::Count), "One name per bus");
	static_assert(UE_ARRAY_COUNT(SettingNames) == static_cast<int32>(EBCVolume::Count), "One setting per bus");
	static_assert(UE_ARRAY_COUNT(StateNames) == static_cast<int32>(EBCMixState::Count), "One name per state");

	/** What a surface sounds like. Takes the combat module's words, and SurfaceType8 as the character module sends it. */
	FName Material(FName Surface)
	{
		static const TCHAR* const Physical[] = { TEXT("dirt"), TEXT("dirt"), TEXT("sand"), TEXT("grass"), TEXT("asphalt"), TEXT("stone"), TEXT("brick"), TEXT("plaster"), TEXT("wood"), TEXT("metal"), TEXT("glass"),
			TEXT("rubber"), TEXT("cloth"), TEXT("hay"), TEXT("foliage"), TEXT("paper"), TEXT("water"), TEXT("flesh"), TEXT("mud"), TEXT("gravel"), TEXT("leather") };
		FString Text = Surface.ToString();
		if (Text.RemoveFromStart(TEXT("SurfaceType")))
		{
			Text.RemoveFromStart(TEXT("_"));
			const int32 Number = FCString::Atoi(*Text);
			return FName(Physical[Number > 0 && Number < static_cast<int32>(UE_ARRAY_COUNT(Physical)) ? Number : 0]);
		}
		return Surface;
	}

	FName StepSound(FName Matter, bool bIndoors, bool bWet)
	{
		static const TMap<FName, FName> Map = { { TEXT("dirt"), TEXT("step_dirt") }, { TEXT("sand"), TEXT("step_sand") }, { TEXT("grass"), TEXT("step_grass") }, { TEXT("asphalt"), TEXT("step_stone") }, { TEXT("stone"), TEXT("step_stone") },
			{ TEXT("brick"), TEXT("step_stone") }, { TEXT("plaster"), TEXT("step_stone") }, { TEXT("wood"), TEXT("step_wood") }, { TEXT("metal"), TEXT("step_metal") }, { TEXT("glass"), TEXT("step_gravel") }, { TEXT("rubber"), TEXT("step_carpet") },
			{ TEXT("cloth"), TEXT("step_carpet") }, { TEXT("leather"), TEXT("step_carpet") }, { TEXT("hay"), TEXT("step_hay") }, { TEXT("foliage"), TEXT("step_leaves") }, { TEXT("paper"), TEXT("step_leaves") }, { TEXT("water"), TEXT("step_water") },
			{ TEXT("mud"), TEXT("step_mud") }, { TEXT("gravel"), TEXT("step_gravel") } };
		const FName* Found = Map.Find(Matter);
		FName Sound = Found ? *Found : FName(TEXT("step_dirt"));
		if (Sound == TEXT("step_wood") && !bIndoors)
		{
			Sound = TEXT("step_porch");
		}
		else if (Sound == TEXT("step_stone") && bIndoors)
		{
			Sound = TEXT("step_tile");
		}
		else if (bWet && (Sound == TEXT("step_dirt") || Sound == TEXT("step_grass")))
		{
			Sound = TEXT("step_mud");
		}
		return Sound;
	}

	FName ImpactSound(FName Matter)
	{
		static const TMap<FName, FName> Map = { { TEXT("asphalt"), TEXT("impact_stone") }, { TEXT("stone"), TEXT("impact_stone") }, { TEXT("brick"), TEXT("impact_stone") }, { TEXT("plaster"), TEXT("impact_stone") }, { TEXT("gravel"), TEXT("impact_stone") },
			{ TEXT("wood"), TEXT("impact_wood") }, { TEXT("paper"), TEXT("impact_wood") }, { TEXT("metal"), TEXT("impact_metal") }, { TEXT("glass"), TEXT("impact_glass") }, { TEXT("water"), TEXT("impact_water") }, { TEXT("flesh"), TEXT("impact_flesh") } };
		const FName* Found = Map.Find(Matter);
		return Found ? *Found : FName(TEXT("impact_dirt"));
	}

	/** A body on boards sounds hollow. And as long as a new sound is not imported, the older one that is most like it. */
	FName Fitting(const UBCAudioSubsystem& Audio, FName Sound, const FVector& At)
	{
		static const FName Fall(TEXT("body_fall"));
		static const FName FallOnWood(TEXT("body_fall_wood"));
		if (Sound == Fall && Audio.GetMetres(At) < 60.f)
		{
			FCollisionQueryParams Query(SCENE_QUERY_STAT(BCAudioFloor), true);
			Query.bReturnPhysicalMaterial = true;
			FHitResult Hit;
			const bool bWood = Audio.GetWorld()->LineTraceSingleByChannel(Hit, At + FVector(0.0, 0.0, 30.0), At - FVector(0.0, 0.0, 220.0), ECC_Visibility, Query)
				&& Material(FName(*FString::Printf(TEXT("SurfaceType%d"), static_cast<int32>(UPhysicalMaterial::DetermineSurfaceType(Hit.PhysMaterial.Get()))))) == TEXT("wood");
			return bWood && Audio.Find(FallOnWood) ? FallOnWood : Fall;
		}
		static const TMap<FName, FName> Older = { { TEXT("wallet_drop"), TEXT("pickup") }, { TEXT("gun_drop"), TEXT("drop") }, { TEXT("camera_press"), TEXT("camera") } };
		const FName* Other = Audio.Find(Sound) ? nullptr : Older.Find(Sound);
		return Other ? *Other : Sound;
	}

	bool IsFemale(const AActor* Who)
	{
		const IBCAIPerson* Known = Cast<IBCAIPerson>(Who);
		if (Known && Known->IsFemale())
		{
			return true;
		}
		static const TSet<FString> Names = { TEXT("bonnie"), TEXT("blanche"), TEXT("ma"), TEXT("st"), TEXT("stephanie"), TEXT("queenie"), TEXT("opal"), TEXT("lila"), TEXT("emma"), TEXT("cumie"), TEXT("nell"), TEXT("ada"), TEXT("ruby"), TEXT("rosa"), TEXT("ivy"), TEXT("sister"),
			TEXT("hattie"), TEXT("june"), TEXT("granny"), TEXT("irene"), TEXT("pearl"), TEXT("mabel"), TEXT("edna"), TEXT("viola"), TEXT("bessie"), TEXT("lottie"), TEXT("della"), TEXT("myrtle"), TEXT("velma"), TEXT("ora"), TEXT("lula"), TEXT("thelma"), TEXT("inez"),
			TEXT("beulah"), TEXT("gladys"), TEXT("jewel"), TEXT("eula"), TEXT("leona"), TEXT("estelle"), TEXT("mrs."), TEXT("mrs"), TEXT("miss") };
		FString Name;
		if (const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Who))
		{
			Name = Character->GetCastId().ToString();
		}
		if (const IBCAIPerson* Someone = Cast<IBCAIPerson>(Who))
		{
			Name = Someone->GetPersonName();
		}
		FString First, Rest;
		Name.ReplaceInline(TEXT("_"), TEXT(" "));
		if (!Name.Split(TEXT(" "), &First, &Rest))
		{
			First = Name;
		}
		return Names.Contains(First.ToLower());
	}

	/** Once for each line: somebody only murmurs, and why. */
	void TellMurmur(const FString& Line, FName Speaker, const TCHAR* Why)
	{
		static TSet<uint32> Told;
		bool bKnown = false;
		Told.Add(HashCombine(BCSpokenLine::Hash(Line), GetTypeHash(Speaker)), &bKnown);
		if (!bKnown)
		{
			UE_LOG(LogBCAudio, Warning, TEXT("Murmured, because %s: %s says \"%s\""), Why, *Speaker.ToString(), *Line);
		}
	}

	FVector PlaceOf(const FBCEvent& Event)
	{
		if (Event.Position.IsNearlyZero())
		{
			const AActor* Actor = Event.Instigator ? Event.Instigator.Get() : Event.Target.Get();
			return Actor ? Actor->GetActorLocation() : FVector::ZeroVector;
		}
		return Event.Position;
	}
}

// ---------------------------------------------------------------- loops

void FBCLoopVoice::Stop(float Fade)
{
	if (UAudioComponent* Voice = Component.Get())
	{
		Voice->bAutoDestroy = true;
		if (Voice->IsPlaying())
		{
			Voice->FadeOut(FMath::Max(Fade, 0.02f), 0.f);
		}
		else
		{
			Voice->DestroyComponent();
		}
	}
	Component.Reset();
	Sound = NAME_None;
	Quiet = 0.f;
}

bool FBCLoopVoice::IsPlaying() const
{
	const UAudioComponent* Voice = Component.Get();
	return Voice && Voice->IsPlaying();
}

void FBCLoopVoice::Drive(UBCAudioSubsystem& Audio, const FBCDrive& How)
{
	const FBCSoundEntry* Entry = How.Sound.IsNone() ? nullptr : Audio.Find(How.Sound);
	if (!How.Sound.IsNone() && (!Entry || Entry->Takes.IsEmpty() || !Entry->Takes[0]))
	{
		BCReady::Silent(FName(*(TEXT("sound ") + How.Sound.ToString())), TEXT("A sound that goes on, such as an engine or the wind, is not heard. build_all.py, step audio."));
	}
	const FName Shape = How.Shape.IsNone() && Entry ? Entry->Shape : How.Shape;
	const bool bHeard = Entry && Entry->Takes.Num() > 0 && How.Volume > 0.004f && (!How.At || Audio.GetMetres(*How.At) < UBCAudioSubsystem::GetReach(Shape));
	if (!bHeard)
	{
		// Keeps the voice a moment: most silences are short
		Quiet += Audio.GetWorld()->GetDeltaSeconds();
		if (UAudioComponent* Voice = Component.Get())
		{
			if (Quiet > 0.8f || !Entry)
			{
				Stop(0.15f);
			}
			else
			{
				Voice->SetVolumeMultiplier(0.f);
			}
		}
		return;
	}
	Quiet = 0.f;

	UAudioComponent* Voice = Component.Get();
	const bool bPlacedNow = How.At != nullptr;
	if (Voice && (Sound != How.Sound || bPlaced != bPlacedNow))
	{
		Stop(0.25f);
		Voice = nullptr;
	}
	const float Volume = How.Volume * Entry->Volume;
	const float Pitch = FMath::Clamp(How.Pitch, 0.1f, 4.f);
	if (!Voice)
	{
		// A finished single sound is not started again: the caller changes the name for the next one
		if (Sound == How.Sound && !Entry->bLoop)
		{
			return;
		}
		if (!Entry->bLoop && How.From >= Entry->Seconds - 0.05f)
		{
			Sound = How.Sound;
			return;
		}
		Voice = Audio.MakeVoice(*Entry, Entry->Takes[0], How.At, How.Shape, How.Bus, false);
		if (!Voice)
		{
			return;
		}
		Component = Voice;
		Sound = How.Sound;
		bPlaced = bPlacedNow;
		Voice->SetPitchMultiplier(Pitch);
		Voice->SetVolumeMultiplier(Volume);
		const float From = Entry->bLoop && Entry->Seconds > 0.1f ? FMath::Fmod(FMath::Max(How.From, 0.f), Entry->Seconds) : FMath::Max(How.From, 0.f);
		Voice->FadeIn(How.From > 0.f ? 0.12f : 0.25f, 1.f, From);
	}
	else
	{
		Voice->SetVolumeMultiplier(Volume);
		Voice->SetPitchMultiplier(Pitch);
		if (Entry->bLoop && !Voice->IsPlaying())
		{
			// Pushed out by something more important a moment ago
			Voice->Play(Entry->Seconds > 0.1f ? FMath::Fmod(FMath::Max(How.From, 0.f), Entry->Seconds) : 0.f);
		}
	}
	if (How.At)
	{
		Voice->SetWorldLocation(Audio.Place(*How.At));
	}
	Voice->SetLowPassFilterEnabled(How.LowPass > 0.f);
	if (How.LowPass > 0.f)
	{
		Voice->SetLowPassFilterFrequency(How.LowPass);
	}
}

// ---------------------------------------------------------------- life

bool UBCAudioSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return !IsRunningDedicatedServer() && Super::ShouldCreateSubsystem(Outer);
}

bool UBCAudioSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBCAudioSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCAudioSubsystem, STATGROUP_Tickables);
}

void UBCAudioSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	// A dedicated server started from the editor shares the process with the players
	if (InWorld.GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	Bank = UBCAudioSettings::Get().Bank.LoadSynchronous();
	AnswerReady();
	if (!Bank)
	{
		BCReady::Silent(TEXT("/Game/Generated/Audio/DA_AudioBank"), TEXT("There is no sound at all. build_all.py, step audio."));
		return;
	}
	FActorSpawnParameters Params;
	Params.ObjectFlags |= RF_Transient;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Rig = InWorld.SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Params);
	if (!Rig)
	{
		return;
	}

	BCGrowth::Watch(TEXT("sounds that go on"), this, 0, [this] { return static_cast<double>(Loops.Num() + Pending.Num()); });
	for (float& Ray : Rays)
	{
		Ray = 6000.f;
	}
	for (int32 At = 0; At < static_cast<int32>(EBCVolume::Count); ++At)
	{
		Volumes[At] = 1.f;
		Applied[At] = -1.f;
	}
	if (Bank->FaderMix)
	{
		UGameplayStatics::PushSoundMixModifier(this, Bank->FaderMix);
	}

	Cars = MakeShared<FBCAudioCars>();
	Ambience = MakeShared<FBCAudioAmbience>();
	Music = MakeShared<FBCAudioMusic>();
	Radio = MakeShared<FBCAudioRadio>();
	Chat = MakeShared<FBCAudioChat>();

	Listen(TEXT("BC.Event.CombatFX"), &UBCAudioSubsystem::OnCombat);
	Listen(TEXT("BC.Event.CharacterFX"), &UBCAudioSubsystem::OnCharacter);
	Listen(TEXT("BC.Event.VehicleFX"), &UBCAudioSubsystem::OnVehicle);
	Listen(TEXT("BC.Event.Train.Whistle"), &UBCAudioSubsystem::OnVehicle);
	Listen(TEXT("BC.Event.AI.Speech"), &UBCAudioSubsystem::OnSpeech);
	Listen(TEXT("BC.Event.BuildingFX.Door"), &UBCAudioSubsystem::OnWorldEvent);
	Listen(TEXT("BC.Event.Weather.Thunder"), &UBCAudioSubsystem::OnWorldEvent);
	Listen(TEXT("BC.Event.InteractionFX"), &UBCAudioSubsystem::OnWorldEvent);
	Listen(TEXT("BC.Event.EconomyFX.Cue"), &UBCAudioSubsystem::OnWorldEvent);
	Listen(TEXT("BC.Event.Time.Hour"), &UBCAudioSubsystem::OnWorldEvent);
	Listen(TEXT("BC.Event.Player.MoneyChanged"), &UBCAudioSubsystem::OnWorldEvent);
	Listen(TEXT("BC.Event.Mission.Collectible"), &UBCAudioSubsystem::OnMission);
	Listen(TEXT("BC.Event.MissionFX"), &UBCAudioSubsystem::OnMission);
	bReady = true;
}

void UBCAudioSubsystem::Deinitialize()
{
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Handle : Handles)
		{
			Events->StopListening(Handle.Key, Handle.Value);
		}
	}
	Handles.Reset();
	if (bReady && Bank)
	{
		for (int32 At = 0; At < static_cast<int32>(EBCMixState::Count); ++At)
		{
			const TObjectPtr<USoundMix>* Mix = Bank->States.Find(FName(StateNames[At]));
			if (bMixPushed[At] && Mix && *Mix)
			{
				UGameplayStatics::PopSoundMixModifier(this, *Mix);
			}
		}
		if (Bank->FaderMix)
		{
			UGameplayStatics::PopSoundMixModifier(this, Bank->FaderMix);
		}
	}
	bReady = false;
	Story = FStory();
	Prepared.Reset();
	Cars.Reset();
	Ambience.Reset();
	Music.Reset();
	Radio.Reset();
	Chat.Reset();
	Super::Deinitialize();
}

void UBCAudioSubsystem::AnswerReady()
{
	const auto HasDevice = [this](FString& Words)
	{
		if (GetWorld() && GetWorld()->GetAudioDeviceRaw())
		{
			return true;
		}
		Words = TEXT("this program runs without sound");
		return false;
	};
	BCReady::Watch(TEXT("sounds"), this, [this, HasDevice](FString& Words)
	{
		int32 Empty = 0;
		const int32 All = Bank ? Bank->Sounds.Num() : 0;
		for (int32 Index = 0; Index < All; ++Index)
		{
			const TArray<TObjectPtr<USoundBase>>& Takes = Bank->Sounds[Index].Takes;
			Empty += Takes.IsEmpty() || !Takes[0] ? 1 : 0;
		}
		const bool bWhole = bReady && Rig && All > 0 && Empty == 0;
		Words = FString::Printf(TEXT("%d in the bank, %d of them without a file, all sound at %.0f%%"), All, Empty, bReady ? Volumes[static_cast<int32>(EBCVolume::Master)] * 100.f : 0.f);
		if (!bWhole)
		{
			return BCReady::EAnswer::No;
		}
		return HasDevice(Words) ? BCReady::EAnswer::Yes : BCReady::EAnswer::NotNow;
	});
	BCReady::Watch(TEXT("engines"), this, [this, HasDevice](FString& Words)
	{
		if (!Bank || !Cars)
		{
			Words = TEXT("there are no sounds");
			return BCReady::EAnswer::No;
		}
		int32 Whole = 0;
		TArray<FString> Lost;
		for (const FBCEngineEntry& Engine : Bank->Engines)
		{
			int32 Layers = 0;
			for (int32 Layer = 0; Layer < 8; ++Layer)
			{
				const FBCSoundEntry* Loop = Bank->Find(FName(*FString::Printf(TEXT("eng_%s_%d_%s"), *Engine.Id.ToString(), Layer / 2, Layer % 2 == 0 ? TEXT("on") : TEXT("off"))));
				Layers += Loop && Loop->Takes.Num() > 0 && Loop->Takes[0] ? 1 : 0;
			}
			if (Layers == 8 && Engine.Rpm.Num() >= 4)
			{
				++Whole;
			}
			else
			{
				Lost.Add(Engine.Id.ToString());
			}
		}
		int32 Turning = 0;
		int32 Heard = 0;
		Cars->CountEngines(*this, Turning, Heard);
		Words = FString::Printf(TEXT("%d kinds of engine have their loops%s%s; %d engines run within 60 m, %d of them play"), Whole, Lost.IsEmpty() ? TEXT("") : TEXT(", not whole: "), *FString::Join(Lost, TEXT(" ")), Turning, Heard);
		if (Whole == 0 || !Lost.IsEmpty())
		{
			return BCReady::EAnswer::No;
		}
		if (!HasDevice(Words) || Turning == 0)
		{
			return BCReady::EAnswer::NotNow;
		}
		return Heard > 0 ? BCReady::EAnswer::Yes : BCReady::EAnswer::No;
	});
	BCReady::Watch(TEXT("voices"), this, [this](FString& Words)
	{
		TArray<FName> Names;
		BCVoiceLines::GetNames(Names);
		// The files cannot come or go while the program runs. In a project they are counted on the disk, which is quick; an app is asked for each.
		static int32 Found = INDEX_NONE;
		if (Found == INDEX_NONE)
		{
			TSet<FString> Files;
			if (!FPlatformProperties::RequiresCookedData())
			{
				TArray<FString> OnDisk;
				IFileManager::Get().FindFiles(OnDisk, *(FPaths::ProjectContentDir() / TEXT("Generated/Audio/Voices/*.uasset")), true, false);
				for (const FString& File : OnDisk)
				{
					Files.Add(FPaths::GetBaseFilename(File).ToLower());
				}
			}
			Found = 0;
			for (const FName Name : Names)
			{
				const FString Short = TEXT("S_") + Name.ToString().ToLower();
				Found += Files.Contains(Short.ToLower()) || (FPlatformProperties::RequiresCookedData() && FPackageName::DoesPackageExist(TEXT("/Game/Generated/Audio/Voices/") + Short)) ? 1 : 0;
			}
		}
		// And one of them is really opened.
		bool bOpens = false;
		for (int32 Index = 0; Index < FMath::Min(Names.Num(), 20) && !bOpens; ++Index)
		{
			const USoundBase* Sound = FindRecording(Names[Index]);
			bOpens = Sound && Sound->GetDuration() > 0.f;
		}
		Words = FString::Printf(TEXT("%d found of %d recorded lines, %s"), Found, Names.Num(), bOpens ? TEXT("they open") : TEXT("none of the first twenty opens"));
		return Names.Num() > 0 && Found >= Names.Num() * 0.98 && bOpens ? BCReady::EAnswer::Yes : BCReady::EAnswer::No;
	});
	BCReady::Watch(TEXT("surroundings"), this, [this, HasDevice](FString& Words)
	{
		int32 Wanted = 0;
		int32 Playing = 0;
		if (Ambience)
		{
			Ambience->CountBeds(Wanted, Playing);
		}
		Words = FString::Printf(TEXT("%d of %d sounds of wind, birds and rooms play"), Playing, Wanted);
		if (Playing > 0)
		{
			return BCReady::EAnswer::Yes;
		}
		return !HasDevice(Words) || (Ambience && Wanted == 0) ? BCReady::EAnswer::NotNow : BCReady::EAnswer::No;
	});
}

void UBCAudioSubsystem::Listen(const TCHAR* Tag, void (UBCAudioSubsystem::*Handler)(const FBCEvent&))
{
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	const FGameplayTag Found = FGameplayTag::RequestGameplayTag(FName(Tag), false);
	if (Events && Found.IsValid())
	{
		Handles.Emplace(Found, Events->Listen(Found, FBCEventDelegate::FDelegate::CreateUObject(this, Handler)));
	}
}

void UBCAudioSubsystem::Tick(float DeltaTime)
{
	CSV_SCOPED_TIMING_STAT(BC, Sound);
	Super::Tick(DeltaTime);
	if (!bReady || !Rig || !GetPlayer())
	{
		return;
	}
	UpdateContext(DeltaTime);
	UpdateSpace(DeltaTime);
	UpdateQueue();
	UpdateLoops();
	UpdateBody(DeltaTime);
	UpdateStory(DeltaTime);
	UpdateStreet();
	Cars->Update(*this, DeltaTime);
	Ambience->Update(*this, DeltaTime);
	Radio->Update(*this, DeltaTime);
	Music->Update(*this, DeltaTime);
	Chat->Update(*this, DeltaTime);
	UpdateMix(DeltaTime);
}

// ---------------------------------------------------------------- small answers

const FBCSoundEntry* UBCAudioSubsystem::Find(FName Sound) const
{
	return Bank ? Bank->Find(Sound) : nullptr;
}

float UBCAudioSubsystem::GetReach(FName Shape)
{
	// Metres, as in assets-src/audio/catalog.mjs
	static const TMap<FName, float> Reach = { { TEXT("tiny"), 25.f }, { TEXT("small"), 60.f }, { TEXT("medium"), 130.f }, { TEXT("large"), 350.f }, { TEXT("huge"), 900.f }, { TEXT("vast"), 2600.f }, { TEXT("sky"), 9000.f } };
	const float* Found = Reach.Find(Shape);
	return Found ? *Found : 130.f;
}

APlayerController* UBCAudioSubsystem::GetPlayer() const
{
	return GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
}

UBCAudioWorldComponent* UBCAudioSubsystem::GetWorldPart() const
{
	const AGameStateBase* State = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	return State ? State->FindComponentByClass<UBCAudioWorldComponent>() : nullptr;
}

float UBCAudioSubsystem::GetServerTime() const
{
	const AGameStateBase* State = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	return State ? static_cast<float>(State->GetServerWorldTimeSeconds()) : 0.f;
}

bool UBCAudioSubsystem::IsRadioHeard() const
{
	return Radio && Radio->IsHeard();
}

bool UBCAudioSubsystem::IsBandHeard() const
{
	return Ambience && Ambience->IsBandHeard();
}

float UBCAudioSubsystem::GetSetting(const TCHAR* Key, float Default) const
{
	const UBCUIServiceBase* UI = UBCUIServiceBase::Get(this);
	return UI ? UI->GetSetting(FName(Key), Default) : Default;
}

FVector UBCAudioSubsystem::Place(const FVector& At) const
{
	return bMono ? Ears.Location + Ears.Front * FVector::Dist(At, Ears.Location) : At;
}

float UBCAudioSubsystem::GetDoppler(const FVector& At, const FVector& Velocity) const
{
	const FVector Way = At - Ears.Location;
	const double Distance = Way.Size();
	if (Distance < 200.0)
	{
		return 1.f;
	}
	const float Away = static_cast<float>(FVector::DotProduct(Velocity - Ears.Velocity, Way) / Distance) * 0.01f;
	return SpeedOfSound / (SpeedOfSound + FMath::Clamp(Away, -80.f, 80.f));
}

// ---------------------------------------------------------------- single sounds

UAudioComponent* UBCAudioSubsystem::MakeVoice(const FBCSoundEntry& Entry, USoundBase* Source, const FVector* At, FName Shape, FName Bus, bool bOnce)
{
	if (!Source || !Rig || !Bank)
	{
		return nullptr;
	}
	const FName UsedShape = Shape.IsNone() ? Entry.Shape : Shape;
	UAudioComponent* Voice = NewObject<UAudioComponent>(Rig);
	Voice->bAutoActivate = false;
	Voice->bAutoDestroy = bOnce;
	Voice->bStopWhenOwnerDestroyed = true;
	Voice->bAllowSpatialization = At != nullptr;
	Voice->bIsUISound = Entry.Bus == TEXT("interface") || Entry.Bus == TEXT("music");
	Voice->bOverridePriority = true;
	Voice->Priority = FMath::Clamp(Entry.Priority * 10.f, 1.f, 100.f);
	if (At)
	{
		if (const TObjectPtr<USoundAttenuation>* Found = Bank->Shapes.Find(UsedShape))
		{
			Voice->AttenuationSettings = *Found;
		}
	}
	if (const TObjectPtr<USoundClass>* Found = Bank->Classes.Find(Bus.IsNone() ? Entry.Bus : Bus))
	{
		Voice->SoundClassOverride = *Found;
	}
	Voice->SetSound(Source);
	Voice->RegisterComponentWithWorld(GetWorld());
	if (At)
	{
		Voice->SetWorldLocation(Place(*At));
	}
	return Voice;
}

UAudioComponent* UBCAudioSubsystem::MakeSpeech(FName Recording, const FVector* At, FName Bus, bool bToMe, bool bCry)
{
	FBCSoundEntry Entry;
	Entry.Bus = TEXT("voice");
	// Cries carry further than talk.
	Entry.Shape = bCry ? TEXT("medium") : TEXT("small");
	// Before every engine (8). When more sounds are wanted than the machine plays, words are the last to go.
	Entry.Priority = bToMe ? 10.f : 9.f;
	UAudioComponent* Voice = MakeVoice(Entry, FindRecording(Recording), At, NAME_None, Bus, true);
	if (Voice && Voice->AttenuationSettings)
	{
		// One post or barrel between the camera and the mouth took five decibels and all high notes: two people who speak side by side sounded like two different rooms.
		FSoundAttenuationSettings Air = Voice->AttenuationSettings->Attenuation;
		Air.bEnableOcclusion = !bToMe;
		Air.OcclusionVolumeAttenuation = 0.75f;
		Air.OcclusionLowPassFilterFrequency = 2600.f;
		Voice->bOverrideAttenuation = true;
		Voice->AttenuationOverrides = Air;
	}
	if (Voice)
	{
		// The same for everybody who speaks. How far away they stand does the rest.
		Voice->SetVolumeMultiplier(At ? 1.25f : 1.f);
	}
	return Voice;
}

void UBCAudioSubsystem::Start(const FBCSoundEntry& Entry, const FVector* At, float Volume, float Pitch, float LowPass)
{
	const double Now = GetWorld()->GetTimeSeconds();
	FRunning& State = Running.FindOrAdd(Entry.Id);
	if (Entry.Takes.IsEmpty() || Now - State.Last < Entry.Gap)
	{
		return;
	}
	State.Voices.RemoveAll([](const TWeakObjectPtr<UAudioComponent>& Voice) { return !Voice.IsValid() || !Voice->IsPlaying(); });
	if (State.Voices.Num() >= FMath::Max(1, Entry.Limit))
	{
		State.Voices[0]->FadeOut(0.04f, 0.f);
		State.Voices.RemoveAt(0);
	}
	int32 Take = 0;
	if (Entry.Takes.Num() > 1)
	{
		Take = FMath::RandRange(0, Entry.Takes.Num() - 2);
		Take += Take >= State.LastTake && State.LastTake != INDEX_NONE ? 1 : 0;
	}
	UAudioComponent* Voice = MakeVoice(Entry, Entry.Takes[Take], At, NAME_None, NAME_None, true);
	if (!Voice)
	{
		return;
	}
	State.Last = Now;
	State.LastTake = Take;
	State.Voices.Add(Voice);
	Voice->SetVolumeMultiplier(FMath::Clamp(Volume, 0.f, 3.f) * Entry.Volume);
	Voice->SetPitchMultiplier(FMath::Clamp(Pitch * (1.f + FMath::FRandRange(-Entry.PitchSpread, Entry.PitchSpread)), 0.1f, 4.f));
	if (LowPass > 0.f)
	{
		Voice->SetLowPassFilterEnabled(true);
		Voice->SetLowPassFilterFrequency(LowPass);
	}
	Voice->Play();
	if (Entry.Duck > 0.f && At)
	{
		const float Near = 1.f - GetMetres(*At) / 60.f;
		if (Near > 0.f)
		{
			Duck(Entry.Duck * Near * FMath::Min(Volume, 1.f), 0.45f);
		}
	}
}

void UBCAudioSubsystem::Emit(FName Sound, const FVector& At, float Volume, float Pitch, float Delay, AActor* Follow, float LowPass)
{
	const FBCSoundEntry* Entry = Find(Sound);
	if (!Entry && !Sound.IsNone())
	{
		BCReady::Silent(FName(*(TEXT("sound ") + Sound.ToString())), TEXT("It is not in the list of sounds: nothing is heard. build_all.py, step audio."));
	}
	if (!Entry || Volume <= 0.005f)
	{
		return;
	}
	const float Metres = GetMetres(At);
	if (Metres > GetReach(Entry->Shape))
	{
		return;
	}
	if (Entry->bDelayed)
	{
		Delay += Metres / SpeedOfSound;
	}
	if (Delay < 0.03f)
	{
		Start(*Entry, &At, Volume, Pitch, LowPass);
		return;
	}
	if (Pending.Num() < 400)
	{
		FPending& Item = Pending.AddDefaulted_GetRef();
		Item.Time = GetWorld()->GetTimeSeconds() + Delay;
		Item.Sound = Sound;
		Item.At = At;
		Item.Follow = Follow;
		Item.bFollow = Follow != nullptr;
		Item.Volume = Volume;
		Item.Pitch = Pitch;
		Item.LowPass = LowPass;
	}
}

void UBCAudioSubsystem::EmitFlat(FName Sound, float Volume, float Pitch, float Delay)
{
	const FBCSoundEntry* Entry = Find(Sound);
	if (!Entry && !Sound.IsNone())
	{
		BCReady::Silent(FName(*(TEXT("sound ") + Sound.ToString())), TEXT("It is not in the list of sounds: nothing is heard. build_all.py, step audio."));
	}
	if (!Entry || Volume <= 0.005f)
	{
		return;
	}
	if (Delay < 0.03f)
	{
		Start(*Entry, nullptr, Volume, Pitch, 0.f);
	}
	else if (Pending.Num() < 400)
	{
		FPending& Item = Pending.AddDefaulted_GetRef();
		Item.Time = GetWorld()->GetTimeSeconds() + Delay;
		Item.Sound = Sound;
		Item.bFlat = true;
		Item.Volume = Volume;
		Item.Pitch = Pitch;
	}
}

void UBCAudioSubsystem::UpdateQueue()
{
	const double Now = GetWorld()->GetTimeSeconds();
	for (int32 At = Pending.Num() - 1; At >= 0; --At)
	{
		if (Pending[At].Time > Now)
		{
			continue;
		}
		const FPending Item = Pending[At];
		Pending.RemoveAtSwap(At);
		const FBCSoundEntry* Entry = Find(Item.Sound);
		const AActor* Follow = Item.Follow.Get();
		// Late by more than a moment (a hitch, a pause): better not at all
		if (!Entry || (Item.bFollow && !Follow) || Now - Item.Time > 0.5)
		{
			continue;
		}
		const FVector Where = Follow ? Follow->GetActorLocation() + FVector(0.0, 0.0, 60.0) : Item.At;
		Start(*Entry, Item.bFlat ? nullptr : &Where, Item.Volume, Item.Pitch, Item.LowPass);
	}
}

bool UBCAudioSubsystem::HasSound(FName Sound) const
{
	return Find(Sound) != nullptr;
}

void UBCAudioSubsystem::PlayAt(FName Sound, const FVector& Location, float Volume, float Pitch)
{
	if (bReady)
	{
		Emit(Fitting(*this, Sound, Location), Location, Volume, Pitch);
	}
}

void UBCAudioSubsystem::PlayFlat(FName Sound, float Volume, float Pitch)
{
	if (bReady)
	{
		EmitFlat(Fitting(*this, Sound, Ears.Location), Volume, Pitch);
	}
}

int32 UBCAudioSubsystem::StartLoop(FName Sound, USceneComponent* Attach, float Volume, float Pitch)
{
	if (!bReady || !Find(Sound))
	{
		return 0;
	}
	const int32 Handle = NextLoop++;
	FLoop& Loop = Loops.Add(Handle);
	Loop.Sound = Sound;
	Loop.Attach = Attach;
	Loop.bAttached = Attach != nullptr;
	Loop.Volume = Volume;
	Loop.Pitch = Pitch;
	return Handle;
}

void UBCAudioSubsystem::SetLoop(int32 Handle, float Volume, float Pitch)
{
	if (FLoop* Loop = Loops.Find(Handle))
	{
		Loop->Volume = Volume;
		Loop->Pitch = Pitch;
	}
}

void UBCAudioSubsystem::StopLoop(int32 Handle, float FadeSeconds)
{
	if (FLoop* Loop = Loops.Find(Handle))
	{
		Loop->Voice.Stop(FadeSeconds);
		Loops.Remove(Handle);
	}
}

void UBCAudioSubsystem::UpdateLoops()
{
	for (auto It = Loops.CreateIterator(); It; ++It)
	{
		FLoop& Loop = It.Value();
		const USceneComponent* Attach = Loop.Attach.Get();
		if (Loop.bAttached && !Attach)
		{
			Loop.Voice.Stop(0.2f);
			It.RemoveCurrent();
			continue;
		}
		const FVector Where = Attach ? Attach->GetComponentLocation() : FVector::ZeroVector;
		FBCDrive How;
		How.Sound = Loop.Sound;
		How.At = Attach ? &Where : nullptr;
		How.Volume = Loop.Volume;
		How.Pitch = Loop.Pitch;
		Loop.Voice.Drive(*this, How);
	}
}

// ---------------------------------------------------------------- speech

float UBCAudioSubsystem::Speak(AActor* Speaker, const FString& Line, FName SpeakerId)
{
	const float Seconds = BCSpokenLine::GetSeconds(Line);
	if (!bReady || Line.IsEmpty())
	{
		return Seconds;
	}
	if (bStoryVoiced && (Story.bOn || IsMixState(EBCMixState::Cutscene)))
	{
		// A recorded voice has the word. A murmur beside it would sound like a mistake; the words can still be read.
		return Seconds;
	}
	const FVector Where = Speaker ? Speaker->GetActorLocation() + FVector(0.0, 0.0, 60.0) : Ears.Location;
	if (Speaker && GetMetres(Where) > 60.f)
	{
		return Seconds;
	}
	MoveMouth(Speaker, Line, Seconds);
	SpeechDuck = FMath::Max(SpeechDuck, Seconds);

	const FName Recording = BCSpokenLine::GetRecordingName(Line);
	if (const FBCSoundEntry* Entry = Find(Recording))
	{
		if (Speaker)
		{
			Emit(Recording, Where, 1.f, 1.f, 0.f, Speaker);
		}
		else
		{
			EmitFlat(Recording);
		}
		return Entry->Seconds;
	}
	Murmur(Speaker, Line, SpeakerId, Seconds);
	return Seconds;
}

void UBCAudioSubsystem::MoveMouth(AActor* Speaker, const FString& Line, float Seconds) const
{
	if (!Speaker)
	{
		return;
	}
	// The lips follow the letters.
	if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Speaker))
	{
		Character->SpeakLine(Line, Seconds);
	}
	else if (IBCAIPerson* Someone = Cast<IBCAIPerson>(Speaker))
	{
		Someone->SpeakLine(Line, Seconds);
	}
	if (IBCAIService* People = Seconds > 0.f ? IBCAIService::Get(this) : nullptr)
	{
		People->NoticeVoice(Speaker, Seconds);
	}
}

void UBCAudioSubsystem::Murmur(AActor* Speaker, const FString& Line, FName SpeakerId, float Seconds)
{
	if (!UBCAudioSettings::Get().bMurmur)
	{
		return;
	}
	const FVector Where = Speaker ? Speaker->GetActorLocation() + FVector(0.0, 0.0, 60.0) : Ears.Location;
	// One person says one thing at a time
	const uint32 Key = Speaker ? Speaker->GetUniqueID() : 0u;
	const double Now = GetWorld()->GetTimeSeconds();
	if (SpeakingUntil.FindRef(Key) > Now)
	{
		Pending.RemoveAll([Speaker](const FPending& Item) { return Item.bFollow && Item.Follow.Get() == Speaker && Item.Sound.ToString().StartsWith(TEXT("syl_")); });
	}
	SpeakingUntil.Add(Key, Now + Seconds);
	if (SpeakingUntil.Num() > 64)
	{
		for (auto It = SpeakingUntil.CreateIterator(); It; ++It)
		{
			if (It.Value() < Now)
			{
				It.RemoveCurrent();
			}
		}
	}

	const FString Who = SpeakerId.IsNone() ? (Speaker ? Speaker->GetName() : FString(TEXT("narrator"))) : SpeakerId.ToString();
	const uint32 Hash = BCSpokenLine::Hash(Who);
	// A voice behind a fence: high and light, and nobody is there.
	const bool bChild = SpeakerId == TEXT("child");
	const TCHAR* Kind = bChild || IsFemale(Speaker) ? TEXT("f") : Hash % 5 == 0 ? TEXT("o") : Hash % 4 == 0 ? TEXT("l") : TEXT("m");
	const float Tone = bChild ? 1.42f : 0.93f + 0.01f * static_cast<float>(Hash % 15);
	TArray<BCSpokenLine::FSyllable> Syllables;
	BCSpokenLine::Split(Line, Syllables);
	for (const BCSpokenLine::FSyllable& Syllable : Syllables)
	{
		const FName Sound(*FString::Printf(TEXT("syl_%s_%d"), Kind, Syllable.Vowel));
		if (Speaker)
		{
			// As loud as a recorded voice (measured: 6 dB softer before). Who only murmurs is still somebody who speaks.
			Emit(Sound, Where, Syllable.Volume * 1.9f, Tone * Syllable.Pitch, Syllable.Time + 0.04f, Speaker);
		}
		else
		{
			EmitFlat(Sound, Syllable.Volume * 0.7f, Tone * Syllable.Pitch, Syllable.Time + 0.04f);
		}
	}
}

// ---------------------------------------------------------------- the story, recorded

USoundBase* UBCAudioSubsystem::FindRecording(FName Name) const
{
	const FString Short = TEXT("S_") + Name.ToString().ToLower();
	const FString Package = TEXT("/Game/Generated/Audio/Voices/") + Short;
	const TSoftObjectPtr<USoundBase> Sound{ FSoftObjectPath(Package + TEXT(".") + Short) };
	if (USoundBase* Loaded = Sound.Get())
	{
		return Loaded;
	}
	// Late, because somebody joined in the middle of a sentence. Only the head of the file: the sound itself is streamed.
	return FPackageName::DoesPackageExist(Package) ? Sound.LoadSynchronous() : nullptr;
}

void UBCAudioSubsystem::PrepareStory(FName Mission, const TArray<FString>& Lines, const TArray<FName>& Party)
{
	if (Mission == PreparedFor)
	{
		return;
	}
	PreparedFor = Mission;
	Prepared.Reset();
	TArray<FSoftObjectPath> Paths;
	TArray<FName> Names;
	for (const FString& Line : Lines)
	{
		BCVoiceLines::FindAll(Line, Party, Names);
	}
	for (const FName Name : Names)
	{
		const FString Short = TEXT("S_") + Name.ToString().ToLower();
		const FString Package = TEXT("/Game/Generated/Audio/Voices/") + Short;
		if (Paths.IsEmpty() && !FPackageName::DoesPackageExist(Package))
		{
			UE_LOG(LogBCAudio, Warning, TEXT("The voices of the story are not imported (SourceArt/audio/voices, then the step audio of build_all.py). People murmur."));
			return;
		}
		Paths.AddUnique(FSoftObjectPath(Package + TEXT(".") + Short));
	}
	if (Paths.Num() > 0)
	{
		Prepared = UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
	}
}

void UBCAudioSubsystem::StopStory()
{
	if (!Story.bOn)
	{
		return;
	}
	if (UAudioComponent* Voice = Story.Voice.Get())
	{
		Voice->FadeOut(0.06f, 0.f);
	}
	AActor* Speaker = Story.Speaker.Get();
	if (!Story.Line)
	{
		const bool bSomebody = Story.bFromSomebody;
		Pending.RemoveAll([Speaker, bSomebody](const FPending& Item) { return Item.bFlat != bSomebody && (!bSomebody || Item.Follow.Get() == Speaker) && Item.Sound.ToString().StartsWith(TEXT("syl_")); });
	}
	if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Speaker))
	{
		Character->SetVoiceLevel(0.f);
	}
	MoveMouth(Speaker, FString(), 0.f);
	SpeechDuck = 0.f;
	Story = FStory();
}

void UBCAudioSubsystem::SpeakStory(const FBCStoryLine& Line)
{
	StopStory();
	if (!bReady || Line.Text.IsEmpty() || Line.Seconds - Line.Into < 0.2f)
	{
		return;
	}
	Story.Line = Line.bVoiced ? BCVoiceLines::Find(Line.Text, Line.SpeakerId) : nullptr;
	if (Story.Line && !FindRecording(Story.Line->Name))
	{
		TellMurmur(Line.Text, Line.SpeakerId, TEXT("its recording is not imported"));
		Story.Line = nullptr;
	}
	else if (!Story.Line)
	{
		TellMurmur(Line.Text, Line.SpeakerId, BCVoiceLines::Find(Line.Text, Line.SpeakerId) ? TEXT("another line of this scene is not recorded") : TEXT("it is not recorded"));
	}
	Story.Speaker = Line.Speaker;
	Story.bFromSomebody = Line.Speaker != nullptr;
	Story.SpeakerId = Line.SpeakerId;
	Story.Text = Line.Text;
	Story.Seconds = Line.Seconds;
	Story.Start = GetWorld()->GetTimeSeconds() - Line.Into;
	Story.bWaits = true;
	Story.bOn = true;
	bStoryVoiced = Story.Line != nullptr;
	UpdateStory(0.f);
}

FVector UBCAudioSubsystem::MouthOf(const AActor& Speaker)
{
	static const FName Head(TEXT("head"));
	const ACharacter* Body = Cast<ACharacter>(&Speaker);
	const USkeletalMeshComponent* Mesh = Body ? Body->GetMesh() : nullptr;
	return Mesh && Mesh->DoesSocketExist(Head) ? Mesh->GetSocketLocation(Head) : Speaker.GetActorLocation() + FVector(0.0, 0.0, 60.0);
}

bool UBCAudioSubsystem::SpeakStreet(AActor* Speaker, const FString& Line, FName Kind)
{
	const FBCVoiceLine* Recorded = BCVoiceLines::FindKind(Line, Kind);
	const IBCAIPerson* Answering = Cast<IBCAIPerson>(Speaker);
	const bool bToMe = Answering && Answering->WasSaidTo(Cast<APawn>(Person.Get()));
	// Whoever is spoken to answers aloud, also while somebody of the job is still talking. A silent mouth looks like a fault.
	// The others only become quieter for that moment (GetRankVolume); nobody is silenced here.
	const bool bHushed = bStoryVoiced && IsMixState(EBCMixState::Cutscene);
	if (!bReady || !Speaker || !Recorded || GetMetres(Speaker->GetActorLocation()) > 60.f || bHushed)
	{
		// Speak knows what to do with all of these.
		return false;
	}
	const FString Short = TEXT("S_") + Recorded->Name.ToString().ToLower();
	const FString Package = TEXT("/Game/Generated/Audio/Voices/") + Short;
	if (!FPackageName::DoesPackageExist(Package))
	{
		TellMurmur(Line, Kind, TEXT("its recording is not imported"));
		return false;
	}
	// One person says one thing at a time.
	for (int32 Index = Street.Num() - 1; Index >= 0; --Index)
	{
		if (Street[Index].Speaker == Speaker)
		{
			if (UAudioComponent* Voice = Street[Index].Voice.Get())
			{
				Voice->FadeOut(0.06f, 0.f);
			}
			Street.RemoveAt(Index);
		}
	}
	Pending.RemoveAll([Speaker](const FPending& Item) { return Item.bFollow && Item.Follow.Get() == Speaker && Item.Sound.ToString().StartsWith(TEXT("syl_")); });
	FStreet& Said = Street.AddDefaulted_GetRef();
	Said.Speaker = Speaker;
	Said.Line = Recorded;
	Said.Tone = GetToneOf(*Speaker);
	Said.Start = GetWorld()->GetTimeSeconds();
	Said.bToMe = bToMe;
	Said.Loaded = UAssetManager::GetStreamableManager().RequestAsyncLoad(FSoftObjectPath(Package + TEXT(".") + Short));
	SpeechDuck = FMath::Max(SpeechDuck, Recorded->Seconds);
	return true;
}

void UBCAudioSubsystem::UpdateStreet()
{
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bWords = (Story.bOn && !Story.bWaits) || Street.ContainsByPredicate([](const FStreet& One) { return One.bToMe && One.Voice.IsValid(); });
	WordsHush = FMath::FInterpConstantTo(WordsHush, bWords ? 1.f : 0.f, static_cast<float>(GetWorld()->GetDeltaSeconds()), bWords ? 6.f : 2.f);
	for (int32 Index = Street.Num() - 1; Index >= 0; --Index)
	{
		FStreet& Said = Street[Index];
		AActor* Speaker = Said.Speaker.Get();
		// Nobody goes on talking who has been shot.
		const IBCAIPerson* Someone = Cast<IBCAIPerson>(Speaker);
		if (!Speaker || Now > Said.Start + Said.Line->Seconds / Said.Tone + 0.1 || (Someone && !Someone->IsAliveAndUp()))
		{
			if (UAudioComponent* Voice = Said.Voice.Get())
			{
				Voice->FadeOut(0.06f, 0.f);
			}
			Street.RemoveAt(Index);
			continue;
		}
		// Cries and orders carry further than talk.
		const EBCVoiceRank Rank = Someone ? Someone->GetLastRank() : EBCVoiceRank::Talk;
		const bool bCry = Rank == EBCVoiceRank::Fear || Rank == EBCVoiceRank::Direct;
		const FVector Mouth = PlaceStreet(Said);
		if (UAudioComponent* Voice = Said.Voice.Get())
		{
			Voice->SetWorldLocation(Mouth);
			Voice->SetVolumeMultiplier(GetRankVolume(Speaker));
		}
		else if (!Said.bWaits && Now < Said.Start + Said.Line->Seconds / Said.Tone - 0.5)
		{
			// Pushed out by too many other sounds: go on in the middle of the sentence.
			if (UAudioComponent* Again = MakeSpeech(Said.Line->Name, &Mouth, NAME_None, Said.bToMe, bCry))
			{
				Again->SetPitchMultiplier(Said.Tone);
				Again->SetVolumeMultiplier(GetRankVolume(Speaker));
				Again->Play(static_cast<float>(Now - Said.Start) * Said.Tone);
				Said.Voice = Again;
			}
		}
		else if (Said.bWaits && (!Said.Loaded.IsValid() || Said.Loaded->HasLoadCompleted()))
		{
			Said.bWaits = false;
			if (UAudioComponent* New = MakeSpeech(Said.Line->Name, &Mouth, NAME_None, Said.bToMe, bCry))
			{
				// It took a moment to load: from the beginning all the same, unless that was long.
				const float Late = static_cast<float>(Now - Said.Start);
				Said.Start = Late < 0.4f ? Now : Said.Start;
				New->SetPitchMultiplier(Said.Tone);
				New->SetVolumeMultiplier(GetRankVolume(Speaker));
				New->Play(Late < 0.4f ? 0.f : Late);
				Said.Voice = New;
				if (New->IsPlaying())
				{
					NoteHeard(Speaker, Someone ? Someone->GetLastLine() : FString(), Mouth);
				}
			}
		}
	}
}

FVector UBCAudioSubsystem::PlaceStreet(const FStreet& Said) const
{
	const FVector Mouth = MouthOf(*Said.Speaker);
	// Who answers the player is never further from the ears than across a counter, wherever the camera hangs.
	return Place(Said.bToMe ? Ears.Location + (Mouth - Ears.Location).GetClampedToMaxSize(400.0) : Mouth);
}

FVector UBCAudioSubsystem::PlaceStory(const AActor& Speaker) const
{
	const FVector Mouth = MouthOf(Speaker);
	const IBCCharacterInterface* Someone = Cast<IBCCharacterInterface>(&Speaker);
	const AActor* Ride = Someone ? Someone->GetSeat().Vehicle.Get() : Speaker.GetAttachParentActor();
	const bool bSameCar = Ride && Ride == Vehicle.Get();
	// A film has its microphone at the actors and not at the camera. In the same car nobody is behind a window. And what the story says is never quite out of hearing.
	// Ten metres are 6 dB. At the 22 of before a task was 17 dB softer than the same person beside you, and nobody understood it.
	const double Longest = bSameCar ? 130.0 : IsMixState(EBCMixState::Cutscene) ? 450.0 : 1000.0;
	const FVector Way = Mouth - Ears.Location;
	return Place(Ears.Location + Way.GetClampedToMaxSize(Longest));
}

void UBCAudioSubsystem::UpdateStory(float DeltaTime)
{
	const double Now = GetWorld()->GetTimeSeconds();
	AActor* Speaker = Story.Speaker.Get();
	if (Story.bOn && Story.bWaits && Now >= Story.Start)
	{
		Story.bWaits = false;
		const float From = static_cast<float>(Now - Story.Start);
		if (Story.Line)
		{
			const FVector At = Speaker ? PlaceStory(*Speaker) : Ears.Location;
			const FName Bus = Speaker || !Bank->Classes.Contains(TEXT("narration")) ? FName(TEXT("voice")) : FName(TEXT("narration"));
			if (UAudioComponent* Voice = MakeSpeech(Story.Line->Name, Speaker ? &At : nullptr, Bus, true))
			{
				Voice->Play(From < 0.06f ? 0.f : From);
				Story.Voice = Voice;
			}
		}
		else if (From < 0.5f)
		{
			Murmur(Speaker, Story.Text, Story.SpeakerId, Story.Seconds);
		}
		MoveMouth(Speaker, Story.Text, Story.Seconds - From);
		SpeechDuck = FMath::Max(SpeechDuck, Story.Seconds - From);
	}
	const bool bHeard = Story.bOn && !Story.bWaits && Story.Line;
	StoryHush = FMath::FInterpConstantTo(StoryHush, bHeard ? 1.f : 0.f, DeltaTime, bHeard ? 7.f : 2.5f);
	if (!Story.bOn || Story.bWaits)
	{
		return;
	}
	if (UAudioComponent* Voice = Story.Voice.Get(); Voice && Speaker)
	{
		Voice->SetWorldLocation(PlaceStory(*Speaker));
	}
	if (IBCCharacterInterface* Character = bHeard ? Cast<IBCCharacterInterface>(Speaker) : nullptr)
	{
		Character->SetVoiceLevel(FMath::Max(0.f, GetVoiceLevel(Speaker)));
	}
	if (Now > Story.Start + Story.Seconds + 0.1)
	{
		Story = FStory();
	}
}

float UBCAudioSubsystem::GetVoiceLevel(const AActor* Speaker) const
{
	if (!Speaker || !Story.bOn || Story.bWaits || !Story.Line || Story.Speaker.Get() != Speaker)
	{
		const FStreet* Said = Speaker ? Street.FindByPredicate([Speaker](const FStreet& One) { return One.Speaker == Speaker && One.Voice.IsValid(); }) : nullptr;
		return Said ? Said->Line->GetLevel(static_cast<float>(GetWorld()->GetTimeSeconds() - Said->Start) * Said->Tone) : -1.f;
	}
	return Story.Line->GetLevel(static_cast<float>(GetWorld()->GetTimeSeconds() - Story.Start));
}

void UBCAudioSubsystem::OnSpeech(const FBCEvent& Event)
{
	AActor* Speaker = Event.Instigator;
	if (const IBCAIPerson* Someone = Cast<IBCAIPerson>(Speaker))
	{
		const FName Kind = Someone->GetLastVoice();
		if (Kind == TEXT("scream"))
		{
			// Without words, from their mouth.
			if (!IsMixState(EBCMixState::Cutscene))
			{
				const FVector Mouth = MouthOf(*Speaker);
				const FName Sound = Someone->IsFemale() ? FName(TEXT("scream_f")) : FName(TEXT("scream_m"));
				Emit(Sound, Mouth, GetRankVolume(Speaker), GetToneOf(*Speaker), 0.f, Speaker);
				if (HasSound(Sound))
				{
					NoteHeard(Speaker, FString(), Mouth);
				}
			}
			return;
		}
		if (!Kind.IsNone() && !SpeakStreet(Speaker, Someone->GetLastLine(), Kind))
		{
			Speak(Speaker, Someone->GetLastLine(), Someone->GetPersonId());
		}
	}
	else if (Speaker)
	{
		// The law sends its shouts as the name of the event
		Speak(Speaker, Event.Name.ToString(), NAME_None);
	}
}

// ---------------------------------------------------------------- guns

void UBCAudioSubsystem::Shot(const FVector& At, FName Weapon)
{
	// The carbine has no recording of its own: the rifle, a shade lighter.
	const bool bLever = Weapon == TEXT("lever_rifle");
	const FString Recorded = bLever ? FString(TEXT("rifle")) : Weapon.ToString();
	const float Tone = bLever ? 1.07f : 1.f;
	const FName Near(*(TEXT("gun_") + Recorded));
	if (!Find(Near))
	{
		return;
	}
	const FName Middle(*(TEXT("mid_") + Recorded));
	const bool bHeavy = bLever || Weapon == TEXT("rifle") || Weapon == TEXT("bar") || Weapon == TEXT("shotgun") || Weapon == TEXT("sawed_off");
	const bool bFast = Weapon == TEXT("bar") || Weapon == TEXT("thompson");
	const float Metres = GetMetres(At);

	// Three recordings of the same shot, crossfaded by distance
	Emit(Near, At, Metres < 70.f ? 1.f : FMath::Clamp(1.f - (Metres - 70.f) / 130.f, 0.f, 1.f), Tone);
	Emit(Middle, At, FMath::Clamp((Metres - 60.f) / 70.f, 0.f, 1.f) * FMath::Clamp(1.f - (Metres - 450.f) / 350.f, 0.f, 1.f), Tone);
	Emit(bHeavy ? TEXT("far_heavy") : TEXT("far_light"), At, FMath::Clamp((Metres - 280.f) / 220.f, 0.f, 1.f), bHeavy ? 1.f : 1.1f);

	// What the place around the ears gives back
	const double Now = GetWorld()->GetTimeSeconds();
	if (Metres < 260.f && Now - LastTail > (bFast ? 0.16 : 0.05))
	{
		LastTail = Now;
		const FName Tail = Space.Name == TEXT("hall") || Space.Name == TEXT("cave") ? FName(TEXT("tail_hall")) : Space.Inside > 0.5f ? FName(TEXT("tail_room")) : Space.Name == TEXT("street") ? FName(TEXT("tail_town"))
			: Space.Name == TEXT("woods") ? FName(TEXT("tail_woods")) : Space.Name == TEXT("hills") ? FName(TEXT("tail_hills")) : FName(TEXT("tail_open"));
		Emit(Tail, At, bHeavy ? 1.f : 0.7f);
	}
	if (Metres < 14.f && Weapon != TEXT("revolver") && Weapon != TEXT("sawed_off"))
	{
		Emit(TEXT("shell_casing"), At - FVector(0.0, 0.0, 120.0), 1.f, 1.f, FMath::FRandRange(0.38f, 0.58f));
	}
	if (Metres < 40.f && (bLever || Weapon == TEXT("shotgun") || Weapon == TEXT("rifle")))
	{
		Emit(Weapon == TEXT("shotgun") ? TEXT("pump") : TEXT("bolt"), At, 1.f, bLever ? 1.15f : 1.f, Weapon == TEXT("shotgun") ? 0.3f : 0.4f);
	}
	if (Metres < 200.f)
	{
		Gunfire = FMath::Min(Gunfire + (Metres < 60.f ? 1.f : 0.5f), 12.f);
	}
	if (Metres < 6.f)
	{
		Concuss((Space.Inside > 0.5f ? 0.16f : 0.06f) * (bHeavy ? 1.3f : 0.8f));
	}
}

float UBCAudioSubsystem::GetToneOf(const AActor& Who)
{
	// Several people share one recorded voice. A little higher or lower each, always the same for the same one; whoever has a name keeps the voice as it was recorded.
	const IBCAIPerson* Someone = Cast<IBCAIPerson>(&Who);
	return Someone && Someone->GetPersonId().IsNone() ? 0.95f + 0.01f * static_cast<float>(BCSpokenLine::Hash(Who.GetName()) % 11) : 1.f;
}

float UBCAudioSubsystem::GetRankVolume(const AActor* Who) const
{
	const IBCAIPerson* Someone = Cast<IBCAIPerson>(Who);
	// As loud as in MakeSpeech.
	constexpr float Everybody = 1.25f;
	if (!Someone || Someone->WasSaidTo(Cast<APawn>(Person.Get())))
	{
		return Everybody;
	}
	const EBCVoiceRank Rank = Someone->GetLastRank();
	const float Loud = Rank == EBCVoiceRank::Fear ? 1.25f : Rank == EBCVoiceRank::Direct ? 1.05f : Rank == EBCVoiceRank::Answer ? 1.f : Rank == EBCVoiceRank::Call ? 0.95f : 0.9f;
	// While a job is told, or somebody answers this player, the others step back. They are not forbidden to speak.
	return Everybody * Loud * (1.f - 0.6f * WordsHush);
}

void UBCAudioSubsystem::NoteHeard(const AActor* Speaker, const FString& Line, const FVector& Where)
{
	if (HeardVoices.Num() >= 100)
	{
		HeardVoices.RemoveAt(0);
	}
	FBCHeardVoice& One = HeardVoices.AddDefaulted_GetRef();
	One.Speaker = Speaker;
	One.Line = Line;
	One.Time = GetWorld()->GetTimeSeconds();
	One.Metres = GetMetres(Where);
}

void UBCAudioSubsystem::HearNeighbour()
{
	const IBCAIService* People = IBCAIService::Get(this);
	if (!People || Story.bOn || IsMixState(EBCMixState::Cutscene) || IsMixState(EBCMixState::Menu) || IsMixState(EBCMixState::Focus))
	{
		return;
	}
	for (int32 Try = 0; Try < 8; ++Try)
	{
		const FVector Way = FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0).Vector();
		FVector Where;
		if (People->FindCrowdOnRay(Ears.Location + Way * 800.0, Ears.Location + Way * 4000.0, 300.f, Where))
		{
			static const FName Sounds[] = { TEXT("laugh_m"), TEXT("laugh_f"), TEXT("laugh_m"), TEXT("shout_m") };
			const FName Sound = Sounds[FMath::RandRange(0, UE_ARRAY_COUNT(Sounds) - 1)];
			// The call across the street is far less than the same voice in a fright.
			Emit(Sound, Where, Sound == TEXT("shout_m") ? 0.45f : 0.9f, FMath::FRandRange(0.95f, 1.05f));
			return;
		}
	}
}

void UBCAudioSubsystem::GetHeard(double Since, TArray<FBCHeardVoice>& Out) const
{
	Out = HeardVoices.FilterByPredicate([Since](const FBCHeardVoice& One) { return One.Time >= Since; });
}

void UBCAudioSubsystem::Blast(const FVector& At, float RadiusMetres)
{
	// A bursting car is told by combat and by the car
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now - LastBlastTime < 0.35 && FVector::DistSquared(At, LastBlast) < FMath::Square(600.0))
	{
		return;
	}
	LastBlast = At;
	LastBlastTime = Now;
	const float Metres = GetMetres(At);
	const float Size = FMath::Clamp(RadiusMetres / 7.f, 0.45f, 1.5f);
	Emit(RadiusMetres < 3.2f ? TEXT("explosion_small") : TEXT("explosion"), At, Size * FMath::Clamp(1.f - (Metres - 150.f) / 250.f, 0.f, 1.f));
	Emit(TEXT("explosion_far"), At, Size * FMath::Clamp((Metres - 100.f) / 250.f, 0.f, 1.f));
	Emit(TEXT("debris"), At, 1.f, 1.f, 0.45f);
	if (Space.Name == TEXT("hills"))
	{
		Emit(TEXT("tail_hills"), At, 2.f);
	}
	const float Hurt = 1.f - Metres / FMath::Max(RadiusMetres * 4.f, 1.f);
	if (Hurt > 0.f)
	{
		Concuss(Hurt);
	}
	Gunfire = FMath::Min(Gunfire + 3.f, 12.f);
}

void UBCAudioSubsystem::Action(AActor* Who, FName Weapon, int32 Which, const FVector& At)
{
	const TCHAR* Sex = IsFemale(Who) ? TEXT("f") : TEXT("m");
	const auto Voice = [&](const TCHAR* Kind, float Volume = 1.f, float Delay = 0.f)
	{
		const float Tone = 0.92f + 0.01f * static_cast<float>((Who ? BCSpokenLine::Hash(Who->GetName()) : 7u) % 17);
		Emit(FName(*FString::Printf(TEXT("%s_%s"), Kind, Sex)), At, Volume, Tone, Delay, Who);
	};
	switch (static_cast<EBCCombatAction>(FMath::Clamp(Which, 0, 255)))
	{
	case EBCCombatAction::DryFire:
		Emit(TEXT("gun_dry"), At);
		break;
	case EBCCombatAction::Reload:
		Emit(Weapon == TEXT("revolver") ? TEXT("reload_revolver") : Weapon == TEXT("shotgun") || Weapon == TEXT("sawed_off") || Weapon == TEXT("lever_rifle") ? TEXT("reload_shell") : Weapon == TEXT("rifle") ? TEXT("bolt") : TEXT("reload_mag"), At);
		break;
	case EBCCombatAction::ReloadRound:
		Emit(TEXT("reload_shell"), At);
		break;
	case EBCCombatAction::Equip:
		Emit(TEXT("weapon_draw"), At);
		break;
	case EBCCombatAction::MeleeSwing:
		Emit(TEXT("whoosh"), At);
		break;
	case EBCCombatAction::MeleeHeavy:
		Emit(TEXT("whoosh"), At, 1.3f, 0.85f);
		Voice(TEXT("effort"));
		break;
	case EBCCombatAction::Takedown:
		Emit(TEXT("punch"), At);
		Emit(Fitting(*this, TEXT("body_fall"), At), At, 1.f, 1.f, 0.7f);
		break;
	case EBCCombatAction::Block:
	case EBCCombatAction::Parry:
		Emit(TEXT("bat_hit"), At, 0.5f);
		break;
	case EBCCombatAction::Throw:
		Emit(TEXT("whoosh"), At, 1.f, 0.9f);
		Voice(TEXT("effort"), 0.7f);
		break;
	case EBCCombatAction::GrappleStart:
	case EBCCombatAction::Held:
		Emit(TEXT("cloth"), At, 1.6f);
		Voice(TEXT("gasp"));
		break;
	case EBCCombatAction::GrappleChoke:
	case EBCCombatAction::GrappleShove:
		Emit(TEXT("cloth"), At, 1.6f);
		Voice(TEXT("effort"));
		break;
	case EBCCombatAction::HitReact:
		Voice(TEXT("hurt"), 1.5f);
		break;
	case EBCCombatAction::Stagger:
		Voice(TEXT("hurt"), 1.2f);
		Emit(TEXT("scuff"), At);
		break;
	case EBCCombatAction::Surrender:
		Voice(TEXT("gasp"), 0.8f);
		break;
	case EBCCombatAction::KnockedOut:
	case EBCCombatAction::Down:
		Voice(TEXT("hurt"), 1.2f);
		Emit(Fitting(*this, TEXT("body_fall"), At), At, 1.f, 1.f, 0.5f);
		break;
	case EBCCombatAction::Death:
		Voice(TEXT("die"));
		Emit(Fitting(*this, TEXT("body_fall"), At), At, 1.f, 1.f, 0.7f);
		break;
	case EBCCombatAction::Recover:
		Voice(TEXT("effort"), 0.7f);
		break;
	default:
		break;
	}
}

void UBCAudioSubsystem::OnCombat(const FBCEvent& Event)
{
	const FName Tag = Event.Id.GetTagName();
	const FVector At = PlaceOf(Event);
	if (Tag == TEXT("BC.Event.CombatFX.Shot"))
	{
		Shot(At, Event.Name);
	}
	else if (Tag == TEXT("BC.Event.CombatFX.Impact"))
	{
		const FName Matter = Material(Event.Name);
		const float Strength = FMath::Clamp(Event.Amount <= 0.f ? 1.f : Event.Amount, 0.3f, 1.3f);
		Emit(ImpactSound(Matter), At, Strength);
		if ((Matter == TEXT("metal") || Matter == TEXT("stone") || Matter == TEXT("asphalt")) && FMath::FRand() < 0.3f)
		{
			Emit(TEXT("ricochet"), At, Strength);
		}
	}
	else if (Tag == TEXT("BC.Event.CombatFX.Whiz"))
	{
		// Rifle bullets are faster than sound and crack; the others hiss past
		const bool bCrack = Event.Name == TEXT("rifle") || Event.Name == TEXT("lever_rifle") || Event.Name == TEXT("bar");
		Emit(bCrack ? TEXT("bullet_crack") : TEXT("bullet_whiz"), At, FMath::Clamp(Event.Amount, 0.2f, 1.f));
	}
	else if (Tag == TEXT("BC.Event.CombatFX.Explosion"))
	{
		Blast(At, Event.Amount);
	}
	else if (Tag == TEXT("BC.Event.CombatFX.Break"))
	{
		Emit(Event.Name == TEXT("glass") ? TEXT("glass_break") : Event.Name == TEXT("wood") ? TEXT("crate_break") : TEXT("debris"), At);
	}
	else if (Tag == TEXT("BC.Event.CombatFX.Action"))
	{
		Action(Event.Instigator, Event.Name, FMath::RoundToInt32(Event.Amount), At);
	}
}

// ---------------------------------------------------------------- people, cars, doors

void UBCAudioSubsystem::Step(const FBCEvent& Event)
{
	const FVector At = PlaceOf(Event);
	if (GetMetres(At) > 25.f)
	{
		return;
	}
	const bool bMe = Event.Instigator && Event.Instigator.Get() == Person.Get();
	const float Loud = FMath::Clamp(Event.Amount, 0.05f, 1.5f) * (bMe ? 0.75f : 1.f);
	Emit(StepSound(Material(Event.Name), Space.Inside > 0.5f, Weather.Wetness > 0.6f), At, 0.5f + 1.2f * Loud);
	if (Event.Amount > 0.7f && FMath::FRand() < 0.25f)
	{
		Emit(TEXT("cloth"), At + FVector(0.0, 0.0, 90.0), 0.5f);
	}
	else if (FMath::FRand() < 0.06f)
	{
		Emit(TEXT("scuff"), At);
	}
}

void UBCAudioSubsystem::OnCharacter(const FBCEvent& Event)
{
	const FName Tag = Event.Id.GetTagName();
	if (Tag == TEXT("BC.Event.CharacterFX.Footstep"))
	{
		Step(Event);
	}
	else if (Tag == TEXT("BC.Event.CharacterFX.Land"))
	{
		Emit(TEXT("land"), PlaceOf(Event), FMath::Clamp(Event.Amount / 6.f, 0.3f, 1.6f));
		if (Event.Amount > 7.f)
		{
			Emit(TEXT("body_fall"), PlaceOf(Event), FMath::Clamp(Event.Amount / 10.f, 0.5f, 1.4f), 1.f, 0.05f);
		}
	}
	else if (Tag == TEXT("BC.Event.CharacterFX.Splash"))
	{
		Emit(Event.Amount > 0.4f ? TEXT("splash") : TEXT("step_water"), PlaceOf(Event), FMath::Clamp(Event.Amount * 1.5f, 0.3f, 1.3f));
	}
}

void UBCAudioSubsystem::OnVehicle(const FBCEvent& Event)
{
	const FName Tag = Event.Id.GetTagName();
	const FVector At = Event.Position.IsNearlyZero() && Event.Target ? Event.Target->GetActorLocation() : Event.Position;
	const float Strength = FMath::Clamp(Event.Amount, 0.f, 1.f);
	if (Tag == TEXT("BC.Event.VehicleFX.Impact"))
	{
		if (Event.Name == TEXT("tyre"))
		{
			Emit(TEXT("tyre_pop"), At);
		}
		else if (Event.Name == TEXT("glass"))
		{
			Emit(TEXT("glass_break"), At, 0.5f + 0.7f * Strength);
		}
		else
		{
			Emit(Strength < 0.3f ? TEXT("crash_light") : Strength < 0.65f ? TEXT("crash_medium") : TEXT("crash_heavy"), At, 0.4f + 0.8f * Strength);
			if (Strength > 0.45f && Event.Target && Event.Target.Get() == Vehicle.Get())
			{
				Concuss((Strength - 0.4f) * 0.6f);
			}
		}
	}
	else if (Tag == TEXT("BC.Event.VehicleFX.Door"))
	{
		Emit(Event.Amount > 0.5f ? TEXT("door_open") : TEXT("door_close"), At);
	}
	else if (Tag == TEXT("BC.Event.VehicleFX.Part"))
	{
		Emit(TEXT("crash_light"), At, 0.7f, 1.15f);
	}
	else if (Tag == TEXT("BC.Event.VehicleFX.Explosion"))
	{
		Blast(At, 7.f);
	}
	else if (Tag == TEXT("BC.Event.Train.Whistle"))
	{
		// Close by it is a warning. From far away it is only mood: soft, seldom, and never from the other side of the county.
		const float Metres = GetMetres(At);
		const double Now = FPlatformTime::Seconds();
		if (Metres < 150.f || (Metres < 900.f && Now > FarWhistle + 120.0))
		{
			FarWhistle = Now;
			Emit(TEXT("train_whistle"), At, Metres < 150.f ? 0.6f : 0.3f);
		}
	}
}

void UBCAudioSubsystem::OnWorldEvent(const FBCEvent& Event)
{
	const FName Tag = Event.Id.GetTagName();
	if (Tag == TEXT("BC.Event.Weather.Thunder"))
	{
		// It arrives now: the environment module has already let it travel
		const float Metres = Event.Amount * 0.01f;
		const FBCSoundEntry* Entry = Find(Metres < 1100.f ? TEXT("thunder") : TEXT("thunder_far"));
		if (Entry)
		{
			Start(*Entry, &Event.Position, FMath::Clamp(1.2f - Metres / 9000.f, 0.25f, 1.2f), 1.f, Space.Inside > 0.5f ? 900.f : 0.f);
		}
		if (Metres < 250.f)
		{
			Duck(0.5f, 1.5f);
		}
	}
	else if (Tag == TEXT("BC.Event.BuildingFX.Door"))
	{
		// Name says what happened to it, Amount how strong the lock is: 1 to 3, where 3 is a cell or a vault.
		const FVector At = PlaceOf(Event);
		const bool bIron = Event.Amount >= 2.5f;
		if (Event.Name == TEXT("open"))
		{
			Emit(bIron ? TEXT("jail_door") : TEXT("wood_door_open"), At);
			// The bell over the door of a store, for those who are near: one hears that somebody comes in.
			const IBCDoorInterface* Door = Cast<IBCDoorInterface>(Event.Target.Get());
			const UBCBuildingService* Houses = Door && !bIron && GetMetres(At) < 12.f ? UBCBuildingService::Get(this) : nullptr;
			TArray<const FBCBuildingInfo*> Near;
			if (Houses)
			{
				Houses->GetBuildingsNear(At, 3000.f, Near);
			}
			static const TSet<FName> Stores = { TEXT("general"), TEXT("grocery"), TEXT("drugs"), TEXT("bakery"), TEXT("butcher"), TEXT("dry"), TEXT("shoes"), TEXT("hardware"), TEXT("feed"), TEXT("parts"), TEXT("barber") };
			const bool bStore = Near.ContainsByPredicate([&At](const FBCBuildingInfo* House) { return House && Stores.Contains(House->Use) && FVector::DistSquared2D(House->Entrance.GetLocation(), At) < FMath::Square(180.0); });
			static double LastBell = -100.0;
			if (bStore && FPlatformTime::Seconds() - LastBell > 5.0)
			{
				LastBell = FPlatformTime::Seconds();
				Emit(TEXT("shop_bell"), At + FVector(0.0, 0.0, 210.0), 0.6f, 1.f, 0.12f);
			}
		}
		else if (Event.Name == TEXT("close"))
		{
			Emit(bIron ? TEXT("jail_door") : TEXT("wood_door_close"), At);
		}
		else if (Event.Name == TEXT("break") || Event.Name == TEXT("kick"))
		{
			Emit(TEXT("door_kick"), At);
		}
		else if (Event.Name == TEXT("lock") || Event.Name == TEXT("rattle"))
		{
			Emit(TEXT("wood_door_close"), At, 0.35f, 1.5f);
		}
	}
	else if (Tag == TEXT("BC.Event.EconomyFX.Cue"))
	{
		// For the hands of the player at this machine. "pay" is left out: the money that changes is heard already.
		static const TMap<FName, FName> Hands = { { TEXT("till"), TEXT("till_open") }, { TEXT("coins"), TEXT("coins") }, { TEXT("bills"), TEXT("paper") }, { TEXT("safe_open"), TEXT("safe_open") }, { TEXT("safe_dial"), TEXT("safe_tumbler") },
			{ TEXT("bell"), TEXT("shop_bell") }, { TEXT("cloth"), TEXT("cloth") }, { TEXT("plan"), TEXT("pencil") } };
		if (const FName* Sound = Hands.Find(Event.Name))
		{
			// The drawer first, then the bills out of it.
			EmitFlat(*Sound, 0.8f, 1.f, Event.Name == TEXT("bills") ? 0.35f : 0.f);
		}
	}
	else if (Tag == TEXT("BC.Event.InteractionFX.Bag"))
	{
		Emit(Event.Amount > 0.5f ? TEXT("bag_grab") : TEXT("bag_drop"), PlaceOf(Event));
	}
	else if (Tag == TEXT("BC.Event.Time.Hour"))
	{
		Ambience->Strike(*this, FMath::RoundToInt32(Event.Amount));
	}
	else if (Tag == TEXT("BC.Event.Player.MoneyChanged"))
	{
		const APlayerController* Player = GetPlayer();
		if (Player && Player->PlayerState && Event.Instigator.Get() == Player->PlayerState.Get())
		{
			EmitFlat(Event.Amount < 0.f ? TEXT("cash_register") : Event.Amount >= 2000.f ? TEXT("money") : TEXT("coins"), 0.6f);
		}
	}
}

void UBCAudioSubsystem::OnMission(const FBCEvent& Event)
{
	const FName Tag = Event.Id.GetTagName();
	if (Tag == TEXT("BC.Event.MissionFX.Music"))
	{
		Music->SetMission(Event.Name == TEXT("none") ? FName() : Event.Name);
	}
	else if (Tag == TEXT("BC.Event.MissionFX.Sting"))
	{
		// Six short sounds that always mean the same (docs/unreal/GTA.md, 28): goal reached, new goal, money (MoneyChanged), wanted and got away (the interface), failed.
		if (Event.Name == TEXT("reached"))
		{
			EmitFlat(TEXT("ui_stamp"));
		}
		else if (Event.Name == TEXT("stage") || Event.Name == TEXT("vote"))
		{
			// After the one for the goal that is reached, not on top of it.
			EmitFlat(TEXT("ui_note"), 1.f, 1.f, 0.4f);
		}
		else
		{
			PlaySting(Event.Name == TEXT("start") ? FName(TEXT("chapter")) : Event.Name);
		}
	}
	else if (Tag == TEXT("BC.Event.MissionFX.Line"))
	{
		// Only the length is known here, so the murmur is made for a line of that length
		const int32 Words = FMath::Clamp(FMath::RoundToInt32(Event.Amount * 2.6f), 1, 60);
		FString Line;
		for (int32 Word = 0; Word < Words; ++Word)
		{
			Line += Word % 7 == 6 ? TEXT("along, ") : Word % 3 == 0 ? TEXT("over ") : Word % 3 == 1 ? TEXT("the ") : TEXT("road ");
		}
		Speak(Event.Instigator, Line, Event.Name);
	}
	else if (Tag == TEXT("BC.Event.MissionFX.Flash"))
	{
		const FVector At = Event.Position.IsNearlyZero() ? Ears.Location + Ears.Front * 800.0 : Event.Position;
		if (Event.Name == TEXT("gunshot"))
		{
			Shot(At, TEXT("revolver"));
		}
		else if (Event.Name == TEXT("gunburst"))
		{
			for (int32 Round = 0; Round < 7; ++Round)
			{
				Emit(TEXT("gun_thompson"), At, 1.f, 1.f, 0.09f * static_cast<float>(Round));
			}
			Emit(TEXT("tail_town"), At, 1.f, 1.f, 0.6f);
		}
		else if (Event.Name == TEXT("crash"))
		{
			Emit(TEXT("crash_heavy"), At);
		}
	}
	else if (Tag == TEXT("BC.Event.MissionFX.Ambience"))
	{
		Ambience->SetScene(Event.Name == TEXT("none") ? FName() : Event.Name);
	}
	else if (Tag == TEXT("BC.Event.Mission.Collectible"))
	{
		PlaySting(TEXT("discovery"));
	}
}

// ---------------------------------------------------------------- what is around

void UBCAudioSubsystem::UpdateContext(float DeltaTime)
{
	const APlayerController* Player = GetPlayer();
	FVector Location, Front, Right;
	Player->GetAudioListenerPosition(Location, Front, Right);
	if (DeltaTime > 0.001f)
	{
		const FVector Velocity = (Location - Ears.Location) / DeltaTime;
		// A cut of the camera is not a movement
		Ears.Velocity = Velocity.SizeSquared() < FMath::Square(9000.0) ? FMath::VInterpTo(Ears.Velocity, Velocity, DeltaTime, 8.f) : FVector::ZeroVector;
	}
	Ears.Location = Location;
	Ears.Front = Front;
	Ears.Right = Right;

	Person = UBCAudioPlayerComponent::GetPerson(Player);
	Vehicle = UBCAudioPlayerComponent::GetVehicle(Player);
	if (const ABCGameState* State = GetWorld()->GetGameState<ABCGameState>())
	{
		Hour = State->Hour;
		const FDateTime Date = State->GetDate();
		Month = Date.GetMonth();
		bSunday = State->GetWeekday() == 0;
	}
	if (const IBCEnvironmentInterface* Environment = IBCEnvironmentInterface::Get(this))
	{
		Weather = Environment->SampleWeather(Location);
		bNight = Environment->IsNight();
	}
	else
	{
		bNight = Hour < 6.f || Hour > 20.5f;
	}
	Gunfire = FMath::Max(0.f, Gunfire - DeltaTime * 0.8f);

	// The settings page, twice a second
	SettingsIn -= DeltaTime;
	if (SettingsIn <= 0.f)
	{
		SettingsIn = 0.5f;
		if (const UBCUIServiceBase* UI = UBCUIServiceBase::Get(this))
		{
			for (int32 At = 0; At < static_cast<int32>(EBCVolume::Count); ++At)
			{
				const float Percent = UI->GetSetting(FName(SettingNames[At]), -1.f);
				if (Percent >= 0.f)
				{
					Volumes[At] = FMath::Clamp(Percent * 0.01f, 0.f, 1.f);
				}
			}
			RingLevel = FMath::Clamp(UI->GetSetting(TEXT("audio.ringing"), 40.f) * 0.01f, 0.f, 1.f);
			bMono = UI->GetSetting(TEXT("audio.mono"), 0.f) > 0.5f;
			// The same rule as in UBCUISubsystem::PagesChanged. While a question is open somebody is talking: as a menu it made just that voice soft and dull.
			const EBCUIPage Page = UI->GetPage();
			SetMixState(EBCMixState::Menu, TEXT("page"), Page != EBCUIPage::None && Page != EBCUIPage::Choice && Page != EBCUIPage::Photo);
		}
	}
}

void UBCAudioSubsystem::UpdateBody(float DeltaTime)
{
	const AActor* Me = Person.Get();
	float Fear = 0.f;
	if (const IBCCombatantInterface* Body = IBCCombatantInterface::Get(Me))
	{
		const float Health = Body->GetHealth() / FMath::Max(1.f, Body->GetMaxHealth());
		Fear = Body->GetCondition() == EBCCondition::Down ? 1.f : Body->GetCondition() == EBCCondition::Able ? FMath::Clamp((0.3f - Health) / 0.25f, 0.f, 1.f) : 0.f;
	}
	FBCDrive Beat;
	Beat.Sound = TEXT("heartbeat");
	Beat.Volume = Fear;
	Beat.Pitch = 0.9f + 0.35f * Fear;
	Heart.Drive(*this, Beat);

	FBCDrive Under;
	Under.Sound = TEXT("amb_under_water");
	Under.Volume = Space.bUnderwater ? 1.4f : 0.f;
	Water.Drive(*this, Under);
	SetMixState(EBCMixState::Underwater, TEXT("water"), Space.bUnderwater);

	Concussion = FMath::Max(0.f, Concussion - DeltaTime * 0.22f);
	// What stays when the dizziness is over: the server decides how deaf this person is, the settings page how much of it is heard here.
	const IBCHearingInterface* Hearing = IBCHearingInterface::Get(this);
	const float Share = FMath::Clamp(GetSetting(TEXT("access.deafness"), 100.f) * 0.01f, 0.f, 1.f);
	Deafness = FMath::FInterpTo(Deafness, Hearing ? Hearing->GetDeafness(Me) * Share : 0.f, DeltaTime, 9.f);
	SetMixState(EBCMixState::Concussed, TEXT("blast"), FMath::Max(Concussion * Share, Deafness) > 0.3f);
	const float Ringing = Hearing ? Hearing->GetRinging(Me) : 0.f;
	RingIn -= DeltaTime;
	if (RingLevel > 0.01f && Ringing > 0.2f && RingIn <= 0.f)
	{
		// The tone lasts four seconds and fades. It comes in waves, softer each time, and is never louder than speech.
		RingIn = 3.1f;
		EmitFlat(TEXT("tinnitus"), FMath::Min(Ringing, 0.8f) * RingLevel);
	}
}

void UBCAudioSubsystem::Concuss(float Strength)
{
	Concussion = FMath::Clamp(FMath::Max(Concussion + Strength * 0.3f, Strength), 0.f, 1.f);
}

// ---------------------------------------------------------------- the mix

void UBCAudioSubsystem::Duck(float Amount, float Seconds, bool bMusicToo)
{
	DuckNow = FMath::Max(DuckNow, FMath::Clamp(Amount, 0.f, 0.9f));
	if (bMusicToo)
	{
		DuckMusic = FMath::Max(DuckMusic, FMath::Clamp(Amount * 0.7f, 0.f, 0.8f));
	}
	DuckFall = 1.f / FMath::Max(Seconds, 0.05f);
}

// Every change of the sound ends again. Each reason for less sound is of the moment and is worked out anew here; whatever keeps the voices or the street below half for long although nothing explains it
// is told in the log, with its name, and taken back. The first person who played got out of a police car and heard almost nothing for the rest of the game.
void UBCAudioSubsystem::WatchMix(const float* Goal, float DeltaTime)
{
	const auto Left = [this, Goal](EBCVolume Bus)
	{
		const float Wanted = FMath::Pow(Volumes[static_cast<int32>(Bus)], 1.6f);
		return Wanted > 0.01f ? Goal[static_cast<int32>(Bus)] / Wanted : 1.f;
	};
	const float Least = FMath::Min3(Left(EBCVolume::Voice), Left(EBCVolume::Ambience), Left(EBCVolume::Effects));
	const bool bFilter = bMixPushed[static_cast<int32>(EBCMixState::Focus)] || bMixPushed[static_cast<int32>(EBCMixState::Underwater)] || bMixPushed[static_cast<int32>(EBCMixState::Concussed)];
	// A page that is open, a scene and a dive last as long as they last.
	const UBCUIServiceBase* UI = UBCUIServiceBase::Get(this);
	const bool bPage = UI && UI->GetPage() != EBCUIPage::None;
	// So does the ringing after shots, up to 55 seconds: taken back, everything would be loud for a moment every twelve seconds.
	const IBCHearingInterface* Hearing = IBCHearingInterface::Get(this);
	const bool bRinging = Hearing && Person.IsValid() && Hearing->GetDeafness(Person.Get()) > 0.02f;
	const bool bRight = bPage || bRinging || IsMixState(EBCMixState::Cutscene) || Space.bUnderwater;
	SoftFor = !bRight && (Least < 0.5f || bFilter || IsMixState(EBCMixState::Menu)) ? SoftFor + DeltaTime : 0.f;
	if (SoftFor < 12.f)
	{
		return;
	}
	SoftFor = 0.f;
	FString Why = FString::Printf(TEXT("voices %.2f, street %.2f, effects %.2f; duck %.2f, deaf %.2f, concussion %.2f, story %.2f, speech %.1f s"), Left(EBCVolume::Voice), Left(EBCVolume::Ambience),
		Left(EBCVolume::Effects), DuckNow, Deafness, Concussion, StoryHush, SpeechDuck);
	for (int32 At = 0; At < static_cast<int32>(EBCMixState::Count); ++At)
	{
		for (const FName Source : MixSources[At])
		{
			Why += FString::Printf(TEXT(", %s by %s"), StateNames[At], *Source.ToString());
		}
	}
	UE_LOG(LogBCAudio, Warning, TEXT("SOUND: soft for 12 seconds without a reason, taken back: %s"), *Why);
	for (int32 At = 0; At < static_cast<int32>(EBCMixState::Count); ++At)
	{
		for (const FName Source : TSet<FName>(MixSources[At]))
		{
			SetMixState(static_cast<EBCMixState>(At), Source, false);
		}
	}
	DuckNow = DuckMusic = Concussion = Deafness = StoryHush = SpeechDuck = 0.f;
	for (float& One : Applied)
	{
		// Every fader is set anew, whatever the engine believes it to be.
		One = -1.f;
	}
}

void UBCAudioSubsystem::UpdateMix(float DeltaTime)
{
	for (float* One : { &DuckNow, &DuckMusic, &DuckFall, &SpeechDuck, &Deafness, &Concussion, &StoryHush, &Gunfire })
	{
		// A number that is none stays none in every sum after it, and no fader would ever move again.
		if (!FMath::IsFinite(*One))
		{
			UE_LOG(LogBCAudio, Warning, TEXT("SOUND: a loudness was no number"));
			*One = One == &DuckFall ? 1.f : 0.f;
		}
	}
	DuckNow = FMath::Max(0.f, DuckNow - DeltaTime * DuckFall);
	DuckMusic = FMath::Max(0.f, DuckMusic - DeltaTime * DuckFall * 0.6f);
	SpeechDuck = FMath::Max(0.f, SpeechDuck - DeltaTime);
	const bool bTalk = SpeechDuck > 0.f || (Chat && Chat->IsAnyoneTalking());
	const bool bMenu = IsMixState(EBCMixState::Menu);
	const bool bScene = IsMixState(EBCMixState::Cutscene);
	const bool bFocus = IsMixState(EBCMixState::Focus);

	float Goal[static_cast<int32>(EBCVolume::Count)];
	for (int32 At = 0; At < static_cast<int32>(EBCVolume::Count); ++At)
	{
		// Faders in the ear's own steps: half way sounds half as loud
		Goal[At] = FMath::Pow(Volumes[At], 1.6f);
	}
	const auto Scale = [&Goal](EBCVolume Bus, float By) { Goal[static_cast<int32>(Bus)] *= By; };
	Scale(EBCVolume::Music, (1.f - DuckMusic) * (bTalk ? 0.62f : 1.f) * (bFocus ? 0.25f : 1.f));
	Scale(EBCVolume::Radio, (1.f - DuckMusic) * (bTalk ? 0.55f : 1.f) * (bMenu ? 0.5f : 1.f) * (bFocus ? 0.3f : 1.f));
	Scale(EBCVolume::Ambience, (1.f - DuckNow) * (bTalk ? 0.8f : 1.f) * (bMenu ? 0.4f : 1.f) * (bFocus ? 0.35f : 1.f));
	// The voice over the pictures has the fader of the voices and nothing else: no walls, no ringing ears.
	const float Narrator = Goal[static_cast<int32>(EBCVolume::Voice)] * (bMenu ? 0.6f : 1.f);
	// Guns and engines stay loud, but a recorded voice of the story comes through.
	Scale(EBCVolume::Effects, (bMenu ? 0.45f : 1.f) * (bScene ? 0.85f : 1.f) * (1.f - 0.48f * StoryHush));
	Scale(EBCVolume::Ambience, 1.f - 0.3f * StoryHush);
	Scale(EBCVolume::Music, 1.f - 0.25f * StoryHush);
	Scale(EBCVolume::Voice, (1.f - 0.4f * DuckNow) * (bMenu ? 0.6f : 1.f));
	if (Deafness > 0.02f && !bScene)
	{
		// The world goes, high tones first (that is the mix "concussed"). One's own heart and the ringing are effects, so those keep a little.
		Scale(EBCVolume::Effects, 1.f - 0.7f * Deafness);
		Scale(EBCVolume::Ambience, 1.f - 0.92f * Deafness);
		Scale(EBCVolume::Voice, 1.f - 0.85f * Deafness);
		Scale(EBCVolume::Radio, 1.f - 0.9f * Deafness);
		Scale(EBCVolume::Music, 1.f - 0.6f * Deafness);
	}

	WatchMix(Goal, DeltaTime);
	if (!Bank->FaderMix)
	{
		return;
	}
	for (int32 At = 0; At < static_cast<int32>(EBCVolume::Chat); ++At)
	{
		const TObjectPtr<USoundClass>* Class = Bank->Classes.Find(FName(BusNames[At]));
		if (Class && *Class && FMath::Abs(Goal[At] - Applied[At]) > 0.012f)
		{
			const bool bDown = Goal[At] < Applied[At];
			Applied[At] = Goal[At];
			// The master is the parent of the others and must not be counted twice: each class carries only its own share
			UGameplayStatics::SetSoundMixClassOverride(this, Bank->FaderMix, *Class, Goal[At], 1.f, bDown ? 0.04f : 0.15f, At == 0);
		}
	}
	const TObjectPtr<USoundClass>* Over = Bank->Classes.Find(TEXT("narration"));
	if (Over && *Over && FMath::Abs(Narrator - NarratorVolume) > 0.012f)
	{
		NarratorVolume = Narrator;
		UGameplayStatics::SetSoundMixClassOverride(this, Bank->FaderMix, *Over, Narrator, 1.f, 0.1f, false);
	}
}

void UBCAudioSubsystem::SetMixState(EBCMixState State, FName Source, bool bOn)
{
	const int32 At = static_cast<int32>(State);
	if (State == EBCMixState::Count)
	{
		return;
	}
	if (bOn)
	{
		MixSources[At].Add(Source);
	}
	else
	{
		MixSources[At].Remove(Source);
	}
	const bool bWant = !MixSources[At].IsEmpty();
	if (bWant == bMixPushed[At] || !bReady)
	{
		return;
	}
	bMixPushed[At] = bWant;
	if (const TObjectPtr<USoundMix>* Mix = Bank->States.Find(FName(StateNames[At])))
	{
		if (*Mix && bWant)
		{
			UGameplayStatics::PushSoundMixModifier(this, *Mix);
		}
		else if (*Mix)
		{
			UGameplayStatics::PopSoundMixModifier(this, *Mix);
		}
	}
	if (State == EBCMixState::Focus)
	{
		EmitFlat(bWant ? TEXT("focus_on") : TEXT("focus_off"));
	}
}

void UBCAudioSubsystem::SetVolume(EBCVolume Bus, float Volume)
{
	if (Bus != EBCVolume::Count)
	{
		Volumes[static_cast<int32>(Bus)] = FMath::Clamp(Volume, 0.f, 1.f);
	}
}

float UBCAudioSubsystem::GetVolume(EBCVolume Bus) const
{
	return bReady && Bus != EBCVolume::Count ? Volumes[static_cast<int32>(Bus)] : 1.f;
}

void UBCAudioSubsystem::SetMusic(FName Mood)
{
	if (Music)
	{
		Music->SetLocal(Mood);
	}
}

void UBCAudioSubsystem::PlaySting(FName Sting)
{
	const FName Sound(*(TEXT("sting_") + Sting.ToString()));
	if (bReady && Find(Sound))
	{
		EmitFlat(Sound);
		DuckMusic = FMath::Max(DuckMusic, 0.8f);
		DuckFall = 0.35f;
	}
}

// ---------------------------------------------------------------- radio and chat

void UBCAudioSubsystem::RequestNextStation()
{
	const APlayerController* Player = GetPlayer();
	if (UBCAudioPlayerComponent* Component = Player ? Player->FindComponentByClass<UBCAudioPlayerComponent>() : nullptr)
	{
		Component->ServerNextStation();
	}
}

FString UBCAudioSubsystem::GetStationName(const AActor* InVehicle) const
{
	const UBCAudioWorldComponent* World = GetWorldPart();
	const FBCStationEntry* Station = World && Bank ? Bank->FindStation(World->GetVehicleStation(InVehicle)) : nullptr;
	return Station ? Station->Name : FString();
}

float UBCAudioSubsystem::GetChatLevel(const APlayerState* Speaker) const
{
	return Chat ? Chat->GetLevel(Speaker) : 0.f;
}

#include "BCMissionCinema.h"

#include "BCLog.h"
#include "BCEventSubsystem.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "BCGroundRescue.h"
#include "BCInputSubsystem.h"
#include "BCMissionRun.h"
#include "BCMissionWorld.h"
#include "BCTestMap.h"
#include "BCMissionsComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "CineCameraActor.h"
#include "CineCameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCAudioInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "UObject/UObjectIterator.h"

namespace
{
	const FName Source = TEXT("mission");
	/** Four-perforation 35 mm film, cropped to the screen: millimetres. */
	constexpr float NegativeWidth = 24.89f;
	constexpr float NegativeHeight = 14.0f;
	/** The box of prime lenses. */
	constexpr float Lenses[] = { 18.f, 21.f, 25.f, 28.f, 32.f, 35.f, 40.f, 50.f, 65.f, 75.f, 100.f, 135.f };

	float NearestLens(float Wanted)
	{
		float Best = Lenses[0];
		for (const float Lens : Lenses)
		{
			// By ratio: 18 to 21 is a bigger step than 100 to 105.
			if (FMath::Abs(FMath::Loge(Lens / Wanted)) < FMath::Abs(FMath::Loge(Best / Wanted)))
			{
				Best = Lens;
			}
		}
		return Best;
	}

	float FovToFocal(float VerticalDegrees)
	{
		return NegativeHeight * 0.5f / FMath::Tan(FMath::DegreesToRadians(VerticalDegrees * 0.5f));
	}
}

bool UBCMissionCinema::ShouldCreateSubsystem(UObject* Outer) const
{
	return !IsRunningDedicatedServer() && Super::ShouldCreateSubsystem(Outer);
}

bool UBCMissionCinema::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBCMissionCinema::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCMissionCinema, STATGROUP_Tickables);
}

void UBCMissionCinema::Deinitialize()
{
	Camera = nullptr;
	Board = nullptr;
	Print = nullptr;
	Super::Deinitialize();
}

void UBCMissionCinema::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	APlayerController* Player = World->GetFirstPlayerController();
	if (!Player || !Player->IsLocalController() || !Player->PlayerState)
	{
		return;
	}
	const UBCMissionsComponent* Missions = UBCMissionsComponent::Get(World);
	const ABCMissionRun* Run = Missions ? Missions->FindRunOf(Player->PlayerState) : nullptr;
	// The host ends a scene. When that does not reach us, or never happens, it is over here all the same.
	const bool bOverdue = Run && Run->Scene.Serial != 0 && Run->GetServerTime() - Run->Scene.Start > Run->Scene.GetLength() + 15.f;
	const bool bView = Run && Run->IsViewer(Player->PlayerState) && Run->Scene.Shots.Num() > 0 && !bOverdue;

	if (Showing != 0 && bOverdue)
	{
		UE_LOG(LogBC, Warning, TEXT("Stuck: scene %d of %s should have ended 15 s ago. Let go."), Showing, *Run->MissionId.ToString());
	}
	if (Showing != 0 && (!bView || Run->Scene.Serial != Showing || Run->Serial != ShowingRun))
	{
		Close(Player);
	}
	if (bView && Showing == 0)
	{
		Open(*Player, *Run);
	}
	if (Showing != 0)
	{
		if (IBCPlayerInterface* Controls = Cast<IBCPlayerInterface>(Player))
		{
			// Said again in every frame: what is not said again is let go by the controller.
			Controls->SetInputBlocked(Source, true);
		}
		Film(*Player, *Run, DeltaTime);
		ShowTownTitle(*Player, *Run);
		if (UBCUIServiceBase* UI = UBCUIServiceBase::Get(Player))
		{
			// Every frame: if this scene ever ends without a word, the instruments come back by themselves.
			UI->SetHudHidden(Source, true, true);
		}
	}
	// Whoever walks about beside a scene keeps the gun in the coat: nobody shoots into it.
	const bool bBeside = Run && Run->IsAway(Player->PlayerState);
	if (bBeside != bUnarmed)
	{
		bUnarmed = bBeside;
		if (const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(World))
		{
			Keys->SetContextActive(Player->GetLocalPlayer(), BCInput::ContextWeapon, !bBeside);
			Keys->SetContextActive(Player->GetLocalPlayer(), BCInput::ContextScene, bBeside);
		}
	}

	// Between two places the screen is dark until the scene is ready, but never for long.
	const FBCStageDef* Stage = Run ? Run->GetStage() : nullptr;
	const bool bQuiet = Run && Run->GetDef() && Run->GetDef()->bQuiet;
	const UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Player);
	// A new game: dark from the page of the characters to the first picture, not a second of play in between.
	const bool bDue = DueFor < 14.f && !Run && Missions && Missions->IsOpeningDue() && Screen && !Screen->IsInTitle() && Screen->GetPage() == EBCUIPage::None;
	DueFor += bDue ? DeltaTime : 0.f;
	const bool bWaiting = bDue || (Stage && Stage->Type == EBCStageType::Cutscene && Run->Phase == EBCRunPhase::Playing
		&& (((Stage->Teleport.IsSet() || bQuiet) && Run->Scene.Serial == 0) || (bQuiet && Run->GetServerTime() < Run->Scene.Start)));
	BlackFor = bWaiting ? BlackFor + DeltaTime : 0.f;
	const bool bWantBlack = bWaiting && BlackFor < 14.f;
	if (bWantBlack != bBlack)
	{
		bBlack = bWantBlack;
		if (UBCUIServiceBase* UI = UBCUIServiceBase::Get(Player))
		{
			UI->SetFade(bBlack ? 1.f : 0.f, bBlack ? 0.15f : 0.7f);
		}
	}
	else if (bBlack)
	{
		if (UBCUIServiceBase* UI = UBCUIServiceBase::Get(Player))
		{
			// Every frame, see UBCUIServiceBase::SetFade.
			UI->SetFade(1.f, 0.15f);
		}
	}
	UpdateGrade(Run ? Run->Grade : NAME_None, DeltaTime);
}

void UBCMissionCinema::Open(APlayerController& Player, const ABCMissionRun& Run)
{
	UWorld* World = GetWorld();
	if (!IsValid(Camera))
	{
		FActorSpawnParameters Parameters;
		Parameters.ObjectFlags |= RF_Transient;
		Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Camera = World->SpawnActor<ACineCameraActor>(ACineCameraActor::StaticClass(), FTransform::Identity, Parameters);
		if (!Camera)
		{
			return;
		}
		Camera->SetReplicates(false);
		UCineCameraComponent* Lens = Camera->GetCineCameraComponent();
		FCameraFilmbackSettings Filmback = Lens->Filmback;
		Filmback.SensorWidth = NegativeWidth;
		Filmback.SensorHeight = NegativeHeight;
		Lens->SetFilmback(Filmback);
		FCameraLensSettings Settings = Lens->LensSettings;
		Settings.MinFocalLength = 12.f;
		Settings.MaxFocalLength = 200.f;
		Settings.MinFStop = 1.4f;
		Settings.MaxFStop = 22.f;
		Settings.DiaphragmBladeCount = 9;
		Lens->SetLensSettings(Settings);
		Lens->bConstrainAspectRatio = false;
	}
	Showing = Run.Scene.Serial;
	ShowingRun = Run.Serial;
	bQuietOne = Run.GetDef() && Run.GetDef()->bQuiet;
	bLastShot = false;
	ShotIndex = INDEX_NONE;

	if (IBCPlayerInterface* Controls = Cast<IBCPlayerInterface>(&Player))
	{
		Controls->SetInputBlocked(Source, true);
		Controls->SetCameraOverride(Camera, 0.f);
	}
	else
	{
		Player.SetViewTarget(Camera);
	}
	if (const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(World))
	{
		Keys->SetContextActive(Player.GetLocalPlayer(), BCInput::ContextMenu, true);
	}
	if (UBCUIServiceBase* UI = UBCUIServiceBase::Get(&Player))
	{
		UI->SetHudHidden(Source, true, true);
		const bool bJustBegun = Run.GetServerTime() - Run.Scene.Start < 3.f;
		// The first scene opens under the name of the chapter, which has the date with it: one card, not two.
		if (bJustBegun && bQuietOne)
		{
			// With the first picture, not with a clock: ShowTownTitle.
			bTitleDue = true;
		}
		else if (bJustBegun && Run.StageIndex > 0 && !Run.Scene.Title.IsEmpty() && !BCTestMap::IsTownGame(World))
		{
			UI->ShowTitleCard(Run.Scene.Title, FString(), 3.5f);
		}
	}
	if (UBCAudioServiceBase* Audio = UBCAudioServiceBase::Get(World))
	{
		Audio->SetMixState(EBCMixState::Cutscene, Source, true);
	}
	if (Player.PlayerCameraManager && Run.GetServerTime() - Run.Scene.Start < 1.f)
	{
		// The flash of a muzzle, or a dissolve from white.
		const bool bWhite = Run.Scene.Fade == TEXT("white") || Run.Scene.Flash == TEXT("white");
		if (bWhite || !Run.Scene.Flash.IsNone())
		{
			Player.PlayerCameraManager->StartCameraFade(bWhite ? 1.f : 0.85f, 0.f, bWhite ? 1.6f : 0.22f, bWhite ? FLinearColor::White : FLinearColor(1.f, 0.93f, 0.78f), false, false);
		}
	}
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(World))
	{
		if (!Run.Scene.Flash.IsNone() && Run.GetServerTime() - Run.Scene.Start < 1.5f)
		{
			Events->Broadcast(FGameplayTag::RequestGameplayTag(TEXT("BC.Event.MissionFX.Flash"), false), nullptr, nullptr, Run.Scene.Shots[0].LookPosition, Run.Scene.Flash);
		}
		if (!Run.Scene.Ambient.IsNone())
		{
			Events->Broadcast(FGameplayTag::RequestGameplayTag(TEXT("BC.Event.MissionFX.Ambience"), false), nullptr, nullptr, FVector::ZeroVector, Run.Scene.Ambient);
		}
	}
}

void UBCMissionCinema::ShowTownTitle(APlayerController& Player, const ABCMissionRun& Run)
{
	UBCUIServiceBase* UI = bTitleDue ? UBCUIServiceBase::Get(&Player) : nullptr;
	if (!UI || bBlack || Run.GetServerTime() < Run.Scene.Start)
	{
		return;
	}
	TArray<FString> Lying;
	UI->GetOnScreen(Lying);
	if (!Lying.Contains(TEXT("black")))
	{
		// The street can be seen: half a second after the dark begins to go. It is gone again before the second picture.
		bTitleDue = false;
		UI->ShowTitleCard(TEXT("GRAPEVINE, TEXAS"), TEXT("1933"), 4.5f);
	}
}

void UBCMissionCinema::Close(APlayerController* Player)
{
	if (UBCUIServiceBase* UI = bTitleDue ? UBCUIServiceBase::Get(Player) : nullptr)
	{
		// Skipped before the name of the town was there: then it stands over the street where one plays.
		UI->ShowTitleCard(TEXT("GRAPEVINE, TEXAS"), TEXT("1933"), 4.5f);
	}
	bTitleDue = false;
	// The first scene of a game lets go softly after its last picture. Skipped before that, the camera would fly through the houses: a cut out of the dark.
	const bool bSlowly = bQuietOne && bLastShot;
	const bool bSkipped = bQuietOne && !bLastShot;
	if (bSkipped && Player && Player->PlayerCameraManager)
	{
		Player->PlayerCameraManager->StartCameraFade(1.f, 0.f, 0.5f, FLinearColor::Black, false, false);
	}
	Showing = 0;
	ShotIndex = INDEX_NONE;
	if (IsValid(Board))
	{
		Board->SetIntensity(0.f);
	}
	if (!Player)
	{
		return;
	}
	if (IBCPlayerInterface* Controls = Cast<IBCPlayerInterface>(Player))
	{
		Controls->SetCameraOverride(nullptr, bSkipped ? 0.f : bSlowly ? 1.1f : 0.55f);
		Controls->SetInputBlocked(Source, false);
	}
	else if (APawn* Pawn = Player->GetPawn())
	{
		Player->SetViewTargetWithBlend(Pawn, 0.55f, VTBlend_Cubic);
	}
	if (const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(this))
	{
		Keys->SetContextActive(Player->GetLocalPlayer(), BCInput::ContextMenu, false);
	}
	if (UBCUIServiceBase* UI = UBCUIServiceBase::Get(Player))
	{
		UI->SetHudHidden(Source, false, false);
	}
	if (UBCAudioServiceBase* Audio = UBCAudioServiceBase::Get(this))
	{
		Audio->SetMixState(EBCMixState::Cutscene, Source, false);
	}
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		Events->Broadcast(FGameplayTag::RequestGameplayTag(TEXT("BC.Event.MissionFX.Ambience"), false), nullptr, nullptr, FVector::ZeroVector, NAME_None);
	}
}

FVector UBCMissionCinema::StandPoint(const FBCMissionShot& Shot) const
{
	if (!IsValid(Shot.At))
	{
		return Shot.AtPosition;
	}
	const ACharacter* Person = Cast<ACharacter>(Shot.At);
	return Shot.At->GetActorLocation() - FVector(0.0, 0.0, Person ? Person->GetSimpleCollisionHalfHeight() : 0.f);
}

FVector UBCMissionCinema::LookPoint(const FBCMissionShot& Shot) const
{
	const AActor* Actor = Shot.Look;
	if (!IsValid(Actor))
	{
		return FVector(Shot.LookPosition) + FVector(0.0, 0.0, FMath::IsNearlyZero(Shot.LookUp) ? 130.0 : 20.0 + Shot.LookUp);
	}
	if (const ACharacter* Person = Cast<ACharacter>(Actor))
	{
		static const FName Head = TEXT("head");
		const USkeletalMeshComponent* Body = Person->GetMesh();
		if (Body && Body->GetSkeletalMeshAsset() && Body->DoesSocketExist(Head))
		{
			return Body->GetSocketLocation(Head) + FVector(0.0, 0.0, 6.0);
		}
		return Person->GetPawnViewLocation();
	}
	return Actor->GetActorLocation() + FVector(0.0, 0.0, Cast<IBCVehicleInterface>(Actor) ? 95.0 : 40.0);
}

void UBCMissionCinema::Film(APlayerController& Player, const ABCMissionRun& Run, float DeltaTime)
{
	if (!IsValid(Camera))
	{
		return;
	}
	const FBCMissionScene& Scene = Run.Scene;
	float Into = FMath::Max(0.f, Run.GetServerTime() - Scene.Start);
	int32 Index = 0;
	while (Index < Scene.Shots.Num() - 1 && Into >= Scene.Shots[Index].Duration)
	{
		Into -= Scene.Shots[Index].Duration;
		++Index;
	}
	// The estimate of server time wobbles by a few milliseconds: a cut is never taken back.
	if (ShotIndex != INDEX_NONE && Index < ShotIndex)
	{
		Index = ShotIndex;
		Into = 0.f;
	}
	const FBCMissionShot& Shot = Scene.Shots[Index];
	const bool bCut = Index != ShotIndex;
	bLastShot = Index == Scene.Shots.Num() - 1;
	ShotIndex = Index;

	const FVector StandNow = StandPoint(Shot);
	const FVector LookNow = LookPoint(Shot);
	if (bCut)
	{
		Stand = StandNow;
		Look = LookNow;
	}
	else
	{
		// The operator follows a little late; a car needs a faster hand.
		const float Hand = FVector::Dist(Stand, StandNow) > 150.0 ? 9.f : 3.f;
		Stand = FMath::VInterpTo(Stand, StandNow, DeltaTime, Hand);
		Look = FMath::VInterpTo(Look, LookNow, DeltaTime, FVector::Dist(Look, LookNow) > 80.0 ? 9.f : 4.5f);
	}

	const float Alpha = Shot.Duration > 0.f ? FMath::Clamp(Into / Shot.Duration, 0.f, 1.f) : 1.f;
	const float Eased = FMath::InterpEaseInOut(0.f, 1.f, Alpha, 1.6f);
	const FVector Written = Stand + FVector(Shot.From) + FVector(Shot.Move) * Eased;
	FVector Away = Written - Look;
	const double Distance = FMath::Max(40.0, Away.Size());
	Away = Away.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);

	FCollisionQueryParams Query(SCENE_QUERY_STAT(BCMissionCamera), false);
	Query.AddIgnoredActor(Shot.At.Get());
	Query.AddIgnoredActor(Shot.Look.Get());
	Query.AddIgnoredActor(Player.GetPawn());
	if (bCut)
	{
		// The author framed for a screen. Faces look better through a longer lens from further back: same size, softer background, no big noses.
		const bool bFace = Cast<ACharacter>(Shot.Look) != nullptr;
		const float Base = FovToFocal(Shot.Fov);
		const float Longer = bFace && Distance < 350.0 ? 1.6f : (bFace && Distance < 800.0 ? 1.25f : 1.f);
		Focal = NearestLens(Base * Longer);
		Pull = Focal / Base;
		FHitResult Wall;
		const FVector Wanted = Look + Away * Distance * Pull;
		if (GetWorld()->SweepSingleByChannel(Wall, Look + Away * 45.0, Wanted, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(14.f), Query) && !Wall.bStartPenetrating)
		{
			// A wall behind the camera: as far back as there is room, through the lens that keeps the frame.
			Pull = static_cast<float>(FMath::Clamp((FVector::Dist(Wall.Location, Look) - 6.0) / Distance, 0.25, static_cast<double>(Pull)));
			Focal = FMath::Clamp(Base * Pull, 14.f, 135.f);
		}
		Focus = static_cast<float>(Distance * Pull);
		const double Near = Distance * Pull;
		const bool bLit = bQuietOne && Near < 500.0 && !BCMissionWorld::IsNight(GetWorld());
		if (bLit && !IsValid(Board))
		{
			Board = NewObject<USpotLightComponent>(Camera, NAME_None, RF_Transient);
			Board->SetMobility(EComponentMobility::Movable);
			Board->SetupAttachment(Camera->GetRootComponent());
			Board->SetIntensityUnits(ELightUnits::Candelas);
			Board->SetAttenuationRadius(700.f);
			Board->SetInnerConeAngle(20.f);
			Board->SetOuterConeAngle(42.f);
			Board->SetSourceRadius(45.f);
			Board->SetCastShadows(false);
			Board->RegisterComponent();
		}
		if (IsValid(Board))
		{
			float Sun = 0.f;
			for (TObjectIterator<UDirectionalLightComponent> Light; Light; ++Light)
			{
				Sun = Light->GetWorld() == GetWorld() && Light->IsVisible() ? FMath::Max(Sun, Light->Intensity) : Sun;
			}
			// A quarter of the sun at the faces, whatever the weather makes of it. Candelas: lux times metres squared.
			const float Metres = static_cast<float>(Near / 100.0);
			Board->SetRelativeLocationAndRotation(FVector(0.0, 0.0, -60.0), FRotator(FMath::RadiansToDegrees(FMath::Atan2(60.0, Near)), 0.0, 0.0));
			Board->SetIntensity(bLit ? 0.25f * Sun * FMath::Square(Metres) : 0.f);
		}
		if (Player.PlayerCameraManager)
		{
			// Nothing of the last picture may be blended into this one.
			Player.PlayerCameraManager->SetGameCameraCutThisFrame();
		}
	}
	FVector Position = Look + Away * Distance * Pull;
	FHitResult Floor;
	if (GetWorld()->LineTraceSingleByChannel(Floor, Position + FVector(0.0, 0.0, 120.0), Position - FVector(0.0, 0.0, 25.0), ECC_WorldStatic, Query) && !Floor.bStartPenetrating && Floor.ImpactNormal.Z > 0.5)
	{
		Position.Z = FMath::Max(Position.Z, Floor.ImpactPoint.Z + 25.0);
	}
	if (const UBCWorldMapBase* Map = BCGroundRescue::IsLost(GetWorld(), Position) ? UBCWorldMapBase::Get(this) : nullptr)
	{
		// From underneath there is no town.
		Position.Z = Map->GetGroundHeight(Position.X, Position.Y) + 150.0;
	}

	// Eyes on the upper third.
	const double HalfFrame = FVector::Dist(Position, Look) * (NegativeHeight * 0.5) / Focal;
	const FVector Aim = Look - FVector(0.0, 0.0, Cast<ACharacter>(Shot.Look) ? HalfFrame * 0.3 : 0.0);

	// A camera on a man's shoulder: breath, and nerves when things go wrong.
	NoiseTime += DeltaTime;
	const bool bNervous = Run.Music == TEXT("chase") || Run.Music == TEXT("shootout");
	const float Amount = (bNervous ? 0.55f : 0.13f) * FMath::Clamp(35.f / Focal, 0.35f, 1.4f);
	const float Time = static_cast<float>(FMath::Fmod(NoiseTime, 4096.0)) * (bNervous ? 1.5f : 0.45f);
	FRotator Rotation = (Aim - Position).Rotation();
	Rotation.Pitch += FMath::PerlinNoise1D(Time) * Amount;
	Rotation.Yaw += FMath::PerlinNoise1D(Time + 71.3f) * Amount;
	Rotation.Roll = FMath::PerlinNoise1D(Time * 0.7f + 151.9f) * Amount * 0.6f;
	Camera->SetActorLocationAndRotation(Position, Rotation);

	// Aperture by distance, wider at night, and the focus pulled to the eyes.
	UCineCameraComponent* Lens = Camera->GetCineCameraComponent();
	const float Metres = static_cast<float>(FVector::Dist(Position, Look) / 100.0);
	float Stop = Metres < 2.5f ? 2.f : (Metres < 6.f ? 2.8f : (Metres < 15.f ? 4.f : 8.f));
	if (BCMissionWorld::IsNight(GetWorld()))
	{
		Stop = FMath::Min(Stop, 2.8f);
	}
	Focus = bCut ? Metres * 100.f : FMath::FInterpTo(Focus, Metres * 100.f, DeltaTime, 6.f);
	Lens->SetCurrentFocalLength(Focal);
	Lens->SetCurrentAperture(Stop);
	FCameraFocusSettings Focusing = Lens->FocusSettings;
	Focusing.FocusMethod = ECameraFocusMethod::Manual;
	Focusing.ManualFocusDistance = Focus;
	Focusing.bSmoothFocusChanges = false;
	Lens->SetFocusSettings(Focusing);
}

void UBCMissionCinema::UpdateGrade(FName Grade, float DeltaTime)
{
	const FName Wanted = Grade == TEXT("color") ? NAME_None : Grade;
	const bool bChange = Wanted != PrintName;
	if (Wanted.IsNone() && PrintWeight <= 0.f)
	{
		PrintName = NAME_None;
		return;
	}
	if (!IsValid(Print))
	{
		FActorSpawnParameters Parameters;
		Parameters.ObjectFlags |= RF_Transient;
		Print = GetWorld()->SpawnActor<APostProcessVolume>(APostProcessVolume::StaticClass(), FTransform::Identity, Parameters);
		if (!Print)
		{
			return;
		}
		Print->bUnbound = true;
		Print->Priority = 50.f;
		Print->BlendWeight = 0.f;
	}
	if (bChange && !Wanted.IsNone())
	{
		PrintName = Wanted;
		const bool bNewsreel = Wanted == TEXT("newsreel");
		const bool bNoir = Wanted == TEXT("noir");
		const double Saturation = bNewsreel ? 0.0 : (bNoir ? 0.04 : 0.3);
		const double Contrast = bNewsreel ? 1.22 : (bNoir ? 1.32 : 1.06);
		FPostProcessSettings Settings;
		Settings.bOverride_ColorSaturation = true;
		Settings.ColorSaturation = FVector4(Saturation, Saturation, Saturation, 1.0);
		Settings.bOverride_ColorContrast = true;
		Settings.ColorContrast = FVector4(Contrast, Contrast, Contrast, 1.0);
		Settings.bOverride_SceneColorTint = true;
		Settings.SceneColorTint = Wanted == TEXT("sepia") ? FLinearColor(1.f, 0.88f, 0.7f) : FLinearColor(1.f, 0.985f, 0.95f);
		Settings.bOverride_FilmGrainIntensity = true;
		Settings.FilmGrainIntensity = bNewsreel ? 0.75f : (bNoir ? 0.35f : 0.4f);
		Settings.bOverride_VignetteIntensity = true;
		Settings.VignetteIntensity = bNewsreel ? 0.8f : 0.6f;
		Print->Settings = Settings;
	}
	const bool bOn = !Wanted.IsNone();
	PrintWeight = FMath::Clamp(PrintWeight + (bOn ? DeltaTime : -DeltaTime) / 0.6f, 0.f, 1.f);
	if (!bOn && PrintWeight <= 0.f)
	{
		PrintName = NAME_None;
	}
	// An old projector never burns quite evenly.
	const float Flicker = PrintName == TEXT("newsreel") ? 0.94f + 0.06f * FMath::PerlinNoise1D(static_cast<float>(FMath::Fmod(GetWorld()->GetTimeSeconds(), 1024.0)) * 11.f) : 1.f;
	Print->BlendWeight = PrintWeight * Flicker;
}

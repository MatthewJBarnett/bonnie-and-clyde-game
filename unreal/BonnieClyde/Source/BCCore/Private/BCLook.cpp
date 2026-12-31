#include "CoreMinimal.h"

// BC.Look: photographs the same views in every round, so that two rounds can be laid side by side. Views: Content/Data/Look/views.json.
// How to use and score them: docs/unreal/GRAPHICS.md. From the editor: Content/Python/bc/look.py.

#if !UE_BUILD_SHIPPING

#include "BCGameFramework.h"
#include "BCGameUserSettings.h"
#include "BCQuiet.h"
#include "BCLog.h"
#include "BCStandIns.h"
#include "BCTestMap.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Containers/Ticker.h"
#include "Dom/JsonObject.h"
#include "DynamicRHI.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/App.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UnrealClient.h"

namespace BCLook
{
	constexpr int32 ThumbWidth = 640;
	constexpr int32 ThumbHeight = 360;
	constexpr int32 CaptionHeight = 24;
	constexpr int32 Columns = 3;
	/** Seconds over which the time of a frame is averaged, before the picture. */
	constexpr double MeasureSeconds = 3.0;
	constexpr double LongestWait = 240.0;
	/** Seconds after the usual ones that a place may take to come to rest. */
	constexpr double LongestRest = 45.0;

	/** Pictures and times are those of the level itself, without the steps that BCFrameKeeper takes for 60 a second. */
	void KeepLevel(bool bOn)
	{
		if (IConsoleVariable* Keeper = IConsoleManager::Get().FindConsoleVariable(TEXT("bc.FrameKeeper")))
		{
			Keeper->Set(bOn ? 0 : 1, ECVF_SetByConsole);
		}
	}

	enum class EStage : uint8
	{
		WaitForGame,
		Arrive,
		Soak,
		Settle,
		Measure,
		Picture
	};

	struct FShot
	{
		FString Id;
		double Ms = 0.0;
		double GpuMs = 0.0;
		/** The longest frame of the measurement, and the seconds until the place was quiet. */
		double Worst = 0.0;
		double Waited = 0.0;
		FString Note;
		TArray<FColor> Thumb;
	};

	struct FRun
	{
		TArray<TSharedPtr<FJsonObject>> Views;
		TArray<FShot> Shots;
		TArray<FString> Only;
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<ACameraActor> Camera;
		TWeakObjectPtr<APawn> Car;
		/** The sun of a map without weather, and how it stood. */
		TWeakObjectPtr<AActor> Sun;
		FRotator SunWas = FRotator::ZeroRotator;
		FTSTicker::FDelegateHandle Ticker;
		FDelegateHandle Captured;
		FString Folder;
		FString Round;
		FString Notes;
		FString OldLimit;
		FString OldSync;
		EStage Stage = EStage::WaitForGame;
		double StageStart = 0.0;
		double LastFrame = 0.0;
		TArray<double> Frames;
		TArray<double> Gpu;
		FBCQuiet Quiet;
		int32 View = INDEX_NONE;
		int32 Width = 0;
		int32 Height = 0;
		int32 Day = 75;
		bool bQuit = false;
		bool bWeather = false;
	};

	TSharedPtr<FRun> Active;

	// ---------------------------------------------------------------- small helpers

	void Execute(UWorld* World, const FString& Command)
	{
		if (GEngine && World)
		{
			GEngine->Exec(World, *Command);
		}
	}

	FString Exchange(const TCHAR* Name, const FString& Value)
	{
		IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name);
		const FString Old = Variable ? Variable->GetString() : FString();
		if (Variable)
		{
			Variable->Set(*Value, ECVF_SetByConsole);
		}
		return Old;
	}

	void Note(FRun& Run, const FString& Text)
	{
		UE_LOG(LogBC, Warning, TEXT("BC.Look: %s"), *Text);
		if (Run.Shots.Num())
		{
			FString& Line = Run.Shots.Last().Note;
			Line += (Line.IsEmpty() ? TEXT("") : TEXT("; ")) + Text;
		}
		else
		{
			Run.Notes += Text + TEXT("; ");
		}
	}

	double Number(const FJsonObject& View, const TCHAR* Key, double Otherwise)
	{
		double Out = Otherwise;
		return View.TryGetNumberField(Key, Out) ? Out : Otherwise;
	}

	/** False when the field is missing or too short. */
	bool Numbers(const FJsonObject& View, const TCHAR* Key, int32 Count, double* Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (!View.TryGetArrayField(Key, List) || !List || List->Num() < Count)
		{
			return false;
		}
		for (int32 Index = 0; Index < Count; ++Index)
		{
			Out[Index] = (*List)[Index]->AsNumber();
		}
		return true;
	}

	FString TextOf(const FJsonObject& View, const TCHAR* Key)
	{
		FString Out;
		View.TryGetStringField(Key, Out);
		return Out;
	}

	double GroundAt(UWorld* World, double X, double Y, const AActor* Ignore)
	{
		if (const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World))
		{
			if (Map->IsReady())
			{
				return Map->GetGroundHeight(X, Y);
			}
		}
		FCollisionQueryParams Query(SCENE_QUERY_STAT(BCLookGround), false, Ignore);
		double From = 60000.0;
		// Roofs and trees are in the way: the lowest thing that is hit counts.
		double Lowest = 0.0;
		bool bFound = false;
		for (int32 Try = 0; Try < 8; ++Try)
		{
			FHitResult Hit;
			if (!World->LineTraceSingleByChannel(Hit, FVector(X, Y, From), FVector(X, Y, -20000.0), ECC_WorldStatic, Query))
			{
				break;
			}
			Lowest = Hit.ImpactPoint.Z;
			bFound = true;
			From = Hit.ImpactPoint.Z - 30.0;
			if (Hit.GetComponent())
			{
				Query.AddIgnoredComponent(Hit.GetComponent());
			}
		}
		return bFound ? Lowest : 0.0;
	}

	FString MapKind(const UWorld* World)
	{
		return BCTestMap::IsSlice(World) ? TEXT("slice") : BCTestMap::Is(World) ? TEXT("test") : TEXT("world");
	}

	/** 13, or rise+0.5, or set-1. */
	double HourOf(const FRun& Run, const FJsonObject& View)
	{
		double Hour = 13.0;
		if (View.TryGetNumberField(TEXT("hour"), Hour))
		{
			return Hour;
		}
		FString Text = TextOf(View, TEXT("hour"));
		float Rise = 5.6f;
		float Set = 19.3f;
		if (const IBCEnvironmentInterface* Environment = IBCEnvironmentInterface::Get(Run.World.Get()))
		{
			Environment->GetSunTimes(Rise, Set);
		}
		if (Text.RemoveFromStart(TEXT("rise")))
		{
			return Rise + FCString::Atod(*Text);
		}
		if (Text.RemoveFromStart(TEXT("set")))
		{
			return Set + FCString::Atod(*Text);
		}
		return Hour;
	}

	void MovePerson(APawn* Pawn, const FVector& Feet, double Yaw)
	{
		const FRotator Way(0.0, Yaw, 0.0);
		const FVector At = Feet + FVector(0.0, 0.0, 105.0);
		if (IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn))
		{
			Person->TeleportCharacter(At, Way);
		}
		else if (Pawn)
		{
			Pawn->TeleportTo(At, Way, false, true);
		}
		if (Pawn && Pawn->GetController())
		{
			Pawn->GetController()->SetControlRotation(Way);
		}
	}

	// ---------------------------------------------------------------- captions: letters of five by seven dots, one byte a column

	const uint8* Glyph(TCHAR Letter)
	{
		static const uint8 Digits[10][5] = {
			{0x3E, 0x51, 0x49, 0x45, 0x3E}, {0x00, 0x42, 0x7F, 0x40, 0x00}, {0x42, 0x61, 0x51, 0x49, 0x46}, {0x21, 0x41, 0x45, 0x4B, 0x31}, {0x18, 0x14, 0x12, 0x7F, 0x10},
			{0x27, 0x45, 0x45, 0x45, 0x39}, {0x3C, 0x4A, 0x49, 0x49, 0x30}, {0x01, 0x71, 0x09, 0x05, 0x03}, {0x36, 0x49, 0x49, 0x49, 0x36}, {0x06, 0x49, 0x49, 0x29, 0x1E}};
		static const uint8 Letters[26][5] = {
			{0x7E, 0x11, 0x11, 0x11, 0x7E}, {0x7F, 0x49, 0x49, 0x49, 0x36}, {0x3E, 0x41, 0x41, 0x41, 0x22}, {0x7F, 0x41, 0x41, 0x22, 0x1C}, {0x7F, 0x49, 0x49, 0x49, 0x41}, {0x7F, 0x09, 0x09, 0x09, 0x01},
			{0x3E, 0x41, 0x49, 0x49, 0x7A}, {0x7F, 0x08, 0x08, 0x08, 0x7F}, {0x00, 0x41, 0x7F, 0x41, 0x00}, {0x20, 0x40, 0x41, 0x3F, 0x01}, {0x7F, 0x08, 0x14, 0x22, 0x41}, {0x7F, 0x40, 0x40, 0x40, 0x40},
			{0x7F, 0x02, 0x0C, 0x02, 0x7F}, {0x7F, 0x04, 0x08, 0x10, 0x7F}, {0x3E, 0x41, 0x41, 0x41, 0x3E}, {0x7F, 0x09, 0x09, 0x09, 0x06}, {0x3E, 0x41, 0x51, 0x21, 0x5E}, {0x7F, 0x09, 0x19, 0x29, 0x46},
			{0x46, 0x49, 0x49, 0x49, 0x31}, {0x01, 0x01, 0x7F, 0x01, 0x01}, {0x3F, 0x40, 0x40, 0x40, 0x3F}, {0x1F, 0x20, 0x40, 0x20, 0x1F}, {0x3F, 0x40, 0x38, 0x40, 0x3F}, {0x63, 0x14, 0x08, 0x14, 0x63},
			{0x07, 0x08, 0x70, 0x08, 0x07}, {0x61, 0x51, 0x49, 0x45, 0x43}};
		static const uint8 Point[5] = {0x00, 0x60, 0x60, 0x00, 0x00};
		static const uint8 Dash[5] = {0x08, 0x08, 0x08, 0x08, 0x08};
		static const uint8 None[5] = {0, 0, 0, 0, 0};
		if (Letter >= TEXT('0') && Letter <= TEXT('9'))
		{
			return Digits[Letter - TEXT('0')];
		}
		const TCHAR Upper = FChar::ToUpper(Letter);
		if (Upper >= TEXT('A') && Upper <= TEXT('Z'))
		{
			return Letters[Upper - TEXT('A')];
		}
		return Letter == TEXT('.') ? Point : Letter == TEXT('-') || Letter == TEXT('_') ? Dash : None;
	}

	void Write(TArray<FColor>& Sheet, int32 SheetWidth, int32 X, int32 Y, const FString& Text, int32 Most)
	{
		constexpr int32 Dot = 2;
		for (int32 Index = 0; Index < Text.Len() && (Index + 1) * 6 * Dot <= Most; ++Index)
		{
			const uint8* Bits = Glyph(Text[Index]);
			for (int32 Column = 0; Column < 5 * Dot; ++Column)
			{
				for (int32 Row = 0; Row < 7 * Dot; ++Row)
				{
					const int32 At = (Y + Row) * SheetWidth + X + Index * 6 * Dot + Column;
					if ((Bits[Column / Dot] >> (Row / Dot)) & 1 && Sheet.IsValidIndex(At))
					{
						Sheet[At] = FColor(236, 228, 208, 255);
					}
				}
			}
		}
	}

	void SaveSheet(const FRun& Run)
	{
		const int32 NumRows = FMath::DivideAndRoundUp(Run.Shots.Num(), Columns);
		if (NumRows == 0)
		{
			return;
		}
		constexpr int32 Gap = 8;
		const int32 Width = Columns * (ThumbWidth + Gap) + Gap;
		const int32 Height = NumRows * (ThumbHeight + CaptionHeight + Gap) + Gap;
		TArray<FColor> Sheet;
		Sheet.Init(FColor(22, 21, 19, 255), Width * Height);
		for (int32 Index = 0; Index < Run.Shots.Num(); ++Index)
		{
			const FShot& Shot = Run.Shots[Index];
			const int32 X = Gap + (Index % Columns) * (ThumbWidth + Gap);
			const int32 Y = Gap + (Index / Columns) * (ThumbHeight + CaptionHeight + Gap);
			if (Shot.Thumb.Num() == ThumbWidth * ThumbHeight)
			{
				for (int32 Row = 0; Row < ThumbHeight; ++Row)
				{
					FMemory::Memcpy(&Sheet[(Y + Row) * Width + X], &Shot.Thumb[Row * ThumbWidth], ThumbWidth * sizeof(FColor));
				}
			}
			Write(Sheet, Width, X + 2, Y + ThumbHeight + 5, FString::Printf(TEXT("%s  %.1f MS  GPU %.1f%s"), *Shot.Id, Shot.Ms, Shot.GpuMs, Shot.Note.IsEmpty() ? TEXT("") : TEXT("  SEE NOTES")), ThumbWidth);
		}
		const TArray<FColor>& Pixels = Sheet;
		FImageUtils::SaveImageByExtension(*(Run.Folder / TEXT("sheet.jpg")), FImageView(Pixels.GetData(), Width, Height, EGammaSpace::sRGB), 88);
	}

	void SaveReport(const FRun& Run)
	{
		FString Text;
		const TSharedRef<TJsonWriter<>> Json = TJsonWriterFactory<>::Create(&Text);
		const UBCGameUserSettings* Settings = UBCGameUserSettings::Get();
		const IConsoleVariable* Share = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
		Json->WriteObjectStart();
		Json->WriteValue(TEXT("round"), Run.Round);
		Json->WriteValue(TEXT("taken"), FDateTime::UtcNow().ToIso8601());
		Json->WriteValue(TEXT("map"), Run.World.IsValid() ? MapKind(Run.World.Get()) : FString());
		Json->WriteValue(TEXT("graphics"), GIsEditor ? FString(TEXT("inside of the editor: its own settings, not a level of the game")) : FString::Printf(TEXT("level %d"), Settings ? static_cast<int32>(Settings->GetPreset()) : -1));
		Json->WriteValue(TEXT("screen_percentage"), Share ? Share->GetString() : FString());
		Json->WriteValue(TEXT("width"), Run.Width);
		Json->WriteValue(TEXT("height"), Run.Height);
		Json->WriteValue(TEXT("weather"), Run.bWeather);
		Json->WriteValue(TEXT("times"), TEXT("medians of three seconds, taken when the place was quiet; until 31 December 2026 09:20 UTC they were means, ten seconds after a jump"));
		Json->WriteValue(TEXT("notes"), Run.Notes);
		Json->WriteArrayStart(TEXT("views"));
		for (const FShot& Shot : Run.Shots)
		{
			Json->WriteObjectStart();
			Json->WriteValue(TEXT("id"), Shot.Id);
			Json->WriteValue(TEXT("frame_ms"), Shot.Ms);
			Json->WriteValue(TEXT("gpu_ms"), Shot.GpuMs);
			Json->WriteValue(TEXT("longest_ms"), Shot.Worst);
			Json->WriteValue(TEXT("quiet_after_s"), Shot.Waited);
			Json->WriteValue(TEXT("notes"), Shot.Note);
			Json->WriteObjectEnd();
		}
		Json->WriteArrayEnd();
		Json->WriteObjectEnd();
		Json->Close();
		FFileHelper::SaveStringToFile(Text, *(Run.Folder / TEXT("look.json")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	// ---------------------------------------------------------------- the run

	void Finish(const TCHAR* Why)
	{
		const TSharedPtr<FRun> Done = Active;
		if (!Done.IsValid())
		{
			return;
		}
		Active.Reset();
		FTSTicker::GetCoreTicker().RemoveTicker(Done->Ticker);
		UGameViewportClient::OnScreenshotCaptured().Remove(Done->Captured);
		KeepLevel(false);
		SaveSheet(*Done);
		SaveReport(*Done);
		if (UWorld* World = Done->World.Get())
		{
			APlayerController* Player = World->GetFirstPlayerController();
			if (Player && Player->GetPawn())
			{
				Player->SetViewTarget(Player->GetPawn());
			}
			if (Done->bWeather)
			{
				Execute(World, TEXT("BC.Weather auto"));
			}
			Execute(World, TEXT("BC.TimeScale 60"));
			if (ACameraActor* Camera = Done->Camera.Get())
			{
				Camera->Destroy();
			}
			if (APawn* Car = Done->Car.Get())
			{
				Car->Destroy();
			}
			if (AActor* Sun = Done->Sun.Get())
			{
				Sun->SetActorRotation(Done->SunWas);
			}
		}
		if (!Done->OldLimit.IsEmpty())
		{
			Exchange(TEXT("t.MaxFPS"), Done->OldLimit);
			Exchange(TEXT("r.VSync"), Done->OldSync);
		}
		UE_LOG(LogBC, Display, TEXT("BC.Look: %s, %d pictures in %s"), Why, Done->Shots.Num(), *FPaths::ConvertRelativePathToFull(Done->Folder));
		if (Done->bQuit)
		{
			FPlatformMisc::RequestExit(false);
		}
	}

	bool Wanted(const FRun& Run, const FJsonObject& View)
	{
		const FString Id = TextOf(View, TEXT("id"));
		if (Run.Only.Num() && !Run.Only.ContainsByPredicate([&Id](const FString& Part) { return Id.Contains(Part); }))
		{
			return false;
		}
		TArray<FString> Maps;
		View.TryGetStringArrayField(TEXT("maps"), Maps);
		return Maps.IsEmpty() || Maps.Contains(MapKind(Run.World.Get()));
	}

	/** Puts the body, the subject and the light in place. The camera follows in Aim, once the subject stands. */
	void BeginView(FRun& Run, UWorld* World, APlayerController& Player)
	{
		const FJsonObject& View = *Run.Views[Run.View];
		Run.Shots.AddDefaulted_GetRef().Id = TextOf(View, TEXT("id"));
		Run.Stage = EStage::Arrive;
		Run.StageStart = FPlatformTime::Seconds();
		if (APawn* Old = Run.Car.Get())
		{
			Old->Destroy();
		}
		Execute(World, FString::Printf(TEXT("BC.Time %.3f %d"), HourOf(Run, View), Run.Day));

		APawn* Pawn = Player.GetPawn();
		const FString Subject = TextOf(View, TEXT("subject"));
		double Spot[2] = {-6900.0, -72900.0};
		if (MapKind(World) == TEXT("test"))
		{
			// The open ground of the test map, clear of its yard.
			Spot[0] = -6000.0;
			Spot[1] = -4000.0;
		}
		double Yaw = Number(View, TEXT("yaw"), 0.0);
		// sun: height and bearing it shines from, for maps whose sun stands still. Every other view gets it back as it was.
		if (AActor* Sun = Run.Sun.Get())
		{
			double From[2] = {0.0, 0.0};
			Sun->SetActorRotation(Numbers(View, TEXT("sun"), 2, From) ? FRotator(-From[0], From[1] + 180.0, 0.0) : Run.SunWas);
		}
		if (Subject.IsEmpty())
		{
			double At[2] = {0.0, 0.0};
			Numbers(View, TEXT("at"), 2, At);
			double Look[2] = {0.0, 0.0};
			if (Numbers(View, TEXT("look"), 2, Look))
			{
				Yaw = FMath::RadiansToDegrees(FMath::Atan2(Look[1] - At[1], Look[0] - At[0]));
			}
			// The crowd lives around the body, so it waits behind the camera.
			const FVector Back = FVector(At[0], At[1], 0.0) - FRotator(0.0, Yaw, 0.0).Vector() * (View.HasField(TEXT("z")) ? 120.0 : 350.0);
			MovePerson(Pawn, FVector(Back.X, Back.Y, View.HasField(TEXT("z")) ? Number(View, TEXT("z"), 0.0) - 165.0 : GroundAt(World, Back.X, Back.Y, Pawn)), Yaw);
		}
		else
		{
			if (MapKind(World) != TEXT("test"))
			{
				Numbers(View, TEXT("stand"), 2, Spot);
			}
			else if (Numbers(View, TEXT("testStand"), 2, Spot))
			{
				// A chosen place of the test map: in the shade of its shop, or behind its door.
			}
			// Turned so that the sun comes from the side, which shows form. Without weather the sun of the test map stands still.
			double SunYaw = 40.0;
			if (const IBCEnvironmentInterface* Environment = IBCEnvironmentInterface::Get(World))
			{
				SunYaw = Environment->GetSunDirection().Rotation().Yaw;
			}
			Yaw = View.HasField(TEXT("faceYaw")) ? Number(View, TEXT("faceYaw"), 0.0) : SunYaw + Number(View, TEXT("faceSun"), 60.0);
			const FVector Place(Spot[0], Spot[1], GroundAt(World, Spot[0], Spot[1], Pawn));
			if (Subject == TEXT("car"))
			{
				MovePerson(Pawn, Place + FRotator(0.0, Yaw + 180.0, 0.0).Vector() * 900.0, Yaw);
				FBCVehicleSpawn Order;
				Order.Model = TEXT("ford_v8_b400");
				Order.Transform = FTransform(FRotator(0.0, Yaw, 0.0), Place);
				Order.Owner = TEXT("player");
				Order.Dirt = 0.4f;
				UBCVehicleServiceBase* Service = UBCVehicleServiceBase::Get(World);
				Run.Car = Service ? Service->SpawnVehicle(Order) : nullptr;
				if (!Run.Car.IsValid())
				{
					Note(Run, TEXT("no car could be made"));
				}
			}
			else
			{
				MovePerson(Pawn, Place, Yaw);
				// Bare heads for portraits: a brim hides what is to be judged.
				const FString Hat = TextOf(View, TEXT("hat"));
				if (IBCCharacterInterface* Person = Hat.IsEmpty() ? nullptr : Cast<IBCCharacterInterface>(Pawn))
				{
					Person->SetHat(FName(*Hat));
				}
			}
		}
		if (IBCCombatantInterface* Fighter = IBCCombatantInterface::Get(Pawn))
		{
			bool bAim = false;
			View.TryGetBoolField(TEXT("aim"), bAim);
			Fighter->SetHolstered(!bAim);
			Fighter->SetAiming(bAim);
		}
	}

	void Aim(FRun& Run, UWorld* World, APlayerController& Player, ACameraActor& Camera)
	{
		const FJsonObject& View = *Run.Views[Run.View];
		const FString Subject = TextOf(View, TEXT("subject"));
		FVector Eye = FVector::ZeroVector;
		FVector Target = FVector::ZeroVector;
		APawn* Pawn = Player.GetPawn();
		if (Subject.IsEmpty())
		{
			double At[2] = {0.0, 0.0};
			double Look[2] = {0.0, 0.0};
			Numbers(View, TEXT("at"), 2, At);
			Eye = FVector(At[0], At[1], View.HasField(TEXT("z")) ? Number(View, TEXT("z"), 0.0) : GroundAt(World, At[0], At[1], Pawn) + Number(View, TEXT("up"), 165.0));
			if (Numbers(View, TEXT("look"), 2, Look))
			{
				Target = FVector(Look[0], Look[1], View.HasField(TEXT("lookZ")) ? Number(View, TEXT("lookZ"), 0.0) : GroundAt(World, Look[0], Look[1], Pawn) + Number(View, TEXT("lookUp"), 165.0));
			}
			else
			{
				Target = Eye + FRotator(Number(View, TEXT("pitch"), 0.0), Number(View, TEXT("yaw"), 0.0), 0.0).Vector() * 1000.0;
			}
		}
		else
		{
			const APawn* Thing = Subject == TEXT("car") ? Run.Car.Get() : Pawn;
			if (!Thing)
			{
				return;
			}
			// From the ground below it: a car's origin and a person's are at different heights.
			FVector Base = Thing->GetActorLocation();
			Base.Z = GroundAt(World, Base.X, Base.Y, Thing);
			const FRotationMatrix Axes(FRotator(0.0, Thing->GetActorRotation().Yaw, 0.0));
			double From[3] = {300.0, 0.0, 150.0};
			double To[3] = {0.0, 0.0, 100.0};
			Numbers(View, TEXT("from"), 3, From);
			Numbers(View, TEXT("to"), 3, To);
			Eye = Base + Axes.TransformVector(FVector(From[0], From[1], From[2]));
			Target = Base + Axes.TransformVector(FVector(To[0], To[1], To[2]));
			const FString Bone = TextOf(View, TEXT("bone"));
			if (!Bone.IsEmpty())
			{
				const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Thing);
				const USkeletalMeshComponent* Body = Person ? Person->GetBodyMesh() : nullptr;
				// Our skeleton says hand_r; so does the engine's.
				if (Body && Body->DoesSocketExist(FName(*Bone)))
				{
					Target = Body->GetSocketLocation(FName(*Bone)) + FVector(0.0, 0.0, Number(View, TEXT("aimUp"), 0.0));
					// Level with what is photographed, whatever the height of the person.
					Eye.Z = Target.Z + 4.0;
				}
				else
				{
					Target = Base + FVector(0.0, 0.0, From[2]);
					Note(Run, FString::Printf(TEXT("the body has no bone %s"), *Bone));
				}
			}
		}
		Camera.SetActorLocationAndRotation(Eye, (Target - Eye).Rotation());
		if (UCameraComponent* Lens = Camera.GetCameraComponent())
		{
			Lens->SetFieldOfView(static_cast<float>(Number(View, TEXT("fov"), 60.0)));
			const double Stop = Number(View, TEXT("fstop"), 0.0);
			Lens->PostProcessSettings.bOverride_DepthOfFieldFstop = Stop > 0.0;
			Lens->PostProcessSettings.DepthOfFieldFstop = static_cast<float>(FMath::Max(1.0, Stop));
			Lens->PostProcessSettings.bOverride_DepthOfFieldFocalDistance = Stop > 0.0;
			Lens->PostProcessSettings.DepthOfFieldFocalDistance = static_cast<float>(FVector::Dist(Eye, Target) - 6.0);
			// ev: a fixed exposure in EV100, so that two versions of a face get the same light on the same film.
			const bool bFixed = View.HasField(TEXT("ev"));
			const float Exposure = static_cast<float>(Number(View, TEXT("ev"), 0.0));
			Lens->PostProcessSettings.bOverride_AutoExposureMinBrightness = bFixed;
			Lens->PostProcessSettings.AutoExposureMinBrightness = Exposure;
			Lens->PostProcessSettings.bOverride_AutoExposureMaxBrightness = bFixed;
			Lens->PostProcessSettings.AutoExposureMaxBrightness = Exposure;
			Lens->PostProcessSettings.bOverride_AutoExposureBias = bFixed;
			Lens->PostProcessSettings.AutoExposureBias = 0.f;
		}
	}

	void SendWeather(FRun& Run, UWorld* World, const FString& Kind)
	{
		if (Run.bWeather && !Kind.IsEmpty())
		{
			Execute(World, FString::Printf(TEXT("BC.Weather %s 0 now"), *Kind));
		}
	}

	void NextView(FRun& Run, UWorld* World, APlayerController& Player)
	{
		do
		{
			++Run.View;
		}
		while (Run.Views.IsValidIndex(Run.View) && !Wanted(Run, *Run.Views[Run.View]));
		if (Run.Views.IsValidIndex(Run.View))
		{
			BeginView(Run, World, Player);
		}
	}

	void OnPicture(int32 Width, int32 Height, const TArray<FColor>& Colours)
	{
		if (!Active.IsValid() || Active->Stage != EStage::Picture || Active->Shots.IsEmpty() || Width <= 0 || Height <= 0 || Colours.Num() < Width * Height)
		{
			return;
		}
		FRun& Run = *Active;
		FShot& Shot = Run.Shots.Last();
		Run.Width = Width;
		Run.Height = Height;
		TArray<FColor> Solid = Colours;
		for (FColor& Colour : Solid)
		{
			Colour.A = 255;
		}
		const TArray<FColor>& Pixels = Solid;
		if (!FImageUtils::SaveImageByExtension(*(Run.Folder / (Shot.Id + TEXT(".jpg"))), FImageView(Pixels.GetData(), Width, Height, EGammaSpace::sRGB), 93))
		{
			Note(Run, TEXT("the picture could not be written"));
		}
		// The thumbnail has the shape of a wide screen; the rest of a taller window is cut off, never squeezed.
		const int32 CutHeight = FMath::Min(Height, Width * ThumbHeight / ThumbWidth);
		const int32 CutWidth = FMath::Min(Width, CutHeight * ThumbWidth / ThumbHeight);
		TArray<FColor> Cut;
		Cut.SetNumUninitialized(CutWidth * CutHeight);
		for (int32 Row = 0; Row < CutHeight; ++Row)
		{
			FMemory::Memcpy(&Cut[Row * CutWidth], &Solid[(Row + (Height - CutHeight) / 2) * Width + (Width - CutWidth) / 2], CutWidth * sizeof(FColor));
		}
		Shot.Thumb.SetNumUninitialized(ThumbWidth * ThumbHeight);
		FImageUtils::ImageResize(CutWidth, CutHeight, Cut, ThumbWidth, ThumbHeight, Shot.Thumb, true, true);
		// Step sees that the picture is there and goes on.
		Run.StageStart = -1.0;
	}

	UWorld* RunningGame()
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			UWorld* World = Context.World();
			if (World && (Context.WorldType == EWorldType::Game || Context.WorldType == EWorldType::PIE) && World->GetNetMode() != NM_Client)
			{
				return World;
			}
		}
		return nullptr;
	}

	/** True once the game runs and there is somebody to move around. */
	bool Begin(FRun& Run)
	{
		UWorld* World = RunningGame();
		APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		if (!Player || !Player->GetPawn() || !World->GetGameState<ABCGameState>())
		{
			return false;
		}
		FActorSpawnParameters Parameters;
		Parameters.ObjectFlags |= RF_Transient;
		Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ACameraActor* Camera = World->SpawnActor<ACameraActor>(FVector::ZeroVector, FRotator::ZeroRotator, Parameters);
		if (!Camera)
		{
			return false;
		}
		Camera->GetCameraComponent()->SetConstraintAspectRatio(false);
		for (TActorIterator<ADirectionalLight> It(World); It && !Run.Sun.IsValid(); ++It)
		{
			if (It->ActorHasTag(TEXT("BCTestLight")))
			{
				Run.Sun = *It;
				Run.SunWas = It->GetActorRotation();
			}
		}
		Run.World = World;
		Run.Camera = Camera;
		Run.bWeather = IBCEnvironmentInterface::Get(World) != nullptr;
		if (!Run.bWeather)
		{
			Note(Run, TEXT("BCEnvironment does not run on this map: the light is the map's own, whatever hour a view asks for"));
		}
		Run.OldLimit = Exchange(TEXT("t.MaxFPS"), TEXT("0"));
		Run.OldSync = Exchange(TEXT("r.VSync"), TEXT("0"));
		Execute(World, TEXT("DisableAllScreenMessages"));
		Execute(World, TEXT("BC.TimeScale 0"));
		Player->SetViewTarget(Camera);
		NextView(Run, World, *Player);
		return true;
	}

	bool Step(float DeltaTime)
	{
		const TSharedPtr<FRun> Held = Active;
		if (!Held.IsValid())
		{
			return false;
		}
		FRun& Run = *Held;
		const double Now = FPlatformTime::Seconds();
		if (Run.Stage == EStage::WaitForGame)
		{
			if (!Begin(Run) && Now - Run.StageStart > LongestWait)
			{
				Finish(TEXT("no running game with a player was found"));
				return false;
			}
			return true;
		}
		UWorld* World = Run.World.Get();
		APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		ACameraActor* Camera = Run.Camera.Get();
		if (!World || World->bIsTearingDown || !Player || !Camera)
		{
			Finish(TEXT("stopped, the game is gone"));
			return false;
		}
		if (!Run.Views.IsValidIndex(Run.View))
		{
			Finish(TEXT("finished"));
			return false;
		}
		if (Player->GetViewTarget() != Camera)
		{
			Player->SetViewTarget(Camera);
		}

		const FJsonObject& View = *Run.Views[Run.View];
		const double InStage = Now - Run.StageStart;
		const auto Enter = [&Run, Now](EStage Stage)
		{
			Run.Stage = Stage;
			Run.StageStart = Now;
		};
		switch (Run.Stage)
		{
		case EStage::Arrive:
			// The ground may still be loading, and a fall takes a moment.
			if (InStage > 1.5)
			{
				Aim(Run, World, *Player, *Camera);
				if (Number(View, TEXT("soak"), 0.0) > 0.0)
				{
					SendWeather(Run, World, TEXT("Rain"));
					Enter(EStage::Soak);
				}
				else
				{
					SendWeather(Run, World, TextOf(View, TEXT("weather")));
					Run.Quiet.Reset();
					Enter(EStage::Settle);
				}
			}
			break;
		case EStage::Soak:
			if (!Run.bWeather || InStage > Number(View, TEXT("soak"), 0.0))
			{
				SendWeather(Run, World, TextOf(View, TEXT("weather")));
				Run.Quiet.Reset();
				Enter(EStage::Settle);
			}
			break;
		case EStage::Settle:
			// Shaders, textures, exposure and bounced light need time. Then the camera is set once more, on a body that has come to rest.
			// And as long as grass, pieces of the map or shaders are still being made, longer; not for ever.
			if (const FString Busy = Run.Quiet.Ask(World); InStage > Number(View, TEXT("settle"), 10.0) && (Busy.IsEmpty() || InStage > Number(View, TEXT("settle"), 10.0) + LongestRest))
			{
				Run.Shots.Last().Waited = InStage;
				if (!Busy.IsEmpty())
				{
					Note(Run, FString::Printf(TEXT("WAITED IN VAIN, %.0f s, the times are too long: %s"), InStage, *Busy));
				}
				Aim(Run, World, *Player, *Camera);
				Run.Frames.Reset();
				Run.Gpu.Reset();
				Run.LastFrame = 0.0;
				Enter(EStage::Measure);
			}
			break;
		case EStage::Measure:
			if (Run.LastFrame > 0.0)
			{
				Run.Frames.Add((Now - Run.LastFrame) * 1000.0);
				Run.Gpu.Add(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
			}
			Run.LastFrame = Now;
			if (InStage > MeasureSeconds)
			{
				FShot& Shot = Run.Shots.Last();
				Run.Frames.Sort();
				Run.Gpu.Sort();
				Shot.Ms = Run.Frames.Num() ? Run.Frames[Run.Frames.Num() / 2] : 0.0;
				Shot.GpuMs = Run.Gpu.Num() ? Run.Gpu[Run.Gpu.Num() / 2] : 0.0;
				Shot.Worst = Run.Frames.Num() ? Run.Frames.Last() : 0.0;
				for (const FString& Fault : BCStandIns::Find(World))
				{
					Note(Run, TEXT("STAND-IN ") + Fault);
				}
				UE_LOG(LogBC, Display, TEXT("BC.Look: %s: frame %.1f ms, GPU %.1f, longest %.0f, quiet after %.0f s%s%s"), *Shot.Id, Shot.Ms, Shot.GpuMs, Shot.Worst, Shot.Waited, Shot.Note.IsEmpty() ? TEXT("") : TEXT(". "), *Shot.Note);
				Enter(EStage::Picture);
				FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Look_%s.png"), *Shot.Id), false, false);
			}
			break;
		case EStage::Picture:
			if (Run.StageStart < 0.0)
			{
				NextView(Run, World, *Player);
			}
			else if (InStage > 20.0)
			{
				Note(Run, TEXT("no picture arrived"));
				NextView(Run, World, *Player);
			}
			break;
		default:
			break;
		}
		return true;
	}

	void Start(const TArray<FString>& Args)
	{
		if (!FApp::CanEverRender())
		{
			UE_LOG(LogBC, Warning, TEXT("BC.Look needs a renderer."));
			return;
		}
		Finish(TEXT("stopped, started again"));
		FString Text;
		TSharedPtr<FJsonObject> Root;
		const FString File = FPaths::ProjectContentDir() / TEXT("Data/Look/views.json");
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (!FFileHelper::LoadFileToString(Text, *File) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid() || !Root->TryGetArrayField(TEXT("views"), List))
		{
			UE_LOG(LogBC, Warning, TEXT("BC.Look: %s is missing or damaged."), *File);
			return;
		}
		Active = MakeShared<FRun>();
		for (const TSharedPtr<FJsonValue>& Value : *List)
		{
			const TSharedPtr<FJsonObject>* Object = nullptr;
			if (Value.IsValid() && Value->TryGetObject(Object) && Object)
			{
				Active->Views.Add(*Object);
			}
		}
		Active->Day = static_cast<int32>(Number(*Root, TEXT("day"), 75.0));
		Active->Round = TEXT("round");
		for (int32 Index = 0; Index < Args.Num(); ++Index)
		{
			if (Args[Index] == TEXT("quit"))
			{
				Active->bQuit = true;
			}
			else if (Index == 0)
			{
				Active->Round = FPaths::MakeValidFileName(Args[Index]);
			}
			else
			{
				Active->Only.Add(Args[Index]);
			}
		}
		const FString Docs = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../../docs/unreal/shots"));
		Active->Folder = (IFileManager::Get().DirectoryExists(*Docs) ? Docs / TEXT("look") : FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Look"))) / Active->Round;
		IFileManager::Get().MakeDirectory(*Active->Folder, true);
		Active->StageStart = FPlatformTime::Seconds();
		KeepLevel(true);
		Active->Captured = UGameViewportClient::OnScreenshotCaptured().AddStatic(&OnPicture);
		Active->Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Step), 0.f);
		UE_LOG(LogBC, Display, TEXT("BC.Look: %d views, pictures go to %s"), Active->Views.Num(), *Active->Folder);
	}

	void Stop()
	{
		Finish(TEXT("stopped by hand"));
	}

	/** Turns one ingredient of all materials up or down while the game runs, to lay two pictures side by side. */
	void Set(const TArray<FString>& Arguments, UWorld* World)
	{
		UMaterialParameterCollection* Values = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Generated/Materials/MPC_BC_World.MPC_BC_World"));
		if (!World || !Values || Arguments.Num() < 2)
		{
			UE_LOG(LogBC, Warning, TEXT("BC.Look.Set <name> <value>, for example BC.Look.Set Contact 0. Names: Contact, WallAge, Pores, LeafHue, Panes, Blinds, RoomWear."));
			return;
		}
		const float Value = FCString::Atof(*Arguments[1]);
		UMaterialParameterCollectionInstance* Now = World->GetParameterCollectionInstance(Values);
		const bool bKnown = Now && Now->SetScalarParameterValue(FName(*Arguments[0]), Value);
		UE_LOG(LogBC, Display, TEXT("BC.Look.Set: %s %s %.3f"), *Arguments[0], bKnown ? TEXT("is now") : TEXT("is not a value of MPC_BC_World; not set to"), Value);
	}

	FAutoConsoleCommandWithWorldAndArgs SetCommand(TEXT("BC.Look.Set"), TEXT("BC.Look.Set <name> <value>: one ingredient of the materials, 1 on, 0 off: Contact (dirt and shade where things meet), WallAge, Pores, LeafHue, Panes (mirror of windows), Blinds, RoomWear."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Set));
	FAutoConsoleCommand LookCommand(TEXT("BC.Look"), TEXT("BC.Look <round> <parts of view names, none for all> <quit>: photographs the fixed views of Content/Data/Look/views.json into docs/unreal/shots/look/<round>. About 20 seconds each."), FConsoleCommandWithArgsDelegate::CreateStatic(&Start));
	FAutoConsoleCommand StopCommand(TEXT("BC.Look.Stop"), TEXT("BC.Look.Stop: ends early and keeps the pictures that were taken."), FConsoleCommandDelegate::CreateStatic(&Stop));
}

#endif

#include "CoreMinimal.h"

// BC.Look.Jumps: goes down Main Street with the camera, first on foot and then at 40 km/h, and looks for things that appear, vanish or change from one picture to the next.
// What only moves is found again a little further on in the next picture; what jumps is found nowhere. The ten worst are kept as pairs of pictures.

#if !UE_BUILD_SHIPPING

#include "BCLog.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "ImageUtils.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace BCJumps
{
	/** The small grey picture that is compared, its tiles, and how far a tile is looked for. */
	constexpr int32 Wide = 384;
	constexpr int32 High = 216;
	constexpr int32 Tile = 12;
	constexpr int32 Search = 7;
	/** Grey levels, mean over a tile. A change this large is seen by anybody. */
	constexpr float Seen = 14.f;
	constexpr int32 Keep = 10;

	struct FPicture
	{
		TArray<float> Grey;
		TArray<FColor> Colours;
		FIntPoint Size = FIntPoint::ZeroValue;
		FVector Place = FVector::ZeroVector;
	};

	struct FJump
	{
		float Size = 0.f;
		int32 Tiles = 0;
		FIntPoint Middle = FIntPoint::ZeroValue;
		FString Way;
		FVector Place = FVector::ZeroVector;
		FPicture Before;
		FPicture After;
	};

	struct FRun
	{
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<ACameraActor> Camera;
		FTSTicker::FDelegateHandle Ticker;
		TArray<FVector> Road;
		/** 0 on foot, 1 by car. */
		int32 Way = 0;
		double Along = 0.0;
		double Length = 0.0;
		int32 Settle = 0;
		int32 Frame = 0;
		int32 Pictures = 0;
		TArray<FPicture> Last;
		/** The rest of each tile in the pictures before: a tile with fine grass is always a little different. */
		TArray<float> Usual;
		TArray<FJump> Worst;
		int32 Jumps[2] = { 0, 0 };
		bool bDone = false;
	};
	TSharedPtr<FRun> Active;

	bool Take(FPicture& Out)
	{
		FViewport* Screen = GEngine && GEngine->GameViewport ? GEngine->GameViewport->Viewport : nullptr;
		if (!Screen || !Screen->ReadPixels(Out.Colours))
		{
			return false;
		}
		Out.Size = Screen->GetSizeXY();
		if (Out.Size.X < Wide || Out.Size.Y < High || Out.Colours.Num() < Out.Size.X * Out.Size.Y)
		{
			return false;
		}
		Out.Grey.SetNumUninitialized(Wide * High);
		for (int32 Y = 0; Y < High; ++Y)
		{
			for (int32 X = 0; X < Wide; ++X)
			{
				const int32 FromX = X * Out.Size.X / Wide;
				const int32 ToX = FMath::Max(FromX + 1, (X + 1) * Out.Size.X / Wide);
				const int32 FromY = Y * Out.Size.Y / High;
				const int32 ToY = FMath::Max(FromY + 1, (Y + 1) * Out.Size.Y / High);
				float Sum = 0.f;
				int32 Count = 0;
				for (int32 V = FromY; V < ToY; V += 2)
				{
					for (int32 U = FromX; U < ToX; U += 2)
					{
						const FColor& C = Out.Colours[V * Out.Size.X + U];
						Sum += 0.2126f * C.R + 0.7152f * C.G + 0.0722f * C.B;
						++Count;
					}
				}
				Out.Grey[Y * Wide + X] = Sum / FMath::Max(1, Count);
			}
		}
		return true;
	}

	/** The least difference between a tile of the new picture and any place near it in the old one. */
	float Rest(const FPicture& Old, const FPicture& New, int32 X0, int32 Y0)
	{
		float Best = 1.e9f;
		for (int32 DY = -Search; DY <= Search; ++DY)
		{
			for (int32 DX = -Search; DX <= Search; ++DX)
			{
				if (X0 + DX < 0 || Y0 + DY < 0 || X0 + DX + Tile > Wide || Y0 + DY + Tile > High)
				{
					continue;
				}
				float Sum = 0.f;
				for (int32 Y = 0; Y < Tile && Sum < Best * Tile * Tile; ++Y)
				{
					const float* A = &Old.Grey[(Y0 + DY + Y) * Wide + X0 + DX];
					const float* B = &New.Grey[(Y0 + Y) * Wide + X0];
					for (int32 X = 0; X < Tile; ++X)
					{
						Sum += FMath::Abs(A[X] - B[X]);
					}
				}
				Best = FMath::Min(Best, Sum / (Tile * Tile));
			}
		}
		return Best;
	}

	void Compare(FRun& Run, FPicture& Old, FPicture& New)
	{
		const int32 Columns = Wide / Tile;
		const int32 Rows = High / Tile;
		const bool bKnown = Run.Usual.Num() == Columns * Rows;
		Run.Usual.SetNumZeroed(Columns * Rows);
		float Size = 0.f;
		int32 Tiles = 0;
		FVector2D Middle = FVector2D::ZeroVector;
		// The outermost tiles come in from the side and have no picture before.
		for (int32 Row = 1; Row + 1 < Rows; ++Row)
		{
			for (int32 Column = 1; Column + 1 < Columns; ++Column)
			{
				float& Usual = Run.Usual[Row * Columns + Column];
				const float Here = Rest(Old, New, Column * Tile, Row * Tile);
				if (bKnown && Here > Seen && Here > Usual * 3.f)
				{
					Size += Here;
					++Tiles;
					Middle += FVector2D(Column + 0.5, Row + 0.5);
				}
				Usual = FMath::Lerp(Usual, FMath::Min(Here, Usual * 2.f + 4.f), 0.2f);
			}
		}
		if (Tiles == 0)
		{
			return;
		}
		++Run.Jumps[Run.Way];
		if (Run.Worst.Num() >= Keep && Size <= Run.Worst.Last().Size)
		{
			return;
		}
		FJump Jump;
		Jump.Size = Size;
		Jump.Tiles = Tiles;
		Jump.Middle = FIntPoint(FMath::RoundToInt32(Middle.X / Tiles * 100.0 / Columns), FMath::RoundToInt32(Middle.Y / Tiles * 100.0 / Rows));
		Jump.Way = Run.Way == 0 ? TEXT("walk") : TEXT("drive");
		Jump.Place = New.Place;
		Jump.Before = Old;
		Jump.After = New;
		Run.Worst.Add(MoveTemp(Jump));
		Run.Worst.Sort([](const FJump& A, const FJump& B) { return A.Size > B.Size; });
		Run.Worst.SetNum(FMath::Min(Run.Worst.Num(), Keep));
	}

	FVector At(const FRun& Run, double Along)
	{
		for (int32 Index = 0; Index + 1 < Run.Road.Num(); ++Index)
		{
			const double Piece = FVector::Dist(Run.Road[Index], Run.Road[Index + 1]);
			if (Along <= Piece)
			{
				return FMath::Lerp(Run.Road[Index], Run.Road[Index + 1], Along / FMath::Max(1.0, Piece));
			}
			Along -= Piece;
		}
		return Run.Road.Last();
	}

	void Finish(const TCHAR* Why)
	{
		if (!Active.IsValid())
		{
			return;
		}
		FRun& Run = *Active;
		const FString Folder = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Jumps"));
		IFileManager::Get().DeleteDirectory(*Folder, false, true);
		IFileManager::Get().MakeDirectory(*Folder, true);
		FString Text = FString::Printf(TEXT("JUMPS result: %d on foot, %d by car, in %d pictures%s\n"), Run.Jumps[0], Run.Jumps[1], Run.Pictures, Why);
		for (int32 Index = 0; Index < Run.Worst.Num(); ++Index)
		{
			FJump& Jump = Run.Worst[Index];
			Text += FString::Printf(TEXT("%d. %s at %.0f, %.0f: %d tiles, size %.0f, in the picture at %d%% from the left and %d%% from above\n"), Index + 1, *Jump.Way, Jump.Place.X, Jump.Place.Y, Jump.Tiles, Jump.Size, Jump.Middle.X, Jump.Middle.Y);
			for (int32 Side = 0; Side < 2; ++Side)
			{
				FPicture& Picture = Side == 0 ? Jump.Before : Jump.After;
				for (FColor& Colour : Picture.Colours)
				{
					Colour.A = 255;
				}
				FImageUtils::SaveImageByExtension(*(Folder / FString::Printf(TEXT("%02d_%s.jpg"), Index + 1, Side == 0 ? TEXT("a") : TEXT("b"))), FImageView(Picture.Colours.GetData(), Picture.Size.X, Picture.Size.Y, EGammaSpace::sRGB), 88);
			}
		}
		FFileHelper::SaveStringToFile(Text, *(Folder / TEXT("jumps.txt")));
		UE_LOG(LogBC, Display, TEXT("%sPictures: %s"), *Text, *Folder);
		UWorld* World = Run.World.Get();
		if (APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr; Player && Player->GetPawn())
		{
			Player->SetViewTarget(Player->GetPawn());
		}
		if (ACameraActor* Lens = Run.Camera.Get())
		{
			Lens->Destroy();
		}
		Run.Last.Reset();
		Run.Worst.Reset();
		Run.bDone = true;
	}

	bool Tick(float)
	{
		if (!Active.IsValid() || Active->bDone)
		{
			return false;
		}
		FRun& Run = *Active;
		ACameraActor* Lens = Run.Camera.Get();
		if (!Run.World.IsValid() || !Lens)
		{
			Finish(TEXT(", stopped: the world went away"));
			return false;
		}
		// Somebody on foot goes 2.5 cm in a frame of a sixtieth, a car 18. Steps and not seconds: reading a picture back takes long, and must not look like speed.
		const double Step = Run.Way == 0 ? 2.5 : 18.5;
		const double End = Run.Way == 0 ? FMath::Min(Run.Length, 6000.0) : Run.Length;
		if (Run.Settle > 0)
		{
			--Run.Settle;
		}
		else
		{
			Run.Along += Step;
			// On foot each fourth step a picture, by car each one: near enough that nothing has moved out of reach.
			if (++Run.Frame % 4 == 0 || Run.Way == 1)
			{
				FPicture New;
				if (Take(New))
				{
					New.Place = Lens->GetActorLocation();
					++Run.Pictures;
					if (Run.Last.Num() > 0)
					{
						Compare(Run, Run.Last[0], New);
						Run.Last[0] = MoveTemp(New);
					}
					else
					{
						Run.Last.Add(MoveTemp(New));
					}
				}
			}
		}
		if (Run.Along >= End)
		{
			if (Run.Way == 1)
			{
				Finish(TEXT(""));
				return false;
			}
			Run.Way = 1;
			Run.Along = 0.0;
			Run.Settle = 300;
			Run.Last.Reset();
			Run.Usual.Reset();
		}
		const FVector Here = At(Run, Run.Along);
		const FVector There = At(Run, FMath::Min(Run.Length, Run.Along + 2500.0));
		const double Height = Run.Way == 0 ? 165.0 : 210.0;
		const FVector Way = (There - Here).IsNearlyZero(10.0) ? Lens->GetActorForwardVector() : (There - Here).GetSafeNormal();
		Lens->SetActorLocationAndRotation(Here + FVector(0.0, 0.0, Height), FRotator(-1.5, Way.Rotation().Yaw, 0.0));
		return true;
	}

	bool Start(UWorld* World)
	{
		APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		const UBCWorldMapBase* Map = World ? UBCWorldMapBase::Get(World) : nullptr;
		if (!Player || !Map || !Map->IsReady() || (Active.IsValid() && !Active->bDone))
		{
			return false;
		}
		TSharedPtr<FRun> Run = MakeShared<FRun>();
		// Main Street from its west end to its east end (docs/unreal/worldgen.md, network.json).
		const FBCLot* Bank = Map->FindLot(TEXT("grapevine_bank"));
		const FVector Middle = Bank ? Bank->Front : Player->PlayerCameraManager->GetCameraLocation();
		FBCRoadPoint Point;
		if (!Map->FindNearestRoad(Middle, 6000.f, Point))
		{
			return false;
		}
		const FVector Way = Point.Direction.GetSafeNormal2D();
		for (int32 Index = -40; Index <= 40; ++Index)
		{
			FBCRoadPoint Next;
			const FVector Wanted = Point.Position + Way * (Index * 400.0);
			// Straight on: a side street does not count.
			if (Map->FindNearestRoad(Wanted, 500.f, Next) && FMath::Abs(FVector::DotProduct(Next.Direction.GetSafeNormal2D(), Way)) > 0.9)
			{
				Run->Road.Add(Next.Position);
			}
		}
		if (Run->Road.Num() < 5)
		{
			return false;
		}
		for (int32 Index = 0; Index + 1 < Run->Road.Num(); ++Index)
		{
			Run->Length += FVector::Dist(Run->Road[Index], Run->Road[Index + 1]);
		}
		FActorSpawnParameters Spawn;
		Spawn.ObjectFlags |= RF_Transient;
		Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Run->Camera = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform(Run->Road[0]), Spawn);
		if (!Run->Camera.IsValid())
		{
			return false;
		}
		Run->World = World;
		Run->Settle = 600;
		Player->SetViewTarget(Run->Camera.Get());
		Active = Run;
		Active->Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Tick), 0.f);
		UE_LOG(LogBC, Display, TEXT("JUMPS: %.0f m of road, about %d pictures"), Run->Length / 100.0, static_cast<int32>(6000.0 / 10.0 + Run->Length / 18.5));
		return true;
	}

	FAutoConsoleCommandWithWorld JumpsCommand(TEXT("BC.Look.Jumps"), TEXT("BC.Look.Jumps: goes down Main Street on foot and at 40 km/h, counts what appears, vanishes or changes at once, and keeps the ten worst as pairs of pictures in Saved/Jumps."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (!Start(World))
			{
				UE_LOG(LogBC, Warning, TEXT("JUMPS: no street, no player, or one is running already"));
			}
		}));
}

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	class FBCJumpsWait : public IAutomationLatentCommand
	{
	public:
		explicit FBCJumpsWait(FAutomationTestBase* InTest) : Test(InTest) {}

		virtual bool Update() override
		{
			const double Now = FPlatformTime::Seconds();
			Began = Began == 0.0 ? Now : Began;
			if (!bStarted)
			{
				for (const FWorldContext& Context : GEngine->GetWorldContexts())
				{
					bStarted = bStarted || (Context.World() && Context.World()->IsGameWorld() && BCJumps::Start(Context.World()));
				}
				if (Now - Began > 120.0)
				{
					Test->AddError(TEXT("no street to go down"));
					return true;
				}
				return false;
			}
			if (BCJumps::Active.IsValid() && !BCJumps::Active->bDone && Now - Began < 1500.0)
			{
				return false;
			}
			const int32 Walk = BCJumps::Active.IsValid() ? BCJumps::Active->Jumps[0] : 0;
			const int32 Drive = BCJumps::Active.IsValid() ? BCJumps::Active->Jumps[1] : 0;
			Test->TestTrue(TEXT("pictures were taken"), BCJumps::Active.IsValid() && BCJumps::Active->Pictures > 100);
			Test->TestEqual(TEXT("jumps on foot"), Walk, 0);
			Test->TestEqual(TEXT("jumps by car"), Drive, 0);
			return true;
		}

	private:
		FAutomationTestBase* Test;
		double Began = 0.0;
		bool bStarted = false;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBCJumpsTest, "BC.Look.Jumps", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FBCJumpsTest::RunTest(const FString&)
{
	AddCommand(new FBCJumpsWait(this));
	return true;
}

#endif
#endif

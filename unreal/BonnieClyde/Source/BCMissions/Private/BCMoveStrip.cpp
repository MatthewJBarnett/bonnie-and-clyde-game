#include "BCMoveStrip.h"

#if !UE_BUILD_SHIPPING

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/GameViewportClient.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Interfaces/BCCharacterInterface.h"
#include "UnrealClient.h"

FBCMoveStrip::FBCMoveStrip(int32 InRows, const FString& InFile)
	: Rows(InRows)
	, File(InFile)
{
	Sheet.Init(FColor(22, 21, 19, 255), (Columns * (PictureWidth + Gap) + Gap) * (Rows * (PictureHeight + Gap) + Gap));
	// As long as this is bound the engine writes no pictures of its own.
	Captured = UGameViewportClient::OnScreenshotCaptured().AddRaw(this, &FBCMoveStrip::OnPicture);
}

FBCMoveStrip::~FBCMoveStrip()
{
	UGameViewportClient::OnScreenshotCaptured().Remove(Captured);
	if (IBCPlayerInterface* Eyes = Cast<IBCPlayerInterface>(Watcher.Get()))
	{
		Eyes->SetCameraOverride(nullptr, 0.f);
	}
	if (ACameraActor* Lens = Camera.Get())
	{
		Lens->Destroy();
	}
}

void FBCMoveStrip::Aim(APlayerController& Player, const AActor& Body, double Distance)
{
	Away = Distance;
	const FVector Chest = Body.GetActorLocation() + FVector(0.0, 0.0, 10.0);
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(BCMoveStrip), false, &Body);
	double Best = -1.0;
	// A little from ahead, so that the face is seen too. Where neither side has room, whatever has the most.
	for (const double Turn : { 65.0, -65.0, 25.0, -25.0, 115.0, -115.0, 180.0 })
	{
		const FVector Way = FRotator(0.0, Body.GetActorRotation().Yaw + Turn, 0.0).Vector();
		FHitResult Hit;
		const double Room = Body.GetWorld()->LineTraceSingleByChannel(Hit, Chest, Chest + Way * (Away + 30.0), ECC_Visibility, Query) ? Hit.Distance : Away + 30.0;
		if (Room > Best + 20.0)
		{
			Best = Room;
			Side = Way;
		}
	}
	Away = FMath::Clamp(Best - 30.0, 120.0, Away);
	if (!Camera.IsValid())
	{
		FActorSpawnParameters Parameters;
		Parameters.ObjectFlags |= RF_Transient;
		Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ACameraActor* Lens = Body.GetWorld()->SpawnActor<ACameraActor>(Chest, FRotator::ZeroRotator, Parameters);
		if (!Lens)
		{
			return;
		}
		Lens->GetCameraComponent()->SetConstraintAspectRatio(false);
		Lens->GetCameraComponent()->SetFieldOfView(62.f);
		Camera = Lens;
	}
	Follow(Body);
	Watcher = &Player;
	if (IBCPlayerInterface* Eyes = Cast<IBCPlayerInterface>(&Player))
	{
		Eyes->SetCameraOverride(Camera.Get(), 0.f);
	}
}

void FBCMoveStrip::Follow(const AActor& Body)
{
	if (ACameraActor* Lens = Camera.Get())
	{
		const FVector Chest = Body.GetActorLocation() + FVector(0.0, 0.0, 5.0);
		const FVector Eye = Chest + Side * Away + FVector(0.0, 0.0, 25.0);
		Lens->SetActorLocationAndRotation(Eye, (Chest - Eye).Rotation());
	}
}

void FBCMoveStrip::Take(int32 InRow, int32 InColumn)
{
	Row = InRow;
	Column = InColumn;
	bWaiting = true;
	FScreenshotRequest::RequestScreenshot(TEXT("BCMoves.png"), false, false);
}

void FBCMoveStrip::OnPicture(int32 Width, int32 Height, const TArray<FColor>& Colours)
{
	if (!bWaiting || Width <= 0 || Height <= 0 || Colours.Num() < Width * Height || Row < 0 || Row >= Rows || Column < 0 || Column >= Columns)
	{
		return;
	}
	bWaiting = false;
	// The middle of the screen: that is where they are.
	const int32 CutHeight = FMath::Min(Height, Width * PictureHeight / PictureWidth);
	const int32 CutWidth = FMath::Min(Width, CutHeight * PictureWidth / PictureHeight);
	TArray<FColor> Cut;
	Cut.SetNumUninitialized(CutWidth * CutHeight);
	for (int32 Line = 0; Line < CutHeight; ++Line)
	{
		FMemory::Memcpy(&Cut[Line * CutWidth], &Colours[(Line + (Height - CutHeight) / 2) * Width + (Width - CutWidth) / 2], CutWidth * sizeof(FColor));
	}
	TArray<FColor> Small;
	Small.SetNumUninitialized(PictureWidth * PictureHeight);
	FImageUtils::ImageResize(CutWidth, CutHeight, Cut, PictureWidth, PictureHeight, Small, true, true);
	const int32 SheetWidth = Columns * (PictureWidth + Gap) + Gap;
	for (int32 Line = 0; Line < PictureHeight; ++Line)
	{
		FMemory::Memcpy(&Sheet[(Gap + Row * (PictureHeight + Gap) + Line) * SheetWidth + Gap + Column * (PictureWidth + Gap)], &Small[Line * PictureWidth], PictureWidth * sizeof(FColor));
	}
	++Taken;
}

bool FBCMoveStrip::Save() const
{
	const TArray<FColor>& Pixels = Sheet;
	return FImageUtils::SaveImageByExtension(*File, FImageView(Pixels.GetData(), Columns * (PictureWidth + Gap) + Gap, Rows * (PictureHeight + Gap) + Gap, EGammaSpace::sRGB), 90);
}

#endif

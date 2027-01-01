#pragma once

#include "CoreMinimal.h"
#include "Camera/PlayerCameraManager.h"
#include "BCPlayerCameraManager.generated.h"

class ABCCharacter;

/** Third person over the shoulder, aiming, cover, cars, first person, and the sweep from one character to the other. Local only. */
UCLASS()
class BCCHARACTER_API ABCPlayerCameraManager : public APlayerCameraManager
{
	GENERATED_BODY()

public:
	ABCPlayerCameraManager();

	void ToggleFirstPerson() { bFirstPerson = !bFirstPerson; }
	bool IsFirstPerson() const { return bFirstPerson; }
	void SwapShoulder() { Side = -Side; }
	void SetLookBack(bool bLook) { bLookBack = bLook; }
	/** The player moved the camera: a car's camera leaves it alone for a while. */
	void NoteLookInput() { SinceLook = 0.f; }
	void AddRecoil(float Pitch, float Yaw);
	/** 0 to 1. */
	void AddShake(float Strength) { Shake = FMath::Min(1.f, Shake + Strength); }
	/** 1 without zoom. The player controller slows the mouse by it. */
	float GetZoomFactor() const { return FMath::Clamp((Lens - FovOffset) / BaseFov, 0.2f, 1.2f); }
	/** 1 is the distance this game was made for. Aiming stays as it is. */
	void SetDistanceShare(float Share) { DistanceShare = FMath::Clamp(Share, 0.7f, 1.5f); }
	void SetFovOffset(float Degrees) { FovOffset = FMath::Clamp(Degrees, -20.f, 30.f); }
	bool IsSweeping() const { return SweepLength > 0.f; }
	/** Somebody they speak to: into the picture, unless the player looks about. */
	void TakeIn(AActor* Whom) { TalkWith = Whom; TalkLeft = 0.8f; }

	virtual void UpdateViewTarget(FTViewTarget& OutVT, float DeltaTime) override;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "BC") float Distance = 335.f;
	UPROPERTY(EditDefaultsOnly, Category = "BC") float AimDistance = 165.f;
	/** Inside a house: near behind the shoulder. */
	UPROPERTY(EditDefaultsOnly, Category = "BC") float RoomDistance = 175.f;
	UPROPERTY(EditDefaultsOnly, Category = "BC") float Shoulder = 42.f;
	UPROPERTY(EditDefaultsOnly, Category = "BC") float AimShoulder = 56.f;
	/** Horizontal, degrees. */
	UPROPERTY(EditDefaultsOnly, Category = "BC") float BaseFov = 82.f;
	/** From the settings page: degrees more or less than the lens above. */
	float FovOffset = 0.f;
	float DistanceShare = 1.f;
	UPROPERTY(EditDefaultsOnly, Category = "BC") float AimFov = 62.f;
	UPROPERTY(EditDefaultsOnly, Category = "BC") float SprintFov = 89.f;
	UPROPERTY(EditDefaultsOnly, Category = "BC") float FirstPersonFov = 92.f;

private:
	ABCCharacter* FindPerson(const AActor* Target) const;
	void ThirdPerson(ABCCharacter& Person, float DeltaTime, FMinimalViewInfo& View);
	void FirstPerson(ABCCharacter& Person, float DeltaTime, FMinimalViewInfo& View);
	/** Turns the view with the car while nobody moves it by hand. */
	void FollowCar(const ABCCharacter& Person, const AActor& Car, float DeltaTime, bool bInside);
	void Vehicle(ABCCharacter& Person, AActor& Car, float DeltaTime, FMinimalViewInfo& View);
	/** How far a small ball gets from A towards B, 0 to 1. */
	float Clear(const FVector& A, const FVector& B, float Radius, const ABCCharacter& Person) const;
	void Sweep(float DeltaTime, FMinimalViewInfo& View);

	TWeakObjectPtr<ABCCharacter> LastPerson;
	bool bFirstPerson = false;
	bool bLookBack = false;
	bool bHeadHidden = false;
	bool bFresh = true;
	bool bWasInCar = false;
	float Side = 1.f;

	FVector Pivot = FVector::ZeroVector;
	/** Height of the feet as the eyes in the head take it. */
	double FeetZ = 0.0;
	void HideWhatWeAreIn(const ABCCharacter& Person, const FVector& Eye);
	/** Hidden for this eye in this frame, because it is inside of them. */
	TArray<TWeakObjectPtr<AActor>> InsideOf;
	/** From the hips to the metal of the car they sit in; 0: high enough. */
	TWeakObjectPtr<const AActor> RoofOf;
	/** Over the hips, cm; 0 where the head is right. BCCarRoofs::GetEyes. */
	float EyesInCar = 0.f;
	TWeakObjectPtr<AActor> TalkWith;
	float TalkLeft = 0.f;
	/** The way in or out of a car, not to another person. */
	bool bCarSweep = false;
	/** 1: the eyes go wholly with the head, on the way into a car. */
	float BoardEyes = 0.f;
	float PivotHeight = 62.f;
	float SideNow = 42.f;
	float DistanceNow = 335.f;
	/** 0 outdoors, 1 in a room; in between at the door. */
	float Room = 0.f;
	/** The eye is so near that their own body would fill the picture. */
	bool bBodyInWay = false;
	float Aim = 0.f;
	float Sprint = 0.f;
	float Lens = 82.f;
	float SinceLook = 10.f;
	/** Behind the car: length of the arm without anything in the way, seconds of driving backwards, and where the car pointed in the last frame. */
	float ArmNow = 520.f;
	float BackFor = 0.f;
	double CarYaw = 0.0;
	float Bob = 0.f;

	FVector2D Recoil = FVector2D::ZeroVector;
	float Shake = 0.f;
	float Clock = 0.f;

	FMinimalViewInfo SweepFrom;
	float SweepTime = 0.f;
	float SweepLength = 0.f;
	float SweepHeight = 0.f;
};

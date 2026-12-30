#pragma once

#include "BCMinigameSession.h"
#include "BCPhotoGame.generated.h"

USTRUCT()
struct FBCPhotoSeat
{
	GENERATED_BODY()

	UPROPERTY() uint8 Film = 6;
	/** 0 to 100. */
	UPROPERTY() uint8 Best = 0;
	UPROPERTY() uint8 Last = 0;
	UPROPERTY() uint8 Shots = 0;
	/** Everybody sees the flash go off. */
	UPROPERTY() bool bFlash = false;
	UPROPERTY() double Time = -100.0;
	/** The roll in this camera and the picture just taken on it. 0: a mission's plates, which are not kept. */
	UPROPERTY() int32 Roll = 0;
	UPROPERTY() int32 Frame = -1;
};

USTRUCT()
struct FBCPhotoState
{
	GENERATED_BODY()

	UPROPERTY() TArray<FBCPhotoSeat> Seats;
	/** 0 to 100. */
	UPROPERTY() uint8 Needed = 50;
	/** The person or thing asked for; null for whatever is in the frame. */
	UPROPERTY() TObjectPtr<AActor> Subject = nullptr;
	/** Their own cameras: nobody learns how a picture has come out before the film is developed. */
	UPROPERTY() bool bOwn = false;
};

/** What a judge would say about a picture. */
struct FBCPhotoJudgement
{
	TWeakObjectPtr<AActor> Subject;
	/** Centimetres. */
	double Distance = 0.0;
	float Framing = 0.f;
	float Size = 0.f;
	float Sharpness = 0.f;
	float Light = 1.f;
	float Face = 1.f;
	float Score = 0.f;
	const TCHAR* Remark = TEXT("");
};

/** A folding camera with a coupled rangefinder: frame, focus by bringing two images together, wait for the moment. */
UCLASS(NotPlaceable)
class ABCPhotoGame : public ABCMinigameSession
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FString GetJoinPrompt() const override { return TEXT("Take a picture too"); }
	virtual int32 GetMaxPlayers() const override { return 6; }
	virtual EBCMinigameHold GetHold() const override { return EBCMinigameHold::Look; }
	virtual float GetView(const UBCMinigamePlayerComponent& Me) const override { return 42.f; }
	virtual FString GetHelp(bool bGamepad) const override;
	virtual void LocalTick(UBCMinigamePlayerComponent& Me, const FBCMinigameInput& Input, float DeltaSeconds) override;
	virtual void Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const override;

protected:
	virtual bool Setup() override;
	virtual void HandleAct(int32 Seat, const FBCMinigameAct& Act) override;
	virtual void OnJoined(int32 Seat) override;
	virtual void OnDeadline() override;
	virtual void CosmeticTick(float DeltaSeconds) override;
	virtual void MarkState() override;
	virtual FName GetClip(int32 Seat) const override { return TEXT("photograph"); }

private:
	/** The same on the server and, for the viewfinder, on the player's machine. Focus in metres. */
	FBCPhotoJudgement Judge(const APawn* Photographer, const FVector& Eye, const FVector& Direction, float Focus, bool bFlash) const;
	float Rate(const AActor* Subject, const APawn* Photographer, const FVector& Eye, const FVector& Direction, double& OutDistance, float& OutFraming, float& OutSize) const;
	void FindSubject();
	void Conclude();
	/** Server: own film into the camera of this seat. */
	void Load(int32 Seat);
	/** Server: what the lens saw goes onto the roll. */
	void Expose(int32 Seat, const APawn* Pawn, const FVector& Eye, const FVector& Direction, float Focus, const FBCPhotoJudgement& Result);

	UPROPERTY(Replicated) FBCPhotoState State;
	FBCPhotoJudgement Shown;
	float JudgeIn = 0.f;
	TArray<uint8> HeardShots;
	double PressedAt = -10.0;
};

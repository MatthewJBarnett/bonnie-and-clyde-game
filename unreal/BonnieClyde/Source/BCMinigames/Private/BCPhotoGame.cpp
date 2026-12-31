#include "BCPhotoGame.h"

#include "BCFilmComponent.h"
#include "BCFilmPlayerComponent.h"
#include "BCGameFramework.h"
#include "BCMinigamePainter.h"
#include "BCMinigamePlayerComponent.h"
#include "BCMinigameSynth.h"
#include "CollisionQueryParams.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "Net/Core/PushModel/PushModel.h"

namespace
{
	enum EPhotoVerb : uint8 { VerbShoot = 1, VerbDone = 2 };
	constexpr float HalfView = 21.f;
	constexpr double PhotoReach = 6000.0;

	FName IdOf(const AActor* Actor)
	{
		if (const IBCAIPerson* Person = Cast<IBCAIPerson>(Actor))
		{
			if (!Person->GetPersonId().IsNone())
			{
				return Person->GetPersonId();
			}
		}
		const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Actor);
		return Body ? Body->GetCastId() : NAME_None;
	}
}

void ABCPhotoGame::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCPhotoGame, State, Params);
}

void ABCPhotoGame::MarkState()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCPhotoGame, State, this);
}

static bool IsShutterClosed(const UBCMinigamePlayerComponent& Me)
{
	const APlayerController* Controller = Me.GetController();
	const UBCFilmPlayerComponent* Hands = Controller ? Controller->FindComponentByClass<UBCFilmPlayerComponent>() : nullptr;
	return Hands && Hands->IsShutterClosed();
}

float ABCPhotoGame::GetView(const UBCMinigamePlayerComponent& Me) const
{
	return IsShutterClosed(Me) ? UBCFilmPlayerComponent::ShutterView : 42.f;
}

FString ABCPhotoGame::GetHelp(bool bGamepad) const
{
	return bGamepad ? TEXT("Left stick up, down: focus   X: flash powder   A: shutter") : TEXT("Wheel or W, S: focus   Right click or Shift: flash powder   Click: shutter");
}

bool ABCPhotoGame::Setup()
{
	State.Seats.SetNum(Shared.Seats.Num());
	State.bOwn = Request.Item == TEXT("own_film");
	for (int32 Seat = 0; Seat < State.Seats.Num(); ++Seat)
	{
		Load(Seat);
	}
	if (State.bOwn && State.Seats[0].Film == 0)
	{
		return false;
	}
	State.Needed = static_cast<uint8>(FMath::Clamp(38 + 7 * Shared.Difficulty, 30, 75));
	State.Subject = Request.Target;
	if (!State.Subject)
	{
		FindSubject();
	}
	Say(TEXT("Turn until the two images line up, and then take the picture."));
	return true;
}

void ABCPhotoGame::FindSubject()
{
	// Somebody by name, or whoever is posing closest.
	const FName Wanted = Request.Variant;
	const APawn* Photographer = GetSeatPawn(FirstPlayer());
	double Best = FMath::Square(2500.0);
	if (Wanted.IsNone())
	{
		return;
	}
	for (int32 Pass = 0; Pass < 2 && !State.Subject; ++Pass)
	{
		for (TActorIterator<APawn> It(GetWorld()); It; ++It)
		{
			const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(*It);
			const bool bFits = Pass == 0 ? IdOf(*It) == Wanted : Body && Body->IsPlayerSide();
			const double Distance = FVector::DistSquared(It->GetActorLocation(), GetActorLocation());
			if (*It != Photographer && bFits && Distance < Best)
			{
				Best = Distance;
				State.Subject = *It;
			}
		}
	}
}

void ABCPhotoGame::OnJoined(int32 Seat)
{
	State.Seats.SetNum(FMath::Max(State.Seats.Num(), Shared.Seats.Num()));
	State.Seats[Seat] = FBCPhotoSeat();
	Load(Seat);
}

void ABCPhotoGame::Load(int32 Seat)
{
	UBCFilmComponent* Film = UBCFilmComponent::Find(this);
	ABCPlayerState* Player = Cast<ABCPlayerState>(Shared.Seats[Seat].Player);
	FBCPhotoSeat& Camera = State.Seats[Seat];
	if (!Film || !Player)
	{
		return;
	}
	if (State.bOwn)
	{
		FString Why;
		Camera.Roll = Film->LoadCamera(Player, Why);
		Camera.Film = static_cast<uint8>(Film->GetLeft(Camera.Roll));
	}
	else
	{
		// The pictures at the quarry are kept, because the story loses them. The plates of other missions belong to whoever asked for them.
		Camera.Roll = Film->LoadStoryRoll(Player);
	}
}

void ABCPhotoGame::Expose(int32 Seat, const APawn* Pawn, const FVector& Eye, const FVector& Direction, float Focus, const FBCPhotoJudgement& Result)
{
	FBCPhotoSeat& Camera = State.Seats[Seat];
	UBCFilmComponent* Film = Camera.Roll > 0 ? UBCFilmComponent::Find(this) : nullptr;
	Camera.Frame = INDEX_NONE;
	if (Film)
	{
		// A street without people is a picture too, if there is light on it.
		const float Score = Result.Subject.IsValid() ? Result.Score : 0.5f * Result.Light;
		FBCFilmFrame Frame;
		Film->Compose(Pawn, Eye, Direction, Focus, FMath::RoundToInt32(Score * 100.f), Frame);
		Camera.Frame = Film->Expose(Camera.Roll, Frame);
	}
}

float ABCPhotoGame::Rate(const AActor* Subject, const APawn* Photographer, const FVector& Eye, const FVector& Direction, double& OutDistance, float& OutFraming, float& OutSize) const
{
	FVector Centre;
	FVector Extent;
	Subject->GetActorBounds(true, Centre, Extent);
	if (Extent.IsNearlyZero())
	{
		Centre = Subject->GetActorLocation();
		Extent = FVector(40.0, 40.0, 60.0);
	}
	const FVector To = Centre - Eye;
	OutDistance = To.Size();
	if (OutDistance < 30.0 || OutDistance > PhotoReach || FVector::DotProduct(To, Direction) <= 0.0)
	{
		return 0.f;
	}
	const float Off = FMath::RadiansToDegrees(static_cast<float>(FMath::Acos(FMath::Clamp(FVector::DotProduct(To / OutDistance, Direction), -1.0, 1.0))));
	const float Tall = FMath::RadiansToDegrees(static_cast<float>(FMath::Atan2(FMath::Max(Extent.Z, Extent.Size2D() * 0.7), OutDistance)));
	// A little off the middle is as good as the middle; cut off at the edge is not.
	OutFraming = FMath::Clamp(1.f - FMath::Max(0.f, Off - 6.f) / 12.f, 0.f, 1.f);
	const float Fill = Tall / (HalfView * 0.62f);
	OutSize = FMath::Clamp(Fill < 0.45f ? Fill / 0.45f : 1.f - FMath::Max(0.f, Fill - 1.15f) / 1.2f, 0.f, 1.f);
	if (OutFraming <= 0.f || OutSize <= 0.05f)
	{
		return 0.f;
	}
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCPhotoSight), true, this);
	Params.AddIgnoredActor(Photographer);
	Params.AddIgnoredActor(Subject);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Eye, Centre, ECC_Visibility, Params))
	{
		return 0.f;
	}
	return OutFraming * OutSize;
}

FBCPhotoJudgement ABCPhotoGame::Judge(const APawn* Photographer, const FVector& Eye, const FVector& Direction, float Focus, bool bFlash) const
{
	FBCPhotoJudgement Result;
	float Best = 0.f;
	const auto Consider = [&](AActor* Subject)
	{
		double Distance = 0.0;
		float Framing = 0.f;
		float Size = 0.f;
		const float Value = Rate(Subject, Photographer, Eye, Direction, Distance, Framing, Size);
		if (Value > Best)
		{
			Best = Value;
			Result.Subject = Subject;
			Result.Distance = Distance;
			Result.Framing = Framing;
			Result.Size = Size;
		}
	};
	if (State.Subject)
	{
		Consider(State.Subject);
	}
	else
	{
		for (TActorIterator<APawn> It(GetWorld()); It; ++It)
		{
			if (*It != Photographer && FVector::DistSquared(It->GetActorLocation(), Eye) < FMath::Square(PhotoReach))
			{
				Consider(*It);
			}
		}
	}
	const AActor* Subject = Result.Subject.Get();
	if (!Subject)
	{
		Result.Remark = TEXT("There's nobody in the picture.");
		return Result;
	}
	const float Blur = FMath::Loge(FMath::Max(0.3f, Focus) / FMath::Max(0.3f, static_cast<float>(Result.Distance * 0.01)));
	Result.Sharpness = FMath::Exp(-FMath::Square(Blur / 0.24f));
	const float Speed = static_cast<float>(Subject->GetVelocity().Size() + Photographer->GetVelocity().Size());
	const bool bMoved = Speed > 60.f;
	Result.Sharpness *= bMoved ? 0.55f : 1.f;

	const ABCGameState* Clock = GetWorld()->GetGameState<ABCGameState>();
	const float Hour = Clock ? Clock->Hour : 12.f;
	const float Day = FMath::Clamp(FMath::Min(Hour - 5.5f, 20.f - Hour) / 1.5f, 0.f, 1.f);
	Result.Light = FMath::Max(0.35f + 0.65f * Day, bFlash && Result.Distance < 900.0 ? 0.92f : 0.f);
	if (Cast<IBCCharacterInterface>(Subject) || Cast<IBCAIPerson>(Subject))
	{
		const float Facing = static_cast<float>(FVector::DotProduct(Subject->GetActorForwardVector().GetSafeNormal2D(), (Eye - Subject->GetActorLocation()).GetSafeNormal2D()));
		Result.Face = 0.6f + 0.4f * FMath::Clamp((Facing + 0.3f) / 0.9f, 0.f, 1.f);
	}
	Result.Score = FMath::Clamp((0.3f * Result.Framing + 0.25f * Result.Size + 0.45f * Result.Sharpness) * Result.Light * Result.Face * (Result.Sharpness < 0.2f ? 0.6f : 1.f), 0.f, 1.f);

	Result.Remark = bMoved && Result.Sharpness < 0.6f ? TEXT("Somebody moved.")
		: Result.Sharpness < 0.5f ? TEXT("It's blurry. Check the focus.")
		: Result.Light < 0.6f ? TEXT("It's too dark. Use flash powder.")
		: Result.Size < 0.5f ? TEXT("It's sharp, but too far away. Get closer.")
		: Result.Framing < 0.5f ? TEXT("Part of the person is outside the picture.")
		: Result.Face < 0.75f ? TEXT("You can only see the back of their head.")
		: Result.Score > 0.85f ? TEXT("That's a great picture.") : TEXT("That's a good picture.");
	return Result;
}

void ABCPhotoGame::HandleAct(int32 Seat, const FBCMinigameAct& Act)
{
	FBCPhotoSeat& Camera = State.Seats[Seat];
	if (Act.Verb == VerbDone)
	{
		if (Camera.Shots > 0)
		{
			Conclude();
		}
		return;
	}
	const double Now = GetNow();
	// One plate at a time: winding on takes a moment.
	if (Act.Verb != VerbShoot || Camera.Film == 0 || Now < Camera.Time + 1.2)
	{
		return;
	}
	const APawn* Pawn = GetSeatPawn(Seat);
	const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn);
	if (!Person)
	{
		return;
	}
	// The picture is judged from where the server knows the person stands and looks, not from what the player's machine claims.
	FVector Eye;
	FVector Direction;
	Person->GetAimRay(Eye, Direction);
	const FBCPhotoJudgement Result = Judge(Pawn, Eye, Direction, FMath::Clamp(Act.Value, 0.5f, 60.f), Act.A != 0);
	Expose(Seat, Pawn, Eye, Direction, FMath::Clamp(Act.Value, 0.5f, 60.f), Result);
	--Camera.Film;
	++Camera.Shots;
	Camera.Time = Now;
	Camera.bFlash = Act.A != 0;
	Camera.Last = static_cast<uint8>(FMath::RoundToInt32(Result.Score * 100.f));
	Camera.Best = FMath::Max(Camera.Best, Camera.Last);
	Shared.Seats[Seat].Score = Camera.Best / 100.f;
	Shared.Seats[Seat].Count = Camera.Shots;
	if (Camera.bFlash)
	{
		MakeNoise(Seat, 15.f);
	}
	Say(!State.bOwn ? FString(Result.Remark) : Camera.Film == 0 ? FString(TEXT("The film is full. Now you have to get it developed.")) : FString::Printf(TEXT("%d left on the roll."), static_cast<int32>(Camera.Film)));
	AActor* Subject = Result.Subject.Get();
	RaiseEvent(TEXT("BC.Event.Minigame.Photograph"), Seat, Subject, IdOf(Subject), Result.Score);

	// A mission wants one good picture; somebody out for pleasure uses up the film.
	const bool bGood = Camera.Best >= State.Needed && !State.bOwn;
	bool bFilm = false;
	for (int32 Other = 0; Other < State.Seats.Num(); ++Other)
	{
		bFilm = bFilm || (!Shared.Seats[Other].bEmpty && State.Seats[Other].Film > 0);
	}
	if ((bGood && State.Subject) || !bFilm)
	{
		Conclude();
	}
}

void ABCPhotoGame::OnDeadline()
{
	Conclude();
}

void ABCPhotoGame::Conclude()
{
	bool bAny = false;
	for (int32 Seat = 0; Seat < Shared.Seats.Num(); ++Seat)
	{
		Shared.Seats[Seat].bWon = !Shared.Seats[Seat].bEmpty && State.Seats[Seat].Best >= State.Needed;
		bAny = bAny || Shared.Seats[Seat].bWon;
	}
	Request.Title = Shared.Notice;
	Finish(bAny);
}

void ABCPhotoGame::LocalTick(UBCMinigamePlayerComponent& Me, const FBCMinigameInput& Input, float DeltaSeconds)
{
	const int32 Seat = FindSeat(Me.GetPlayer());
	if (!State.Seats.IsValidIndex(Seat))
	{
		return;
	}
	float& Focus = Me.Local[0];
	if (Focus <= 0.f)
	{
		Focus = 3.f;
	}
	// The ring moves in proportion, as on a real lens.
	Focus = FMath::Clamp(Focus * FMath::Exp(static_cast<float>(Input.Stick.Y) * 0.9f * DeltaSeconds + Input.Wheel * 0.07f), 0.7f, 50.f);
	if (Input.bSecondaryPressed)
	{
		Me.Mask ^= 1;
	}
	const APawn* Pawn = GetSeatPawn(Seat);
	const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn);
	JudgeIn -= DeltaSeconds;
	if (Person && JudgeIn <= 0.f)
	{
		JudgeIn = 0.06f;
		FVector Eye;
		FVector Direction;
		Person->GetAimRay(Eye, Direction);
		Shown = Judge(Pawn, Eye, Direction, Focus, Me.Mask != 0);
	}
	const double Pressed = GetWorld()->GetTimeSeconds();
	if (Input.bPrimaryPressed && State.Seats[Seat].Film > 0 && Pressed > PressedAt + 1.25)
	{
		PressedAt = Pressed;
		const APlayerController* Controller = Me.GetController();
		if (UBCFilmPlayerComponent* Hands = Controller && State.Seats[Seat].Roll > 0 ? Controller->FindComponentByClass<UBCFilmPlayerComponent>() : nullptr)
		{
			// This player's own picture, taken behind the shutter. It is kept once the server has said which one it is.
			Hands->Capture(Focus, Me.Mask != 0);
		}
		Me.Act(VerbShoot, Me.Mask, 0, Focus);
	}
	if (Input.bNext && FMath::IsNearlyZero(Input.Wheel))
	{
		Me.Act(VerbDone);
	}
}

void ABCPhotoGame::CosmeticTick(float DeltaSeconds)
{
	HeardShots.SetNumZeroed(State.Seats.Num());
	for (int32 Seat = 0; Seat < State.Seats.Num(); ++Seat)
	{
		const FBCPhotoSeat& Camera = State.Seats[Seat];
		const float Age = static_cast<float>(GetNow() - Camera.Time);
		if (HeardShots[Seat] != Camera.Shots)
		{
			HeardShots[Seat] = Camera.Shots;
			const UBCMinigamePlayerComponent* Mine = GetLocalPlayer();
			if (Mine && Camera.Frame >= 0 && FindSeat(Mine->GetPlayer()) == Seat)
			{
				const APlayerController* Controller = Mine->GetController();
				if (UBCFilmPlayerComponent* Hands = Controller ? Controller->FindComponentByClass<UBCFilmPlayerComponent>() : nullptr)
				{
					Hands->Keep(Camera.Roll, Camera.Frame);
				}
			}
			if (UBCMinigameSynth* Sound = GetSynth(); Sound && Age < 1.5f)
			{
				Sound->Strike(1900.f, 0.05f, 0.8f, 0.6f);
				if (Camera.bFlash)
				{
					Sound->Strike(130.f, 0.35f, 1.f, 0.9f);
				}
			}
			if (Camera.bFlash && Age < 0.5f)
			{
				if (const APawn* Pawn = GetSeatPawn(Seat))
				{
					// Magnesium powder: a third of a second of hard white light. Candela at two metres' height.
					UPointLightComponent* Flash = NewObject<UPointLightComponent>(this);
					Flash->SetupAttachment(Root);
					Flash->SetMobility(EComponentMobility::Movable);
					Flash->RegisterComponent();
					Flash->SetWorldLocation(Pawn->GetActorLocation() + Pawn->GetActorForwardVector() * 30.0 + FVector(0.0, 0.0, 110.0));
					Flash->SetIntensityUnits(ELightUnits::Candelas);
					Flash->SetIntensity(60000.f);
					Flash->SetLightColor(FLinearColor(1.f, 0.93f, 0.82f));
					Flash->SetAttenuationRadius(3000.f);
					Flash->SetSourceRadius(12.f);
					const TWeakObjectPtr<UPointLightComponent> Weak(Flash);
					FTimerHandle Timer;
					GetWorld()->GetTimerManager().SetTimer(Timer, FTimerDelegate::CreateLambda([Weak]()
					{
						if (Weak.IsValid())
						{
							Weak->DestroyComponent();
						}
					}), 0.22f, false);
				}
			}
		}
	}
}

void ABCPhotoGame::Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const
{
	const int32 Seat = FindSeat(Me.GetPlayer());
	if (!State.Seats.IsValidIndex(Seat))
	{
		return;
	}
	const FBCPhotoSeat& Camera = State.Seats[Seat];
	// The finder of a folding camera: a bright frame in a dark tunnel.
	const double Wide = 560.0;
	const double High = 370.0;
	const double Side = Painter.HalfWidth() - Wide;
	const FLinearColor Tunnel(0.f, 0.f, 0.f, 0.9f);
	Painter.Box(FVector2D(0.0, -(High + 540.0) * 0.5), FVector2D(Painter.HalfWidth() * 2.0, 540.0 - High), Tunnel);
	Painter.Box(FVector2D(0.0, (High + 540.0) * 0.5), FVector2D(Painter.HalfWidth() * 2.0, 540.0 - High), Tunnel);
	Painter.Box(FVector2D(-(Wide + Side * 0.5), 0.0), FVector2D(Side, High * 2.0), Tunnel);
	Painter.Box(FVector2D(Wide + Side * 0.5, 0.0), FVector2D(Side, High * 2.0), Tunnel);
	for (int32 Corner = 0; Corner < 4; ++Corner)
	{
		const FVector2D Out(Corner % 2 == 0 ? -1.0 : 1.0, Corner < 2 ? -1.0 : 1.0);
		const FVector2D At(Out.X * (Wide - 40.0), Out.Y * (High - 40.0));
		Painter.Line(At, At - FVector2D(Out.X * 60.0, 0.0), BCInk::Paper, 2.f);
		Painter.Line(At, At - FVector2D(0.0, Out.Y * 60.0), BCInk::Paper, 2.f);
	}

	// The rangefinder patch: two images of the same edge. They meet when the distance is right.
	const float Focus = FMath::Max(0.5f, Me.Local[0]);
	Painter.Box(FVector2D::ZeroVector, FVector2D(150.0, 84.0), FLinearColor(0.5f, 0.38f, 0.12f, 0.12f), 4.f, BCInk::Faint, 1.f);
	if (Shown.Subject.IsValid() && Shown.Distance > 30.0)
	{
		const double Apart = FMath::Clamp(70.0 * FMath::Loge(Focus / (Shown.Distance * 0.01)), -66.0, 66.0);
		Painter.Line(FVector2D(0.0, -34.0), FVector2D(0.0, 0.0), BCInk::Paper, 4.f);
		Painter.Line(FVector2D(Apart, 0.0), FVector2D(Apart, 34.0), FLinearColor(0.9f, 0.6f, 0.15f, 0.9f), 4.f);
	}
	Painter.Text(FVector2D(0.0, 62.0), Focus < 10.f ? FString::Printf(TEXT("%.1f m"), Focus) : FString::Printf(TEXT("%.0f m"), Focus), 18.f, BCInk::Paper);

	for (int32 Plate = 0; Plate < (State.bOwn ? UBCFilmComponent::Exposures : 6); ++Plate)
	{
		Painter.Box(FVector2D(-Wide + 40.0 + Plate * 26.0, High + 30.0), FVector2D(18.0, 24.0), Plate < Camera.Film ? BCInk::Paper : BCInk::Shade, 2.f, BCInk::Faint, 1.f);
	}
	Painter.Text(FVector2D(Wide - 40.0, High + 30.0), Me.Mask != 0 ? TEXT("Flash: ready") : TEXT("Flash: off"), 20.f, Me.Mask != 0 ? BCInk::Paper : BCInk::Faint, 1.f);
	if (Camera.Shots > 0 && !State.bOwn)
	{
		Painter.Text(FVector2D(0.0, High + 30.0), FString::Printf(TEXT("Last %d   Best %d   Needed %d"), static_cast<int32>(Camera.Last), static_cast<int32>(Camera.Best), static_cast<int32>(State.Needed)), 20.f, BCInk::Paper);
	}
	if (IsShutterClosed(Me))
	{
		// Nothing of the frames in which the picture is taken is to be seen, not even at the edges.
		Painter.Box(FVector2D::ZeroVector, FVector2D(Painter.HalfWidth() * 2.0 + 8.0, 1088.0), FLinearColor::Black);
		return;
	}
	const float Age = static_cast<float>(GetNow() - Camera.Time);
	// The plates of a mission have no picture of their own, only the blink.
	if (Camera.Roll == 0 && Age >= 0.f && Age < 0.22f)
	{
		Painter.Box(FVector2D::ZeroVector, FVector2D(Wide * 2.0, High * 2.0), Camera.bFlash && Age < 0.1f ? FLinearColor(1.f, 0.97f, 0.9f, 0.9f) : FLinearColor(0.f, 0.f, 0.f, 1.f));
	}
}

#include "BCArmWrestleGame.h"

#include "BCMinigamePainter.h"
#include "BCMinigamePlayerComponent.h"
#include "BCMinigameSynth.h"
#include "Components/StaticMeshComponent.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"

namespace
{
	enum EArmWrestleVerb : uint8 { VerbHeave = 1, VerbBrace = 2 };
	/** From the first twitch of the shoulder until the weight comes. */
	constexpr double WindUp = 0.5;
	constexpr double HeaveSeconds = 0.9;
}

void ABCArmWrestleGame::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCArmWrestleGame, State, Params);
}

void ABCArmWrestleGame::MarkState()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCArmWrestleGame, State, this);
}

FString ABCArmWrestleGame::GetHelp(bool bGamepad) const
{
	return bGamepad ? TEXT("Left stick up: push, but save your breath   A: push hard   X: hold when they push") : TEXT("W or mouse forward: push, but save your breath   Click: push hard   Right click or Shift: hold when they push");
}

bool ABCArmWrestleGame::Setup()
{
	State.bFurniture = Request.bNeedsFurniture;
	State.bWaiting = Shared.Seats.Num() < 2;
	State.StartAt = GetNow() + (State.bWaiting ? 60.0 : 3.0);
	NextHeave = State.StartAt + 2.5;
	Say(State.bWaiting ? TEXT("Put your elbow on the table. Who wants to try?") : TEXT("Elbows on the table. Wait for the start."));
	return true;
}

void ABCArmWrestleGame::OnJoined(int32 Seat)
{
	State.bWaiting = false;
	State.StartAt = GetNow() + 3.0;
}

void ABCArmWrestleGame::OnLeft(int32 Seat)
{
	const int32 Other = 1 - Seat;
	if (Shared.Seats.IsValidIndex(Other) && !Shared.Seats[Other].bEmpty && !Shared.Seats[Other].bComputer && !State.bWaiting)
	{
		Win(Other);
	}
	else if (!State.bWaiting && GetNow() > State.StartAt)
	{
		Forfeit(Seat);
	}
}

int64 ABCArmWrestleGame::GetKeep(int32 Seat) const
{
	// The same rules as OnLeft.
	const int32 Other = 1 - Seat;
	const bool bAgainstPlayer = Shared.Seats.IsValidIndex(Other) && !Shared.Seats[Other].bEmpty && !Shared.Seats[Other].bComputer;
	const bool bLoses = !State.bWaiting && (bAgainstPlayer || GetNow() > State.StartAt);
	return bLoses ? 0 : Super::GetKeep(Seat);
}

float ABCArmWrestleGame::GetStrength(int32 Seat) const
{
	if (Shared.Seats[Seat].bComputer)
	{
		return 0.72f + 0.36f * GetOpponentSkill(Seat);
	}
	return (0.84f + 0.055f * GetSkill(Seat, TEXT("stamina"))) * FMath::Sqrt(GetMod(Seat, TEXT("meleeDamage")));
}

void ABCArmWrestleGame::StartHeave(int32 Seat)
{
	if (GetNow() > Arm(Seat).Heave + WindUp + HeaveSeconds + 0.4 && Breath[Seat] > 0.24f)
	{
		Breath[Seat] -= 0.22f;
		Arm(Seat).Heave = GetNow();
		Arm(Seat).bBraced = false;
	}
}

void ABCArmWrestleGame::Brace(int32 Seat, double When)
{
	FBCArm& Other = Arm(1 - Seat);
	const double Into = When - Other.Heave;
	if (Into > 0.08 && Into < WindUp + 0.12)
	{
		Other.bBraced = true;
	}
	else
	{
		// Bracing against nothing is a waste of breath, so it cannot simply be hammered.
		Breath[Seat] = FMath::Max(0.f, Breath[Seat] - 0.08f);
	}
}

void ABCArmWrestleGame::HandleAct(int32 Seat, const FBCMinigameAct& Act)
{
	if (State.bWaiting || GetNow() < State.StartAt || Seat > 1)
	{
		return;
	}
	if (Act.Verb == VerbHeave)
	{
		StartHeave(Seat);
	}
	else if (Act.Verb == VerbBrace)
	{
		Brace(Seat, FairTime(Act));
	}
}

void ABCArmWrestleGame::HandleStick(int32 Seat, const FBCMinigameStick& Stick)
{
	if (Seat < 2)
	{
		Push[Seat] = FMath::Clamp(Stick.Y / 100.f, 0.f, 1.f);
	}
}

void ABCArmWrestleGame::Think(int32 Seat)
{
	const double Now = GetNow();
	const float Skill = GetOpponentSkill(Seat);
	const float Losing = Seat == 0 ? -Angle : Angle;
	// Rests when breath is short, digs in when the hand goes down.
	Push[Seat] = FMath::Clamp(0.42f + 0.35f * Losing + 0.5f * (Breath[Seat] - 0.45f) + 0.08f * FMath::Sin(static_cast<float>(Now) * 1.7f), 0.15f, 1.f);
	if (Now > NextHeave)
	{
		NextHeave = Now + Random.FRandRange(2.8f, 6.5f) - 1.5f * Skill;
		if (Breath[Seat] > 0.45f)
		{
			StartHeave(Seat);
		}
	}
	const double Theirs = Arm(1 - Seat).Heave;
	if (Theirs > AnsweredHeave && Now - Theirs > 0.32)
	{
		AnsweredHeave = Theirs;
		if (Random.FRand() < 0.1f + 0.45f * Skill)
		{
			Brace(Seat, Now);
		}
	}
}

void ABCArmWrestleGame::ServerTick(float DeltaSeconds)
{
	const double Now = GetNow();
	if (State.bWaiting)
	{
		if (Now > State.StartAt)
		{
			Say(TEXT("Nobody wanted to arm wrestle."));
			Finish(false);
		}
		return;
	}
	if (Now < State.StartAt || Shared.Seats.Num() < 2)
	{
		return;
	}

	const float Tired = FMath::Clamp(1.f - static_cast<float>(Now - State.StartAt) / 60.f, 0.35f, 1.f);
	float Force[2] = { 0.f, 0.f };
	for (int32 Seat = 0; Seat < 2; ++Seat)
	{
		if (Shared.Seats[Seat].bComputer)
		{
			Think(Seat);
		}
		// Half strength costs little; all of it empties the lungs in eight seconds. Nobody recovers as well after a minute, so it ends.
		Breath[Seat] = FMath::Clamp(Breath[Seat] + DeltaSeconds * (0.1f * Tired - 0.22f * FMath::Square(Push[Seat])), 0.f, 1.f);
		Force[Seat] += GetStrength(Seat) * Push[Seat] * (0.35f + 0.65f * Breath[Seat]);
		const double Into = Now - Arm(Seat).Heave - WindUp;
		if (Into > 0.0 && Into < HeaveSeconds)
		{
			const float Weight = 0.75f * GetStrength(Seat) * FMath::Sin(UE_PI * static_cast<float>(Into / HeaveSeconds));
			Force[Arm(Seat).bBraced ? 1 - Seat : Seat] += Arm(Seat).bBraced ? Weight * 0.45f : Weight;
		}
	}
	// The further down, the more the arm's own geometry helps the one on top.
	Angle += DeltaSeconds * (0.8f * (Force[0] - Force[1]) + 0.14f * Angle);
	Angle = FMath::Clamp(Angle, -1.f, 1.f);

	State.Angle = static_cast<int8>(FMath::RoundToInt32(Angle * 100.f));
	for (int32 Seat = 0; Seat < 2; ++Seat)
	{
		Arm(Seat).Breath = static_cast<uint8>(FMath::RoundToInt32(Breath[Seat] * 100.f));
		Arm(Seat).Push = static_cast<uint8>(FMath::RoundToInt32(Push[Seat] * 100.f));
	}
	if (FMath::Abs(Angle) >= 1.f)
	{
		Win(Angle > 0.f ? 0 : 1);
	}
}

void ABCArmWrestleGame::Win(int32 Seat)
{
	FBCMinigameSeat& Who = Shared.Seats[Seat];
	Who.bWon = true;
	Who.Score = 0.6f + 0.4f * Breath[Seat];
	const int32 Other = 1 - Seat;
	Shared.Seats[Other].Score = 0.3f;
	Say(FString::Printf(TEXT("%s pushes %s's hand down onto the table."), *GetSeatName(Seat), *GetSeatName(Other)));
	if (GetBuyIn() > 0)
	{
		TakeAll(Seat);
	}
	Finish(!Who.bComputer);
}

void ABCArmWrestleGame::LocalTick(UBCMinigamePlayerComponent& Me, const FBCMinigameInput& Input, float DeltaSeconds)
{
	float& Pushing = Me.Local[0];
	float& Mouse = Me.Local[1];
	// The mouse moves a lever that stays where it is; stick and keys push while they are held.
	Mouse = FMath::Clamp(Mouse + static_cast<float>(Input.Drag.Y) * 0.012f, 0.f, 1.f);
	Pushing = FMath::Clamp(FMath::Max(Mouse, static_cast<float>(Input.Stick.Y)), 0.f, 1.f);
	Me.SendStick(0, FMath::RoundToInt32(Pushing * 100.f), 0);
	if (Input.bPrimaryPressed)
	{
		Me.Act(VerbHeave);
	}
	if (Input.bSecondaryPressed)
	{
		Me.Act(VerbBrace);
	}
	if (GetNow() > State.StartAt && Pushing > 0.7f)
	{
		Me.Rumble((Pushing - 0.6f) * 0.8f, 0.05f);
	}
}

void ABCArmWrestleGame::CosmeticTick(float DeltaSeconds)
{
	ShownAngle = FMath::FInterpTo(ShownAngle, State.Angle / 100.f, DeltaSeconds, 10.f);
	UBCMinigameSynth* Sound = GetSynth();
	for (int32 Seat = 0; Seat < 2; ++Seat)
	{
		if (Arm(Seat).Heave > HeardHeave[Seat])
		{
			HeardHeave[Seat] = Arm(Seat).Heave;
			// Late joiners do not hear old ones.
			if (Sound && GetNow() - Arm(Seat).Heave < 1.0)
			{
				Sound->Strike(95.f, 0.35f, 0.9f, 0.6f);
			}
		}
	}
	if (State.bFurniture)
	{
		if (UStaticMeshComponent* Table = Piece(TEXT("table"), TEXT("furniture/table_saloon"), TEXT(""), FVector(110.0, 110.0, 75.0), BCInk::Dim(BCInk::Brass, 0.3f)))
		{
			Table->SetRelativeLocation(FVector(0.0, 0.0, Table->GetRelativeScale3D().Equals(FVector::OneVector) ? 0.0 : 37.5));
		}
		for (int32 Seat = 0; Seat < 2; ++Seat)
		{
			if (UStaticMeshComponent* Chair = Piece(FName(TEXT("chair"), Seat + 1), TEXT("furniture/chair_bentwood"), TEXT(""), FVector(40.0, 40.0, 44.0), BCInk::Dim(BCInk::Brass, 0.3f)))
			{
				Chair->SetRelativeLocationAndRotation(FVector(Seat == 0 ? 90.0 : -90.0, 0.0, Chair->GetRelativeScale3D().Equals(FVector::OneVector) ? 0.0 : 22.0), FRotator(0.f, Seat == 0 ? 180.f : 0.f, 0.f));
			}
		}
	}
}

void ABCArmWrestleGame::Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const
{
	const int32 Mine = FMath::Max(0, FindSeat(Me.GetPlayer()));
	const int32 Other = 1 - Mine;
	const float Side = Mine == 0 ? 1.f : -1.f;
	const double Now = GetNow();
	if (State.bWaiting)
	{
		return;
	}
	if (Now < State.StartAt)
	{
		Painter.Text(FVector2D(0.0, -120.0), FString::FromInt(FMath::CeilToInt32(State.StartAt - Now)), 90.f, BCInk::Paper, 0.5f, true);
	}
	// The hand between the two edges of the table. Right is the player's own side.
	const FVector2D Middle(0.0, 330.0);
	Painter.Arc(Middle, 170.f, -90.f, 90.f, BCInk::Faint, 3.f);
	const float Tilt = FMath::DegreesToRadians(ShownAngle * Side * 90.f);
	const FVector2D Hand = Middle + FVector2D(FMath::Sin(Tilt), -FMath::Cos(Tilt)) * 170.0;
	Painter.Line(Middle, Hand, BCInk::Paper, 16.f);
	Painter.Disc(Hand, 24.f, BCInk::Brass, BCInk::Paper, 2.f);
	Painter.Line(Middle + FVector2D(-210.0, 0.0), Middle + FVector2D(210.0, 0.0), BCInk::Brass, 5.f);
	for (int32 Seat = 0; Seat < 2 && Shared.Seats.IsValidIndex(Seat); ++Seat)
	{
		const FBCArm& Which = Arm(Seat);
		const FVector2D At(Seat == Mine ? 390.0 : -390.0, 300.0);
		Painter.Text(At + FVector2D(0.0, -36.0), Shared.Seats[Seat].Name, 22.f, BCInk::Paper, 0.5f, Seat == Mine);
		Painter.Bar(At, FVector2D(230.0, 14.0), Which.Breath / 100.f, Which.Breath < 25 ? BCInk::Red : BCInk::Paper);
		Painter.Text(At + FVector2D(0.0, 22.0), TEXT("breath"), 16.f, BCInk::Faint);
		Painter.Bar(At + FVector2D(0.0, 46.0), FVector2D(230.0, 8.0), Seat == Mine ? Me.Local[0] : Which.Push / 100.f, BCInk::Brass);
	}
	const double Into = Now - Arm(Other).Heave;
	if (Into >= 0.0 && Into < WindUp + 0.1)
	{
		Painter.Arc(FVector2D(-390.0, 180.0), 36.f, 0.f, 360.f * static_cast<float>(FMath::Max(0.05, 1.0 - Into / WindUp)), BCInk::Red, 8.f);
		Painter.Text(FVector2D(-390.0, 180.0), TEXT("!"), 40.f, BCInk::Paper, 0.5f, true);
	}
	else if (Arm(Other).bBraced && Into < WindUp + HeaveSeconds)
	{
		Painter.Text(FVector2D(390.0, 200.0), TEXT("Held"), 26.f, BCInk::Paper, 0.5f, true);
	}
}

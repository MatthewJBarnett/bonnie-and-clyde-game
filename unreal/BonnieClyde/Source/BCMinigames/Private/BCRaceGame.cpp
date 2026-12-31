#include "BCRaceGame.h"

#include "BCMinigamePainter.h"
#include "BCMinigamePlayerComponent.h"
#include "BCMinigameSynth.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"

namespace
{
	constexpr double CarGate = 1400.0;
	constexpr double FootGate = 550.0;
	/** Faster than anything on these roads: more than this between two checks was not driving. */
	constexpr double TopSpeed = 6500.0;
	const TCHAR* const RivalNames[] = { TEXT("Eddie Vale"), TEXT("Slim Garrity"), TEXT("Dutch Meeker") };
	const TCHAR* const Ordinals[] = { TEXT("-"), TEXT("1st"), TEXT("2nd"), TEXT("3rd"), TEXT("4th"), TEXT("5th"), TEXT("6th"), TEXT("7th"), TEXT("8th"), TEXT("9th") };
}

ABCRaceGame::ABCRaceGame()
{
	// It is played all over the map.
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(8.f);
}

void ABCRaceGame::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCRaceGame, State, Params);
}

void ABCRaceGame::MarkState()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCRaceGame, State, this);
}

AActor* ABCRaceGame::GetRunner(int32 Seat) const
{
	APawn* Pawn = GetSeatPawn(Seat);
	const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn);
	if (Person && Person->GetSeat().Vehicle)
	{
		return Person->GetSeat().Vehicle;
	}
	// A driver may only be known to the car.
	AActor* Parent = Pawn ? Pawn->GetAttachParentActor() : nullptr;
	return Parent ? Parent : Pawn;
}

// ---------------------------------------------------------------- server

bool ABCRaceGame::MakeRoute(const FVector& From)
{
	const UBCVehicleServiceBase* Cars = UBCVehicleServiceBase::Get(this);
	if (!Cars)
	{
		return false;
	}
	// Tries a few directions, beginning straight ahead, for a road of about a kilometre.
	for (int32 Try = 0; Try < 8; ++Try)
	{
		const float Yaw = GetActorRotation().Yaw + (Try % 2 == 0 ? 1.f : -1.f) * 25.f * ((Try + 1) / 2);
		TArray<FVector> Route;
		if (!Cars->FindRoute(From, From + FRotator(0.f, Yaw, 0.f).Vector() * 110000.0, Route) || Route.Num() < 2)
		{
			continue;
		}
		double Length = 0.0;
		double NextGate = 16000.0;
		State.Gates.Reset();
		Road.Reset();
		Road.Add(Route[0]);
		for (int32 Index = 1; Index < Route.Num() && Length < 130000.0; ++Index)
		{
			const double Piece = FVector::Dist(Route[Index - 1], Route[Index]);
			while (Piece > 1.0 && NextGate <= Length + Piece)
			{
				State.Gates.Add(FVector_NetQuantize(FMath::Lerp(Route[Index - 1], Route[Index], (NextGate - Length) / Piece)));
				NextGate += 16000.0;
			}
			Length += Piece;
			Road.Add(Route[Index]);
		}
		if (State.Gates.Num() >= 3)
		{
			return true;
		}
	}
	return false;
}

bool ABCRaceGame::Setup()
{
	const FVector From = GetActorLocation();
	State.bOnFoot = Request.bOnFoot;
	State.bBlind = Request.Variant == TEXT("blind");
	State.Laps = static_cast<uint8>(FMath::Clamp(Request.Laps, 1, 20));
	for (const FVector& Point : Request.Points)
	{
		State.Gates.Add(FVector_NetQuantize(Point));
	}
	if (State.Gates.IsEmpty() && !MakeRoute(From))
	{
		UE_LOG(LogBCMinigames, Warning, TEXT("Race: no gates given and no road found near %s"), *From.ToString());
		return false;
	}

	State.StartAt = GetNow() + 4.0;
	double Length = FVector::Dist2D(From, State.Gates[0]);
	for (int32 Index = 1; Index < State.Gates.Num(); ++Index)
	{
		Length += FVector::Dist2D(State.Gates[Index - 1], State.Gates[Index]);
	}
	if (State.Laps > 1)
	{
		Length = Length * State.Laps + FVector::Dist2D(State.Gates.Last(), State.Gates[0]) * (State.Laps - 1);
	}
	if (Request.TimeLimit > 0.f)
	{
		Request.TimeLimit += 4.f;
	}
	else
	{
		Request.TimeLimit = 40.f + static_cast<float>(Length) / (State.bOnFoot ? 280.f : 850.f);
	}
	AddRivals(From);
	const int32 Num = Shared.Seats.Num();
	State.Racers.SetNum(Num);
	Last.Init(FVector::ZeroVector, Num);
	OffFor.Init(0.f, Num);
	for (int32 Seat = 0; Seat < Num; ++Seat)
	{
		const AActor* Runner = GetRunner(Seat);
		Last[Seat] = Runner ? Runner->GetActorLocation() : From;
	}
	Say(State.bBlind ? TEXT("Listen for the posts. Keep her straight.") : State.bOnFoot ? TEXT("On your marks.") : TEXT("Engines."));
	return true;
}

void ABCRaceGame::AddRivals(const FVector& From)
{
	UBCVehicleServiceBase* Cars = UBCVehicleServiceBase::Get(this);
	if (!Cars || State.bOnFoot)
	{
		return;
	}
	const FRotator Facing(0.f, (FVector(State.Gates[0]) - From).Rotation().Yaw, 0.f);
	const FVector Side = FRotationMatrix(Facing).GetUnitAxis(EAxis::Y);
	for (int32 Index = 0; Index < FMath::Min(Request.Rivals.Num(), 3); ++Index)
	{
		FBCVehicleSpawn Spawn;
		Spawn.Model = Request.Rivals[Index];
		Spawn.Transform = FTransform(Facing, From + Side * (420.0 * (Index + 1)) + FVector(0.0, 0.0, 60.0));
		Spawn.Seed = Random.RandRange(1, 100000);
		Spawn.bPersistent = false;
		APawn* Car = Cars->SpawnVehicle(Spawn);
		if (!Car)
		{
			continue;
		}
		RivalCars.Add(Car);
		FBCMinigameOpponent Rival;
		Rival.Name = Request.Opponents.IsValidIndex(Index) && !Request.Opponents[Index].Name.IsEmpty() ? Request.Opponents[Index].Name : FString(RivalNames[Index]);
		Rival.Pawn = Car;
		if (IBCAIService* People = IBCAIService::Get(this))
		{
			// Without somebody at the wheel no car takes orders (UBCVehicleSubsystem::GetDriverFor).
			FBCAISpawn Man;
			Man.Transform = FTransform(Facing, Spawn.Transform.GetLocation() - Side * 200.0 + FVector(0.0, 0.0, 40.0));
			Man.Name = Rival.Name;
			Man.Seed = Spawn.Seed;
			APawn* Driver = People->SpawnNPC(Man);
			if (IBCAIPerson* Mind = Cast<IBCAIPerson>(Driver))
			{
				Mind->SetVehicle(Car, 0);
				RivalDrivers.Add(Driver);
			}
		}
		if (Shared.Seats.IsValidIndex(CountSeats(true) + Index))
		{
			// Named by the mission: the seat exists already.
			Shared.Seats[CountSeats(true) + Index].Body = Car;
		}
		else
		{
			AddOpponent(Rival);
		}
	}
}

void ABCRaceGame::OnJoined(int32 Seat)
{
	while (State.Racers.Num() < Shared.Seats.Num())
	{
		State.Racers.AddDefaulted();
		Last.Add(FVector::ZeroVector);
		OffFor.Add(0.f);
	}
	State.Racers[Seat] = FBCRacer();
	OffFor[Seat] = 0.f;
	const AActor* Runner = GetRunner(Seat);
	Last[Seat] = Runner ? Runner->GetActorLocation() : GetActorLocation();
}

void ABCRaceGame::OnLeft(int32 Seat)
{
	if (bGone)
	{
		Forfeit(Seat);
	}
	if (State.Racers.IsValidIndex(Seat))
	{
		State.Racers[Seat] = FBCRacer();
	}
}

void ABCRaceGame::Track(int32 Seat)
{
	FBCRacer& Racer = State.Racers[Seat];
	const AActor* Runner = GetRunner(Seat);
	if (!Runner || Racer.Time > 0.f)
	{
		return;
	}
	const FVector Now = Runner->GetActorLocation();
	const FVector Before = Last[Seat];
	Last[Seat] = Now;
	const double Moved = FVector::Dist2D(Before, Now);
	if (Moved > TopSpeed * FMath::Max(0.05, GetNow() - LastCheck) + 600.0)
	{
		// Moved by something other than legs or wheels.
		return;
	}
	const FVector Gate = State.Gates[Racer.Passed % State.Gates.Num()];
	const FVector Flat(Gate.X, Gate.Y, 0.0);
	const double Off = FMath::PointDistToSegment(Flat, FVector(Before.X, Before.Y, 0.0), FVector(Now.X, Now.Y, 0.0));
	if (Off > (State.bOnFoot ? FootGate : CarGate))
	{
		return;
	}
	++Racer.Passed;
	if (Racer.Passed >= GetGoal())
	{
		Racer.Time = FMath::Max(0.01f, static_cast<float>(GetNow() - State.StartAt));
		Say(FString::Printf(TEXT("%s is in: %d:%04.1f."), *GetSeatName(Seat), FMath::FloorToInt32(Racer.Time / 60.f), FMath::Fmod(Racer.Time, 60.f)));
		if (WaitUntil == 0.0)
		{
			WaitUntil = GetNow() + 25.0;
		}
	}
}

void ABCRaceGame::WatchRoad(int32 Seat, float DeltaSeconds)
{
	const AActor* Runner = GetRunner(Seat);
	if (!Runner || Road.Num() < 2)
	{
		return;
	}
	double Best = TNumericLimits<double>::Max();
	const FVector At(Runner->GetActorLocation().X, Runner->GetActorLocation().Y, 0.0);
	for (int32 Index = 1; Index < Road.Num(); ++Index)
	{
		Best = FMath::Min(Best, static_cast<double>(FMath::PointDistToSegment(At, FVector(Road[Index - 1].X, Road[Index - 1].Y, 0.0), FVector(Road[Index].X, Road[Index].Y, 0.0))));
	}
	State.Racers[Seat].Off = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Best / 14.0), 0, 100));
	OffFor[Seat] = Best > 1400.0 ? OffFor[Seat] + DeltaSeconds : FMath::Max(0.f, OffFor[Seat] - DeltaSeconds);
	if (OffFor[Seat] > 4.f)
	{
		Say(TEXT("Into the ditch."));
		Finish(false);
	}
}

void ABCRaceGame::Rank()
{
	const auto Progress = [this](int32 Seat)
	{
		const FBCRacer& Racer = State.Racers[Seat];
		if (Racer.Time > 0.f)
		{
			return 1000000.0 - Racer.Time;
		}
		const FVector Gate = State.Gates[Racer.Passed % State.Gates.Num()];
		return Racer.Passed + 1.0 / (1.0 + FVector::Dist2D(Last[Seat], Gate) / 10000.0);
	};
	for (int32 Seat = 0; Seat < State.Racers.Num(); ++Seat)
	{
		if (Shared.Seats[Seat].bEmpty)
		{
			continue;
		}
		int32 Place = 1;
		for (int32 Other = 0; Other < State.Racers.Num(); ++Other)
		{
			Place += Other != Seat && !Shared.Seats[Other].bEmpty && Progress(Other) > Progress(Seat) ? 1 : 0;
		}
		State.Racers[Seat].Place = static_cast<uint8>(Place);
	}
}

void ABCRaceGame::ServerTick(float DeltaSeconds)
{
	const double Now = GetNow();
	if (Now < State.StartAt)
	{
		return;
	}
	if (!bGone)
	{
		bGone = true;
		LastCheck = Now;
		Say(TEXT("Go!"));
		if (UBCVehicleServiceBase* Cars = UBCVehicleServiceBase::Get(this))
		{
			TArray<FVector> Path;
			for (const FVector_NetQuantize& Gate : State.Gates)
			{
				Path.Add(Gate);
			}
			for (int32 Index = 0; Index < RivalCars.Num(); ++Index)
			{
				if (RivalCars[Index])
				{
					if (IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(RivalCars[Index].Get()))
					{
						Car->SetEngineOn(true);
					}
					Cars->DriveAlong(RivalCars[Index], Path, 1750.f + 230.f * Shared.Difficulty + 90.f * Index, true, State.Laps > 1);
				}
			}
		}
	}
	// Ten times a second is enough for gates twenty-eight metres wide.
	if (Now - LastCheck < 0.1)
	{
		return;
	}
	const float Step = static_cast<float>(Now - LastCheck);
	bool bRunning = false;
	for (int32 Seat = 0; Seat < State.Racers.Num() && IsPlaying(); ++Seat)
	{
		if (Shared.Seats[Seat].bEmpty)
		{
			continue;
		}
		Track(Seat);
		if (!Shared.Seats[Seat].bComputer)
		{
			bRunning = bRunning || State.Racers[Seat].Time <= 0.f;
			if (State.bBlind)
			{
				WatchRoad(Seat, Step);
			}
		}
	}
	LastCheck = Now;
	if (!IsPlaying())
	{
		return;
	}
	Rank();
	if (!bRunning || (WaitUntil > 0.0 && Now > WaitUntil))
	{
		Conclude();
	}
}

void ABCRaceGame::OnDeadline()
{
	Rank();
	Conclude();
}

void ABCRaceGame::Conclude()
{
	int32 First = INDEX_NONE;
	for (int32 Seat = 0; Seat < State.Racers.Num(); ++Seat)
	{
		if (!Shared.Seats[Seat].bEmpty && State.Racers[Seat].Time > 0.f && (First == INDEX_NONE || State.Racers[Seat].Time < State.Racers[First].Time))
		{
			First = Seat;
		}
	}
	bool bAny = false;
	for (int32 Seat = 0; Seat < State.Racers.Num(); ++Seat)
	{
		FBCMinigameSeat& Who = Shared.Seats[Seat];
		const FBCRacer& Racer = State.Racers[Seat];
		if (Who.bEmpty || Who.bComputer)
		{
			continue;
		}
		const float Spare = Racer.Time > 0.f && Request.TimeLimit > 0.f ? FMath::Clamp(1.f - Racer.Time / Request.TimeLimit, 0.f, 1.f) : 0.f;
		Who.bWon = Seat == First;
		Who.Score = Racer.Time <= 0.f ? 0.3f * Racer.Passed / FMath::Max(1, GetGoal()) : FMath::Clamp((Racer.Place == 1 ? 0.7f : 0.6f - 0.1f * Racer.Place) + 0.4f * Spare, 0.f, 1.f);
		Who.Count = Racer.Place;
		bAny = bAny || Who.bWon;
	}
	if (First != INDEX_NONE)
	{
		if (GetBuyIn() > 0)
		{
			TakeAll(First);
		}
		Say(FString::Printf(TEXT("%s wins."), *GetSeatName(First)));
	}
	else
	{
		Say(TEXT("Nobody made it in time."));
	}
	Finish(bAny);
}

void ABCRaceGame::OnEnded()
{
	if (UBCVehicleServiceBase* Cars = UBCVehicleServiceBase::Get(this))
	{
		for (APawn* Car : RivalCars)
		{
			if (Car)
			{
				Cars->StopDriving(Car);
			}
		}
	}
	for (APawn* Driver : RivalDrivers)
	{
		if (IsValid(Driver))
		{
			Driver->SetLifeSpan(60.f);
		}
	}
}

// ---------------------------------------------------------------- player

void ABCRaceGame::GetMarks(const APlayerState* Player, TArray<TPair<FVector, FString>>& Out) const
{
	const int32 Seat = FindSeat(Player);
	if (!State.Racers.IsValidIndex(Seat) || State.Racers[Seat].Time > 0.f || State.bBlind)
	{
		return;
	}
	const int32 Passed = State.Racers[Seat].Passed;
	for (int32 Ahead = 0; Ahead < 2 && Passed + Ahead < GetGoal(); ++Ahead)
	{
		const bool bLast = Passed + Ahead == GetGoal() - 1;
		Out.Emplace(FVector(State.Gates[(Passed + Ahead) % State.Gates.Num()]) + FVector(0.0, 0.0, 200.0), bLast ? FString(TEXT("Finish")) : FString::FromInt(Passed + Ahead + 1));
	}
}

void ABCRaceGame::CosmeticTick(float DeltaSeconds)
{
	UBCMinigamePlayerComponent* Me = GetLocalPlayer();
	if (!Me || !IsPlaying())
	{
		return;
	}
	const int32 Count = FMath::Max(0, FMath::CeilToInt32(State.StartAt - GetNow()));
	const int32 Seat = FindSeat(Me->GetPlayer());
	const int32 Passed = State.Racers.IsValidIndex(Seat) ? State.Racers[Seat].Passed : 0;
	if (UBCMinigameSynth* Sound = GetSynth())
	{
		// The session stands at the start, but these sounds are for the driver.
		const APawn* Pawn = GetSeatPawn(Seat);
		if (Pawn)
		{
			Sound->SetWorldLocation(Pawn->GetActorLocation());
		}
		if (Count != HeardCount && Count < 4)
		{
			Sound->Strike(Count == 0 ? 880.f : 440.f, Count == 0 ? 0.6f : 0.2f, 0.1f, 0.7f);
		}
		if (Passed > HeardPassed)
		{
			Sound->Strike(660.f, 0.3f, 0.1f, 0.5f);
		}
	}
	HeardCount = Count;
	HeardPassed = Passed;
}

void ABCRaceGame::Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const
{
	const int32 Seat = FindSeat(Me.GetPlayer());
	if (!State.Racers.IsValidIndex(Seat))
	{
		return;
	}
	const FBCRacer& Racer = State.Racers[Seat];
	const double Now = GetNow();
	if (State.bBlind && IsPlaying())
	{
		// Glare and blood: only a slit that opens and closes, and a post that goes by on the side the car is drifting to.
		const double Slit = 26.0 + 34.0 * FMath::Max(0.0, FMath::Sin(Now * 1.3));
		const FVector2D Size(Painter.HalfWidth() * 2.0 + 20.0, FBCMinigamePainter::HalfHeight);
		Painter.Box(FVector2D(0.0, -Slit - Size.Y * 0.5), Size, FLinearColor(0.02f, 0.008f, 0.006f, 0.93f));
		Painter.Box(FVector2D(0.0, Slit + Size.Y * 0.5), Size, FLinearColor(0.02f, 0.008f, 0.006f, 0.93f));
		Painter.Text(FVector2D(0.0, 300.0), Racer.Off > 55 ? TEXT("Off the road!") : Racer.Off > 25 ? TEXT("Gravel under the wheels") : TEXT("Steady"), 30.f, Racer.Off > 25 ? BCInk::Red : BCInk::Paper, 0.5f, true);
	}
	if (Now < State.StartAt)
	{
		Painter.Text(FVector2D(0.0, -150.0), FString::FromInt(FMath::CeilToInt32(State.StartAt - Now)), 120.f, BCInk::Paper, 0.5f, true);
		return;
	}
	const FVector2D At(Painter.HalfWidth() - 170.0, -400.0);
	Painter.Panel(At, FVector2D(260.0, 130.0));
	Painter.Text(At + FVector2D(0.0, -30.0), FString::Printf(TEXT("%s of %d"), Ordinals[FMath::Min<int32>(Racer.Place, 9)], CountSeats(true) + CountSeats(false)), 36.f, BCInk::Paper, 0.5f, true);
	const int32 Num = FMath::Max(1, State.Gates.Num());
	Painter.Text(At + FVector2D(0.0, 10.0), State.Laps > 1 ? FString::Printf(TEXT("Lap %d of %d"), FMath::Min<int32>(State.Laps, Racer.Passed / Num + 1), static_cast<int32>(State.Laps)) : FString::Printf(TEXT("Gate %d of %d"), FMath::Min(Racer.Passed + 1, Num), Num), 22.f, BCInk::Paper);
	const float Time = Racer.Time > 0.f ? Racer.Time : static_cast<float>(Now - State.StartAt);
	Painter.Text(At + FVector2D(0.0, 40.0), FString::Printf(TEXT("%d:%04.1f"), FMath::FloorToInt32(Time / 60.f), FMath::Fmod(Time, 60.f)), 22.f, BCInk::Faint);
}

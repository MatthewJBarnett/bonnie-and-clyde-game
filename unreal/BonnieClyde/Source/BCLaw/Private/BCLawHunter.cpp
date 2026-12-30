#include "BCLawHunter.h"

#include "BCDataSubsystem.h"
#include "BCLawCourts.h"
#include "BCLawDirector.h"
#include "BCLawMan.h"
#include "BCLawRoadNet.h"
#include "BCLawSettings.h"
#include "BCLawSubsystem.h"
#include "BCLawWitnesses.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "GameFramework/Pawn.h"

namespace BCLawHamer
{
	static const TCHAR* Lines[] = {
		TEXT("The Governor has called in an old Ranger, Frank Hamer. He works alone and he does not hurry."),
		TEXT("Hamer is living out of his car now, sleeping where you slept."),
		TEXT("Hamer has a map with your stops marked on it. Stop going back to the same places."),
		TEXT("Hamer was at your last camp while the ashes were warm."),
		TEXT("He knows where you will be next. Change everything.")
	};

	static double Metres(const FVector& A, const FVector& B)
	{
		return FVector::Dist2D(A, B) / 100.0;
	}

	/** Hamer is real; the men beside him have invented names. */
	static TArray<FString> Names(int32 Count, bool bHamer)
	{
		static const TCHAR* Others[] = { TEXT("Silas Maddern"), TEXT("Bert Aldous"), TEXT("Ned Hanlon"), TEXT("Deputy Jorgens"), TEXT("Pat Oakley") };
		TArray<FString> Out;
		if (bHamer)
		{
			Out.Add(TEXT("Frank Hamer"));
		}
		for (int32 Index = 0; Out.Num() < Count && Index < UE_ARRAY_COUNT(Others); ++Index)
		{
			Out.Add(Others[Index]);
		}
		return Out;
	}
}

void FBCLawHunter::StartUp(UBCDataSubsystem& Data)
{
	static const TSet<FName> Types = { "safehouse", "house", "camp", "motel", "hotel", "speakeasy" };
	for (const TPair<FName, FBCLocation>& Pair : Data.GetLocations())
	{
		if (Pair.Value.Radius <= 0.f && Types.Contains(Pair.Value.Type))
		{
			FHaunt& Haunt = Haunts.AddDefaulted_GetRef();
			Haunt.Id = Pair.Key;
			Haunt.Location = Pair.Value.Position;
		}
	}
	if (GetDefault<UBCLawSettings>()->bHunterFromStart)
	{
		Begin();
	}
}

int32 FBCLawHunter::SquareOf(const FVector& Where)
{
	return FMath::FloorToInt32(Where.X / 20000.0) * 1000 + FMath::FloorToInt32(Where.Y / 20000.0);
}

bool FBCLawHunter::TopPlace(const FHabits& Habits, FName& OutPlace, float& OutCount)
{
	OutPlace = NAME_None;
	OutCount = 0.f;
	for (const TPair<FName, FHabit>& Pair : Habits.Places)
	{
		if (Pair.Value.Count > OutCount)
		{
			OutCount = Pair.Value.Count;
			OutPlace = Pair.Key;
		}
	}
	return !OutPlace.IsNone();
}

float FBCLawHunter::Pattern(const FHabits& Habits) const
{
	FName Place;
	float Top = 0.f;
	TopPlace(Habits, Place, Top);
	float Sum = 0.f;
	for (const TPair<FName, FHabit>& Pair : Habits.Places)
	{
		Sum += Pair.Value.Count;
	}
	float Road = 0.f;
	for (const TPair<int32, float>& Pair : Habits.Roads)
	{
		Road = FMath::Max(Road, Pair.Value);
	}
	return FMath::Clamp(Top / 6.f, 0.f, 1.f) * (Sum > 0.f ? Top / Sum : 0.f) * 0.7f + FMath::Clamp(Road / 12.f, 0.f, 1.f) * 0.3f;
}

FBCOutlaw* FBCLawHunter::Quarry() const
{
	// Whoever is easiest to read among those worth reading. Players with clean hands are never his business.
	FBCOutlaw* Best = nullptr;
	float BestScore = 0.f;
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
	{
		FBCOutlaw& Outlaw = *Pair.Value;
		if (!Outlaw.bPlayer || Outlaw.IsAway() || !Outlaw.Pawn.IsValid() || Outlaw.Custody != EBCCustody::Free || (Outlaw.Bounty <= 0.f && Outlaw.Federal <= 0.f))
		{
			continue;
		}
		const FHabits* Habits = Files.Find(Outlaw.Id);
		const float Score = 0.1f + (Habits ? Pattern(*Habits) : 0.f) + Outlaw.Federal / 200.f + FMath::Min(0.5f, Outlaw.Bounty / 4000.f);
		if (Score > BestScore)
		{
			BestScore = Score;
			Best = &Outlaw;
		}
	}
	return Best;
}

// ---- The file

bool FBCLawHunter::ShouldStart() const
{
	// Hired in February 1934, sooner if they force the matter.
	if (Law.Day() >= 700.0)
	{
		return true;
	}
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
	{
		if (Pair.Value->Federal >= 60.f && Pair.Value->OfficersKilled >= 2)
		{
			return true;
		}
	}
	return false;
}

void FBCLawHunter::Begin()
{
	if (!bOn)
	{
		bOn = true;
		NextMoveDay = Law.Day() + 0.35;
		float Head = 0.f;
		for (const TPair<FName, FHabits>& Pair : Files)
		{
			Head = FMath::Max(Head, Pattern(Pair.Value));
		}
		Closeness = FMath::Max(Closeness, 5.f + Head * 20.f);
		Restage();
	}
}

void FBCLawHunter::Add(float Amount)
{
	if (bOn)
	{
		Closeness = FMath::Clamp(Closeness + Amount, 0.f, 100.f);
		Restage();
	}
}

void FBCLawHunter::Restage()
{
	const int32 New = !bOn ? 0 : Closeness >= 90.f ? 5 : Closeness >= 70.f ? 4 : Closeness >= 45.f ? 3 : Closeness >= 20.f ? 2 : 1;
	if (New == Stage)
	{
		return;
	}
	if (New > Stage)
	{
		Law.Say(FString(), BCLawHamer::Lines[New - 1]);
	}
	Stage = New;
	Law.Raise(TEXT("BC.Event.Law.Hunter"), nullptr, nullptr, FVector::ZeroVector, GetExpectedPlace(), static_cast<float>(Stage));
}

FName FBCLawHunter::GetExpectedPlace() const
{
	const FBCOutlaw* Target = Stage >= 3 ? Quarry() : nullptr;
	const FHabits* Habits = Target ? Files.Find(Target->Id) : nullptr;
	FName Place;
	float Count = 0.f;
	return Habits && TopPlace(*Habits, Place, Count) && Count >= 2.f ? Place : FName();
}

void FBCLawHunter::NoteCrime(const FBCOutlaw& Outlaw, const FBCCrimeSpec& Crime)
{
	if (Crime.Bounty > 0)
	{
		Add(Crime.Floor >= 1.6f ? 1.5f : 0.6f);
	}
}

void FBCLawHunter::NoteCrossing(const FBCOutlaw& Outlaw)
{
	Add(-2.5f);
}

void FBCLawHunter::NoteEscape(const FBCOutlaw& Outlaw)
{
	if (bOn && bMetThem)
	{
		// They slipped him. He starts again from the last good clue.
		bMetThem = false;
		Closeness *= 0.62f;
		Restage();
		NextMoveDay = FMath::Max(NextMoveDay, Law.Day() + 0.8);
	}
}

void FBCLawHunter::NoteSighting()
{
	bMetThem = true;
	if (Law.Now() > NextSighting)
	{
		NextSighting = Law.Now() + 60.0;
		Add(1.f);
	}
}

void FBCLawHunter::NoteHurt()
{
	if (WoundedUntilDay < Law.Day())
	{
		WoundedUntilDay = Law.Day() + 3.0;
		Law.Say(FString(), TEXT("Hamer is hit. He will be back."));
	}
}

void FBCLawHunter::Study(FBCOutlaw& Outlaw, float DeltaTime)
{
	const APawn* Pawn = Outlaw.Pawn.Get();
	if (!Pawn || Outlaw.Custody != EBCCustody::Free)
	{
		return;
	}
	FHabits& Habits = Files.FindOrAdd(Outlaw.Id);
	const FVector Where = Pawn->GetActorLocation();
	if (const AActor* Car = UBCLawSubsystem::CarOf(Outlaw))
	{
		const FName Plate = UBCLawSubsystem::LookOf(Outlaw).Plate;
		if (!Plate.IsNone() && Plate != Outlaw.LastPlate)
		{
			if (!Outlaw.LastPlate.IsNone())
			{
				Add(-1.2f);
			}
			Outlaw.LastPlate = Plate;
		}
		const int32 Square = SquareOf(Where);
		if (Car->GetVelocity().Size2D() > 700.0 && Square != Outlaw.RoadSquare && Law.Witnesses().TownOf(Where, 0.f).IsNone())
		{
			Outlaw.RoadSquare = Square;
			float& Count = Habits.Roads.FindOrAdd(Square);
			Count = FMath::Min(20.f, Count + 1.f);
		}
		Outlaw.HauntAt = NAME_None;
		return;
	}
	FName At;
	for (const FHaunt& Haunt : Haunts)
	{
		if (BCLawHamer::Metres(Haunt.Location, Where) < 34.0)
		{
			At = Haunt.Id;
			break;
		}
	}
	if (At != Outlaw.HauntAt)
	{
		Outlaw.HauntAt = At;
		Outlaw.HauntTime = 0.f;
		Outlaw.bHauntNoted = false;
	}
	if (At.IsNone())
	{
		return;
	}
	Outlaw.HauntTime += DeltaTime;
	if (Outlaw.HauntTime >= 14.f && !Outlaw.bHauntNoted)
	{
		Outlaw.bHauntNoted = true;
		FHabit& Habit = Habits.Places.FindOrAdd(At);
		if (Law.Day() - Habit.LastDay > 0.2)
		{
			Habit.Count = FMath::Min(20.f, Habit.Count + 1.f);
			Habit.LastDay = Law.Day();
			if (Outlaw.Bounty > 0.f)
			{
				Add(Habit.Count >= 6.f ? 5.f : Habit.Count >= 3.f ? 2.5f : -1.f);
			}
		}
	}
}

void FBCLawHunter::Daily()
{
	const double Today = Law.Day();
	if (LastDay < 0.0)
	{
		LastDay = Today;
	}
	const double Passed = Today - LastDay;
	if (Passed < 0.25)
	{
		return;
	}
	LastDay = Today;
	const float Fade = static_cast<float>(FMath::Pow(0.93, FMath::Min(Passed, 20.0)));
	for (TPair<FName, FHabits>& File : Files)
	{
		for (auto It = File.Value.Places.CreateIterator(); It; ++It)
		{
			It.Value().Count *= Fade;
			if (It.Value().Count < 0.3f)
			{
				It.RemoveCurrent();
			}
		}
		for (auto It = File.Value.Roads.CreateIterator(); It; ++It)
		{
			It.Value() *= Fade;
			if (It.Value() < 0.3f)
			{
				It.RemoveCurrent();
			}
		}
	}
	if (const FBCOutlaw* Target = bOn ? Quarry() : nullptr)
	{
		const FHabits* Habits = Files.Find(Target->Id);
		Add(static_cast<float>(FMath::Min(Passed, 5.0)) * ((Habits ? Pattern(*Habits) : 0.f) * 9.f + Target->Federal * 0.02f - 1.2f));
	}
}

// ---- Moves

void FBCLawHunter::MoveMade(EMove Move, double RestDays)
{
	LastMove = Move;
	NextMoveDay = Law.Day() + RestDays;
	CoolUntil = Law.Now() + 420.0;
}

void FBCLawHunter::PlanMove()
{
	if (!bOn || Stage < 2 || Law.IsSuppressed() || Law.Now() < CoolUntil || Law.Day() < NextMoveDay || Law.Day() < WoundedUntilDay || WatchUnit != 0 || AmbushUnit != 0 || RaidUnits.Num() > 0)
	{
		return;
	}
	for (const TSharedPtr<FBCLawUnit>& Unit : Law.Director().GetUnits())
	{
		for (const TSharedPtr<FBCLawMan>& Man : Unit->Men)
		{
			if (Man->bEssential && Man->Pawn.IsValid())
			{
				// There is only one Frank Hamer.
				return;
			}
		}
	}
	FBCOutlaw* Target = Quarry();
	const FHabits* Habits = Target ? Files.Find(Target->Id) : nullptr;
	if (!Target || !Habits || Target->Shown >= 1.f)
	{
		return;
	}
	const FVector Where = Target->Pawn->GetActorLocation();
	const AActor* Car = UBCLawSubsystem::CarOf(*Target);
	if (Stage >= 3 && Car && Car->GetVelocity().Size2D() > 800.0 && Habits->Roads.FindRef(SquareOf(Where)) >= 3.f && LastMove != EMove::Ambush && FMath::FRand() < 0.35f && StartAmbush(*Target))
	{
		return;
	}
	if (Stage >= 4 && Target->HauntTime > 40.f && !Target->HauntAt.IsNone() && LastMove != EMove::Raid)
	{
		const FHabit* Here = Habits->Places.Find(Target->HauntAt);
		if (Here && Here->Count >= 3.f && StartRaid(Target->HauntAt, *Target))
		{
			return;
		}
	}
	FName Place;
	float Count = 0.f;
	if (TopPlace(*Habits, Place, Count) && Count >= 2.5f)
	{
		const FHaunt* Haunt = Haunts.FindByPredicate([Place](const FHaunt& Entry) { return Entry.Id == Place; });
		const double Away = Haunt ? BCLawHamer::Metres(Haunt->Location, Where) : 0.0;
		if (Away > 170.0 && Away < 1200.0)
		{
			StartStakeout(Place, *Target);
		}
	}
}

bool FBCLawHunter::StartStakeout(FName Place, FBCOutlaw& Target)
{
	// A plain sedan near a place they favour.
	const FHaunt* Haunt = Haunts.FindByPredicate([Place](const FHaunt& Entry) { return Entry.Id == Place; });
	if (!Haunt)
	{
		return false;
	}
	FBCUnitOrder Order;
	Order.State = EBCUnitState::Stakeout;
	Order.Men = 2;
	Order.bHamer = Stage >= 4;
	Order.bDark = true;
	Order.Names = BCLawHamer::Names(2, Order.bHamer);
	FBCLawUnit* Unit = Law.Director().SpawnNear(EBCLawAgency::Hunter, Haunt->Location, 62.f, nullptr, &Order);
	if (!Unit)
	{
		return false;
	}
	Unit->bQuiet = true;
	Unit->Until = Law.Now() + 900.0;
	WatchUnit = Unit->Id;
	bWatchHinted = false;
	MoveMade(EMove::Stakeout, 0.9);
	return true;
}

bool FBCLawHunter::StartAmbush(FBCOutlaw& Target)
{
	// The stopped truck by the road they always take, and men in the brush.
	const AActor* Car = UBCLawSubsystem::CarOf(Target);
	FBCRoadHit Spot;
	if (!Car || !Law.Roads().Ahead(Car->GetActorLocation(), Car->GetVelocity(), 27000.f, Spot) || !Law.Witnesses().TownOf(Spot.Point, 0.f).IsNone() || !Law.FindGround(Spot.Point) || !Law.IsUnseen(Spot.Point, 150.f))
	{
		return false;
	}
	const FVector Forward = Spot.Direction;
	const FVector Right(-Forward.Y, Forward.X, 0.0);
	const double Side = FMath::RandBool() ? 1.0 : -1.0;
	FVector Brush = Spot.Point + Right * Side * (Spot.Width * 0.5 + 950.0);
	if (!Law.FindGround(Brush) || FMath::Abs(Brush.Z - Spot.Point.Z) > 400.0)
	{
		return false;
	}
	FBCUnitOrder Order;
	Order.Agency = EBCLawAgency::Hunter;
	Order.State = EBCUnitState::Script;
	Order.TargetId = Target.Id;
	Order.Men = 5;
	Order.bOnFoot = true;
	Order.bHamer = true;
	Order.bDark = true;
	Order.CarModel = TEXT("truck_flatbed");
	Order.Names = BCLawHamer::Names(5, true);
	Order.Location = Spot.Point + Forward * 400.0 - Right * Side * (Spot.Width * 0.5 - 100.0);
	Order.Yaw = static_cast<float>(Forward.Rotation().Yaw);
	FBCLawUnit* Unit = Law.Director().Spawn(Order);
	if (!Unit)
	{
		return false;
	}
	Unit->bQuiet = true;
	for (int32 Index = 0; Index < Unit->Men.Num(); ++Index)
	{
		FBCLawMan& Man = *Unit->Men[Index];
		FVector Place = Brush + Forward * ((Index - 2) * 420.0) + Right * Side * ((Index % 2) * 160.0);
		Law.FindGround(Place);
		if (APawn* Body = Man.Pawn.Get())
		{
			Body->TeleportTo(Place + FVector(0.0, 0.0, 95.0), (Spot.Point - Place).GetSafeNormal2D().Rotation());
		}
		Man.bLurking = true;
	}
	AmbushUnit = Unit->Id;
	AmbushPoint = Spot.Point;
	AmbushTarget = Target.Id;
	AmbushFor = 0.f;
	bAmbushHinted = false;
	MoveMade(EMove::Ambush, 2.2);
	return true;
}

void FBCLawHunter::SpringAmbush()
{
	FBCLawUnit* Unit = Law.Director().FindUnit(AmbushUnit);
	FBCOutlaw* Target = Law.FindOutlaw(AmbushTarget);
	AmbushUnit = 0;
	if (!Unit)
	{
		return;
	}
	Unit->State = EBCUnitState::Hold;
	Unit->Post = Law.Director().PlaceOf(*Unit);
	Unit->bSawTarget = true;
	Unit->bQuiet = false;
	for (const TSharedPtr<FBCLawMan>& Man : Unit->Men)
	{
		Man->bLurking = false;
	}
	if (Target)
	{
		Target->LastSeen = AmbushPoint;
		Target->bLethal = true;
		Target->DispatchAt = Law.Now() + 14.0;
		Law.SetPersonal(*Target, FMath::Max(4.f, Target->Personal));
		Law.RefreshNow();
		const FBCLawMan* First = Unit->Men.Num() > 0 ? Unit->Men[0].Get() : nullptr;
		if (Target->Pawn.IsValid() && BCLawHamer::Metres(Target->Pawn->GetActorLocation(), AmbushPoint) < 90.0)
		{
			Law.Spot(*Target, First ? First->Pawn.Get() : nullptr);
		}
		if (First)
		{
			First->Say(TEXT("Now!"));
		}
	}
	bMetThem = true;
}

bool FBCLawHunter::StartRaid(FName Place, FBCOutlaw& Target)
{
	// They come to the door before dawn, lamps out.
	const FHaunt* Haunt = Haunts.FindByPredicate([Place](const FHaunt& Entry) { return Entry.Id == Place; });
	if (!Haunt)
	{
		return false;
	}
	RaidUnits.Reset();
	for (int32 Index = 0; Index < 2; ++Index)
	{
		FBCUnitOrder Order;
		Order.State = EBCUnitState::Script;
		Order.TargetId = Target.Id;
		Order.Men = Index == 0 ? 3 : 2;
		Order.bHamer = Index == 0;
		Order.bDark = true;
		Order.Names = BCLawHamer::Names(Order.Men, Order.bHamer);
		if (FBCLawUnit* Unit = Law.Director().SpawnNear(EBCLawAgency::Hunter, Haunt->Location, 190.f, nullptr, &Order))
		{
			Unit->bQuiet = true;
			Unit->Post = Haunt->Location;
			RaidUnits.Add(Unit->Id);
		}
	}
	if (RaidUnits.IsEmpty())
	{
		return false;
	}
	RaidPlace = Place;
	RaidTarget = Target.Id;
	RaidFor = 0.f;
	bRaidHinted = false;
	bRaidSprung = false;
	MoveMade(EMove::Raid, 2.5);
	return true;
}

void FBCLawHunter::NoteSleep(FBCOutlaw& Outlaw, FName LocationId)
{
	FHabit& Habit = Files.FindOrAdd(Outlaw.Id).Places.FindOrAdd(LocationId);
	if (Law.Day() - Habit.LastDay > 0.2)
	{
		Habit.Count = FMath::Min(20.f, Habit.Count + 1.f);
		Habit.LastDay = Law.Day();
	}
	if (bOn && Stage >= 4 && Law.Day() >= WoundedUntilDay && Outlaw.Shown < 1.f && Outlaw.Bounty > 0.f && RaidUnits.IsEmpty() && !Law.IsSuppressed() && Habit.Count >= 3.f && FMath::FRand() < 0.25f + Closeness / 200.f)
	{
		StartRaid(LocationId, Outlaw);
	}
}

void FBCLawHunter::Tripped(FBCOutlaw& Outlaw, AActor& By, int32 UnitId)
{
	Outlaw.LastSeen = Outlaw.Pawn.IsValid() ? Outlaw.Pawn->GetActorLocation() : Outlaw.LastSeen;
	Outlaw.DispatchAt = Law.Now() + 9.0;
	Law.SetPersonal(Outlaw, FMath::Max(Outlaw.Personal, 3.2f));
	Law.RefreshNow();
	Law.Say(TEXT("Hamer"), TEXT("We have them in sight."), Outlaw.Id);
	if (FBCLawUnit* Unit = Law.Director().FindUnit(UnitId))
	{
		if (Unit->State == EBCUnitState::Stakeout)
		{
			Unit->State = EBCUnitState::Chase;
			Unit->bQuiet = false;
		}
	}
	Law.Spot(Outlaw, &By);
	bMetThem = true;
	Add(4.f);
}

void FBCLawHunter::Hint(FName About, const TCHAR* First, const TCHAR* Second)
{
	Law.Say(FString(), FMath::RandBool() ? FString(First) : FString(Second), About);
}

void FBCLawHunter::Tick(float DeltaTime)
{
	if (!bOn && ShouldStart())
	{
		Begin();
	}
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
	{
		if (Pair.Value->bPlayer)
		{
			Study(*Pair.Value, DeltaTime);
		}
	}
	Daily();
	if ((PlanIn -= DeltaTime) <= 0.f)
	{
		PlanIn = 2.f;
		PlanMove();
	}

	if (WatchUnit != 0)
	{
		const FBCLawUnit* Unit = Law.Director().FindUnit(WatchUnit);
		if (!Unit || Unit->State != EBCUnitState::Stakeout || !FBCLawDirector::IsAlive(*Unit))
		{
			WatchUnit = 0;
		}
		else if (!bWatchHinted && Law.NearestPlayer(Law.Director().PlaceOf(*Unit)) < 115.f)
		{
			bWatchHinted = true;
			Hint(NAME_None, TEXT("That sedan was not there yesterday. Two hats in it."), TEXT("Don't slow down. See that car, sitting there with its lamps off?"));
		}
	}
	if (AmbushUnit != 0)
	{
		AmbushFor += DeltaTime;
		const FBCLawUnit* Unit = Law.Director().FindUnit(AmbushUnit);
		const FBCOutlaw* Target = Law.FindOutlaw(AmbushTarget);
		const double Away = Target && Target->Pawn.IsValid() ? BCLawHamer::Metres(Target->Pawn->GetActorLocation(), AmbushPoint) : 1.0e9;
		if (!Unit)
		{
			AmbushUnit = 0;
		}
		else if (!bAmbushHinted && Away < 160.0)
		{
			// Always a warning, in time to brake.
			bAmbushHinted = true;
			Hint(AmbushTarget, TEXT("Why's that truck stopped there? Nobody around it."), TEXT("Birds just went up out of that brush."));
		}
		else if (Away > 420.0 || AmbushFor > 150.f)
		{
			if (Law.IsUnseen(AmbushPoint, 100.f))
			{
				Law.Director().Remove(*Law.Director().FindUnit(AmbushUnit));
				AmbushUnit = 0;
				Add(-3.f);
			}
		}
	}
}

void FBCLawHunter::Run(float DeltaTime)
{
	if (AmbushUnit != 0)
	{
		const FBCLawUnit* Unit = Law.Director().FindUnit(AmbushUnit);
		const FBCOutlaw* Target = Law.FindOutlaw(AmbushTarget);
		if (Unit && Target && Target->Pawn.IsValid())
		{
			bool bHurt = false;
			for (const TSharedPtr<FBCLawMan>& Man : Unit->Men)
			{
				bHurt |= !Man->IsActive() || Man->GetHealthShare() < 0.99f;
			}
			const double Away = BCLawHamer::Metres(Target->Pawn->GetActorLocation(), AmbushPoint);
			if (bHurt || Away < 30.0 || (Away < 60.0 && Law.Now() - Target->LastShot < 1.0))
			{
				SpringAmbush();
			}
		}
	}
	if (RaidUnits.IsEmpty())
	{
		return;
	}
	RaidFor += DeltaTime;
	if (!bRaidHinted && RaidFor > 4.f)
	{
		bRaidHinted = true;
		Hint(RaidTarget, TEXT("Listen. Motors, and no lights."), TEXT("Dogs have started up down the lane."));
	}
	for (int32 Index = RaidUnits.Num() - 1; Index >= 0; --Index)
	{
		FBCLawUnit* Unit = Law.Director().FindUnit(RaidUnits[Index]);
		if (!Unit || Unit->State != EBCUnitState::Script)
		{
			RaidUnits.RemoveAt(Index);
			continue;
		}
		const AActor* Car = Unit->Car.Get();
		const bool bThere = !Car || BCLawHamer::Metres(Car->GetActorLocation(), Unit->Post) < 48.0;
		if (!bThere && RaidFor < 90.f)
		{
			Law.Director().DriveRoad(*Unit, Unit->Post, BCLawHamer::Metres(Car->GetActorLocation(), Unit->Post) > 120.0 ? 17.f : 9.f, DeltaTime, 40.f);
			continue;
		}
		if (Car)
		{
			Law.Director().DriveHalt(*Unit);
		}
		if (Car && Car->GetVelocity().Size2D() > 120.0)
		{
			continue;
		}
		Law.Director().GetOutOfCar(*Unit, false);
		Unit->State = EBCUnitState::Chase;
		Unit->bQuiet = false;
		RaidUnits.RemoveAt(Index);
		FBCOutlaw* Target = Law.FindOutlaw(RaidTarget);
		if (!bRaidSprung && Target && Target->Pawn.IsValid() && BCLawHamer::Metres(Target->Pawn->GetActorLocation(), Unit->Post) < 120.0)
		{
			bRaidSprung = true;
			bMetThem = true;
			Target->LastSeen = Target->Pawn->GetActorLocation();
			Target->DispatchAt = Law.Now() + 20.0;
			Law.SetPersonal(*Target, FMath::Max(Target->Personal, 3.4f));
			Law.RefreshNow();
			Law.Say(TEXT("Hamer"), TEXT("House is surrounded. Nobody leaves."), RaidTarget);
		}
	}
}

// ---- Save

void FBCLawHunter::Save(FJsonObject& Root) const
{
	const TSharedRef<FJsonObject> Hunter = MakeShared<FJsonObject>();
	Hunter->SetBoolField(TEXT("on"), bOn);
	Hunter->SetNumberField(TEXT("closeness"), Closeness);
	Hunter->SetNumberField(TEXT("wounded"), WoundedUntilDay);
	Hunter->SetNumberField(TEXT("next"), NextMoveDay);
	const TSharedRef<FJsonObject> People = MakeShared<FJsonObject>();
	for (const TPair<FName, FHabits>& File : Files)
	{
		const TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();
		const TSharedRef<FJsonObject> Places = MakeShared<FJsonObject>();
		for (const TPair<FName, FHabit>& Place : File.Value.Places)
		{
			Places->SetNumberField(Place.Key.ToString(), Place.Value.Count);
		}
		const TSharedRef<FJsonObject> Roads = MakeShared<FJsonObject>();
		for (const TPair<int32, float>& Road : File.Value.Roads)
		{
			Roads->SetNumberField(FString::FromInt(Road.Key), Road.Value);
		}
		Entry->SetObjectField(TEXT("places"), Places);
		Entry->SetObjectField(TEXT("roads"), Roads);
		People->SetObjectField(File.Key.ToString(), Entry);
	}
	Hunter->SetObjectField(TEXT("habits"), People);
	Root.SetObjectField(TEXT("hunter"), Hunter);
}

void FBCLawHunter::Load(const FJsonObject& Root)
{
	const TSharedPtr<FJsonObject>* Hunter = nullptr;
	if (!Root.TryGetObjectField(TEXT("hunter"), Hunter) || !Hunter)
	{
		return;
	}
	double Number = 0.0;
	bool bValue = false;
	Stage = 0;
	bOn = (*Hunter)->TryGetBoolField(TEXT("on"), bValue) && bValue;
	Closeness = (*Hunter)->TryGetNumberField(TEXT("closeness"), Number) ? static_cast<float>(FMath::Clamp(Number, 0.0, 100.0)) : 0.f;
	WoundedUntilDay = (*Hunter)->TryGetNumberField(TEXT("wounded"), Number) ? Number : 0.0;
	NextMoveDay = (*Hunter)->TryGetNumberField(TEXT("next"), Number) ? Number : 0.0;
	LastDay = Law.Day();
	Files.Reset();
	const TSharedPtr<FJsonObject>* People = nullptr;
	if ((*Hunter)->TryGetObjectField(TEXT("habits"), People) && People)
	{
		for (const auto& Person : (*People)->Values)
		{
			const TSharedPtr<FJsonObject> Entry = Person.Value.IsValid() ? Person.Value->AsObject() : nullptr;
			if (!Entry.IsValid())
			{
				continue;
			}
			FHabits& Habits = Files.FindOrAdd(FName(*Person.Key));
			const TSharedPtr<FJsonObject>* Places = nullptr;
			if (Entry->TryGetObjectField(TEXT("places"), Places) && Places)
			{
				for (const auto& Place : (*Places)->Values)
				{
					FHabit& Habit = Habits.Places.FindOrAdd(FName(*Place.Key));
					Habit.Count = static_cast<float>(Place.Value->AsNumber());
				}
			}
			const TSharedPtr<FJsonObject>* Roads = nullptr;
			if (Entry->TryGetObjectField(TEXT("roads"), Roads) && Roads)
			{
				for (const auto& Road : (*Roads)->Values)
				{
					Habits.Roads.Add(FCString::Atoi(*Road.Key), static_cast<float>(Road.Value->AsNumber()));
				}
			}
		}
	}
	Restage();
}

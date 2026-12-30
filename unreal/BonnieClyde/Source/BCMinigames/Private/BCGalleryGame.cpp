#include "BCGalleryGame.h"

#include "BCEventSubsystem.h"
#include "BCMinigamePainter.h"
#include "BCMinigamePlayerComponent.h"
#include "BCMinigameSynth.h"
#include "CollisionQueryParams.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameplayTagContainer.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Math/RandomStream.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"

namespace
{
	enum EGalleryVerb : uint8 { VerbHit = 1 };
	const TCHAR* const ShotTag = TEXT("BC.Event.Combat.Shot");

	bool IsScatter(FName Weapon)
	{
		const FString Name = Weapon.ToString();
		return Name.Contains(TEXT("shotgun")) || Name.Contains(TEXT("sawed"));
	}
}

void ABCGalleryGame::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCGalleryGame, State, Params);
}

void ABCGalleryGame::MarkState()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCGalleryGame, State, this);
}

// ---------------------------------------------------------------- targets

float ABCGalleryGame::GetTargetRadius() const
{
	switch (State.Kind)
	{
	case EBCTargetKind::Ducks:
		return 14.f;
	case EBCTargetKind::Balloons:
		return 48.f;
	case EBCTargetKind::Plates:
		return 24.f;
	default:
		return 11.f;
	}
}

bool ABCGalleryGame::GetTarget(int32 Target, double Time, FVector& Out) const
{
	FRandomStream Path(State.Seed + Target * 7919);
	const double Age = Time - State.StartAt;
	const float Hard = Shared.Difficulty;
	const double Middle = Target - (State.Count - 1) * 0.5;
	FVector Local = FVector::ZeroVector;
	switch (State.Kind)
	{
	case EBCTargetKind::Bottles:
		Local = FVector(1100.0 + 260.0 * Hard, Middle * 62.0 + Path.FRandRange(-9.f, 9.f), State.Ground + 124.0);
		break;
	case EBCTargetKind::Plates:
		Local = FVector(1900.0 + 350.0 * Hard, Middle * 120.0, State.Ground + Path.FRandRange(90.f, 330.f));
		break;
	case EBCTargetKind::Ducks:
	{
		// Two chains running against each other, each a loop of which only the front can be seen.
		const bool bUpper = Target % 2 == 1;
		const double Span = 560.0;
		const double Along = FMath::Frac(Path.FRand() * 0.02 + static_cast<double>(Target / 2) / FMath::Max(1, (State.Count + 1) / 2) + Age * (0.055 + 0.016 * Hard));
		Local = FVector(820.0, (bUpper ? Along - 0.5 : 0.5 - Along) * Span, State.Ground + (bUpper ? 152.0 : 112.0));
		break;
	}
	case EBCTargetKind::Balloons:
	{
		const double Own = Age - Target * FMath::Max(1.2, 3.6 - 0.4 * Hard);
		if (Own < 0.0)
		{
			return false;
		}
		const double Rise = 55.0 + 14.0 * Hard + Path.FRandRange(0.f, 30.f);
		Local.X = 2200.0 + Path.FRandRange(0.f, 1900.f);
		Local.Y = Path.FRandRange(-1500.f, 1500.f) + Own * Path.FRandRange(-45.f, 45.f) + 60.0 * FMath::Sin(Own * 0.7 + Target);
		Local.Z = State.Ground + 260.0 + Own * Rise;
		if (Local.Z > 4200.0)
		{
			return false;
		}
		break;
	}
	}
	if (State.Kind != EBCTargetKind::Balloons && Age < 0.0)
	{
		return false;
	}
	Out = GetActorTransform().TransformPosition(Local);
	return true;
}

bool ABCGalleryGame::IsHit(int32 Target) const
{
	return State.Hits.ContainsByPredicate([Target](const FBCGalleryHit& Hit) { return Hit.Target == Target; });
}

// ---------------------------------------------------------------- server

bool ABCGalleryGame::Setup()
{
	const FName Kind = Request.Variant;
	State.Weapon = Request.Item.IsNone() ? FName(TEXT("rifle")) : Request.Item;
	State.Kind = Kind == TEXT("balloons") ? EBCTargetKind::Balloons
		: Kind == TEXT("ducks") || Kind == TEXT("tin") ? EBCTargetKind::Ducks
		: Kind == TEXT("plates") || (Kind.IsNone() && (State.Weapon == TEXT("bar") || State.Weapon == TEXT("thompson"))) ? EBCTargetKind::Plates : EBCTargetKind::Bottles;
	State.Count = static_cast<uint8>(FMath::Clamp(Request.Count > 0 ? Request.Count : 6 + 2 * Shared.Difficulty, 1, 24));
	State.Needed = static_cast<uint8>(FMath::Clamp(FMath::CeilToInt32(State.Count * (0.55f + 0.06f * Shared.Difficulty)), 1, static_cast<int32>(State.Count)));
	State.Seed = Random.RandRange(1, 1000000);
	State.StartAt = GetNow() + 3.0;
	if (Request.TimeLimit <= 0.f)
	{
		Request.TimeLimit = 45.f;
	}
	Request.TimeLimit += 3.f;

	// The ground where the targets stand.
	const float Range = State.Kind == EBCTargetKind::Ducks ? 820.f : 1100.f + 260.f * Shared.Difficulty;
	const FVector At = GetActorTransform().TransformPosition(FVector(Range, 0.0, 0.0));
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCGalleryGround), false, this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, At + FVector(0.0, 0.0, 500.0), At - FVector(0.0, 0.0, 800.0), ECC_WorldStatic, Params))
	{
		State.Ground = static_cast<float>(Hit.ImpactPoint.Z - GetActorLocation().Z);
	}

	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(ShotTag, false);
		if (Tag.IsValid())
		{
			ShotHandle = Events->Listen(Tag, FBCEventDelegate::FDelegate::CreateUObject(this, &ABCGalleryGame::OnShot));
		}
	}
	Shooters.SetNum(Shared.Seats.Num());
	for (int32 Seat = 0; Seat < Shared.Seats.Num(); ++Seat)
	{
		Lend(Seat);
	}
	Say(FString::Printf(TEXT("%d of %d will do."), static_cast<int32>(State.Needed), static_cast<int32>(State.Count)));
	return true;
}

void ABCGalleryGame::Lend(int32 Seat)
{
	IBCCombatantInterface* Body = IBCCombatantInterface::Get(GetSeatPawn(Seat));
	if (!Body || Shared.Seats[Seat].bComputer)
	{
		return;
	}
	FShooter& Shooter = Shooters[Seat];
	Shooter = FShooter();
	Body->GetLoadout(Shooter.Loadout);
	Shooter.Equipped = Body->GetEquipped();
	Shooter.bLent = true;
	Body->GiveWeapon(State.Weapon, 60, true);
}

void ABCGalleryGame::TakeBack(int32 Seat)
{
	if (Shooters.IsValidIndex(Seat) && Shooters[Seat].bLent)
	{
		Shooters[Seat].bLent = false;
		// The body that borrowed the gun, also when its player has lost the connection.
		if (IBCCombatantInterface* Body = IBCCombatantInterface::Get(GetHeldPawn(Seat)))
		{
			// Exactly what they came with, so the range costs no ammunition and gives none away.
			Body->SetLoadout(Shooters[Seat].Loadout, Shooters[Seat].Equipped);
		}
	}
}

void ABCGalleryGame::OnJoined(int32 Seat)
{
	Shooters.SetNum(FMath::Max(Shooters.Num(), Shared.Seats.Num()));
	Lend(Seat);
}

void ABCGalleryGame::OnLeft(int32 Seat)
{
	TakeBack(Seat);
}

void ABCGalleryGame::OnShot(const FBCEvent& Event)
{
	for (int32 Seat = 0; Seat < Shooters.Num(); ++Seat)
	{
		if (Event.Instigator && GetSeatPawn(Seat) == Event.Instigator)
		{
			Shooters[Seat].Credits = FMath::Min(Shooters[Seat].Credits + 1, 8);
			++Shooters[Seat].Shots;
			if (IBCCombatantInterface* Body = IBCCombatantInterface::Get(Event.Instigator))
			{
				Body->GiveAmmo(State.Weapon, 1);
			}
		}
	}
}

void ABCGalleryGame::HandleAct(int32 Seat, const FBCMinigameAct& Act)
{
	if (Act.Verb != VerbHit || Act.A < 0 || Act.A >= State.Count || IsHit(Act.A) || Claims.Num() > 24)
	{
		return;
	}
	const APawn* Pawn = GetSeatPawn(Seat);
	const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn);
	FVector Target;
	if (!Person || !GetTarget(Act.A, FairTime(Act), Target))
	{
		return;
	}
	// The server knows the eyes and the view of a moment ago, not the camera behind the shoulder: hence more than a hand's breadth of tolerance.
	FVector Origin;
	FVector Direction;
	Person->GetAimRay(Origin, Direction);
	const double Off = FMath::PointDistToLine(Target, Direction, Origin);
	const double Range = FVector::Dist(Origin, Target);
	if (FVector::DotProduct(Target - Origin, Direction) <= 0.0 || Off > 110.0 + GetTargetRadius() + Range * 0.06)
	{
		return;
	}
	FClaim& Claim = Claims.AddDefaulted_GetRef();
	Claim.Seat = Seat;
	Claim.Target = Act.A;
	Claim.Serial = Act.B;
	Claim.Expires = GetNow() + 0.6;
}

void ABCGalleryGame::Settle(const FClaim& Claim)
{
	if (IsHit(Claim.Target))
	{
		return;
	}
	FBCGalleryHit& Hit = State.Hits.AddDefaulted_GetRef();
	Hit.Target = static_cast<uint8>(Claim.Target);
	Hit.Seat = static_cast<uint8>(Claim.Seat);
	Hit.Time = GetNow();
	++Shared.Seats[Claim.Seat].Count;
	if (State.Hits.Num() >= State.Count)
	{
		Conclude();
	}
}

void ABCGalleryGame::ServerTick(float DeltaSeconds)
{
	const double Now = GetNow();
	// The report of a hit and the shot itself travel separately and may arrive in any order.
	for (int32 Index = 0; Index < Claims.Num() && IsPlaying();)
	{
		const FClaim Claim = Claims[Index];
		FShooter* Shooter = Shooters.IsValidIndex(Claim.Seat) ? &Shooters[Claim.Seat] : nullptr;
		bool bGood = false;
		if (Shooter && Shooter->LastSerial == Claim.Serial && Shooter->PerSerial < (IsScatter(State.Weapon) ? 4 : 1))
		{
			bGood = true;
			++Shooter->PerSerial;
		}
		else if (Shooter && Shooter->LastSerial != Claim.Serial && Shooter->Credits > 0)
		{
			bGood = true;
			--Shooter->Credits;
			Shooter->LastSerial = Claim.Serial;
			Shooter->PerSerial = 1;
		}
		if (bGood || Now > Claim.Expires)
		{
			Claims.RemoveAt(Index);
			if (bGood)
			{
				Settle(Claim);
			}
		}
		else
		{
			++Index;
		}
	}
	if (!IsPlaying() || State.Kind != EBCTargetKind::Balloons)
	{
		return;
	}
	// Nothing left in the air.
	const double LastBorn = State.StartAt + (State.Count - 1) * 3.6;
	if (Now > LastBorn)
	{
		for (int32 Target = 0; Target < State.Count; ++Target)
		{
			FVector At;
			if (!IsHit(Target) && GetTarget(Target, Now, At))
			{
				return;
			}
		}
		Conclude();
	}
}

void ABCGalleryGame::OnDeadline()
{
	Conclude();
}

void ABCGalleryGame::Conclude()
{
	const bool bEnough = State.Hits.Num() >= State.Needed;
	const float Left = Shared.Deadline > 0.0 ? FMath::Clamp(static_cast<float>((Shared.Deadline - GetNow()) / FMath::Max(1.f, Request.TimeLimit)), 0.f, 1.f) : 0.f;
	for (int32 Seat = 0; Seat < Shared.Seats.Num(); ++Seat)
	{
		FBCMinigameSeat& Who = Shared.Seats[Seat];
		if (!Who.bEmpty)
		{
			const float Accuracy = static_cast<float>(Who.Count) / FMath::Max(1, FMath::Max(Shooters[Seat].Shots, Who.Count));
			Who.Score = FMath::Clamp(0.6f * State.Hits.Num() / State.Count + 0.2f * Accuracy + 0.2f * Left * 2.f, 0.f, 1.f);
			Who.bWon = bEnough;
		}
	}
	Say(FString::Printf(TEXT("%d out of %d."), State.Hits.Num(), static_cast<int32>(State.Count)));
	Finish(bEnough);
}

void ABCGalleryGame::OnEnded()
{
	for (int32 Seat = 0; Seat < Shooters.Num(); ++Seat)
	{
		TakeBack(Seat);
	}
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		Events->StopListening(FGameplayTag::RequestGameplayTag(ShotTag, false), ShotHandle);
	}
	ShotHandle.Reset();
}

// ---------------------------------------------------------------- player

void ABCGalleryGame::LocalTick(UBCMinigamePlayerComponent& Me, const FBCMinigameInput& Input, float DeltaSeconds)
{
	AActor* Pawn = UBCMinigamePlayerComponent::GetPerson(Me.GetPlayer());
	IBCCombatantInterface* Body = IBCCombatantInterface::Get(Pawn);
	if (!Body)
	{
		return;
	}
	if (Bound.Get() != Pawn)
	{
		Unbind();
		Bound = Pawn;
		ActionHandle = Body->OnCombatAction().AddUObject(this, &ABCGalleryGame::OnLocalAction);
	}
	if (!bAskedWeapon && Body->GetEquipped() != State.Weapon)
	{
		Body->SelectWeapon(State.Weapon);
	}
	if (!bAskedWeapon && Body->GetEquipped() == State.Weapon)
	{
		bAskedWeapon = true;
		Body->SetHolstered(false);
	}
}

void ABCGalleryGame::OnLocalAction(EBCCombatAction Action, FName Weapon, float Seconds, int32 Variant)
{
	UBCMinigamePlayerComponent* Me = GetLocalPlayer();
	const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Bound.Get());
	if (Action != EBCCombatAction::Fire || !Me || !Person || !IsPlaying())
	{
		return;
	}
	FVector Origin;
	FVector Direction;
	Person->GetAimRay(Origin, Direction);
	const bool bScatter = IsScatter(Weapon);
	LocalSerial = (LocalSerial + 1) % 30000;
	int32 Best = INDEX_NONE;
	double BestRange = TNumericLimits<double>::Max();
	for (int32 Target = 0; Target < State.Count; ++Target)
	{
		FVector At;
		if (IsHit(Target) || !GetTarget(Target, GetNow(), At))
		{
			continue;
		}
		const double Range = FVector::DotProduct(At - Origin, Direction);
		if (Range <= 0.0 || FMath::PointDistToLine(At, Direction, Origin) > GetTargetRadius() + Range * (bScatter ? 0.022 : 0.0015))
		{
			continue;
		}
		if (bScatter)
		{
			Me->Act(VerbHit, Target, LocalSerial);
		}
		else if (Range < BestRange)
		{
			Best = Target;
			BestRange = Range;
		}
	}
	if (Best != INDEX_NONE)
	{
		Me->Act(VerbHit, Best, LocalSerial);
	}
}

void ABCGalleryGame::Unbind()
{
	if (IBCCombatantInterface* Body = IBCCombatantInterface::Get(Bound.Get()))
	{
		Body->OnCombatAction().Remove(ActionHandle);
	}
	ActionHandle.Reset();
	Bound = nullptr;
}

void ABCGalleryGame::EndPlay(const EEndPlayReason::Type Reason)
{
	Unbind();
	Super::EndPlay(Reason);
}

void ABCGalleryGame::CosmeticTick(float DeltaSeconds)
{
	static const TCHAR* const TargetParts[] = { TEXT("bottle"), TEXT("tin_duck"), TEXT("balloon"), TEXT("plate") };
	const double Now = GetNow();
	const int32 Kind = FMath::Clamp(static_cast<int32>(State.Kind), 0, 3);
	const FVector Sizes[] = { FVector(7.5, 7.5, 28.0), FVector(3.0, 26.0, 20.0), FVector(80.0, 80.0, 96.0), FVector(2.0, 46.0, 46.0) };
	const FLinearColor Colours[] = { BCInk::Dim(BCInk::Good, 0.4f), BCInk::Brass, BCInk::Paper, BCInk::Paper };
	for (int32 Target = 0; Target < State.Count; ++Target)
	{
		UStaticMeshComponent* Mesh = Piece(FName(TEXT("target"), Target + 1), TEXT("gallery"), TargetParts[Kind], Sizes[Kind], Colours[Kind]);
		FVector At;
		const bool bThere = GetTarget(Target, Now, At);
		const FBCGalleryHit* Hit = State.Hits.FindByPredicate([Target](const FBCGalleryHit& Other) { return Other.Target == Target; });
		if (!Mesh)
		{
			continue;
		}
		if (Hit)
		{
			const float Age = static_cast<float>(Now - Hit->Time);
			if (State.Kind == EBCTargetKind::Ducks || State.Kind == EBCTargetKind::Plates)
			{
				// Tin falls over and stays down.
				Mesh->SetRelativeRotation(FRotator(FMath::Clamp(Age * 420.f, 0.f, 88.f), 0.f, 0.f));
				Mesh->SetVisibility(bThere);
				if (bThere)
				{
					Mesh->SetWorldLocation(At);
				}
			}
			else
			{
				Mesh->SetVisibility(false);
			}
			continue;
		}
		Mesh->SetVisibility(bThere);
		if (bThere)
		{
			Mesh->SetWorldLocation(At);
		}
	}
	if (State.Kind == EBCTargetKind::Bottles)
	{
		const double Range = 1100.0 + 260.0 * Shared.Difficulty;
		const double Width = State.Count * 62.0 + 60.0;
		if (UStaticMeshComponent* Rail = Piece(TEXT("rail"), TEXT("gallery"), TEXT("rail"), FVector(100.0, 9.0, 5.0), BCInk::Dim(BCInk::Brass, 0.4f)))
		{
			// One metre long along X, stretched to fit and turned across the range.
			Rail->SetRelativeLocationAndRotation(FVector(Range, 0.0, State.Ground + 107.0), FRotator(0.f, 90.f, 0.f));
			const FVector Scale = Rail->GetRelativeScale3D();
			Rail->SetRelativeScale3D(FVector(Width / 100.0, Scale.Y, Scale.Z));
		}
		for (int32 Post = 0; Post < 2; ++Post)
		{
			if (UStaticMeshComponent* Mesh = Piece(FName(TEXT("post"), Post + 1), TEXT("gallery"), TEXT("post"), FVector(10.0, 10.0, 130.0), BCInk::Dim(BCInk::Brass, 0.4f)))
			{
				Mesh->SetRelativeLocation(FVector(Range, (Post == 0 ? -0.5 : 0.5) * Width, State.Ground + 45.0));
			}
		}
	}
	if (HeardHits < State.Hits.Num())
	{
		UBCMinigameSynth* Sound = GetSynth();
		for (; HeardHits < State.Hits.Num(); ++HeardHits)
		{
			FVector At;
			if (Sound && Now - State.Hits[HeardHits].Time < 1.5 && GetTarget(State.Hits[HeardHits].Target, Now, At))
			{
				// Heard at the line, like the rest of the range.
				State.Kind == EBCTargetKind::Bottles ? Sound->Strike(2900.f, 0.22f, 0.45f, 0.8f)
					: State.Kind == EBCTargetKind::Balloons ? Sound->Strike(260.f, 0.06f, 1.f, 0.9f) : Sound->Strike(1150.f, 0.6f, 0.05f, 0.8f);
			}
		}
	}
}

void ABCGalleryGame::Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const
{
	const double Now = GetNow();
	if (Now < State.StartAt)
	{
		Painter.Text(FVector2D(0.0, -150.0), FString::FromInt(FMath::CeilToInt32(State.StartAt - Now)), 100.f, BCInk::Paper, 0.5f, true);
	}
	for (int32 Target = 0; Target < State.Count; ++Target)
	{
		const FVector2D At((Target - (State.Count - 1) * 0.5) * 30.0, -410.0);
		const bool bHit = IsHit(Target);
		Painter.Disc(At, 10.f, bHit ? BCInk::Brass : BCInk::Shade, Target < State.Needed ? BCInk::Paper : BCInk::Faint, 2.f);
		if (bHit)
		{
			Painter.Line(At + FVector2D(-5.0, -5.0), At + FVector2D(5.0, 5.0), BCInk::Ink, 2.5f);
			Painter.Line(At + FVector2D(5.0, -5.0), At + FVector2D(-5.0, 5.0), BCInk::Ink, 2.5f);
		}
	}
	if (CountSeats(true) > 1)
	{
		int32 Row = 0;
		for (const FBCMinigameSeat& Seat : Shared.Seats)
		{
			if (!Seat.bEmpty)
			{
				Painter.Text(FVector2D(-Painter.HalfWidth() + 60.0, -300.0 + 30.0 * Row++), FString::Printf(TEXT("%d  %s"), Seat.Count, *Seat.Name), 22.f, BCInk::Paper, 0.f);
			}
		}
	}
}

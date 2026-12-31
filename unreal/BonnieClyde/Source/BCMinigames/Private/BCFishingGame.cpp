#include "BCFishingGame.h"

#include "BCDataSubsystem.h"
#include "BCMinigamePainter.h"
#include "BCMinigamePlayerComponent.h"
#include "BCMinigameSettings.h"
#include "BCMinigameSynth.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Net/UnrealNetwork.h"
#include "Subsystems/WorldSubsystem.h"
#include "Net/Core/PushModel/PushModel.h"

namespace
{
	enum EFishingVerb : uint8 { VerbCast = 1, VerbStrike = 2 };
	constexpr float MaxLine = 48.f;
	constexpr double FlySeconds = 0.9;
}

void ABCFishingGame::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCFishingGame, State, Params);
}

void ABCFishingGame::MarkState()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCFishingGame, State, this);
}

FString ABCFishingGame::GetHelp(bool bGamepad) const
{
	return bGamepad ? TEXT("Hold and release A: cast   A: strike   A held: reel   Left stick: rod against the run") : TEXT("Hold and release the mouse button: cast   Click: strike   Hold: reel   A, D: rod against the run");
}

// ---------------------------------------------------------------- server

void ABCFishingGame::LoadKinds()
{
	UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	if (!Data)
	{
		return;
	}
	const FBCLocation* Near = Data->FindNearestLocation(GetActorLocation());
	for (const TSharedPtr<FJsonValue>& Value : Data->GetBucket(TEXT("minigames")))
	{
		const TSharedPtr<FJsonObject>* Entry = nullptr;
		FString Text;
		if (!Value.IsValid() || !Value->TryGetObject(Entry) || !(*Entry)->TryGetStringField(TEXT("kind"), Text) || Text != TEXT("fish"))
		{
			continue;
		}
		FBCFishKind Kind;
		double Number = 0.0;
		Kind.Id = FName(*(*Entry)->GetStringField(TEXT("id")));
		Kind.Name = (*Entry)->GetStringField(TEXT("name"));
		Kind.MinPounds = (*Entry)->TryGetNumberField(TEXT("min"), Number) ? static_cast<float>(Number) : 0.5f;
		Kind.MaxPounds = (*Entry)->TryGetNumberField(TEXT("max"), Number) ? static_cast<float>(Number) : 3.f;
		Kind.Fight = (*Entry)->TryGetNumberField(TEXT("fight"), Number) ? static_cast<float>(Number) : 0.5f;
		Kind.Share = (*Entry)->TryGetNumberField(TEXT("share"), Number) ? static_cast<float>(Number) : 1.f;
		const TArray<TSharedPtr<FJsonValue>>* Waters = nullptr;
		bool bHere = true;
		if ((*Entry)->TryGetArrayField(TEXT("places"), Waters))
		{
			bHere = false;
			for (const TSharedPtr<FJsonValue>& Place : *Waters)
			{
				const FName Id(*Place->AsString());
				bHere = bHere || (Near && (Near->Id == Id || Near->Region == Id));
			}
		}
		// What a mission asks for swims everywhere.
		if (bHere || Kind.Id == Request.Variant)
		{
			Kinds.Add(Kind);
		}
	}
}

bool ABCFishingGame::FindWater(const FVector& At, float& OutZ) const
{
	const UWorld* World = GetWorld();
	const TSubclassOf<UWorldSubsystem> Class = UBCMinigameSettings::Get().WaterProviderClass.TryLoadClass<UWorldSubsystem>();
	if (World && Class)
	{
		if (const IBCWaterProviderInterface* Water = Cast<IBCWaterProviderInterface>(World->GetSubsystemBase(Class)))
		{
			FVector Current;
			return Water->GetWaterAt(At, OutZ, Current);
		}
	}
	// Without a map of the water, the player's word is taken: a little below the feet.
	OutZ = static_cast<float>(GetActorLocation().Z - 40.0);
	return true;
}

bool ABCFishingGame::Setup()
{
	LoadKinds();
	if (Kinds.IsEmpty())
	{
		UE_LOG(LogBCMinigames, Warning, TEXT("Fishing: no fish in Content/Data/minigames.json for this place"));
		return false;
	}
	// Water within casting distance, in some direction.
	bool bWater = false;
	for (int32 Step = 0; Step < 24 && !bWater; ++Step)
	{
		float Z = 0.f;
		bWater = FindWater(GetActorLocation() + FRotator(0.f, Step * 45.f, 0.f).Vector() * (500.0 + 450.0 * (Step / 8)), Z);
	}
	if (!bWater)
	{
		return false;
	}
	State.Needed = static_cast<uint8>(FMath::Clamp(Request.Count, 0, 50));
	State.Lines.SetNum(Shared.Seats.Num());
	Anglers.SetNum(Shared.Seats.Num());
	Say(TEXT("Find a dark spot in the water and drop your hook there."));
	return true;
}

void ABCFishingGame::OnJoined(int32 Seat)
{
	State.Lines.SetNum(Shared.Seats.Num());
	Anglers.SetNum(Shared.Seats.Num());
	State.Lines[Seat] = FBCFishLine();
	Anglers[Seat] = FAngler();
}

void ABCFishingGame::Enter(int32 Seat, EBCLineStage Stage)
{
	State.Lines[Seat].Stage = Stage;
	State.Lines[Seat].Since = GetNow();
}

void ABCFishingGame::Lose(int32 Seat, const TCHAR* Text)
{
	Enter(Seat, EBCLineStage::Ready);
	State.Lines[Seat].Tension = 0;
	State.Lines[Seat].Out = 0;
	State.Lines[Seat].Run = 0;
	State.Lines[Seat].Fish = NAME_None;
	Say(FString::Printf(TEXT("%s: %s"), *GetSeatName(Seat), Text));
}

void ABCFishingGame::HandleAct(int32 Seat, const FBCMinigameAct& Act)
{
	FBCFishLine& Line = State.Lines[Seat];
	FAngler& Angler = Anglers[Seat];
	if (Act.Verb == VerbCast && Line.Stage == EBCLineStage::Ready)
	{
		const APawn* Pawn = GetSeatPawn(Seat);
		if (!Pawn)
		{
			return;
		}
		FVector Origin = Pawn->GetActorLocation();
		FVector Direction = Pawn->GetActorForwardVector();
		if (const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn))
		{
			Person->GetAimRay(Origin, Direction);
		}
		Direction = Direction.GetSafeNormal2D();
		const float Metres = 4.f + 17.f * FMath::Clamp(Act.Value, 0.f, 1.f);
		FVector Spot = Pawn->GetActorLocation() + Direction * Metres * 100.0;
		float Z = 0.f;
		if (!FindWater(Spot, Z))
		{
			Lose(Seat, TEXT("The hook landed in the grass."));
			return;
		}
		Spot.Z = Z;
		Line.Float = FVector_NetQuantize10(Spot);
		Angler = FAngler();
		Angler.Metres = Metres;
		Line.Out = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Metres * 4.f), 0, 255));
		// Further out and better hidden from the bank: a little sooner. Quiet people disturb less.
		Angler.BiteAt = GetNow() + FlySeconds + Random.FRandRange(4.f, 13.f) * (1.15f - 0.02f * Metres) * FMath::Sqrt(GetMod(Seat, TEXT("noise")));
		Enter(Seat, EBCLineStage::Flying);
	}
	else if (Act.Verb == VerbStrike)
	{
		if (Line.Stage == EBCLineStage::Bite)
		{
			Hook(Seat);
		}
		else if (Line.Stage == EBCLineStage::Waiting)
		{
			// The float dived on the server while the button was already on its way: that counts.
			const double When = FairTime(Act);
			if (When < Line.Since + 0.4)
			{
				return;
			}
			Lose(Seat, TEXT("You pulled too soon. There's only weeds on the hook."));
		}
	}
}

void ABCFishingGame::HandleStick(int32 Seat, const FBCMinigameStick& Stick)
{
	if (Anglers.IsValidIndex(Seat))
	{
		Anglers[Seat].Rod = FMath::Clamp(Stick.X / 100.f, -1.f, 1.f);
		Anglers[Seat].Reel = FMath::Clamp(Stick.Y / 100.f, 0.f, 1.f);
	}
}

void ABCFishingGame::Hook(int32 Seat)
{
	// Which one it is.
	float Sum = 0.f;
	for (const FBCFishKind& Kind : Kinds)
	{
		Sum += Kind.Share;
	}
	float Pick = Random.FRandRange(0.f, Sum);
	const FBCFishKind* Chosen = &Kinds[0];
	for (const FBCFishKind& Kind : Kinds)
	{
		Chosen = &Kind;
		Pick -= Kind.Share;
		if (Pick <= 0.f)
		{
			break;
		}
	}
	if (!Request.Variant.IsNone() && Chosen->Id != Request.Variant && (++WrongKind > 1 || Random.FRand() < 0.6f))
	{
		if (const FBCFishKind* Wanted = Kinds.FindByPredicate([this](const FBCFishKind& Kind) { return Kind.Id == Request.Variant; }))
		{
			Chosen = Wanted;
			WrongKind = 0;
		}
	}
	FBCFishLine& Line = State.Lines[Seat];
	FAngler& Angler = Anglers[Seat];
	// Many small ones, few giants.
	const float Size = FMath::Square(Random.FRand());
	Line.Fish = Chosen->Id;
	Line.Pounds = FMath::Lerp(Chosen->MinPounds, Chosen->MaxPounds, Size);
	Angler.Fight = FMath::Clamp(Chosen->Fight * (0.7f + 0.5f * Size) + 0.05f * Shared.Difficulty, 0.1f, 1.f);
	Angler.Energy = 1.f;
	Angler.Tension = 0.4f;
	Angler.TurnAt = 0.0;
	Enter(Seat, EBCLineStage::Hooked);
	Say(FString::Printf(TEXT("%s has one on."), *GetSeatName(Seat)));
}

void ABCFishingGame::Fight(int32 Seat, float DeltaSeconds)
{
	FBCFishLine& Line = State.Lines[Seat];
	FAngler& Angler = Anglers[Seat];
	const double Now = GetNow();
	if (Now > Angler.TurnAt)
	{
		// Runs one way, rests, runs the other; shorter runs as it tires.
		const bool bRest = Line.Run != 0 && Random.FRand() < 0.35f + 0.4f * (1.f - Angler.Energy);
		Line.Run = bRest ? 0 : Random.FRand() < 0.5f ? -1 : 1;
		Angler.TurnAt = Now + Random.FRandRange(0.9f, 2.6f) * (0.5f + 0.5f * Angler.Energy);
	}
	const float Pull = Line.Run == 0 ? 0.12f : Angler.Fight * (0.35f + 0.65f * Angler.Energy);
	const float Against = Line.Run == 0 ? 0.f : FMath::Clamp(-Angler.Rod * Line.Run, -1.f, 1.f);
	const float Goal = 0.16f + Pull * (0.78f - 0.4f * Against) + Angler.Reel * (0.24f + 0.26f * Pull);
	Angler.Tension += (Goal - Angler.Tension) * FMath::Min(1.f, 3.2f * DeltaSeconds);
	Angler.Metres += DeltaSeconds * (Pull * 2.4f * (1.f - 0.7f * FMath::Max(0.f, Against)) - Angler.Reel * 1.15f * (1.f - 0.6f * Pull));
	Angler.Energy = FMath::Max(0.f, Angler.Energy - DeltaSeconds * (0.012f + 0.05f * FMath::Max(0.f, Against) + 0.02f * Angler.Tension));

	const float Strength = 0.96f + 0.02f * GetSkill(Seat, TEXT("stamina"));
	Angler.OverFor = Angler.Tension > Strength ? Angler.OverFor + DeltaSeconds : 0.f;
	Angler.SlackFor = Angler.Tension < 0.2f ? Angler.SlackFor + DeltaSeconds : 0.f;
	Line.Tension = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Angler.Tension * 100.f), 0, 120));
	Line.Out = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Angler.Metres * 4.f), 0, 255));
	if (const APawn* Pawn = GetSeatPawn(Seat))
	{
		FVector Out = Line.Float - Pawn->GetActorLocation();
		Out.Z = 0.0;
		const FVector Bearing = Out.GetSafeNormal2D().RotateAngleAxis(Line.Run * 14.f * DeltaSeconds * Angler.Fight * 2.f, FVector::UpVector);
		FVector Spot = Pawn->GetActorLocation() + Bearing * Angler.Metres * 100.0;
		Spot.Z = Line.Float.Z;
		Line.Float = FVector_NetQuantize10(Spot);
	}

	if (Angler.OverFor > 0.6f)
	{
		Lose(Seat, TEXT("The line broke."));
	}
	else if (Angler.SlackFor > 2.5f)
	{
		Lose(Seat, TEXT("The line was too loose, and the fish got away."));
	}
	else if (Angler.Metres > MaxLine)
	{
		Lose(Seat, TEXT("The fish took all your line and got away."));
	}
	else if (Angler.Metres < 1.6f)
	{
		Land(Seat);
	}
}

FString ABCFishingGame::GetFishName(const UObject* WorldContext, FName Fish)
{
	UBCDataSubsystem* Data = UBCDataSubsystem::Get(WorldContext);
	const TSharedPtr<FJsonObject> Entry = Data ? Data->FindEntry(TEXT("minigames"), Fish) : nullptr;
	FString Name;
	return Entry.IsValid() && Entry->TryGetStringField(TEXT("name"), Name) ? Name : Fish.ToString();
}

void ABCFishingGame::Land(int32 Seat)
{
	FBCFishLine& Line = State.Lines[Seat];
	FBCMinigameSeat& Who = Shared.Seats[Seat];
	Enter(Seat, EBCLineStage::Landed);
	Line.Run = 0;
	Line.Tension = 0;
	Line.Out = 0;
	State.Best = FMath::Max(State.Best, Line.Pounds);
	const bool bCounts = Request.Variant.IsNone() || Request.Variant == Line.Fish;
	++Who.Count;
	State.Landed = static_cast<uint8>(FMath::Min(255, State.Landed + (bCounts ? 1 : 0)));
	Who.Score = FMath::Clamp(0.45f + 0.1f * Who.Count + 0.05f * State.Best, 0.f, 1.f);
	Say(FString::Printf(TEXT("%s lands a %s, %.1f pounds."), *GetSeatName(Seat), *GetFishName(this, Line.Fish), Line.Pounds));
	RaiseEvent(TEXT("BC.Event.Minigame.Catch"), Seat, this, Line.Fish, Line.Pounds);
	if (State.Needed > 0 && State.Landed >= State.Needed)
	{
		OnDeadline();
	}
}

void ABCFishingGame::OnDeadline()
{
	const bool bEnough = State.Landed >= FMath::Max<int32>(1, State.Needed);
	for (FBCMinigameSeat& Seat : Shared.Seats)
	{
		Seat.bWon = bEnough && !Seat.bEmpty;
	}
	Finish(bEnough);
}

void ABCFishingGame::ServerTick(float DeltaSeconds)
{
	const double Now = GetNow();
	for (int32 Seat = 0; Seat < State.Lines.Num() && IsPlaying(); ++Seat)
	{
		FBCFishLine& Line = State.Lines[Seat];
		FAngler& Angler = Anglers[Seat];
		if (Shared.Seats[Seat].bEmpty)
		{
			Line = FBCFishLine();
			continue;
		}
		switch (Line.Stage)
		{
		case EBCLineStage::Flying:
			if (Now > Line.Since + FlySeconds)
			{
				Enter(Seat, EBCLineStage::Waiting);
			}
			break;
		case EBCLineStage::Waiting:
			if (Now > Angler.BiteAt)
			{
				Enter(Seat, EBCLineStage::Bite);
			}
			break;
		case EBCLineStage::Bite:
			// The player sees it late and answers late: both delays are added to the time there is.
			if (Now > Line.Since + FMath::Max(0.55, 1.15 - 0.1 * Shared.Difficulty) + GetPing(Seat))
			{
				Lose(Seat, TEXT("The fish ate the worm and got away."));
			}
			break;
		case EBCLineStage::Hooked:
			Fight(Seat, DeltaSeconds);
			break;
		case EBCLineStage::Landed:
			if (Now > Line.Since + 3.5)
			{
				Enter(Seat, EBCLineStage::Ready);
				Line.Fish = NAME_None;
			}
			break;
		default:
			break;
		}
	}
}

// ---------------------------------------------------------------- player

void ABCFishingGame::LocalTick(UBCMinigamePlayerComponent& Me, const FBCMinigameInput& Input, float DeltaSeconds)
{
	const int32 Seat = FindSeat(Me.GetPlayer());
	if (!State.Lines.IsValidIndex(Seat))
	{
		return;
	}
	const FBCFishLine& Line = State.Lines[Seat];
	float& Power = Me.Local[0];
	switch (Line.Stage)
	{
	case EBCLineStage::Ready:
		if (Input.bPrimary && (Power > 0.f || Input.bPrimaryPressed))
		{
			Power = FMath::Min(1.f, Power + DeltaSeconds * 0.75f);
		}
		else if (Power > 0.f)
		{
			Me.Act(VerbCast, 0, 0, Power);
			Power = 0.f;
		}
		break;
	case EBCLineStage::Waiting:
	case EBCLineStage::Bite:
		Power = 0.f;
		if (Input.bPrimaryPressed)
		{
			Me.Act(VerbStrike);
		}
		break;
	case EBCLineStage::Hooked:
		Me.SendStick(FMath::RoundToInt32(static_cast<float>(Input.Stick.X) * 100.f), Input.bPrimary ? 100 : 0, 0);
		if (Line.Tension > 80)
		{
			Me.Rumble((Line.Tension - 70) / 40.f, 0.05f);
		}
		break;
	default:
		Power = 0.f;
		break;
	}
}

void ABCFishingGame::CosmeticTick(float DeltaSeconds)
{
	const double Now = GetNow();
	const UBCMinigamePlayerComponent* Me = GetLocalPlayer();
	const int32 Mine = Me ? FindSeat(Me->GetPlayer()) : INDEX_NONE;
	HeardStages.SetNum(State.Lines.Num());
	float Reeling = 0.f;
	for (int32 Seat = 0; Seat < State.Lines.Num(); ++Seat)
	{
		const FBCFishLine& Line = State.Lines[Seat];
		const APawn* Pawn = GetSeatPawn(Seat);
		UStaticMeshComponent* Rod = Piece(FName(TEXT("rod"), Seat + 1), TEXT("fishing"), TEXT("rod"), FVector(240.0, 1.2, 1.2), BCInk::Dim(BCInk::Brass, 0.5f));
		UStaticMeshComponent* Float = Piece(FName(TEXT("float"), Seat + 1), TEXT("fishing"), TEXT("float"), FVector(3.0, 3.0, 9.0), BCInk::Red);
		UStaticMeshComponent* Thread = Piece(FName(TEXT("line"), Seat + 1), TEXT("fishing"), TEXT("line"), FVector(100.0, 0.25, 0.25), BCInk::Paper);
		if (!Rod || !Float || !Thread)
		{
			continue;
		}
		Rod->SetVisibility(Pawn != nullptr);
		const bool bOut = Pawn && Line.Stage != EBCLineStage::Ready;
		Float->SetVisibility(bOut && Line.Stage != EBCLineStage::Hooked && Line.Stage != EBCLineStage::Landed);
		Thread->SetVisibility(bOut);
		if (!Pawn)
		{
			continue;
		}
		FVector Hand = Pawn->GetActorLocation() + Pawn->GetActorForwardVector() * 35.0 + Pawn->GetActorRightVector() * 15.0 + FVector(0.0, 0.0, 15.0);
		if (const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn))
		{
			if (const USkeletalMeshComponent* Body = Person->GetBodyMesh(); Body && Body->DoesSocketExist(TEXT("hand_r")))
			{
				Hand = Body->GetSocketLocation(TEXT("hand_r"));
			}
		}
		const float Bend = Line.Stage == EBCLineStage::Hooked ? Line.Tension * 0.25f : 0.f;
		const FRotator Aim(48.f - Bend, Pawn->GetActorRotation().Yaw + Line.Run * -8.f, 0.f);
		const bool bModel = Rod->GetRelativeScale3D().Equals(FVector::OneVector);
		const FVector Tip = Hand + Aim.Vector() * 240.0;
		// The model's origin is the grip, the stand-in's is its middle.
		Rod->SetWorldLocationAndRotation(bModel ? Hand : (Hand + Tip) * 0.5, Aim);

		FVector End = Line.Float;
		if (Line.Stage == EBCLineStage::Flying)
		{
			const double Part = FMath::Clamp((Now - Line.Since) / FlySeconds, 0.0, 1.0);
			End = FMath::Lerp(Tip, FVector(Line.Float), Part) + FVector(0.0, 0.0, 260.0 * Part * (1.0 - Part) * 4.0);
		}
		else if (Line.Stage == EBCLineStage::Bite)
		{
			End.Z -= 14.0;
		}
		else if (Line.Stage == EBCLineStage::Waiting)
		{
			End.Z += 1.5 * FMath::Sin(Now * 2.1 + Seat);
		}
		else if (Line.Stage == EBCLineStage::Landed)
		{
			End = Hand + Pawn->GetActorForwardVector() * 30.0 + FVector(0.0, 0.0, 10.0);
		}
		Float->SetWorldLocation(End);
		const FVector Along = End - Tip;
		Thread->SetWorldLocationAndRotation((Tip + End) * 0.5, Along.Rotation());
		const FVector Scale = Thread->GetRelativeScale3D();
		Thread->SetWorldScale3D(FVector(FMath::Max(0.01, Along.Size() / 100.0), Scale.Y, Scale.Z));

		if (UStaticMeshComponent* Fish = Piece(FName(TEXT("fish"), Seat + 1), TEXT("fishing"), TEXT("fish"), FVector(42.0, 5.0, 12.0), BCInk::Steel))
		{
			const bool bShow = Line.Stage == EBCLineStage::Landed;
			Fish->SetVisibility(bShow);
			if (bShow)
			{
				// Hangs from the hand, nose up, still fighting a little.
				Fish->SetWorldLocationAndRotation(End - FVector(0.0, 0.0, 22.0), FRotator(90.f, Pawn->GetActorRotation().Yaw + 12.f * static_cast<float>(FMath::Sin(Now * 21.0) * FMath::Max(0.0, 1.0 - (Now - Line.Since) / 2.0)), 0.f));
			}
		}

		if (HeardStages[Seat] != Line.Stage)
		{
			HeardStages[Seat] = Line.Stage;
			if (UBCMinigameSynth* Sound = GetSynth())
			{
				if (Line.Stage == EBCLineStage::Waiting || Line.Stage == EBCLineStage::Bite || Line.Stage == EBCLineStage::Landed)
				{
					Sound->Strike(Line.Stage == EBCLineStage::Bite ? 210.f : 320.f, 0.22f, 0.95f, Line.Stage == EBCLineStage::Bite ? 0.8f : 0.5f);
				}
			}
			if (Me && Seat == Mine && Line.Stage == EBCLineStage::Bite)
			{
				Me->Rumble(0.9f, 0.25f);
			}
		}
		if (Line.Stage == EBCLineStage::Hooked)
		{
			Reeling = FMath::Max(Reeling, 0.1f + 0.004f * Line.Tension);
		}
	}
	if (UBCMinigameSynth* Sound = GetSynth())
	{
		// The ratchet of the reel.
		const float Beat = FMath::Sin(static_cast<float>(FMath::Fmod(Now, 100.0)) * 95.f) > 0.3f ? 1.f : 0.f;
		Sound->SetRush(3100.f, Reeling * Beat);
	}
}

void ABCFishingGame::Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const
{
	const int32 Seat = FindSeat(Me.GetPlayer());
	if (!State.Lines.IsValidIndex(Seat))
	{
		return;
	}
	const FBCFishLine& Line = State.Lines[Seat];
	if (State.Needed > 0)
	{
		Painter.Text(FVector2D(0.0, -420.0), FString::Printf(TEXT("%d of %d"), static_cast<int32>(State.Landed), static_cast<int32>(State.Needed)), 26.f, BCInk::Paper, 0.5f, true);
	}
	if (Me.Local[0] > 0.f)
	{
		Painter.Bar(FVector2D(0.0, 330.0), FVector2D(280.0, 12.0), Me.Local[0], BCInk::Brass);
	}
	if (Line.Stage == EBCLineStage::Bite)
	{
		Painter.Text(FVector2D(0.0, 280.0), TEXT("!"), 70.f, BCInk::Paper, 0.5f, true);
	}
	if (Line.Stage == EBCLineStage::Hooked)
	{
		const FVector2D Middle(0.0, 330.0);
		Painter.Arc(Middle, 120.f, -80.f, 80.f, BCInk::Shade, 16.f);
		Painter.Arc(Middle, 120.f, -80.f, -50.f, BCInk::Faint, 8.f);
		Painter.Arc(Middle, 120.f, 52.f, 80.f, BCInk::Red, 8.f);
		const float Angle = FMath::DegreesToRadians(-80.f + 160.f * FMath::Clamp(Line.Tension / 110.f, 0.f, 1.f));
		Painter.Line(Middle, Middle + FVector2D(FMath::Sin(Angle), -FMath::Cos(Angle)) * 116.0, BCInk::Paper, 5.f);
		Painter.Disc(Middle, 9.f, BCInk::Brass);
		Painter.Text(Middle + FVector2D(0.0, 34.0), FString::Printf(TEXT("%.0f yd"), Line.Out / 4.f * 1.0936f), 22.f, BCInk::Paper);
		if (Line.Run != 0)
		{
			// An arrow the way it runs: lean the other way.
			const double Way = Line.Run;
			Painter.Triangle(Middle + FVector2D(Way * 215.0, -60.0), Middle + FVector2D(Way * 170.0, -85.0), Middle + FVector2D(Way * 170.0, -35.0), BCInk::Paper);
		}
	}
}

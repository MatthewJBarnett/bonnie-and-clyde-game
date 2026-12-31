#include "BCMinigameSession.h"

#include "BCDataSubsystem.h"
#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCMinigamePlayerComponent.h"
#include "BCMinigameService.h"
#include "BCMinigameSettings.h"
#include "BCMinigameSynth.h"
#include "BCModelAsset.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameplayTagContainer.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "BCLog.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"

namespace
{
	const FName HoldSource(TEXT("Minigame"));
	constexpr int32 NumPlaces = 8;
}

ABCMinigameSession::ABCMinigameSession()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = false;
	SetNetUpdateFrequency(20.f);
	SetMinNetUpdateFrequency(5.f);
	SetNetCullDistanceSquared(FMath::Square(6000.f));

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	for (int32 Index = 0; Index < NumPlaces; ++Index)
	{
		USceneComponent* Place = CreateDefaultSubobject<USceneComponent>(*FString::Printf(TEXT("Place%d"), Index));
		Place->SetupAttachment(Root);
		Places.Add(Place);
	}
}

void ABCMinigameSession::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCMinigameSession, Shared, Params);
}

float ABCMinigameSession::GetChairYaw(int32 Chair) const
{
	const int32 Num = FMath::Clamp<int32>(Shared.Chairs, 2, NumPlaces);
	return (Num < NumPlaces ? 180.f : 0.f) + 360.f * Chair / Num;
}

void ABCMinigameSession::ArrangeChairs()
{
	if (Arranged == Shared.Chairs)
	{
		return;
	}
	Arranged = Shared.Chairs;
	for (int32 Index = 0; Index < Places.Num(); ++Index)
	{
		const float Yaw = GetChairYaw(Index);
		// Hip height on a chair, looking at the middle.
		Places[Index]->SetRelativeLocationAndRotation(FRotator(0.f, Yaw, 0.f).Vector() * 86.0 + FVector(0.0, 0.0, 47.0), FRotator(0.f, Yaw + 180.f, 0.f));
	}
}

// ---------------------------------------------------------------- everyone

int32 ABCMinigameSession::FindSeat(const APlayerState* Player) const
{
	return Player ? Shared.Seats.IndexOfByPredicate([Player](const FBCMinigameSeat& Seat) { return !Seat.bEmpty && Seat.Player == Player; }) : INDEX_NONE;
}

APawn* ABCMinigameSession::GetSeatPawn(int32 Seat) const
{
	if (!Shared.Seats.IsValidIndex(Seat) || Shared.Seats[Seat].bEmpty)
	{
		return nullptr;
	}
	const FBCMinigameSeat& Who = Shared.Seats[Seat];
	return Who.bComputer ? Who.Body.Get() : UBCMinigamePlayerComponent::GetPerson(Who.Player);
}

double ABCMinigameSession::GetNow() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	return State ? State->GetServerWorldTimeSeconds() : (World ? World->GetTimeSeconds() : 0.0);
}

bool ABCMinigameSession::CanJoin(const APlayerState* Player) const
{
	if (!Player || !Shared.bOpen || IsOver() || FindSeat(Player) != INDEX_NONE)
	{
		return false;
	}
	return CountSeats(true) < GetMaxPlayers() && CountSeats(true) + CountSeats(false) < GetMaxSeats();
}

float ABCMinigameSession::GetMod(int32 Seat, FName Key) const
{
	if (Shared.Seats.IsValidIndex(Seat) && !Shared.Seats[Seat].bComputer)
	{
		if (const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(GetSeatPawn(Seat)))
		{
			return FMath::Clamp(Person->GetStyleMod(Key), 0.2f, 5.f);
		}
	}
	return 1.f;
}

int32 ABCMinigameSession::GetSkill(int32 Seat, const TCHAR* Skill) const
{
	const ABCPlayerState* Player = Shared.Seats.IsValidIndex(Seat) ? Cast<ABCPlayerState>(Shared.Seats[Seat].Player) : nullptr;
	UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	if (Player && Data)
	{
		const TSharedPtr<FJsonObject> Entry = Data->FindEntry(TEXT("cast"), Player->CastId);
		const TSharedPtr<FJsonObject>* Skills = nullptr;
		double Value = 0.0;
		if (Entry.IsValid() && Entry->TryGetObjectField(TEXT("skills"), Skills) && (*Skills)->TryGetNumberField(Skill, Value))
		{
			return FMath::Clamp(FMath::RoundToInt32(Value), 1, 5);
		}
	}
	return 3;
}

FName ABCMinigameSession::GetGameName() const
{
	return FName(*StaticEnum<EBCMinigame>()->GetNameStringByValue(static_cast<int64>(Shared.Game)));
}

FString ABCMinigameSession::GetJoinPrompt() const
{
	return TEXT("Join in");
}

// ---------------------------------------------------------------- starting, joining and leaving

bool ABCMinigameSession::Open(const FBCMinigameRequest& InRequest, FBCMinigameDone InDone)
{
	Request = InRequest;
	Random.Initialize(static_cast<int32>(FMath::Rand32() ^ GetUniqueID()));
	Shared.Game = Request.Game;
	Shared.Difficulty = static_cast<uint8>(FMath::Clamp(Request.Difficulty, 1, 5));
	Shared.Label = Request.Label;
	Shared.Target = Request.Target;
	bHasTarget = Request.Target != nullptr;
	Shared.bOpen = Request.bOpen && GetMaxPlayers() > 1;
	Shared.StartTime = GetNow();
	Shared.BuyIn = GetBuyIn();
	Shared.Chairs = static_cast<uint8>(FMath::Clamp(Request.Chairs, 2, NumPlaces));
	ArrangeChairs();
	Shared.Rounds = FMath::Max(0, Request.Rounds);

	for (APawn* Pawn : Request.Players)
	{
		APlayerState* Player = UBCMinigamePlayerComponent::GetPlayerOf(Pawn);
		if (Player && FindSeat(Player) == INDEX_NONE && CountSeats(true) < GetMaxPlayers())
		{
			FBCMinigameSeat& Seat = Shared.Seats.AddDefaulted_GetRef();
			Seat.Player = Player;
			Seat.Name = Player->GetPlayerName();
			Privates.AddDefaulted();
		}
	}
	if (Shared.Seats.IsEmpty())
	{
		bReported = true;
		return false;
	}
	for (const FBCMinigameSeat& Seat : Shared.Seats)
	{
		const ABCPlayerState* Purse = Cast<ABCPlayerState>(Seat.Player);
		if (Shared.BuyIn > 0 && !Request.bCredit && (!Purse || Purse->Money < Shared.BuyIn))
		{
			bReported = true;
			return false;
		}
	}
	for (const FBCMinigameOpponent& Opponent : Request.Opponents)
	{
		if (Shared.Seats.Num() < GetMaxSeats())
		{
			AddOpponent(Opponent);
		}
	}
	// Before Setup, which may already whisper something to them.
	for (const FBCMinigameSeat& Seat : Shared.Seats)
	{
		if (UBCMinigamePlayerComponent* Component = UBCMinigamePlayerComponent::Find(Seat.Player))
		{
			Component->SetSession(this, this);
		}
	}
	if (!Setup())
	{
		for (const FBCMinigameSeat& Seat : Shared.Seats)
		{
			if (UBCMinigamePlayerComponent* Component = UBCMinigamePlayerComponent::Find(Seat.Player))
			{
				Component->SetSession(nullptr, this);
			}
		}
		for (int32 Seat = 0; Seat < Shared.Seats.Num(); ++Seat)
		{
			if (Privates[Seat].bMadeBody && Shared.Seats[Seat].Body)
			{
				Shared.Seats[Seat].Body->Destroy();
			}
		}
		Shared.Seats.Reset();
		Privates.Reset();
		// Nothing was taken, nobody is to be told.
		bReported = true;
		return false;
	}

	Done = InDone;
	Shared.Phase = EBCMinigamePhase::Playing;
	if (Request.TimeLimit > 0.f)
	{
		Shared.Deadline = GetNow() + Request.TimeLimit;
	}
	for (int32 Seat = 0; Seat < Shared.Seats.Num(); ++Seat)
	{
		Hold(Seat, true);
	}
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCMinigameSession, Shared, this);
	MarkState();
	RaiseEvent(TEXT("BC.Event.Minigame.Started"), FirstPlayer(), this, GetGameName(), 0.f);
	return true;
}

int32 ABCMinigameSession::AddOpponent(const FBCMinigameOpponent& Opponent)
{
	FBCMinigameSeat Seat;
	Seat.bComputer = true;
	Seat.Name = Opponent.Name.IsEmpty() ? (Opponent.Id.IsNone() ? FString(TEXT("Stranger")) : FName::NameToDisplayString(Opponent.Id.ToString(), false)) : Opponent.Name;
	Seat.Body = Opponent.Pawn ? Opponent.Pawn.Get() : FindBody(Opponent);
	Seat.Stack = GetBuyIn();

	FPrivate Private;
	Private.Id = Opponent.Id.IsNone() ? FName(*Seat.Name) : Opponent.Id;
	Private.Skill = Opponent.Skill >= 0.f ? FMath::Clamp(Opponent.Skill, 0.f, 1.f) : FMath::Clamp(0.15f + 0.17f * Shared.Difficulty, 0.f, 1.f);
	Private.PaidIn = Seat.Stack;
	if (!Seat.Body && !Opponent.Look.IsNone())
	{
		if (IBCAIService* People = IBCAIService::Get(this))
		{
			const int32 Index = Shared.Seats.Num();
			FBCAISpawn Spawn;
			Spawn.Transform = FTransform(FRotator(0.f, GetActorRotation().Yaw, 0.f), GetActorLocation() + FRotator(0.f, 45.f * Index, 0.f).Vector() * 130.f + FVector(0.f, 0.f, 95.f));
			Spawn.Look = Opponent.Look;
			Spawn.Id = Opponent.Id;
			Spawn.Name = Seat.Name;
			Seat.Body = People->SpawnNPC(Spawn);
			Private.bMadeBody = Seat.Body != nullptr;
		}
	}
	Shared.Seats.Add(Seat);
	Privates.Add(Private);
	return Shared.Seats.Num() - 1;
}

APawn* ABCMinigameSession::FindBody(const FBCMinigameOpponent& Opponent) const
{
	if (Opponent.Id.IsNone() && Opponent.Name.IsEmpty())
	{
		return nullptr;
	}
	APawn* Best = nullptr;
	double BestDistance = FMath::Square(4000.0);
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		const IBCAIPerson* Person = Cast<IBCAIPerson>(*It);
		if (!Person || !Person->IsAliveAndUp())
		{
			continue;
		}
		const FString PersonName = Person->GetPersonName();
		const bool bSame = (!Opponent.Id.IsNone() && Person->GetPersonId() == Opponent.Id) || (!Opponent.Name.IsEmpty() && PersonName.Equals(Opponent.Name, ESearchCase::IgnoreCase));
		const double Distance = FVector::DistSquared(It->GetActorLocation(), GetActorLocation());
		if (bSame && Distance < BestDistance)
		{
			Best = *It;
			BestDistance = Distance;
		}
	}
	return Best;
}

bool ABCMinigameSession::CanHelp(const APlayerState* Player) const
{
	return Player && IsPlaying() && FindSeat(Player) == INDEX_NONE && GetNow() >= Shared.HelpAt && !GetHelpPrompt().IsEmpty();
}

bool ABCMinigameSession::Help(APlayerState* Player)
{
	const float Pause = HasAuthority() && CanHelp(Player) ? OnHelped(Player->GetPlayerName()) : 0.f;
	if (Pause <= 0.f)
	{
		return false;
	}
	Shared.HelpAt = GetNow() + Pause;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCMinigameSession, Shared, this);
	MarkState();
	return true;
}

bool ABCMinigameSession::Join(APlayerState* Player)
{
	if (!HasAuthority() || !CanJoin(Player))
	{
		return false;
	}
	const int64 BuyIn = GetBuyIn();
	const ABCPlayerState* Purse = Cast<ABCPlayerState>(Player);
	if (BuyIn > 0 && !Request.bCredit && (!Purse || Purse->Money < BuyIn))
	{
		return false;
	}
	int32 Seat = Shared.Seats.IndexOfByPredicate([](const FBCMinigameSeat& Other) { return Other.bEmpty; });
	if (Seat == INDEX_NONE)
	{
		Seat = Shared.Seats.AddDefaulted();
		Privates.AddDefaulted();
	}
	Shared.Seats[Seat] = FBCMinigameSeat();
	Shared.Seats[Seat].Player = Player;
	Shared.Seats[Seat].Name = Player->GetPlayerName();
	Privates[Seat] = FPrivate();
	Hold(Seat, true);
	OnJoined(Seat);
	Say(FString::Printf(TEXT("%s sits in."), *GetSeatName(Seat)));
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCMinigameSession, Shared, this);
	MarkState();
	return true;
}

void ABCMinigameSession::Leave(APlayerState* Player)
{
	const int32 Seat = FindSeat(Player);
	if (!HasAuthority() || Seat == INDEX_NONE)
	{
		return;
	}
	if (IsPlaying())
	{
		OnLeft(Seat);
	}
	EmptySeat(Seat);
	if (IsPlaying() && CountSeats(true) == 0)
	{
		Close(EBCMinigamePhase::Broken);
	}
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCMinigameSession, Shared, this);
	MarkState();
}

void ABCMinigameSession::EmptySeat(int32 Seat)
{
	FBCMinigameSeat& Who = Shared.Seats[Seat];
	Hold(Seat, false);
	if (!bReported)
	{
		// After the end everybody has been paid, and the stacks are only shown: somebody who gets up during the last picture must not be paid twice.
		Settle(Seat, false);
		FBCMinigamePlayerResult& Result = Gone.AddDefaulted_GetRef();
		Result.Player = Who.Player;
		Result.Score = Who.Score;
		Result.Money = Privates[Seat].PaidOut - Privates[Seat].PaidIn;
	}
	else if (UBCMinigamePlayerComponent* Component = UBCMinigamePlayerComponent::Find(Who.Player))
	{
		Component->SetSession(nullptr, this);
	}
	const FString Name = Who.Name;
	Who = FBCMinigameSeat();
	Who.Name = Name;
	Who.bEmpty = true;
	Privates[Seat] = FPrivate();
}

void ABCMinigameSession::Break()
{
	if (HasAuthority() && IsPlaying())
	{
		for (int32 Seat = 0; Seat < Shared.Seats.Num(); ++Seat)
		{
			Settle(Seat, true);
		}
		Close(EBCMinigamePhase::Broken);
	}
}

void ABCMinigameSession::Finish(bool bSuccess)
{
	if (IsPlaying())
	{
		Close(bSuccess ? EBCMinigamePhase::Won : EBCMinigamePhase::Lost);
	}
}

void ABCMinigameSession::Hold(int32 Seat, bool bHold)
{
	FPrivate& Private = Privates[Seat];
	// Whoever lost the connection has no player any more, but the body still sits here and is given back when they return.
	APawn* Pawn = bHold ? GetSeatPawn(Seat) : GetHeldPawn(Seat);
	FBCMinigameSeat& Who = Shared.Seats[Seat];
	if (bHold)
	{
		Private.Person = Pawn;
	}

	if (Who.Player)
	{
		if (UBCMinigamePlayerComponent* Component = UBCMinigamePlayerComponent::Find(Who.Player))
		{
			// After the end the player keeps the last picture; the component gives the controls back by itself.
			if (bHold || !bReported)
			{
				Component->SetSession(bHold ? this : nullptr, this);
			}
		}
		ABCPlayerState* Purse = Cast<ABCPlayerState>(Who.Player);
		const int64 BuyIn = GetBuyIn();
		if (bHold && Purse && BuyIn > 0)
		{
			const int64 Paid = FMath::Clamp<int64>(Purse->Money, 0, BuyIn);
			if (Paid == 0 || Purse->AddMoney(-Paid))
			{
				Private.PaidIn = Paid;
			}
			Private.Credit = BuyIn - Private.PaidIn;
			Private.Ticket = FGuid::NewGuid().ToString(EGuidFormats::Digits);
			Who.Stack = BuyIn;
		}
	}

	if (IBCAIPerson* Mind = Who.bComputer ? Cast<IBCAIPerson>(Pawn) : nullptr)
	{
		// Stays at the table instead of going about the day.
		if (bHold)
		{
			Mind->CommandBehavior(GetChair(Seat) != INDEX_NONE ? EBCAIBehavior::Sit : EBCAIBehavior::Watch, this);
		}
		else
		{
			Mind->ReleaseCommand();
		}
	}
	IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn);
	if (!Person)
	{
		return;
	}
	const FName Clip = GetClip(Seat);
	if (bHold)
	{
		const int32 Chair = GetChair(Seat);
		if (Places.IsValidIndex(Chair) && !Person->GetSeat().Vehicle)
		{
			Private.StoodAt = Pawn->GetActorTransform();
			Private.bSat = true;
			FBCSeat Place;
			Place.Vehicle = this;
			Place.Attach = Places[Chair];
			Place.Index = static_cast<uint8>(Chair);
			Place.Pose = EBCSeatPose::Chair;
			Person->EnterSeat(Place);
		}
		if (GetHold() != EBCMinigameHold::Free && !Person->GetSeat().Vehicle)
		{
			Person->SetMovementLocked(HoldSource, true);
		}
		if (!Clip.IsNone())
		{
			Person->PlayClip(Clip, true, true, 1.f);
		}
	}
	else
	{
		if (!Clip.IsNone())
		{
			Person->StopClip(Clip);
		}
		Person->SetMovementLocked(HoldSource, false);
		if (Private.bSat && Person->GetSeat().Vehicle == this)
		{
			// A mission may have taken them somewhere else in the middle of the game: then they stay there.
			const bool bTaken = FVector::DistSquared(Pawn->GetActorLocation(), GetActorLocation()) > FMath::Square(UBCMinigameSettings::Get().LeaveRadius);
			Person->LeaveSeat(bTaken ? Pawn->GetActorLocation() : Private.StoodAt.GetLocation(), bTaken ? Pawn->GetActorRotation() : Private.StoodAt.Rotator());
		}
		Private.bSat = false;
	}
}

APawn* ABCMinigameSession::GetHeldPawn(int32 Seat) const
{
	APawn* Person = Privates.IsValidIndex(Seat) ? Privates[Seat].Person.Get() : nullptr;
	return Person ? Person : GetSeatPawn(Seat);
}

int64 ABCMinigameSession::GetKeep(int32 Seat) const
{
	if (!IsPlaying() || GetBuyIn() <= 0 || !Privates.IsValidIndex(Seat) || Shared.Seats[Seat].bEmpty || Shared.Seats[Seat].bComputer)
	{
		return 0;
	}
	return FMath::Max<int64>(0, Shared.Seats[Seat].Stack - Privates[Seat].Credit);
}

void ABCMinigameSession::Settle(int32 Seat, bool bRefund)
{
	FBCMinigameSeat& Who = Shared.Seats[Seat];
	FPrivate& Private = Privates[Seat];
	if (GetBuyIn() <= 0)
	{
		// Matches and buttons, no money.
		return;
	}
	if (!Who.bComputer)
	{
		const int64 Out = bRefund ? Private.PaidIn : FMath::Max<int64>(0, Who.Stack - Private.Credit);
		ABCPlayerState* Purse = Cast<ABCPlayerState>(Who.Player);
		// A lost connection takes the purse with it, after the online module has written the record. Then the record holds the money on the table
		// (UBCMinigameServiceComponent::WritePlayerSave) and it is paid when they return.
		const bool bGone = !IsValid(Purse) || (Purse->CastId.IsNone() && !UBCMinigamePlayerComponent::GetPerson(Purse));
		if (!bGone)
		{
			if (Out > 0 && Purse->AddMoney(Out))
			{
				Private.PaidOut += Out;
			}
			if (UBCMinigameServiceComponent* Service = UBCMinigameServiceComponent::Find(this))
			{
				Service->NoteSettled(Private.Ticket);
			}
		}
	}
	else if (!bRefund && Who.Stack < Private.PaidIn)
	{
		if (UBCMinigameServiceComponent* Service = UBCMinigameServiceComponent::Find(this))
		{
			Service->NoteLoss(Private.Id, static_cast<float>(Private.PaidIn - Who.Stack) / FMath::Max<int64>(1, Private.PaidIn));
		}
	}
	Who.Stack = 0;
	Private.Credit = 0;
}

void ABCMinigameSession::Close(EBCMinigamePhase Phase)
{
	if (!HasAuthority() || bReported)
	{
		return;
	}
	bReported = true;
	Shared.Phase = Phase;
	Shared.bOpen = false;
	CloseAt = GetNow() + UBCMinigameSettings::Get().EndSeconds;

	FBCMinigameResult Result;
	Result.Game = Shared.Game;
	Result.bFinished = Phase != EBCMinigamePhase::Broken;
	Result.bSuccess = Phase == EBCMinigamePhase::Won;
	Result.Seconds = static_cast<float>(GetNow() - Shared.StartTime);
	Result.Text = Request.Title;
	int32 Best = INDEX_NONE;
	for (int32 Seat = 0; Seat < Shared.Seats.Num(); ++Seat)
	{
		FBCMinigameSeat& Who = Shared.Seats[Seat];
		if (Who.bEmpty)
		{
			continue;
		}
		const int64 Stack = Who.Stack;
		Settle(Seat, false);
		if (!Who.bComputer)
		{
			FBCMinigamePlayerResult& Player = Result.Players.AddDefaulted_GetRef();
			Player.Player = Who.Player;
			Player.bWon = Who.bWon && Result.bSuccess;
			Player.Score = FMath::Clamp(Who.Score, 0.f, 1.f);
			Player.Money = Privates[Seat].PaidOut - Privates[Seat].PaidIn;
			Result.Money += Player.Money;
			Result.Count += Who.Count;
			if (Best == INDEX_NONE || Who.Score > Shared.Seats[Best].Score)
			{
				Best = Seat;
			}
		}
		// The last picture still shows who had what.
		Who.Stack = Stack;
	}
	Result.Score = Best != INDEX_NONE ? FMath::Clamp(Shared.Seats[Best].Score, 0.f, 1.f) : 0.f;
	for (const FBCMinigamePlayerResult& Player : Gone)
	{
		Result.Players.Add(Player);
		Result.Money += Player.Money;
	}

	OnEnded();
	RaiseEvent(TEXT("BC.Event.Minigame.Finished"), Best, this, GetGameName(), Result.bSuccess ? Result.Score : -1.f);
	for (int32 Seat = 0; Seat < Shared.Seats.Num(); ++Seat)
	{
		if (Shared.Seats[Seat].bEmpty)
		{
			continue;
		}
		Hold(Seat, false);
		if (Privates[Seat].bMadeBody && Shared.Seats[Seat].Body)
		{
			Shared.Seats[Seat].Body->SetLifeSpan(60.f);
		}
	}
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCMinigameSession, Shared, this);
	MarkState();

	const FBCMinigameDone Callback = Done;
	Done.Unbind();
	if (UBCMinigameServiceComponent* Service = UBCMinigameServiceComponent::Find(this))
	{
		Service->OnMinigameFinished().Broadcast(Result);
	}
	Callback.ExecuteIfBound(Result);
}

void ABCMinigameSession::EndPlay(const EEndPlayReason::Type Reason)
{
	if (HasAuthority() && IsPlaying())
	{
		if (Reason == EEndPlayReason::Destroyed)
		{
			Break();
		}
		else
		{
			// The world is closing: only the money matters.
			for (int32 Seat = 0; Seat < Shared.Seats.Num(); ++Seat)
			{
				Settle(Seat, true);
			}
			OnEnded();
			bReported = true;
		}
	}
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------- running

void ABCMinigameSession::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ArrangeChairs();
	if (HasAuthority())
	{
		if (IsPlaying())
		{
			CheckIn -= DeltaSeconds;
			if (CheckIn <= 0.f)
			{
				CheckIn = 0.25f;
				CheckPlayers();
			}
		}
		if (IsPlaying())
		{
			ServerTick(FMath::Min(DeltaSeconds, 0.1f));
			if (IsPlaying() && Shared.Deadline > 0.0 && GetNow() > Shared.Deadline)
			{
				OnDeadline();
			}
			// Properties are compared before they are sent, so this only costs something while a game is on.
			MARK_PROPERTY_DIRTY_FROM_NAME(ABCMinigameSession, Shared, this);
			MarkState();
		}
		else if (CloseAt > 0.0 && GetNow() > CloseAt)
		{
			Destroy();
			return;
		}
	}
	if (!IsNetMode(NM_DedicatedServer) && Shared.Phase != EBCMinigamePhase::Setup)
	{
		CosmeticTick(DeltaSeconds);
	}
}

void ABCMinigameSession::CheckPlayers()
{
	if (bHasTarget && !IsValid(Request.Target))
	{
		UE_LOG(LogBC, Display, TEXT("Minigame: taken away: the thing it was played at is gone."));
		Break();
		return;
	}
	const float Radius = UBCMinigameSettings::Get().LeaveRadius;
	for (int32 Seat = 0; Seat < Shared.Seats.Num() && IsPlaying(); ++Seat)
	{
		const FBCMinigameSeat& Who = Shared.Seats[Seat];
		if (Who.bEmpty || Who.bComputer)
		{
			continue;
		}
		const APawn* Pawn = GetSeatPawn(Seat);
		const IBCCombatantInterface* Body = IBCCombatantInterface::Get(Pawn);
		const bool bHurt = Body && Body->GetCondition() != EBCCondition::Able;
		const bool bFar = Pawn && GetHold() != EBCMinigameHold::Free && FVector::DistSquared(Pawn->GetActorLocation(), GetActorLocation()) > FMath::Square(Radius);
		const IBCLawPlayerInterface* File = IBCLawPlayerInterface::Get(Who.Player);
		const bool bArrested = File && File->GetCustodyState() != EBCCustody::Free;
		if (!Pawn || bHurt || bFar || bArrested)
		{
			if (APlayerState* Player = Who.Player)
			{
				Leave(Player);
			}
			else
			{
				// The player state is gone already. The money is in the record of that player.
				OnLeft(Seat);
				EmptySeat(Seat);
				if (CountSeats(true) == 0)
				{
					Close(EBCMinigamePhase::Broken);
				}
			}
		}
	}
}

bool ABCMinigameSession::AllowRequest(int32 Seat, bool bStick)
{
	FPrivate& Private = Privates[Seat];
	const int32 Window = FMath::FloorToInt32(GetNow());
	if (Private.Window != Window)
	{
		Private.Window = Window;
		Private.Requests = 0;
		Private.Sticks = 0;
	}
	return bStick ? ++Private.Sticks <= 40 : ++Private.Requests <= UBCMinigameSettings::Get().MaxRequestsPerSecond;
}

void ABCMinigameSession::ReceiveAct(APlayerState* Player, const FBCMinigameAct& Act)
{
	const int32 Seat = FindSeat(Player);
	if (HasAuthority() && IsPlaying() && Seat != INDEX_NONE && FMath::IsFinite(Act.Value) && FMath::IsFinite(Act.Time) && AllowRequest(Seat, false))
	{
		HandleAct(Seat, Act);
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCMinigameSession, Shared, this);
		MarkState();
	}
}

void ABCMinigameSession::ReceiveStick(APlayerState* Player, const FBCMinigameStick& Stick)
{
	const int32 Seat = FindSeat(Player);
	if (HasAuthority() && IsPlaying() && Seat != INDEX_NONE && AllowRequest(Seat, true))
	{
		HandleStick(Seat, Stick);
	}
}

// ---------------------------------------------------------------- helpers

void ABCMinigameSession::Say(const FString& Text)
{
	Shared.Notice = Text;
	++Shared.NoticeSerial;
}

void ABCMinigameSession::Tell(int32 Seat, uint8 Kind, const TArray<uint8>& Data)
{
	if (Shared.Seats.IsValidIndex(Seat))
	{
		if (UBCMinigamePlayerComponent* Component = UBCMinigamePlayerComponent::Find(Shared.Seats[Seat].Player))
		{
			Component->SetSecret(Kind, Data);
		}
	}
}

void ABCMinigameSession::MakeNoise(int32 Seat, float Metres)
{
	APawn* Pawn = GetSeatPawn(Seat);
	const float Heard = Metres * GetMod(Seat, TEXT("noise"));
	RaiseEvent(TEXT("BC.Event.Minigame.Noise"), Seat, this, NAME_None, Heard);
	if (IBCAIService* People = IBCAIService::Get(this))
	{
		FBCAIStimulus Stimulus;
		Stimulus.Type = EBCAIStimulus::Noise;
		Stimulus.Position = GetActorLocation();
		Stimulus.Radius = Heard * 100.f;
		Stimulus.Severity = 0.4f;
		Stimulus.Source = Pawn;
		People->ReportStimulus(Stimulus);
	}
}

void ABCMinigameSession::RaiseEvent(const TCHAR* Tag, int32 Seat, AActor* EventTarget, FName Name, float Amount) const
{
	const FGameplayTag Id = FGameplayTag::RequestGameplayTag(Tag, false);
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	if (Events && Id.IsValid())
	{
		APawn* Pawn = GetSeatPawn(Seat);
		Events->Broadcast(Id, Pawn, EventTarget, Pawn ? Pawn->GetActorLocation() : GetActorLocation(), Name, Amount);
	}
}

double ABCMinigameSession::FairTime(const FBCMinigameAct& Act) const
{
	const double Now = GetNow();
	return FMath::Clamp(Act.Time, Now - UBCMinigameSettings::Get().MaxLagAllowance, Now);
}

float ABCMinigameSession::GetPing(int32 Seat) const
{
	const APlayerState* Player = Shared.Seats.IsValidIndex(Seat) ? Shared.Seats[Seat].Player.Get() : nullptr;
	return Player ? FMath::Clamp(Player->GetPingInMilliseconds() * 0.001f, 0.f, 0.5f) : 0.f;
}

void ABCMinigameSession::Forfeit(int32 Seat)
{
	if (Shared.BuyIn <= 0)
	{
		return;
	}
	const int32 Heir = Shared.Seats.IndexOfByPredicate([this, Seat](const FBCMinigameSeat& Other) { return !Other.bEmpty && &Other != &Shared.Seats[Seat]; });
	if (Heir != INDEX_NONE)
	{
		Shared.Seats[Heir].Stack += Shared.Seats[Seat].Stack;
	}
	Shared.Seats[Seat].Stack = 0;
}

void ABCMinigameSession::TakeAll(int32 Winner)
{
	for (int32 Seat = 0; Seat < Shared.Seats.Num(); ++Seat)
	{
		if (Seat != Winner && Shared.Seats[Seat].Stack > 0)
		{
			Shared.Seats[Winner].Stack += Shared.Seats[Seat].Stack;
			Shared.Seats[Seat].Stack = 0;
		}
	}
}

int32 ABCMinigameSession::CountSeats(bool bPlayers) const
{
	int32 Count = 0;
	for (const FBCMinigameSeat& Seat : Shared.Seats)
	{
		Count += !Seat.bEmpty && Seat.bComputer != bPlayers ? 1 : 0;
	}
	return Count;
}

float ABCMinigameSession::GetOpponentSkill(int32 Seat) const
{
	return Privates.IsValidIndex(Seat) ? Privates[Seat].Skill : 0.5f;
}

int32 ABCMinigameSession::FirstPlayer() const
{
	return Shared.Seats.IndexOfByPredicate([](const FBCMinigameSeat& Seat) { return !Seat.bEmpty && !Seat.bComputer; });
}

UStaticMeshComponent* ABCMinigameSession::Piece(FName Key, const TCHAR* Model, const TCHAR* Part, const FVector& Size, const FLinearColor& Colour)
{
	if (const TObjectPtr<UStaticMeshComponent>* Found = Pieces.Find(Key))
	{
		(*Found)->SetVisibility(true, true);
		return Found->Get();
	}

	const FName ModelName(Model);
	if (!Models.Contains(ModelName))
	{
		FString Area(TEXT("minigames"));
		FString Name(Model);
		Name.Split(TEXT("/"), &Area, &Name);
		const FSoftObjectPath Path = UBCModelAsset::MakePath(Area, Name);
		Models.Add(ModelName, FPackageName::DoesPackageExist(Path.GetLongPackageName()) ? Cast<UBCModelAsset>(Path.TryLoad()) : nullptr);
	}
	const UBCModelAsset* Asset = Models.FindRef(ModelName);
	const bool bWhole = Part[0] == 0;
	const FBCModelPart* Found = Asset && !bWhole ? Asset->FindPart(FName(Part)) : nullptr;
	if (Asset && bWhole)
	{
		Found = Asset->Parts.FindByPredicate([](const FBCModelPart& Other) { return Other.Mesh != nullptr; });
	}

	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this);
	Component->SetupAttachment(Root);
	Component->SetMobility(EComponentMobility::Movable);
	Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Component->SetCanEverAffectNavigation(false);
	if (Found && Found->Mesh)
	{
		Component->SetStaticMesh(Found->Mesh);
		Component->RegisterComponent();
		// The rest hangs on the first piece, where it belongs relative to it.
		const FTransform Base = Asset->GetPartTransform(Found->Name);
		for (int32 Index = 0; bWhole && Index < Asset->Parts.Num(); ++Index)
		{
			const FBCModelPart& Other = Asset->Parts[Index];
			if (Other.Mesh && Other.Name != Found->Name)
			{
				UStaticMeshComponent* More = NewObject<UStaticMeshComponent>(this);
				More->SetupAttachment(Component);
				More->SetMobility(EComponentMobility::Movable);
				More->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				More->SetCanEverAffectNavigation(false);
				More->SetStaticMesh(Other.Mesh);
				More->SetRelativeTransform(Asset->GetPartTransform(Other.Name).GetRelativeTransform(Base));
				More->RegisterComponent();
			}
		}
	}
	else
	{
		Component->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Component->SetRelativeScale3D(Size / 100.0);
		Component->RegisterComponent();
		if (UMaterialInstanceDynamic* Material = Component->CreateDynamicMaterialInstance(0))
		{
			Material->SetVectorParameterValue(TEXT("Color"), Colour);
		}
	}
	Pieces.Add(Key, Component);
	return Component;
}

void ABCMinigameSession::HidePieces(const TCHAR* Prefix)
{
	for (const TPair<FName, TObjectPtr<UStaticMeshComponent>>& Pair : Pieces)
	{
		if (Pair.Value && Pair.Key.ToString().StartsWith(Prefix))
		{
			Pair.Value->SetVisibility(false, true);
		}
	}
}

UBCMinigameSynth* ABCMinigameSession::GetSynth()
{
	if (!Synth && !IsNetMode(NM_DedicatedServer))
	{
		Synth = NewObject<UBCMinigameSynth>(this);
		Synth->SetupAttachment(Root);
		Synth->RegisterComponent();
		Synth->Start();
	}
	return Synth;
}

UBCMinigamePlayerComponent* ABCMinigameSession::GetLocalPlayer() const
{
	const UWorld* World = GetWorld();
	const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	if (!Player || !Player->IsLocalController() || FindSeat(Player->PlayerState) == INDEX_NONE)
	{
		return nullptr;
	}
	return Player->FindComponentByClass<UBCMinigamePlayerComponent>();
}

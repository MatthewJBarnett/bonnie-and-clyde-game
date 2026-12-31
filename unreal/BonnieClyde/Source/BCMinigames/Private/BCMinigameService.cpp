#include "BCMinigameService.h"

#include "BCArmWrestleGame.h"
#include "BCCoordinates.h"
#include "BCDataSubsystem.h"
#include "BCDevelopGame.h"
#include "BCDiceGame.h"
#include "BCFeelGame.h"
#include "BCFilmComponent.h"
#include "BCFishingGame.h"
#include "BCGalleryGame.h"
#include "BCGameFramework.h"
#include "BCHotWireGame.h"
#include "BCMinigamePlayerComponent.h"
#include "BCMinigameSession.h"
#include "BCMinigameSettings.h"
#include "BCPhotoGame.h"
#include "BCPoemGame.h"
#include "BCPokerGame.h"
#include "BCRaceGame.h"
#include "BCSaxGame.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCVehiclesInterface.h"

namespace
{
	struct FGameName
	{
		const TCHAR* Name;
		EBCMinigame Game;
	};

	/** Names in missions.json. */
	const FGameName GameNames[] = {
		{ TEXT("safecrack"), EBCMinigame::SafeCrack },
		{ TEXT("lockpick"), EBCMinigame::LockPick },
		{ TEXT("hotwire"), EBCMinigame::HotWire },
		{ TEXT("poker"), EBCMinigame::Poker },
		{ TEXT("dice"), EBCMinigame::Dice },
		{ TEXT("arm_wrestle"), EBCMinigame::ArmWrestle },
		{ TEXT("race"), EBCMinigame::Race },
		{ TEXT("shooting_gallery"), EBCMinigame::ShootingGallery },
		{ TEXT("fishing"), EBCMinigame::Fishing },
		{ TEXT("photo"), EBCMinigame::Photo },
		{ TEXT("sax"), EBCMinigame::Sax },
		{ TEXT("poem"), EBCMinigame::Poem },
	};

	/** For the test of the wires only. */
	const bool bHotWireGame = false;

	bool IsTable(EBCMinigame Game)
	{
		return Game == EBCMinigame::Poker || Game == EBCMinigame::Dice || Game == EBCMinigame::ArmWrestle;
	}

	void AddNamed(const FString& Text, FBCMinigameRequest& Request)
	{
		FBCMinigameOpponent& Opponent = Request.Opponents.AddDefaulted_GetRef();
		Opponent.Id = FName(*Text.ToLower().Replace(TEXT(" "), TEXT("_")).Replace(TEXT("."), TEXT("")));
		// Ids are written in small letters, names are not.
		Opponent.Name = Text.Equals(Text.ToLower(), ESearchCase::CaseSensitive) ? FString() : Text;
	}
}

UBCMinigameServiceComponent::UBCMinigameServiceComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.2f;
	// Nothing in it is sent; replicating it is what creates it on the clients.
	SetIsReplicatedByDefault(true);
}

UBCMinigameServiceComponent* UBCMinigameServiceComponent::Find(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	return State ? State->FindComponentByClass<UBCMinigameServiceComponent>() : nullptr;
}

void UBCMinigameServiceComponent::BeginPlay()
{
	Super::BeginPlay();
	LoadSpots();
	if (UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this))
	{
		Things->RegisterProvider(this);
	}
}

void UBCMinigameServiceComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this))
	{
		Things->UnregisterProvider(this);
	}
	Super::EndPlay(Reason);
}

void UBCMinigameServiceComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Controller = It->Get();
		if (Controller && Controller->PlayerState && !Controller->FindComponentByClass<UBCMinigamePlayerComponent>())
		{
			UBCMinigamePlayerComponent* Component = NewObject<UBCMinigamePlayerComponent>(Controller, TEXT("Minigames"));
			Component->SetIsReplicated(true);
			Controller->AddInstanceComponent(Component);
			Component->RegisterComponent();
		}
	}
	if (UBCMinigameSettings::Get().bAutoHotWire)
	{
		WatchCars();
	}
}

void UBCMinigameServiceComponent::WatchCars()
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Controller = It->Get();
		APlayerState* Player = Controller ? Controller->PlayerState.Get() : nullptr;
		APawn* Person = UBCMinigamePlayerComponent::GetPerson(Player);
		const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person);
		if (!Body)
		{
			continue;
		}
		// The seat may be known to the car only.
		AActor* Car = Body->GetSeat().Vehicle ? Body->GetSeat().Vehicle.Get() : Person->GetAttachParentActor();
		const IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Car);
		if (!Vehicle || Vehicle->GetOccupant(0) != Person || Vehicle->GetSeatPhase(0) != EBCSeatPhase::HotWiring)
		{
			Wired.Remove(Person);
			continue;
		}
		if (Wired.FindRef(Person).Get() == Car || FindSessionOf(Player))
		{
			continue;
		}
		Wired.Add(Person, Car);
		FBCVehicleReadout Readout;
		Vehicle->GetReadout(Readout);
		FBCMinigameRequest Request;
		Request.Game = EBCMinigame::HotWire;
		Request.Players.Add(Person);
		Request.Target = Car;
		Request.Label = Readout.Name;
		Request.Difficulty = Readout.Engine == TEXT("eight") || Readout.Engine == TEXT("twin") ? 3 : Readout.bLocked ? 2 : 1;
		StartMinigame(Request, FBCMinigameDone());
	}
}

// ---------------------------------------------------------------- sessions

UClass* UBCMinigameServiceComponent::GetSessionClass(EBCMinigame Game)
{
	switch (Game)
	{
	case EBCMinigame::SafeCrack:
	case EBCMinigame::LockPick:
		return ABCFeelGame::StaticClass();
	case EBCMinigame::HotWire:
		return ABCHotWireGame::StaticClass();
	case EBCMinigame::Poker:
		return ABCPokerGame::StaticClass();
	case EBCMinigame::Dice:
		return ABCDiceGame::StaticClass();
	case EBCMinigame::ArmWrestle:
		return ABCArmWrestleGame::StaticClass();
	case EBCMinigame::Race:
		return ABCRaceGame::StaticClass();
	case EBCMinigame::ShootingGallery:
		return ABCGalleryGame::StaticClass();
	case EBCMinigame::Fishing:
		return ABCFishingGame::StaticClass();
	case EBCMinigame::Photo:
		return ABCPhotoGame::StaticClass();
	case EBCMinigame::Sax:
		return ABCSaxGame::StaticClass();
	case EBCMinigame::Poem:
		return ABCPoemGame::StaticClass();
	case EBCMinigame::Develop:
		return ABCDevelopGame::StaticClass();
	default:
		return nullptr;
	}
}

AActor* UBCMinigameServiceComponent::StartMinigame(const FBCMinigameRequest& Asked, FBCMinigameDone Done)
{
	FBCMinigameRequest Request = Asked;
	UWorld* World = GetWorld();
	UClass* Class = GetSessionClass(Request.Game);
	APawn* Leader = nullptr;
	for (APawn* Pawn : Request.Players)
	{
		Leader = Leader ? Leader : Pawn;
	}
	if (!World || !GetOwner()->HasAuthority() || !Class || !Leader)
	{
		return nullptr;
	}

	const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Leader);
	if (Request.Game == EBCMinigame::HotWire && !Request.Target && Body && Body->GetSeat().Vehicle)
	{
		// The car they are sitting in.
		Request.Target = Body->GetSeat().Vehicle;
	}
	if (Request.Game == EBCMinigame::HotWire && !bHotWireGame)
	{
		// Nobody understood the wires. Whoever asks for them, a job or a car, gets a running engine at once and no screen.
		if (IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Request.Target.Get()))
		{
			Car->FinishHotWire(Leader, true);
		}
		FBCMinigameResult Easy;
		Easy.Game = EBCMinigame::HotWire;
		Easy.bFinished = true;
		Easy.bSuccess = true;
		Easy.Score = 1.f;
		Done.ExecuteIfBound(Easy);
		return nullptr;
	}

	FTransform Place = Request.Transform;
	if (!Request.bPlaced)
	{
		const FVector Feet = Leader->GetActorLocation() - FVector(0.0, 0.0, Leader->GetDefaultHalfHeight());
		const FRotator Facing(0.f, Leader->GetActorRotation().Yaw, 0.f);
		if (IsTable(Request.Game))
		{
			Place = FTransform(Facing, Feet + Facing.Vector() * 115.0);
		}
		else if (Request.Target && Request.Game != EBCMinigame::Photo && Request.Game != EBCMinigame::Race)
		{
			Place = FTransform(Request.Target->GetActorRotation(), Request.Target->GetActorLocation());
		}
		else
		{
			Place = FTransform(Facing, Feet);
		}
	}
	Place.SetScale3D(FVector::OneVector);

	for (APawn* Pawn : Request.Players)
	{
		if (APlayerState* Player = UBCMinigamePlayerComponent::GetPlayerOf(Pawn))
		{
			if (ABCMinigameSession* Old = Cast<ABCMinigameSession>(FindSessionOf(Player)))
			{
				Old->Leave(Player);
			}
		}
	}

	ABCMinigameSession* Session = World->SpawnActorDeferred<ABCMinigameSession>(Class, Place, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Session)
	{
		return nullptr;
	}
	Session->FinishSpawning(Place);
	if (!Session->Open(Request, Done))
	{
		Session->Destroy();
		return nullptr;
	}
	return Session;
}

void UBCMinigameServiceComponent::CancelMinigame(AActor* Session)
{
	if (ABCMinigameSession* Game = Cast<ABCMinigameSession>(Session))
	{
		Game->Break();
	}
}

AActor* UBCMinigameServiceComponent::FindSessionOf(const APlayerState* Player) const
{
	for (TActorIterator<ABCMinigameSession> It(GetWorld()); It; ++It)
	{
		if (It->IsPlaying() && It->FindSeat(Player) != INDEX_NONE)
		{
			return *It;
		}
	}
	return nullptr;
}

bool UBCMinigameServiceComponent::ReadOptions(const FString& Game, const TSharedPtr<FJsonObject>& Options, FBCMinigameRequest& InOut) const
{
	InOut.Game = EBCMinigame::None;
	for (const FGameName& Known : GameNames)
	{
		if (Game == Known.Name)
		{
			InOut.Game = Known.Game;
		}
	}
	if (InOut.Game == EBCMinigame::None)
	{
		UE_LOG(LogBCMinigames, Warning, TEXT("No minigame called %s"), *Game);
		return false;
	}
	if (!Options.IsValid())
	{
		return true;
	}

	double Number = 0.0;
	FString Text;
	bool bFlag = false;
	const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
	if (Options->TryGetNumberField(TEXT("difficulty"), Number))
	{
		InOut.Difficulty = FMath::RoundToInt32(Number);
	}
	if (Options->TryGetNumberField(TEXT("time"), Number) || Options->TryGetNumberField(TEXT("timeLimit"), Number))
	{
		InOut.TimeLimit = static_cast<float>(Number);
	}
	if (Options->TryGetNumberField(TEXT("stake"), Number))
	{
		InOut.Stake = FMath::Max<int64>(0, FMath::RoundToInt64(Number * 100.0));
	}
	if (Options->TryGetNumberField(TEXT("hands"), Number) || Options->TryGetNumberField(TEXT("rounds"), Number))
	{
		InOut.Rounds = FMath::RoundToInt32(Number);
	}
	if (Options->TryGetNumberField(TEXT("edge"), Number))
	{
		InOut.Edge = static_cast<float>(FMath::Clamp(Number, 0.0, 1.0));
	}
	if (Options->TryGetNumberField(TEXT("count"), Number))
	{
		InOut.Count = FMath::RoundToInt32(Number);
	}
	if (Options->TryGetNumberField(TEXT("tempo"), Number))
	{
		InOut.Tempo = static_cast<float>(Number);
	}
	if (Options->TryGetNumberField(TEXT("laps"), Number))
	{
		InOut.Laps = FMath::RoundToInt32(Number);
	}
	if (Options->TryGetStringField(TEXT("label"), Text))
	{
		InOut.Label = Text;
	}
	if (Options->TryGetStringField(TEXT("title"), Text))
	{
		InOut.Title = Text;
	}
	if (Options->TryGetStringField(TEXT("weapon"), Text))
	{
		InOut.Item = FName(*Text);
	}
	if (Options->TryGetStringField(TEXT("target"), Text))
	{
		InOut.bToTheEnd = Text == TEXT("bust");
	}
	if (Options->TryGetBoolField(TEXT("scramble"), bFlag))
	{
		InOut.bScramble = bFlag;
	}
	for (const TCHAR* Field : { TEXT("song"), TEXT("theme"), TEXT("targets"), TEXT("species"), TEXT("mode"), TEXT("subject") })
	{
		if (Options->TryGetStringField(Field, Text))
		{
			InOut.Variant = FName(*Text);
		}
	}
	if (Options->TryGetStringField(TEXT("text"), Text))
	{
		// A sentence to copy: a few words at a time.
		TArray<FString> Words;
		Text.ParseIntoArray(Words, TEXT(" "));
		for (int32 First = 0; First < Words.Num(); First += 4)
		{
			FString Line = Words[First];
			for (int32 Index = First + 1; Index < FMath::Min(First + 4, Words.Num()); ++Index)
			{
				Line += TEXT(" ") + Words[Index];
			}
			InOut.Lines.Add(Line);
		}
	}
	if (Options->TryGetArrayField(TEXT("lines"), List))
	{
		for (const TSharedPtr<FJsonValue>& Value : *List)
		{
			InOut.Lines.Add(Value->AsString());
		}
	}
	else if (Options->TryGetNumberField(TEXT("lines"), Number))
	{
		InOut.Count = FMath::RoundToInt32(Number);
	}

	if (Options->TryGetStringField(TEXT("opponent"), Text))
	{
		AddNamed(Text, InOut);
	}
	if (Options->TryGetArrayField(TEXT("opponents"), List))
	{
		for (const TSharedPtr<FJsonValue>& Value : *List)
		{
			AddNamed(Value->AsString(), InOut);
		}
	}
	else if (Options->TryGetNumberField(TEXT("opponents"), Number))
	{
		static const TCHAR* const Strangers[] = { TEXT("Pete Lomax"), TEXT("Oswald Finney"), TEXT("Early Buckner"), TEXT("Tom Sayles"), TEXT("Virgil Pratt") };
		for (int32 Index = InOut.Opponents.Num(); Index < FMath::Min(FMath::RoundToInt32(Number), 5); ++Index)
		{
			AddNamed(Strangers[Index], InOut);
		}
	}
	if (IsTable(InOut.Game) && InOut.Opponents.IsEmpty())
	{
		AddNamed(TEXT("Pete Lomax"), InOut);
	}
	if (InOut.Game == EBCMinigame::Poker && InOut.Rounds == 0 && !InOut.bToTheEnd)
	{
		InOut.Rounds = 5;
	}
	if (InOut.Game == EBCMinigame::Fishing && InOut.Count == 0)
	{
		InOut.Count = 1;
	}
	return true;
}

// ---------------------------------------------------------------- places

void UBCMinigameServiceComponent::LoadSpots()
{
	UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	if (!Data)
	{
		return;
	}
	for (const TSharedPtr<FJsonValue>& Value : Data->GetBucket(TEXT("minigames")))
	{
		const TSharedPtr<FJsonObject>* Entry = nullptr;
		FString Text;
		if (!Value.IsValid() || !Value->TryGetObject(Entry) || !(*Entry)->TryGetStringField(TEXT("kind"), Text) || Text != TEXT("spot"))
		{
			continue;
		}
		const FBCLocation* Location = Data->FindLocation(FName(*(*Entry)->GetStringField(TEXT("loc"))));
		if (!Location)
		{
			continue;
		}
		double Dx = 0.0;
		double Dz = 0.0;
		double Yaw = 0.0;
		double Number = 0.0;
		(*Entry)->TryGetNumberField(TEXT("dx"), Dx);
		(*Entry)->TryGetNumberField(TEXT("dz"), Dz);
		(*Entry)->TryGetNumberField(TEXT("yaw"), Yaw);

		FBCMinigameSpot Spot;
		Spot.Id = FName(*(*Entry)->GetStringField(TEXT("id")));
		Spot.Prompt = (*Entry)->GetStringField(TEXT("prompt"));
		Spot.Transform = FTransform(FRotator(0.f, static_cast<float>(BCCoordinates::YawFromData(FMath::DegreesToRadians(Yaw))), 0.f), Location->Position + BCCoordinates::FromData(Dx, Dz));
		Spot.bExactHeight = false;
		if ((*Entry)->TryGetNumberField(TEXT("radius"), Number))
		{
			Spot.Radius = static_cast<float>(Number * 100.0);
		}
		if ((*Entry)->TryGetNumberField(TEXT("open"), Number))
		{
			Spot.OpenHour = static_cast<float>(Number);
		}
		if ((*Entry)->TryGetNumberField(TEXT("close"), Number))
		{
			Spot.CloseHour = static_cast<float>(Number);
		}
		const TSharedPtr<FJsonObject>* Options = nullptr;
		(*Entry)->TryGetObjectField(TEXT("opts"), Options);
		if (!ReadOptions((*Entry)->GetStringField(TEXT("game")), Options ? *Options : TSharedPtr<FJsonObject>(), Spot.Request))
		{
			continue;
		}
		Spot.Request.bCredit = false;
		Spot.Request.Rounds = 0;
		if (Spot.Request.Game == EBCMinigame::Fishing)
		{
			// For its own sake, until they have had enough.
			Spot.Request.Count = 0;
		}
		if (Spot.Request.Label.IsEmpty())
		{
			Spot.Request.Label = Location->Name;
		}
		FString Look;
		if ((*Entry)->TryGetStringField(TEXT("look"), Look))
		{
			for (FBCMinigameOpponent& Opponent : Spot.Request.Opponents)
			{
				Opponent.Look = FName(*Look);
			}
		}
		// Gates of a race, relative to the place.
		const TArray<TSharedPtr<FJsonValue>>* Points = nullptr;
		if ((*Entry)->TryGetArrayField(TEXT("points"), Points))
		{
			for (const TSharedPtr<FJsonValue>& Point : *Points)
			{
				const TArray<TSharedPtr<FJsonValue>>& Pair = Point->AsArray();
				if (Pair.Num() == 2)
				{
					Spot.Request.Points.Add(Location->Position + BCCoordinates::FromData(Pair[0]->AsNumber(), Pair[1]->AsNumber()));
				}
			}
		}
		if ((*Entry)->TryGetArrayField(TEXT("rivals"), Points))
		{
			for (const TSharedPtr<FJsonValue>& Model : *Points)
			{
				Spot.Request.Rivals.Add(FName(*Model->AsString()));
			}
		}
		RegisterSpot(Spot);
	}
}

void UBCMinigameServiceComponent::RegisterSpot(const FBCMinigameSpot& Spot)
{
	if (!Spot.Id.IsNone())
	{
		Spots.Add(Spot.Id, Spot);
	}
}

void UBCMinigameServiceComponent::UnregisterSpot(FName Id)
{
	Spots.Remove(Id);
}

const FBCMinigameSpot* UBCMinigameServiceComponent::FindSpot(const FVector& Position) const
{
	const ABCGameState* State = Cast<ABCGameState>(GetOwner());
	const float Hour = State ? State->Hour : 12.f;
	const FBCMinigameSpot* Best = nullptr;
	double BestDistance = 0.0;
	for (const TPair<FName, FBCMinigameSpot>& Pair : Spots)
	{
		const FBCMinigameSpot& Spot = Pair.Value;
		const FVector Offset = Position - Spot.Transform.GetLocation();
		const double Distance = Offset.SizeSquared2D();
		if (Distance > FMath::Square(Spot.Radius) || (Spot.bExactHeight && FMath::Abs(Offset.Z) > 220.0) || (Best && Distance >= BestDistance))
		{
			continue;
		}
		const bool bAlways = FMath::IsNearlyEqual(Spot.OpenHour, Spot.CloseHour);
		const bool bOpen = bAlways || (Spot.OpenHour < Spot.CloseHour ? Hour >= Spot.OpenHour && Hour < Spot.CloseHour : Hour >= Spot.OpenHour || Hour < Spot.CloseHour);
		if (bOpen)
		{
			Best = &Spot;
			BestDistance = Distance;
		}
	}
	return Best;
}

void UBCMinigameServiceComponent::StartSpot(APlayerState* Player, FName SpotId)
{
	APawn* Person = UBCMinigamePlayerComponent::GetPerson(Player);
	const FBCMinigameSpot* Spot = Person ? FindSpot(Person->GetActorLocation()) : nullptr;
	if (!Spot || Spot->Id != SpotId)
	{
		return;
	}
	if (ABCMinigameSession* Session = FindTableSession(Spot->Request.Game, Spot->Transform.GetLocation()))
	{
		// The table is taken: sit down there instead.
		Session->Join(Player);
		return;
	}
	const ABCPlayerState* Purse = Cast<ABCPlayerState>(Player);
	FBCMinigameRequest Request = Spot->Request;
	if (Request.Stake > 0 && (!Purse || Purse->Money < Request.Stake))
	{
		return;
	}
	Request.Players = { Person };
	Request.Transform = Spot->Transform;
	Request.bPlaced = IsTable(Request.Game) || Request.Game == EBCMinigame::ShootingGallery;
	Request.bNeedsFurniture = !Spot->bExactHeight;
	if (!Spot->bExactHeight)
	{
		FVector Place = Request.Transform.GetLocation();
		Place.Z = Person->GetActorLocation().Z - Person->GetDefaultHalfHeight();
		Request.Transform.SetLocation(Place);
	}
	Request.Opponents.RemoveAll([this](const FBCMinigameOpponent& Opponent) { return IsBroke(Opponent.Id); });
	if (IsTable(Request.Game) && Request.Opponents.IsEmpty() && Request.Game != EBCMinigame::Dice)
	{
		return;
	}
	StartMinigame(Request, FBCMinigameDone());
}

ABCMinigameSession* UBCMinigameServiceComponent::FindTableSession(EBCMinigame Game, const FVector& Middle) const
{
	for (TActorIterator<ABCMinigameSession> It(GetWorld()); It; ++It)
	{
		const FVector Offset = It->GetActorLocation() - Middle;
		if (It->Shared.Game == Game && It->IsPlaying() && Offset.SizeSquared2D() < FMath::Square(220.0) && FMath::Abs(Offset.Z) < 200.0)
		{
			return *It;
		}
	}
	return nullptr;
}

const FBCMark* UBCMinigameServiceComponent::FindTable(const FBCInteractTarget& Target, int64& OutStake) const
{
	const UBCInteractionServiceBase* Things = Target.Fixture != 0 ? UBCInteractionServiceBase::Get(this) : nullptr;
	const FBCMark* Mark = Things ? Things->FindMark(Target.Fixture) : nullptr;
	if (!Mark || Mark->Kind != TEXT("poker"))
	{
		return nullptr;
	}
	// What is played for depends on the house.
	const FBCPlace* Place = Things->FindPlaceAt(Mark->Location, 50.f);
	OutStake = Place && Place->Use == TEXT("hotel") ? 5000 : Place && Place->Use == TEXT("speakeasy") ? 2000 : 1000;
	return Mark;
}

void UBCMinigameServiceComponent::AddOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const
{
	int64 Stake = 0;
	const FBCMark* Mark = FindTable(Target, Stake);
	if (!Mark)
	{
		return;
	}
	const ABCPlayerState* Purse = Cast<ABCPlayerState>(UBCMinigamePlayerComponent::GetPlayerOf(By));
	FBCInteractOption& Option = Out.AddDefaulted_GetRef();
	Option.Action = TEXT("minigame.sit");
	Option.Label = FText::FromString(FString::Printf(TEXT("Play cards, $%lld"), Stake / 100));
	Option.Range = 260.f;
	if (!Purse || Purse->Money < Stake)
	{
		Option.Refusal = FText::FromString(TEXT("Not enough money to sit down"));
	}
}

bool UBCMinigameServiceComponent::RunAction(const FBCInteractTarget& Target, APawn* By, FName Action, int32 Payload, FText& OutMessage, bool& bOutWorked)
{
	int64 Stake = 0;
	const FBCMark* Mark = Action == TEXT("minigame.sit") ? FindTable(Target, Stake) : nullptr;
	if (!Mark)
	{
		return false;
	}
	bOutWorked = false;
	APlayerState* Player = UBCMinigamePlayerComponent::GetPlayerOf(By);
	if (!Player || FindSessionOf(Player))
	{
		return true;
	}
	// The mark is where somebody stands who looks at the table; its middle is 1.15 m ahead (world_buildings_furnish.py, r_casino).
	const FRotator Facing(0.f, Mark->Yaw, 0.f);
	const FVector Middle = Mark->Location + Facing.Vector() * 115.0;
	if (ABCMinigameSession* Session = FindTableSession(EBCMinigame::Poker, Middle))
	{
		bOutWorked = Session->Join(Player);
		OutMessage = bOutWorked ? FText::GetEmpty() : FText::FromString(TEXT("No chair free"));
		return true;
	}
	static const TCHAR* const Regulars[] = { TEXT("Gus Harlan"), TEXT("Doc Pettit"), TEXT("Sam Dell"), TEXT("Whit Corley"), TEXT("Barney Rusk"), TEXT("Lyle Easter"), TEXT("Mose Tarver"), TEXT("Cy Bannon"), TEXT("Archie Voss") };
	FBCMinigameRequest Request;
	Request.Game = EBCMinigame::Poker;
	Request.Players.Add(By);
	Request.Transform = FTransform(Facing, Middle);
	Request.bPlaced = true;
	Request.bNeedsFurniture = false;
	Request.Chairs = 5;
	Request.Stake = Stake;
	Request.bCredit = false;
	Request.Difficulty = Stake >= 5000 ? 4 : Stake >= 2000 ? 3 : 2;
	Request.Edge = Stake >= 5000 ? 0.1f : 0.f;
	for (int32 Index = 0; Index < 9 && Request.Opponents.Num() < 3; ++Index)
	{
		FBCMinigameOpponent Opponent;
		Opponent.Name = Regulars[(Target.Fixture + Index) % 9u];
		Opponent.Id = FName(*Opponent.Name.ToLower().Replace(TEXT(" "), TEXT("_")));
		Opponent.Look = TEXT("man_town");
		if (!IsBroke(Opponent.Id))
		{
			Request.Opponents.Add(Opponent);
		}
	}
	bOutWorked = !Request.Opponents.IsEmpty() && StartMinigame(Request, FBCMinigameDone()) != nullptr;
	OutMessage = bOutWorked ? FText::GetEmpty() : FText::FromString(TEXT("Nobody here has money left to lose"));
	return true;
}

void UBCMinigameServiceComponent::StartAlone(APlayerState* Player, EBCMinigame Game, AActor* Target)
{
	const bool bAllowed = Game == EBCMinigame::Fishing || Game == EBCMinigame::Photo || Game == EBCMinigame::Sax || Game == EBCMinigame::Poem || Game == EBCMinigame::Dice;
	APawn* Person = UBCMinigamePlayerComponent::GetPerson(Player);
	const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person);
	if (!bAllowed || !Body || Body->GetSeat().Vehicle)
	{
		return;
	}
	FBCMinigameRequest Request;
	Request.Game = Game;
	Request.Players.Add(Person);
	Request.Target = Target && FVector::DistSquared(Target->GetActorLocation(), Person->GetActorLocation()) < FMath::Square(6000.0) ? Target : nullptr;
	Request.Difficulty = 1;
	if (Game == EBCMinigame::Photo)
	{
		// For pleasure one needs a camera, and something in it.
		UBCFilmComponent* Film = UBCFilmComponent::Find(this);
		FString Why;
		if (Film && Film->LoadCamera(Cast<ABCPlayerState>(Player), Why) == 0)
		{
			if (UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this))
			{
				Things->Notify(Person, FText::FromString(Why), true);
			}
			return;
		}
		Request.Item = Film ? FName(TEXT("own_film")) : NAME_None;
	}
	StartMinigame(Request, FBCMinigameDone());
}

void UBCMinigameServiceComponent::RequestMinigame(APlayerController* Player, EBCMinigame Game, AActor* Target)
{
	if (UBCMinigamePlayerComponent* Component = Player ? Player->FindComponentByClass<UBCMinigamePlayerComponent>() : nullptr)
	{
		Component->ServerStart(Game, Target);
	}
}

void UBCMinigameServiceComponent::RequestLeave(APlayerController* Player)
{
	if (UBCMinigamePlayerComponent* Component = Player ? Player->FindComponentByClass<UBCMinigamePlayerComponent>() : nullptr)
	{
		Component->ServerLeave();
	}
}

// ---------------------------------------------------------------- opponents' purses

int32 UBCMinigameServiceComponent::GetDay() const
{
	const ABCGameState* State = Cast<ABCGameState>(GetOwner());
	return State ? State->Day : 0;
}

void UBCMinigameServiceComponent::NoteLoss(FName Opponent, float Stakes)
{
	FLoss& Loss = Losses.FindOrAdd(Opponent);
	if (Loss.Day != GetDay())
	{
		Loss = FLoss();
		Loss.Day = GetDay();
	}
	Loss.Stakes += Stakes;
}

bool UBCMinigameServiceComponent::IsBroke(FName Opponent) const
{
	const FLoss* Loss = Losses.Find(Opponent);
	return Loss && Loss->Day == GetDay() && Loss->Stakes >= UBCMinigameSettings::Get().OpponentStakesPerDay;
}

// ---------------------------------------------------------------- money on a table, in the saved game

void UBCMinigameServiceComponent::NoteSettled(const FString& Ticket)
{
	if (!Ticket.IsEmpty())
	{
		Settled.Add(Ticket);
	}
}

FString UBCMinigameServiceComponent::WritePlayerSave(const ABCPlayerState* Player) const
{
	const ABCMinigameSession* Session = Cast<ABCMinigameSession>(FindSessionOf(Player));
	const int32 Seat = Session ? Session->FindSeat(Player) : INDEX_NONE;
	const int64 Cents = Seat != INDEX_NONE ? Session->GetKeep(Seat) : 0;
	// Never empty: an empty answer would leave the last amount in the record.
	return Cents > 0 ? FString::Printf(TEXT("%lld %s"), Cents, *Session->GetTicket(Seat)) : FString(TEXT("0"));
}

void UBCMinigameServiceComponent::ReadPlayerSave(ABCPlayerState* Player, const FString& Text, int32 Version)
{
	FString Amount;
	FString Ticket;
	if (!Player || !GetOwner()->HasAuthority() || !Text.Split(TEXT(" "), &Amount, &Ticket) || Ticket.IsEmpty() || Settled.Contains(Ticket))
	{
		return;
	}
	const int64 Cents = FCString::Atoi64(*Amount);
	if (Cents > 0 && Player->AddMoney(Cents))
	{
		Settled.Add(Ticket);
		if (UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this))
		{
			Things->Notify(UBCMinigamePlayerComponent::GetPerson(Player), FText::FromString(FString::Printf(TEXT("Your $%.2f from the table was kept for you"), Cents / 100.0)), false);
		}
	}
}

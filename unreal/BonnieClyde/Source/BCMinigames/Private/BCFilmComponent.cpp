#include "BCFilmComponent.h"

#include "BCDarkroom.h"
#include "BCDataSubsystem.h"
#include "BCEventSubsystem.h"
#include "BCFilmPlayerComponent.h"
#include "BCFilmPrint.h"
#include "BCGameFramework.h"
#include "BCMinigamePlayerComponent.h"
#include "CollisionQueryParams.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/FileManager.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "Interfaces/BCMinigamesInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"

const TCHAR* const UBCFilmComponent::FilmItem = TEXT("film_exposed");
const TCHAR* const UBCFilmComponent::NegativeItem = TEXT("photo_negatives");
const TCHAR* const UBCFilmComponent::PrintItem = TEXT("photo_print");

namespace
{
	const FName OutfitItem(TEXT("darkroom_outfit"));
	const FName ChemicalsItem(TEXT("darkroom_chemicals"));
	/** Rolls kept in the books. The oldest that nobody can have any more go first, then simply the oldest. */
	constexpr int32 MostRolls = 24;

	float NumberIn(const FJsonObject& Row, const TCHAR* Field, float Default)
	{
		double Value = 0.0;
		return Row.TryGetNumberField(Field, Value) ? static_cast<float>(Value) : Default;
	}

	FString TextIn(const FJsonObject& Row, const TCHAR* Field)
	{
		FString Value;
		Row.TryGetStringField(Field, Value);
		return Value;
	}

	FString Join(const TArray<FString>& Names)
	{
		FString Out;
		for (int32 Index = 0; Index < Names.Num(); ++Index)
		{
			Out += (Index == 0 ? TEXT("") : Index == Names.Num() - 1 ? TEXT(" and ") : TEXT(", ")) + Names[Index];
		}
		return Out;
	}

	/** The date that the calendar showed when it was taken. */
	FString When(const UWorld* World, float Hours)
	{
		const ABCGameState* Calendar = World ? World->GetGameState<ABCGameState>() : nullptr;
		const FDateTime Date = FDateTime(1932, 3, 1) + FTimespan::FromHours(Calendar ? Calendar->GetDateHours(Hours) : Hours);
		static const TCHAR* const Months[] = { TEXT("January"), TEXT("February"), TEXT("March"), TEXT("April"), TEXT("May"), TEXT("June"), TEXT("July"), TEXT("August"), TEXT("September"), TEXT("October"), TEXT("November"), TEXT("December") };
		return FString::Printf(TEXT("%d %s %d"), Date.GetDay(), Months[FMath::Clamp(Date.GetMonth() - 1, 0, 11)], Date.GetYear());
	}
}

UBCFilmComponent::UBCFilmComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.5f;
	SetIsReplicatedByDefault(true);
}

UBCFilmComponent* UBCFilmComponent::Find(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	return State ? State->FindComponentByClass<UBCFilmComponent>() : nullptr;
}

void UBCFilmComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCFilmComponent, Shown, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCFilmComponent, Orders, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCFilmComponent, Snappers, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCFilmComponent, Stamp, Params);
}

void UBCFilmComponent::BeginPlay()
{
	Super::BeginPlay();
	Dice.Initialize(static_cast<int32>(FMath::Rand32()));
	LoadContent();
	if (UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this))
	{
		Things->RegisterProvider(this);
	}
	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	if (Stamp.IsEmpty())
	{
		Stamp = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCFilmComponent, Stamp, this);
	}
	RobberyTag = FGameplayTag::RequestGameplayTag(TEXT("BC.Event.Robbery.Start"), false);
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	if (Events && RobberyTag.IsValid())
	{
		RobberyHandle = Events->Listen(RobberyTag, FBCEventDelegate::FDelegate::CreateUObject(this, &UBCFilmComponent::OnRobbery));
	}
}

void UBCFilmComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this))
	{
		Things->UnregisterProvider(this);
	}
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	if (Events && RobberyHandle.IsValid())
	{
		Events->StopListening(RobberyTag, RobberyHandle);
	}
	Super::EndPlay(Reason);
}

void UBCFilmComponent::LoadContent()
{
	UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	if (!Data)
	{
		return;
	}
	for (const TSharedPtr<FJsonValue>& Value : Data->GetBucket(TEXT("film")))
	{
		const TSharedPtr<FJsonObject>* Entry = nullptr;
		if (!Value.IsValid() || !Value->TryGetObject(Entry))
		{
			continue;
		}
		const FJsonObject& Row = **Entry;
		const FString Kind = TextIn(Row, TEXT("kind"));
		if (Kind == TEXT("developer"))
		{
			FBCFilmLab Lab;
			Lab.Keeper = FName(*TextIn(Row, TEXT("keeper")));
			Lab.Hours = NumberIn(Row, TEXT("hours"), 0.f);
			Lab.Price = FMath::RoundToInt32(NumberIn(Row, TEXT("price"), 0.f) * 100.f);
			Lab.Print = FMath::RoundToInt32(NumberIn(Row, TEXT("print"), 0.f) * 100.f);
			Lab.Trust = NumberIn(Row, TEXT("trust"), -1.f);
			Lab.bMail = NumberIn(Row, TEXT("mail"), 0.f) > 0.f;
			const FString Place = TextIn(Row, TEXT("place"));
			if (Place.IsEmpty())
			{
				LabsByUse.Add(FName(*TextIn(Row, TEXT("use"))), Lab);
			}
			else
			{
				Labs.Add(FName(*Place), Lab);
			}
		}
		else if (Kind == TEXT("nature"))
		{
			FNature& Nature = Natures.Add(FName(*TextIn(Row, TEXT("trait"))));
			Nature.Call = NumberIn(Row, TEXT("call"), 0.f);
			Nature.Talk = NumberIn(Row, TEXT("talk"), 0.f);
			Nature.Keep = NumberIn(Row, TEXT("keep"), 0.f);
		}
		else if (Kind == TEXT("line"))
		{
			TArray<FString> Texts;
			Row.TryGetStringArrayField(TEXT("texts"), Texts);
			Lines.Add(FName(*TextIn(Row, TEXT("event"))), Texts);
		}
		else if (Kind == TEXT("news"))
		{
			Stories.Add(FStory{ FName(*TextIn(Row, TEXT("event"))), TextIn(Row, TEXT("headline")), TextIn(Row, TEXT("body")) });
		}
	}
}

float UBCFilmComponent::Hours() const
{
	const ABCGameState* State = Cast<ABCGameState>(GetOwner());
	return State ? static_cast<float>(State->GetTotalHours()) : 0.f;
}

// ---------------------------------------------------------------- rolls

const FBCFilmRoll* UBCFilmComponent::FindRoll(int32 Id) const
{
	const TArray<FBCFilmRoll>& Known = GetOwner()->HasAuthority() ? Archive.Rolls : Shown;
	return Known.FindByPredicate([Id](const FBCFilmRoll& Roll) { return Roll.Id == Id; });
}

FBCFilmRoll* UBCFilmComponent::EditRoll(int32 Id)
{
	return Archive.Rolls.FindByPredicate([Id](const FBCFilmRoll& Roll) { return Roll.Id == Id; });
}

int32 UBCFilmComponent::NewRoll(FName By)
{
	FBCFilmRoll& Roll = Archive.Rolls.AddDefaulted_GetRef();
	Roll.Id = ++Archive.LastRoll;
	Roll.By = By;
	const int32 Id = Roll.Id;
	while (Archive.Rolls.Num() > MostRolls)
	{
		// Whoever still has one of these finds that it has faded. A roll that is waiting for somebody is kept.
		const int32 Index = Archive.Rolls.IndexOfByPredicate([this](const FBCFilmRoll& Old)
		{
			return Old.Id != Archive.JoplinRoll && !Orders.ContainsByPredicate([&Old](const FBCFilmOrder& Order) { return Order.Roll == Old.Id; }) && !Snappers.ContainsByPredicate([&Old](const FBCFilmSnapper& One) { return One.Roll == Old.Id; });
		});
		if (Index == INDEX_NONE || Archive.Rolls[Index].Id == Id)
		{
			break;
		}
		Archive.Rolls.RemoveAt(Index);
	}
	return Id;
}

void UBCFilmComponent::Publish()
{
	Shown.Reset();
	for (const FBCFilmRoll& Roll : Archive.Rolls)
	{
		if (Roll.bDeveloped)
		{
			Shown.Add(Roll);
		}
	}
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCFilmComponent, Shown, this);
}

void UBCFilmComponent::MarkOrders()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCFilmComponent, Orders, this);
}

void UBCFilmComponent::MarkSnappers()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCFilmComponent, Snappers, this);
}

ABCPlayerState* UBCFilmComponent::PlayerOf(const APawn* Pawn)
{
	return Cast<ABCPlayerState>(UBCMinigamePlayerComponent::GetPlayerOf(Pawn));
}

IBCWalletInterface* UBCFilmComponent::WalletOf(const APawn* Pawn)
{
	return IBCWalletInterface::Get(UBCMinigamePlayerComponent::GetPlayerOf(Pawn));
}

UBCFilmPlayerComponent* UBCFilmComponent::HandsOf(const APlayerState* Player) const
{
	const APlayerController* Controller = Player ? Player->GetPlayerController() : nullptr;
	return Controller ? Controller->FindComponentByClass<UBCFilmPlayerComponent>() : nullptr;
}

bool UBCFilmComponent::Give(ABCPlayerState* Player, FName Item, int32 Count) const
{
	IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this);
	if (!Economy || !Player)
	{
		return false;
	}
	if (Economy->GiveItem(Player, Item, Count))
	{
		return true;
	}
	// Full pockets. It lies at their feet, and nothing is lost.
	UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
	const APawn* Person = UBCMinigamePlayerComponent::GetPerson(Player);
	return Things && Person && Things->SpawnPickup(TEXT("film_dropped"), Item, Count, Person->GetActorLocation() - FVector(0.0, 0.0, 70.0), FText::FromString(TEXT("Something to put in your pocket"))) != nullptr;
}

bool UBCFilmComponent::Take(ABCPlayerState* Player, FName Item, int32 Count) const
{
	IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this);
	return Economy && Player && Economy->TakeItem(Player, Item, Count);
}

int32 UBCFilmComponent::InPocket(const APawn* By, const TCHAR* Base)
{
	if (const IBCWalletInterface* Wallet = WalletOf(By))
	{
		const FName Wanted(Base);
		for (const FBCItemStack& Stack : Wallet->GetItems())
		{
			if (Stack.Count > 0 && BCFilm::NumberOf(Stack.Item) != INDEX_NONE && BCFilm::BaseOf(Stack.Item) == Wanted)
			{
				return BCFilm::NumberOf(Stack.Item);
			}
		}
	}
	return INDEX_NONE;
}

void UBCFilmComponent::Notify(const APlayerState* Player, const FString& Text, bool bBad) const
{
	UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
	const APawn* Person = UBCMinigamePlayerComponent::GetPerson(Player);
	if (Things && Person)
	{
		Things->Notify(Person, FText::FromString(Text), bBad);
	}
}

int32 UBCFilmComponent::LoadCamera(ABCPlayerState* Player, FString& OutWhy)
{
	const IBCWalletInterface* Wallet = IBCWalletInterface::Get(Player);
	if (!Wallet)
	{
		return 0;
	}
	if (Wallet->CountItem(TEXT("camera")) + Wallet->CountItem(TEXT("camera_folding")) <= 0)
	{
		OutWhy = TEXT("You don't have a camera. You can buy one at a drugstore or pawnshop");
		return 0;
	}
	for (const FBCItemStack& Stack : Wallet->GetItems())
	{
		const FBCFilmRoll* Roll = BCFilm::BaseOf(Stack.Item) == FilmItem ? FindRoll(BCFilm::NumberOf(Stack.Item)) : nullptr;
		if (Roll && !Roll->bDeveloped && Roll->By == Player->CastId && Roll->Frames.Num() < Exposures)
		{
			return Roll->Id;
		}
	}
	if (!Take(Player, TEXT("camera_film"), 1))
	{
		OutWhy = TEXT("You don't have any film");
		return 0;
	}
	const int32 Id = NewRoll(Player->CastId);
	Give(Player, BCFilm::Numbered(FilmItem, Id), 1);
	return Id;
}

int32 UBCFilmComponent::LoadStoryRoll(ABCPlayerState* Player)
{
	const IBCMissionsInterface* Story = IBCMissionsInterface::Get(this);
	FBCMissionView View;
	if (!Player || !Story || !Story->GetMissionView(Player, View) || View.Id != TEXT("st_15_the_cigar"))
	{
		return 0;
	}
	if (!FindRoll(Archive.JoplinRoll))
	{
		Archive.JoplinRoll = NewRoll(Player->CastId);
	}
	return Archive.JoplinRoll;
}

int32 UBCFilmComponent::GetLeft(int32 Id) const
{
	const FBCFilmRoll* Roll = FindRoll(Id);
	return Roll && !Roll->bDeveloped ? FMath::Max(0, Exposures - Roll->Frames.Num()) : 0;
}

int32 UBCFilmComponent::Expose(int32 Id, const FBCFilmFrame& Frame)
{
	FBCFilmRoll* Roll = EditRoll(Id);
	return Roll && !Roll->bDeveloped && Roll->Frames.Num() < Exposures ? Roll->Frames.Add(Frame) : INDEX_NONE;
}

void UBCFilmComponent::Develop(int32 Id, int32 Fog, ABCPlayerState* For, int32 Missing)
{
	FBCFilmRoll* Roll = EditRoll(Id);
	if (!Roll)
	{
		return;
	}
	Roll->bDeveloped = true;
	Roll->Fog = static_cast<uint8>(FMath::Clamp(FMath::Max<int32>(Roll->Fog, Fog), 0, 100));
	Publish();
	if (For)
	{
		Give(For, BCFilm::Numbered(NegativeItem, Id), 1);
		const FBCFilmRoll Copy = *Roll;
		TArray<int32> Envelope;
		for (int32 Frame = 0; Frame < Copy.Frames.Num(); ++Frame)
		{
			if (Copy.Prints(Frame) && Frame != Missing)
			{
				Give(For, BCFilm::Numbered(PrintItem, Id * 10 + Frame), 1);
				Envelope.Add(Id * 10 + Frame);
			}
		}
		UBCFilmPlayerComponent* Hands = HandsOf(For);
		if (Hands && Envelope.Num() > 0)
		{
			// Nobody waits a day for an envelope and then puts it into the pocket unopened.
			Hands->ClientEnvelope(Envelope);
		}
	}
}

// ---------------------------------------------------------------- the small pictures

FString UBCFilmComponent::GetFolder() const
{
	for (const TCHAR Letter : Stamp)
	{
		if (!FChar::IsAlnum(Letter))
		{
			return FString();
		}
	}
	return Stamp.IsEmpty() || Stamp.Len() > 40 ? FString() : FPaths::ProjectSavedDir() / TEXT("Film");
}

bool UBCFilmComponent::MayStore(const ABCPlayerState* Player, int32 Print) const
{
	const FBCFilmRoll* Roll = GetOwner()->HasAuthority() && Print > 0 ? FindRoll(Print / 10) : nullptr;
	return Roll && Player && !Player->CastId.IsNone() && Roll->By == Player->CastId && Roll->Frames.IsValidIndex(Print % 10) && !Smalls.Contains(Print);
}

void UBCFilmComponent::StoreSmall(const ABCPlayerState* Player, int32 Print, const TArray<uint8>& Bytes)
{
	const FString Folder = GetFolder();
	if (Bytes.Num() != BCDarkroom::SmallBytes || Folder.IsEmpty() || !MayStore(Player, Print))
	{
		return;
	}
	Smalls.Add(Print, Bytes);
	// Those of rolls that are no longer in the books go, so there are never more than 24 rolls of them for one game.
	for (auto It = Smalls.CreateIterator(); It; ++It)
	{
		if (!FindRoll(It.Key() / 10))
		{
			IFileManager::Get().Delete(*(Folder / FString::Printf(TEXT("%s_%d.small"), *Stamp, It.Key())), false, true, true);
			It.RemoveCurrent();
		}
	}
	FFileHelper::SaveArrayToFile(Bytes, *(Folder / FString::Printf(TEXT("%s_%d.small"), *Stamp, Print)));
}

bool UBCFilmComponent::FindSmall(int32 Print, TArray<uint8>& Out) const
{
	const FBCFilmRoll* Roll = GetOwner()->HasAuthority() && Print > 0 ? FindRoll(Print / 10) : nullptr;
	const FString Folder = GetFolder();
	if (!Roll || !Roll->bDeveloped || !Roll->Frames.IsValidIndex(Print % 10) || Folder.IsEmpty())
	{
		return false;
	}
	const TArray<uint8>* Known = Smalls.Find(Print);
	if (!Known)
	{
		// From an earlier evening.
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes, *(Folder / FString::Printf(TEXT("%s_%d.small"), *Stamp, Print)), FILEREAD_Silent) || Bytes.Num() != BCDarkroom::SmallBytes)
		{
			return false;
		}
		Known = &Smalls.Add(Print, MoveTemp(Bytes));
	}
	Out = *Known;
	return true;
}

// ---------------------------------------------------------------- through the lens

void UBCFilmComponent::Compose(const AActor* Taker, const FVector& Eye, const FVector& Direction, float Focus, int32 Score, FBCFilmFrame& Out) const
{
	Out.Score = static_cast<uint8>(FMath::Clamp(Score, 0, 100));
	Out.Hours = FMath::RoundToFloat(Hours() * 60.f) / 60.f;
	Out.At = Eye;
	const double Wide = FMath::Cos(FMath::DegreesToRadians(25.0));
	const auto InView = [&](const AActor* What, const FVector& Point, double Reach, double& OutMetres)
	{
		const FVector Way = Point - Eye;
		const double Distance = Way.Size();
		OutMetres = Distance * 0.01;
		if (Distance < 40.0 || Distance > Reach || FVector::DotProduct(Way / Distance, Direction) < Wide)
		{
			return false;
		}
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BCFilmSight), true, Taker);
		Params.AddIgnoredActor(What);
		if (const AActor* Carrier = What->GetAttachParentActor())
		{
			Params.AddIgnoredActor(Carrier);
		}
		return !GetWorld()->LineTraceTestByChannel(Eye, Point, ECC_Visibility, Params);
	};
	const auto IsSharp = [Focus](double Metres)
	{
		return Focus <= 0.f ? Metres > 1.5 : FMath::Abs(FMath::Loge(static_cast<float>(FMath::Max(0.3, Metres)) / FMath::Max(0.3f, Focus))) < 0.3f;
	};
	double Nearest = 1.e9;
	for (TActorIterator<APawn> It(GetWorld()); It && Out.People.Num() < 8; ++It)
	{
		const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(*It);
		const IBCAIPerson* Somebody = Cast<IBCAIPerson>(*It);
		double Metres = 0.0;
		const FVector Head = It->GetActorLocation() + FVector(0.0, 0.0, 60.0);
		if (*It == Taker || (!Body && !Somebody) || !InView(*It, Head, 4500.0, Metres))
		{
			continue;
		}
		const IBCAITarget* Seen = Cast<IBCAITarget>(*It);
		FBCFilmPerson Person;
		Person.Id = Somebody && !Somebody->GetPersonId().IsNone() ? Somebody->GetPersonId() : Body ? Body->GetCastId() : NAME_None;
		const bool bTowards = FVector::DotProduct(It->GetActorForwardVector().GetSafeNormal2D(), (Eye - Head).GetSafeNormal2D()) > 0.1;
		Person.bFace = bTowards && Metres < 14.0 && Score >= 25 && IsSharp(Metres) && !(Seen && Seen->IsMasked());
		Person.bGun = Metres < 25.0 && (Seen ? Seen->IsGunOut() : Somebody && !Somebody->GetWeaponId().IsNone());
		Out.People.Add(Person);
		if (Metres < Nearest)
		{
			// What the picture is of, for the caption: the place where they stand.
			Nearest = Metres;
			Out.At = It->GetActorLocation();
		}
	}
	const UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this);
	TArray<APawn*> Cars;
	if (Vehicles)
	{
		Vehicles->GetVehicles(Cars);
	}
	double Best = 1.e9;
	for (const APawn* Car : Cars)
	{
		const IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Car);
		double Metres = 0.0;
		if (!Vehicle || !InView(Car, Car->GetActorLocation() + FVector(0.0, 0.0, 70.0), 5000.0, Metres) || Metres >= Best)
		{
			continue;
		}
		Best = Metres;
		FBCVehicleReadout Readout;
		Vehicle->GetReadout(Readout);
		Out.CarModel = Readout.Model;
		// Plates are read from the front or from behind, not from the side.
		const double Along = FMath::Abs(FVector::DotProduct(Car->GetActorForwardVector(), (Eye - Car->GetActorLocation()).GetSafeNormal()));
		Out.Plate = Along > 0.55 && Metres < 13.0 && Score >= 35 && IsSharp(Metres) && !Readout.Plate.IsEmpty() ? FName(*Readout.Plate) : NAME_None;
	}
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	const FBCLocation* Location = Data ? Data->FindNearestLocation(Out.At) : nullptr;
	Out.Place = Location && FVector::DistSquared2D(Location->Position, Out.At) < FMath::Square(FMath::Max(9000.0, static_cast<double>(Location->Radius))) ? Location->Id : NAME_None;
	// Whole centimetres: ten digits more would only make the saved game longer.
	Out.At = FVector(FMath::RoundToDouble(Out.At.X), FMath::RoundToDouble(Out.At.Y), FMath::RoundToDouble(Out.At.Z));
}

bool UBCFilmComponent::IsDark(const APawn* Person) const
{
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
	const FBCPlace* Place = Person && Things ? Things->FindPlaceAt(Person->GetActorLocation(), 0.f) : nullptr;
	const ABCGameState* State = Cast<ABCGameState>(GetOwner());
	if (!Place || !State)
	{
		return false;
	}
	if (State->Hour < 5.5f || State->Hour > 20.f || Person->GetActorLocation().Z < Place->Transform.GetLocation().Z - 60.0)
	{
		return true;
	}
	const FBCMark* Closest = nullptr;
	double Best = FMath::Square(450.0);
	for (const FBCMark& Mark : Place->Marks)
	{
		const double Distance = FVector::DistSquared(Mark.Location, Person->GetActorLocation());
		if (Distance < Best)
		{
			Best = Distance;
			Closest = &Mark;
		}
	}
	static const TSet<FName> Blind = { TEXT("cellar"), TEXT("wc"), TEXT("bath"), TEXT("store"), TEXT("storage"), TEXT("closet"), TEXT("pantry"), TEXT("back"), TEXT("vault") };
	return Closest && Blind.Contains(Closest->RoomKind);
}

// ---------------------------------------------------------------- what can be seen on it

FString UBCFilmComponent::NameOf(const UObject* WorldContext, FName Person)
{
	UBCDataSubsystem* Data = UBCDataSubsystem::Get(WorldContext);
	if (Data && Data->GetCastIds().Contains(Person))
	{
		const TSharedPtr<FJsonObject> Row = Data->FindEntry(TEXT("cast"), Person);
		return Row.IsValid() ? TextIn(*Row, TEXT("name")) : Person.ToString();
	}
	const IBCLifeInterface* Life = IBCLifeInterface::Get(WorldContext);
	return Life && Life->IsResident(Person) ? Life->GetResidentName(Person) : FString(TEXT("a stranger"));
}

bool UBCFilmComponent::IsFilm(FName Item) const
{
	const FName Base = BCFilm::BaseOf(Item);
	return Base == FilmItem || Base == NegativeItem || Base == PrintItem || Item == OutfitItem || Item == ChemicalsItem;
}

FString UBCFilmComponent::Describe(FName Item) const
{
	const FName Base = BCFilm::BaseOf(Item);
	const int32 Number = BCFilm::NumberOf(Item);
	if (Number == INDEX_NONE)
	{
		return FString();
	}
	if (Base == FilmItem)
	{
		return TEXT("A roll of film that has been used. Don't open it in the light, or the pictures will be ruined.");
	}
	const FBCFilmRoll* Roll = FindRoll(Base == PrintItem ? Number / 10 : Number);
	if (!Roll)
	{
		return TEXT("The picture has faded. You can't see anything on it any more.");
	}
	if (Base == NegativeItem)
	{
		int32 Good = 0;
		for (int32 Frame = 0; Frame < Roll->Frames.Num(); ++Frame)
		{
			Good += Roll->Prints(Frame) ? 1 : 0;
		}
		return Roll->Frames.IsEmpty() ? FString(TEXT("There are no pictures on this film.")) : FString::Printf(TEXT("%d pictures. %d of them are good enough to print. %s."), Roll->Frames.Num(), Good, *When(GetWorld(), Roll->Frames[0].Hours));
	}
	const int32 Frame = Number % 10;
	if (!Roll->Frames.IsValidIndex(Frame))
	{
		return TEXT("The picture has faded. You can't see anything on it any more.");
	}
	const FBCFilmFrame& Shot = Roll->Frames[Frame];
	TArray<FString> Who;
	int32 Strangers = 0;
	int32 Backs = 0;
	for (const FBCFilmPerson& Person : Shot.People)
	{
		const FString Name = Person.bFace ? NameOf(this, Person.Id) : FString();
		if (!Person.bFace)
		{
			++Backs;
		}
		else if (Name == TEXT("a stranger"))
		{
			++Strangers;
		}
		else
		{
			Who.Add(Name + (Person.bGun ? TEXT(" with a gun") : TEXT("")));
		}
	}
	if (Strangers > 0)
	{
		Who.Add(Strangers == 1 ? FString(TEXT("a stranger")) : FString::Printf(TEXT("%d strangers"), Strangers));
	}
	if (Backs > 0)
	{
		Who.Add(Backs == 1 ? FString(TEXT("somebody whose face one cannot see")) : FString::Printf(TEXT("%d people whose faces you can't see"), Backs));
	}
	FString Text = Join(Who);
	Text = Text.IsEmpty() ? FString(Shot.CarModel.IsNone() ? TEXT("Nobody. Only weather.") : TEXT("Nobody.")) : Text.Left(1).ToUpper() + Text.Mid(1) + TEXT(".");
	if (!Shot.CarModel.IsNone())
	{
		Text += FString::Printf(TEXT(" A %s"), *FName::NameToDisplayString(Shot.CarModel.ToString(), false));
		Text += Shot.Plate.IsNone() ? FString(TEXT(".")) : FString::Printf(TEXT(", and you can read the license plate: %s."), *Shot.Plate.ToString());
	}
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	const FBCLocation* Location = Data ? Data->FindLocation(Shot.Place) : nullptr;
	Text += FString::Printf(TEXT(" %s, %s."), Location ? *Location->Name : TEXT("Somewhere on the road"), *When(GetWorld(), Shot.Hours));
	const int32 Quality = Roll->Quality(Frame);
	Text += Quality < 30 ? TEXT(" It's very blurry.") : Quality < 50 ? TEXT(" A little soft.") : Quality > 84 ? TEXT(" It's very sharp.") : TEXT("");
	return Text;
}

// ---------------------------------------------------------------- saved game

FString UBCFilmComponent::WriteSave() const
{
	FBCFilmArchive Copy = Archive;
	Copy.Stamp = Stamp;
	Copy.Orders = Orders;
	Copy.Snappers = Snappers;
	for (FBCFilmSnapper& One : Copy.Snappers)
	{
		// He has gone home by the time anybody loads this. The film goes its way without him.
		One.Person = nullptr;
	}
	FString Text;
	FJsonObjectConverter::UStructToJsonObjectString(Copy, Text, 0, 0, 0, nullptr, false);
	return Text;
}

void UBCFilmComponent::ReadSave(const FString& Text, int32 Version)
{
	FBCFilmArchive Read;
	if (Text.IsEmpty() || !FJsonObjectConverter::JsonObjectStringToUStruct(Text, &Read, 0, 0))
	{
		return;
	}
	for (const FBCFilmPlaced& Old : Archive.Placed)
	{
		if (AActor* Thing = Old.Thing.Get())
		{
			Thing->Destroy();
		}
	}
	Archive = MoveTemp(Read);
	Smalls.Reset();
	Orders = MoveTemp(Archive.Orders);
	Snappers = MoveTemp(Archive.Snappers);
	Archive.Orders.Reset();
	Archive.Snappers.Reset();
	Stamp = Archive.Stamp.IsEmpty() ? FGuid::NewGuid().ToString(EGuidFormats::Digits) : Archive.Stamp;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCFilmComponent, Stamp, this);
	MarkOrders();
	MarkSnappers();
	Publish();
	for (FBCFilmPlaced& Placed : Archive.Placed)
	{
		Show(Placed);
	}
}

FString UBCFilmComponent::Report(bool bHurry)
{
	const float Now = Hours();
	FString Text = FString::Printf(TEXT("%d rolls, %d orders, %d with the law, %d stories, %d lying or hanging, %d snapshots by others\n"), Archive.Rolls.Num(), Orders.Num(), Archive.Evidence.Num(), Archive.News.Num(), Archive.Placed.Num(), Snappers.Num());
	for (const FBCFilmRoll& Roll : Archive.Rolls)
	{
		Text += FString::Printf(TEXT("roll %d by %s, %d taken%s, fog %d\n"), Roll.Id, *Roll.By.ToString(), Roll.Frames.Num(), Roll.bDeveloped ? TEXT(", developed") : TEXT(""), static_cast<int32>(Roll.Fog));
		for (int32 Frame = 0; Frame < Roll.Frames.Num(); ++Frame)
		{
			Text += FString::Printf(TEXT("  %d: %d%% %s\n"), Frame, Roll.Quality(Frame), *Describe(BCFilm::Numbered(PrintItem, Roll.Id * 10 + Frame)));
		}
	}
	static const TCHAR* const Clerks[] = { TEXT("not seen"), TEXT("quiet"), TEXT("telephoned"), TEXT("kept one"), TEXT("talked") };
	for (FBCFilmOrder& Order : Orders)
	{
		if (bHurry)
		{
			Order.SeenAt = FMath::Min(Order.SeenAt, Now);
			Order.ReadyAt = FMath::Min(Order.ReadyAt, Now);
			Order.ComesAt = FMath::Min(Order.ComesAt, Now + 1.f);
		}
		Text += FString::Printf(TEXT("order: roll %d at %s, ready in %.1f h, clerk %s%s\n"), Order.Roll, *Order.Place.ToString(), Order.ReadyAt - Now, Clerks[static_cast<int32>(Order.Clerk)], Order.bSeized ? TEXT(", taken by the law") : TEXT(""));
	}
	for (FBCFilmEvidence& Thing : Archive.Evidence)
	{
		Thing.Due = bHurry ? FMath::Min(Thing.Due, Now) : Thing.Due;
		Text += FString::Printf(TEXT("law: %s, known in %.1f h%s\n"), *Thing.Item.ToString(), Thing.Due - Now, Thing.bInSack ? TEXT(", in a sack") : TEXT(""));
	}
	for (FBCFilmSnapper& One : Snappers)
	{
		One.Due = bHurry ? FMath::Min(One.Due, Now) : One.Due;
	}
	if (bHurry)
	{
		MarkOrders();
	}
	return Text;
}

// ---------------------------------------------------------------- once a second

void UBCFilmComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Controller = It->Get();
		if (Controller && Controller->PlayerState && !Controller->FindComponentByClass<UBCFilmPlayerComponent>())
		{
			UBCFilmPlayerComponent* Hands = NewObject<UBCFilmPlayerComponent>(Controller, TEXT("Film"));
			Hands->SetIsReplicated(true);
			Controller->AddInstanceComponent(Hands);
			Hands->RegisterComponent();
		}
	}
	const float Now = Hours();
	TickSnappers(Now);
	SlowIn -= DeltaTime;
	if (SlowIn <= 0.f)
	{
		SlowIn = 2.f;
		TickOrders(Now);
		TickEvidence(Now);
		TickNews(Now);
		TickPlaced(Now);
		TickStory();
	}
}

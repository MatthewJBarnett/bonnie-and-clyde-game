#include "BCPairCheck.h"

#if !UE_BUILD_SHIPPING

#include "BCGameFramework.h"
#include "BCLog.h"
#include "BCMissionRun.h"
#include "BCMissionWorld.h"
#include "BCMissionsComponent.h"
#include "BCNetCount.h"
#include "BCTestMap.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "InputKeyEventArgs.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCOnlineInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace BCPairCheck
{
	const FName LawReason = TEXT("pair_check");
	const FName Store = TEXT("grapevine_store");
	/** Two people who stand still are in the same place on both machines, cm. */
	constexpr double SamePlace = 40.0;
	/** A falling body is worked out on each machine by itself: the same place within a step, cm. */
	constexpr double SameFall = 150.0;

	FString Folder()
	{
		return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("CheckTwo"));
	}

	FString Text(const FVector& Place)
	{
		return FString::Printf(TEXT("%.1f %.1f %.1f"), Place.X, Place.Y, Place.Z);
	}

	/** Three words of a list from this one on. */
	FVector Place(const TArray<FString>& Words, int32 First)
	{
		return Words.IsValidIndex(First + 2) ? FVector(FCString::Atod(*Words[First]), FCString::Atod(*Words[First + 1]), FCString::Atod(*Words[First + 2])) : FVector::ZeroVector;
	}
}

TSharedPtr<FBCPairCheck> FBCPairCheck::Create()
{
	FString Side;
	if (GIsEditor || !FParse::Value(FCommandLine::Get(), TEXT("BCPair="), Side))
	{
		return nullptr;
	}
	const TSharedRef<FBCPairCheck> New = MakeShared<FBCPairCheck>();
	New->bGuest = Side == TEXT("guest");
	FString List = TEXT("join,see,time,shot,ride,bank,arrest,again");
	FParse::Value(FCommandLine::Get(), TEXT("BCPairSteps="), List, false);
	TArray<FString> Names;
	List.ParseIntoArray(Names, TEXT(","));
	for (const FString& Name : Names)
	{
		New->Steps.Add(FName(*Name));
	}
	return New;
}

// ---------------------------------------------------------------- both

UWorld* FBCPairCheck::World() const
{
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		UWorld* One = Context.World();
		if (One && Context.WorldType == EWorldType::Game && !One->bIsTearingDown)
		{
			return One;
		}
	}
	return nullptr;
}

APlayerController* FBCPairCheck::Player() const
{
	const UWorld* Here = World();
	return Here ? Here->GetFirstPlayerController() : nullptr;
}

APawn* FBCPairCheck::Me() const
{
	const APlayerController* Local = Player();
	return Local && Local->PlayerState ? BCMissionWorld::PersonOf(Local->PlayerState) : nullptr;
}

ABCPlayerState* FBCPairCheck::FriendState() const
{
	const UWorld* Here = World();
	const AGameStateBase* Game = Here ? Here->GetGameState() : nullptr;
	const APlayerController* Local = Player();
	if (Game && Local)
	{
		for (APlayerState* One : Game->PlayerArray)
		{
			if (One && One != Local->PlayerState && !One->IsInactive())
			{
				return Cast<ABCPlayerState>(One);
			}
		}
	}
	return nullptr;
}

APawn* FBCPairCheck::Friend() const
{
	const APlayerState* Other = FriendState();
	APawn* Person = Other ? BCMissionWorld::PersonOf(Other) : nullptr;
	return Person ? Person : Other ? Other->GetPawn() : nullptr;
}

double FBCPairCheck::T() const
{
	return FPlatformTime::Seconds() - PartSince;
}

void FBCPairCheck::Key(const FKey& Which, bool bDown)
{
	APlayerController* Local = Player();
	if (Local && bDown != Held.Contains(Which))
	{
		Local->InputKey(FInputKeyEventArgs::CreateSimulated(Which, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f));
		if (bDown)
		{
			Held.Add(Which);
		}
		else
		{
			Held.Remove(Which);
		}
	}
}

void FBCPairCheck::AllUp()
{
	const TArray<FKey> Keys = Held;
	for (const FKey& Which : Keys)
	{
		Key(Which, false);
	}
	Held.Reset();
}

void FBCPairCheck::LookAt(const FVector& Where) const
{
	if (const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Me()))
	{
		FVector Eye;
		FVector Direction;
		Body->GetAimRay(Eye, Direction);
		Player()->SetControlRotation((Where - Eye).Rotation());
	}
}

void FBCPairCheck::ClosePages() const
{
	UBCUIServiceBase* Screen = Me() ? UBCUIServiceBase::Get(Player()) : nullptr;
	if (Screen && Screen->GetPage() != EBCUIPage::None)
	{
		Screen->ClosePage(EBCUIPage::None);
	}
}

FString FBCPairCheck::ClothesOf(const APawn* Person)
{
	TArray<FString> Names;
	if (Person)
	{
		TInlineComponentArray<USkeletalMeshComponent*> Parts(Person);
		for (const USkeletalMeshComponent* Piece : Parts)
		{
			if (Piece->GetSkeletalMeshAsset())
			{
				Names.AddUnique(Piece->GetSkeletalMeshAsset()->GetName());
			}
		}
	}
	Names.Sort();
	return FString::Join(Names, TEXT(" "));
}

FVector FBCPairCheck::HipsOf(const APawn& Person)
{
	const USkeletalMeshComponent* Mesh = Person.FindComponentByClass<USkeletalMeshComponent>();
	static const FName Pelvis(TEXT("hips"));
	return Mesh && Mesh->GetBoneIndex(Pelvis) != INDEX_NONE ? Mesh->GetBoneLocation(Pelvis) : Person.GetActorLocation();
}

bool FBCPairCheck::IsLow(const APawn& Person) const
{
	const FVector Middle = HipsOf(Person);
	FVector Floor = Middle;
	return BCMissionWorld::HasFloor(World(), Floor) && Middle.Z - Floor.Z < 55.0;
}

APawn* FBCPairCheck::FindPersonAt(const FVector& Where, double Radius) const
{
	APawn* Found = nullptr;
	for (TActorIterator<APawn> It(World()); It; ++It)
	{
		const double Away = FVector::Dist2D(It->GetActorLocation(), Where);
		if (Away < Radius && Cast<IBCAIPerson>(*It))
		{
			Radius = Away;
			Found = *It;
		}
	}
	return Found;
}

void FBCPairCheck::Picture(const FString& Name) const
{
	if (FApp::CanEverRender())
	{
		FScreenshotRequest::RequestScreenshot(BCPairCheck::Folder() / FString::Printf(TEXT("%s_%s.png"), *Name, bGuest ? TEXT("guest") : TEXT("host")), true, false);
	}
}

void FBCPairCheck::Tell()
{
	const double Now = FPlatformTime::Seconds();
	if (Now < NextTell)
	{
		return;
	}
	NextTell = Now + 0.1;
	FString Lines = FString::Printf(TEXT("beat=%d\n"), ++Beat);
	const auto Add = [&Lines](const TCHAR* What, const FString& Value) { Lines += FString(What) + TEXT("=") + Value + TEXT("\n"); };
	Add(TEXT("order"), FString::Printf(TEXT("%d %s"), OrderGiven, *OrderText));
	Add(TEXT("done"), FString::FromInt(OrderDone));
	Add(TEXT("shots"), FString::FromInt(Shots));
	Add(TEXT("corrections"), FString::Printf(TEXT("%.2f"), Measured));
	const UBCOnlineServiceBase* Online = World() ? UBCOnlineServiceBase::Get(World()) : nullptr;
	if (Online)
	{
		Add(TEXT("online"), FString::FromInt(static_cast<int32>(Online->GetState())));
		Add(TEXT("code"), Online->GetState() == EBCOnlineState::Hosting ? Online->GetCode() : FString());
		Add(TEXT("error"), Online->GetError().Replace(TEXT("\n"), TEXT(" ")));
		Add(TEXT("tries"), FString::FromInt(JoinTries));
	}
	if (const APawn* Mine = Me())
	{
		const ABCPlayerState* State = Cast<ABCPlayerState>(Player()->PlayerState);
		Add(TEXT("me"), BCPairCheck::Text(Mine->GetActorLocation()));
		Add(TEXT("my_clothes"), ClothesOf(Mine));
		Add(TEXT("able"), BCMissionWorld::ConditionOf(Mine) == EBCCondition::Able ? TEXT("1") : TEXT("0"));
		if (const IBCCombatantInterface* Arms = IBCCombatantInterface::Get(Mine))
		{
			Add(TEXT("clip"), FString::FromInt(Arms->GetClip()));
		}
		if (State)
		{
			Add(TEXT("cast"), State->CastId.ToString());
			Add(TEXT("money"), FString::Printf(TEXT("%lld"), State->Money));
			Add(TEXT("ping"), FString::Printf(TEXT("%.0f"), State->GetPingInMilliseconds()));
		}
		if (const APawn* Ride = BCMissionWorld::VehicleOf(Mine))
		{
			Add(TEXT("car"), BCPairCheck::Text(Ride->GetActorLocation()));
			Add(TEXT("in_car"), FString::Printf(TEXT("%.0f"), FVector::Dist2D(Mine->GetActorLocation(), Ride->GetActorLocation())));
		}
		if (const UBCMissionsComponent* Work = UBCMissionsComponent::Get(Player()))
		{
			const ABCMissionRun* Run = Work->FindRunOf(Player()->PlayerState);
			Add(TEXT("stage"), FString::FromInt(Run ? Run->StageIndex : -1));
			Add(TEXT("goal"), Run ? Run->GetObjectiveText().Replace(TEXT("\n"), TEXT(" ")) : FString());
		}
	}
	if (const APawn* Other = Friend())
	{
		Add(TEXT("friend"), BCPairCheck::Text(Other->GetActorLocation()));
		Add(TEXT("friend_clothes"), ClothesOf(Other));
		Add(TEXT("friend_in_car"), BCMissionWorld::VehicleOf(Other) ? TEXT("1") : TEXT("0"));
	}
	if (const APawn* One = Target.Get())
	{
		Add(TEXT("target"), BCPairCheck::Text(HipsOf(*One)));
		Add(TEXT("target_low"), IsLow(*One) ? TEXT("1") : TEXT("0"));
	}
	if (const AGameStateBase* Game = World() ? World()->GetGameState() : nullptr)
	{
		// Both programs run on one computer, whose clock is the same for both.
		Add(TEXT("clock"), FString::Printf(TEXT("%.4f"), Game->GetServerWorldTimeSeconds() - Now));
	}
	const FString File = BCPairCheck::Folder() / (bGuest ? TEXT("guest.txt") : TEXT("host.txt"));
	// The other one never reads half a file.
	if (FFileHelper::SaveStringToFile(Lines, *(File + TEXT(".new")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		IFileManager::Get().Move(*File, *(File + TEXT(".new")), true, true, false, true);
	}
}

void FBCPairCheck::Hear()
{
	FString Lines;
	if (!FFileHelper::LoadFileToString(Lines, *(BCPairCheck::Folder() / (bGuest ? TEXT("host.txt") : TEXT("guest.txt"))), FFileHelper::EHashOptions::None, FILEREAD_Silent) || Lines.IsEmpty())
	{
		return;
	}
	Seen.Reset();
	TArray<FString> All;
	Lines.ParseIntoArrayLines(All);
	for (const FString& Line : All)
	{
		FString What;
		FString Value;
		if (Line.Split(TEXT("="), &What, &Value))
		{
			Seen.Add(What, Value);
		}
	}
	if (const FString Now = Heard(TEXT("beat")); Now != Pulse)
	{
		Pulse = Now;
		HeardAt = FPlatformTime::Seconds();
	}
}

FString FBCPairCheck::Heard(const TCHAR* What) const
{
	const FString* Value = Seen.Find(What);
	return Value ? *Value : FString();
}

FVector FBCPairCheck::HeardPlace(const TCHAR* What) const
{
	TArray<FString> Numbers;
	Heard(What).ParseIntoArray(Numbers, TEXT(" "));
	return BCPairCheck::Place(Numbers, 0);
}

double FBCPairCheck::HeardNumber(const TCHAR* What) const
{
	return FCString::Atod(*Heard(What));
}

bool FBCPairCheck::Tick()
{
	const double Now = FPlatformTime::Seconds();
	if (CloseAt > 0.0)
	{
		if (Now > CloseAt)
		{
			FPlatformMisc::RequestExit(false);
			return false;
		}
		Tell();
		return true;
	}
	if (IConsoleVariable* MaxFPS = Beat == 0 ? IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")) : nullptr)
	{
		// Two games share one computer, and neither may take all of it.
		MaxFPS->Set(bGuest ? 30.f : 45.f, ECVF_SetByCode);
	}
	Hear();
	if (World() && Player())
	{
		if (bGuest)
		{
			Obey();
		}
		else
		{
			Lead();
		}
	}
	Tell();
	return true;
}

// ---------------------------------------------------------------- the guest

void FBCPairCheck::Obey()
{
	const double Now = FPlatformTime::Seconds();
	UBCOnlineServiceBase* Online = UBCOnlineServiceBase::Get(World());
	TArray<FString> Given;
	Heard(TEXT("order")).ParseIntoArray(Given, TEXT(" "));
	const int32 Number = Given.IsEmpty() ? 0 : FCString::Atoi(*Given[0]);
	if (Number > OrderHeard)
	{
		AllUp();
		OrderHeard = Number;
		Words = Given;
		OrderSince = PartSince = Now;
		Part = 0;
		JoinTries = 0;
		JoinAsked = -1000.0;
	}
	ClosePages();
	if (Online && OrderDone < OrderHeard && Words.Num() > 1)
	{
		DoOrder();
	}
}

void FBCPairCheck::DoOrder()
{
	const double Now = FPlatformTime::Seconds();
	const FString& What = Words[1];
	UBCOnlineServiceBase* Online = UBCOnlineServiceBase::Get(World());
	const FVector Where = BCPairCheck::Place(Words, 2);
	bool bDone = false;
	if (What == TEXT("quit"))
	{
		OrderDone = OrderHeard;
		CloseAt = Now + 1.5;
		return;
	}
	if (What == TEXT("join"))
	{
		if (Online->GetState() == EBCOnlineState::Joined && Me())
		{
			bDone = true;
		}
		else if (Now - OrderSince > 2.0 && Now - JoinAsked > 45.0 && JoinTries < 2 && Words.IsValidIndex(2) && World()->HasBegunPlay())
		{
			// First as a player does it, with the five letters alone. Then with the address of this computer.
			JoinAsked = Now;
			Online->ChooseCast(TEXT("bonnie"));
			Online->Join(++JoinTries == 1 ? Words[2] : Words[2] + TEXT("@127.0.0.1"));
		}
	}
	else if (What == TEXT("leave"))
	{
		if (Part == 0)
		{
			Part = 1;
			Online->Leave();
		}
		bDone = Now - OrderSince > 3.0 && Online->GetState() == EBCOnlineState::Offline && World()->GetNetMode() != NM_Client;
	}
	else if (!Me())
	{
		return;
	}
	else if (What == TEXT("walk"))
	{
		// Straight on for two seconds, towards that place.
		LookAt(Where + FVector(0.0, 0.0, 60.0));
		Key(EKeys::W, T() < 2.0);
		bDone = T() > 2.0;
	}
	else if (What == TEXT("about"))
	{
		// To and fro for ten seconds, with a turn every two.
		if (Part == 0)
		{
			Part = 1;
			BCNetCount::Corrections() = 0;
		}
		const double Away = T();
		LookAt(Where + FRotator(0.0, FMath::FloorToDouble(Away / 2.0) * 180.0, 0.0).Vector() * 3000.0);
		Key(EKeys::W, Away < 10.0);
		if (Away > 10.5)
		{
			Measured = BCNetCount::Corrections() / 10.5;
			bDone = true;
		}
	}
	else if (What == TEXT("watch"))
	{
		Target = FindPersonAt(Where, 150.0);
		LookAt(Where);
		bDone = Target.IsValid();
	}
	else if (What == TEXT("shoot"))
	{
		const APawn* One = Target.Get();
		if (!One || IsLow(*One) || T() > 9.0)
		{
			AllUp();
			bDone = true;
		}
		else
		{
			LookAt(One->GetActorLocation() + FVector(0.0, 0.0, 20.0));
			Key(EKeys::RightMouseButton, true);
			const bool bPull = T() > 1.5 && FMath::Fmod(T() - 1.5, 0.9) < 0.15;
			Shots += bPull && !Held.Contains(EKeys::LeftMouseButton) ? 1 : 0;
			Key(EKeys::LeftMouseButton, bPull);
		}
	}
	else if (What == TEXT("enter"))
	{
		LookAt(Where);
		if (T() > 1.5)
		{
			Key(EKeys::E, T() < 1.65);
		}
		bDone = BCMissionWorld::VehicleOf(Me()) != nullptr;
	}
	else if (What == TEXT("surrender"))
	{
		if (IBCCombatantInterface* Hands = IBCCombatantInterface::Get(Me()))
		{
			// As the menu does it.
			Hands->RequestSurrender(true);
		}
		bDone = true;
	}
	else if (What == TEXT("picture"))
	{
		Picture(Words.IsValidIndex(2) ? Words[2] : FString(TEXT("unknown")));
		bDone = true;
	}
	else
	{
		// "look": at that place, and stand still.
		LookAt(Where);
		bDone = T() > 0.3;
	}
	if (bDone)
	{
		AllUp();
		OrderDone = OrderHeard;
	}
}

// ---------------------------------------------------------------- the host

void FBCPairCheck::Write(const FString& Line) const
{
	UE_LOG(LogBC, Display, TEXT("PAIR %s"), *Line);
	// Written at once: a crash must not take it along.
	FFileHelper::SaveStringToFile(Line + TEXT("\n"), *(BCPairCheck::Folder() / TEXT("steps.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
}

void FBCPairCheck::Order(const FString& New)
{
	++OrderGiven;
	OrderText = New;
	// At once, and not with the next tenth of a second.
	NextTell = 0.0;
}

bool FBCPairCheck::IsDone() const
{
	return FCString::Atoi(*Heard(TEXT("done"))) >= OrderGiven;
}

void FBCPairCheck::Next()
{
	++Part;
	PartSince = FPlatformTime::Seconds();
}

void FBCPairCheck::Put(APawn* Person, const FVector& Feet, const FVector& Look) const
{
	if (IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person))
	{
		FVector Spot = Feet;
		BCMissionWorld::HasFloor(World(), Spot);
		Spot = BCMissionWorld::FreeSpot(World(), Spot, Person);
		Body->TeleportCharacter(Spot + FVector(0.0, 0.0, 96.0), (Look - Spot).GetSafeNormal2D().Rotation());
	}
}

void FBCPairCheck::PutBoth(const FVector& Feet, const FVector& Look, double Apart) const
{
	const FVector Ahead = (Look - Feet).GetSafeNormal2D();
	Put(Me(), Feet, Look);
	Put(Friend(), Feet + FVector(-Ahead.Y, Ahead.X, 0.0) * Apart, Look);
}

double FBCPairCheck::LimitOf(FName Step)
{
	return Step == TEXT("join") ? 230.0 : Step == TEXT("bank") ? 170.0 : Step == TEXT("again") ? 150.0 : Step == TEXT("shot") || Step == TEXT("arrest") ? 75.0 : 60.0;
}

void FBCPairCheck::Lead()
{
	const double Now = FPlatformTime::Seconds();
	if (!Steps.IsValidIndex(At))
	{
		if (!IsDone() && T() < 6.0)
		{
			// The last picture of the friend.
			return;
		}
		Write(TEXT("finished"));
		Order(TEXT("quit"));
		CloseAt = Now + 3.0;
		return;
	}
	const FName Step = Steps[At];
	if (!bBegun)
	{
		bBegun = true;
		bClean = false;
		CleanPart = Part = Stage = StagePart = StagesAgreed = 0;
		Stage = INDEX_NONE;
		Most = Best = Took = 0.0;
		Measured = -1.0;
		Target = nullptr;
		Car = nullptr;
		Note.Reset();
		Doubt.Reset();
		StepSince = PartSince = Now;
		Write(TEXT("begin ") + Step.ToString());
	}
	EResult Result = EResult::Going;
	if (Step != TEXT("join") && !bClean)
	{
		if (Clean())
		{
			bClean = true;
			StepSince = PartSince = Now;
		}
		else if (Now - StepSince > 45.0)
		{
			Note = Friend() ? TEXT("the two do not come to stand in the street") : TEXT("the friend is not there");
			Result = EResult::No;
		}
	}
	else
	{
		Result = Run();
		if (Result == EResult::Going && Now - StepSince > LimitOf(Step))
		{
			Result = EResult::No;
			Note = FString::Printf(TEXT("not done after %.0f s, it stopped at part %d: "), LimitOf(Step), Part) + Note;
		}
	}
	if (Result == EResult::Going && HeardAt > 0.0 && Now - HeardAt > 90.0)
	{
		Result = EResult::No;
		Note = TEXT("the second game does not answer any more. ") + Note;
	}
	if (Result == EResult::Going)
	{
		return;
	}
	AllUp();
	if (Result == EResult::No)
	{
		// How it ended, on both screens. A step that went well has taken its pictures at the moment that matters.
		Picture(Step.ToString() + TEXT("_NO"));
		Order(TEXT("picture ") + Step.ToString() + TEXT("_NO"));
	}
	Write(FString::Printf(TEXT("%s %s: %s [%.0f s]"), Result == EResult::Yes ? TEXT("yes") : TEXT("NO"), *Step.ToString(), *Note, Now - StepSince));
	bBegun = false;
	++At;
	PartSince = Now;
	if (Result == EResult::No && Step == TEXT("join") && !Friend())
	{
		// Without a friend there is nothing to compare.
		At = Steps.Num();
	}
}

FBCPairCheck::EResult FBCPairCheck::Run()
{
	const FName Step = Steps[At];
	if (Step == TEXT("join"))
	{
		return Join();
	}
	if (Step == TEXT("again"))
	{
		return Again();
	}
	if (!Me() || !Friend() || !FriendState())
	{
		Note = TEXT("one of the two has no body");
		return T() > 15.0 ? EResult::No : EResult::Going;
	}
	if (Step == TEXT("see"))
	{
		return See();
	}
	if (Step == TEXT("time"))
	{
		return Time();
	}
	if (Step == TEXT("shot"))
	{
		return Shot();
	}
	if (Step == TEXT("ride"))
	{
		return Ride();
	}
	if (Step == TEXT("bank"))
	{
		return Bank();
	}
	if (Step == TEXT("arrest"))
	{
		return Arrest();
	}
	Note = TEXT("there is no such step");
	return EResult::No;
}

bool FBCPairCheck::Clean()
{
	const double Now = FPlatformTime::Seconds();
	if (!Me() || !Friend() || !FriendState())
	{
		return false;
	}
	ClosePages();
	APawn* const Both[] = { Me(), Friend() };
	APlayerState* const States[] = { Player()->PlayerState, FriendState() };
	IBCLawInterface* Law = IBCLawInterface::Get(World());
	if (CleanPart == 0)
	{
		if (!IsDone() && Now - StepSince < 10.0)
		{
			// The picture of the step before.
			return false;
		}
		AllUp();
		for (int32 Index = 0; Index < 2; ++Index)
		{
			if (Law && Law->GetCustody(States[Index]) != EBCCustody::Free && Now - StepSince < 15.0)
			{
				// Handcuffs come off by themselves.
				return false;
			}
		}
		if (UBCMissionsComponent* Work = UBCMissionsComponent::Get(Player()))
		{
			if (ABCMissionRun* Old = Work->FindRunOf(Player()->PlayerState))
			{
				Old->GiveUp();
			}
		}
		for (int32 Index = 0; Index < 2; ++Index)
		{
			if (Law)
			{
				Law->ClearHeat(States[Index]);
				Law->SetSuppressed(BCPairCheck::LawReason, true, States[Index]);
			}
			if (IBCVehicleInterface* Ride = Cast<IBCVehicleInterface>(BCMissionWorld::VehicleOf(Both[Index])))
			{
				Ride->TryExit(Both[Index], true);
			}
			if (IBCCombatantInterface* Body = IBCCombatantInterface::Get(Both[Index]))
			{
				if (Body->GetCondition() != EBCCondition::Able)
				{
					Body->Revive(Body->GetMaxHealth());
				}
				Body->RestoreHealth(Body->GetMaxHealth());
				Body->SetHolstered(true);
			}
		}
		if (ABCGameState* Clock = World()->GetGameState<ABCGameState>(); Clock && (Clock->Hour < 9.f || Clock->Hour > 14.f))
		{
			Clock->SetClock(Clock->Day, 10.f);
		}
		CleanPart = 1;
		CleanSince = Now;
		return false;
	}
	if (CleanPart == 1)
	{
		if (Now - CleanSince < 1.0)
		{
			return false;
		}
		// Whoever is dead, afraid or fights would be part of the next step.
		TArray<AActor*> Away;
		for (TActorIterator<APawn> It(World()); It; ++It)
		{
			const IBCAIPerson* Person = Cast<IBCAIPerson>(*It);
			const EBCAIBehavior Does = Person ? Person->GetBehavior() : EBCAIBehavior();
			if (Person && !Person->IsEssential() && !BCMissionWorld::VehicleOf(*It) && FVector::Dist2D(It->GetActorLocation(), Me()->GetActorLocation()) < 8000.0
				&& (!Person->IsAliveAndUp() || Person->GetEnemyActor() || Does == EBCAIBehavior::Combat || Does == EBCAIBehavior::Flee || Does == EBCAIBehavior::Cower || Does == EBCAIBehavior::Surrender))
			{
				Away.Add(*It);
			}
		}
		for (AActor* One : Away)
		{
			One->Destroy();
		}
		const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World());
		if (const FBCPlace* Place = Things ? Things->FindPlace(BCPairCheck::Store) : nullptr)
		{
			const FVector Door = Place->GetDoorLocation();
			const FVector Out = (Door - Place->Transform.GetLocation()).GetSafeNormal2D();
			const FVector Along(-Out.Y, Out.X, 0.0);
			PutBoth(Door + Out * 700.0, Door + Out * 700.0 + Along * 1000.0, 200.0);
		}
		CleanPart = 2;
		CleanSince = Now;
		return false;
	}
	return Now - CleanSince > 2.5 && BCMissionWorld::ConditionOf(Friend()) == EBCCondition::Able && FMath::Abs(Me()->GetVelocity().Z) < 10.0;
}

FBCPairCheck::EResult FBCPairCheck::Join()
{
	const double Now = FPlatformTime::Seconds();
	UBCOnlineServiceBase* Online = UBCOnlineServiceBase::Get(World());
	if (!Online)
	{
		return EResult::Going;
	}
	if (Part == 0)
	{
		Note = TEXT("no game opens for others");
		if (Online->GetState() == EBCOnlineState::Hosting && Me() && !Online->GetCode().IsEmpty())
		{
			ClosePages();
			// The second game may still be starting: it reads this order when it is ready.
			Order(TEXT("join ") + Online->GetCode());
			Note = TEXT("nobody joins");
			Took = 0.0;
			Next();
		}
		else if (Online->GetState() != EBCOnlineState::Opening && World()->HasBegunPlay() && Now - StartAsked > 90.0 && T() > 3.0)
		{
			StartAsked = Now;
			Online->ChooseCast(TEXT("clyde"));
			Online->StartGame(FString(), EBCJoinAccess::Invited);
		}
	}
	else if (Part == 1)
	{
		ClosePages();
		Took = Took <= 0.0 && Heard(TEXT("tries")) == TEXT("1") ? Now : Took;
		if (!Heard(TEXT("error")).IsEmpty())
		{
			Note = TEXT("nobody joins. The second game says: ") + Heard(TEXT("error"));
		}
		if (Friend() && IsDone() && !Heard(TEXT("me")).IsEmpty())
		{
			Next();
		}
	}
	else if (T() > 2.0)
	{
		const bool bByCode = Heard(TEXT("tries")) == TEXT("1");
		Note = FString::Printf(TEXT("the second game joins %s after %.0f s"), bByCode ? TEXT("with the five letters") : TEXT("only with the address: the five letters found nothing"), Took > 0.0 ? Now - Took - T() : 0.0);
		Note += FString::Printf(TEXT(", and plays %s"), *FriendState()->CastId.ToString());
		return FriendState()->CastId == TEXT("bonnie") && bByCode ? EResult::Yes : EResult::No;
	}
	return EResult::Going;
}

FBCPairCheck::EResult FBCPairCheck::See()
{
	if (Part == 0)
	{
		Note = TEXT("the friend does not begin to walk");
		From = Me()->GetActorLocation();
		FriendFrom = Friend()->GetActorLocation();
		Player()->SetControlRotation((FriendFrom - From).Rotation());
		// Along the street, as both stand.
		Order(TEXT("walk ") + BCPairCheck::Text(FriendFrom + Friend()->GetActorForwardVector() * 3000.0));
		Next();
	}
	else if (Part == 1)
	{
		Most = FMath::Max(Most, Friend()->GetVelocity().Size2D());
		LookAt(Friend()->GetActorLocation());
		if (Took <= 0.0 && Most > 80.0 && T() > 1.2)
		{
			Took = 1.0;
			Picture(TEXT("see_friend_walks"));
		}
		if (IsDone())
		{
			Next();
		}
	}
	else if (Part == 2 && T() > 1.2)
	{
		// Both stand. Where is the friend here, and where are they on their own machine?
		const double Way = FVector::Dist2D(Friend()->GetActorLocation(), FriendFrom);
		const double Off = FVector::Dist2D(Friend()->GetActorLocation(), HeardPlace(TEXT("me")));
		if (Way < 100.0 || Most < 80.0 || Off > BCPairCheck::SamePlace)
		{
			Doubt += FString::Printf(TEXT("the host sees the friend walk %.1f m and stand %.0f cm from where the friend is. "), Way * 0.01, Off);
		}
		Best = Off;
		FriendFrom = HeardPlace(TEXT("friend"));
		Order(TEXT("look ") + BCPairCheck::Text(Me()->GetActorLocation() + Me()->GetActorForwardVector() * 200.0));
		Next();
	}
	else if (Part == 3 && IsDone() && T() > 1.0)
	{
		// Now the host, and the friend looks on.
		LookAt(Me()->GetActorLocation() + Me()->GetActorForwardVector() * 3000.0);
		Key(EKeys::W, true);
		Next();
	}
	else if (Part == 4)
	{
		if (T() > 1.2 && Took < 2.0)
		{
			Took = 2.0;
			Order(TEXT("picture see_host_walks"));
		}
		if (T() > 2.0)
		{
			AllUp();
			Next();
		}
	}
	else if (Part == 5 && T() > 1.5)
	{
		const double Way = FVector::Dist2D(HeardPlace(TEXT("friend")), FriendFrom);
		const double Off = FVector::Dist2D(HeardPlace(TEXT("friend")), Me()->GetActorLocation());
		if (Way < 100.0 || Off > BCPairCheck::SamePlace)
		{
			Doubt += FString::Printf(TEXT("the friend sees the host walk %.1f m and stand %.0f cm from where the host is. "), Way * 0.01, Off);
		}
		const FString Mine = ClothesOf(Me());
		const FString Theirs = ClothesOf(Friend());
		if (Mine != Heard(TEXT("friend_clothes")) || Mine.IsEmpty())
		{
			Doubt += FString::Printf(TEXT("the host wears \"%s\", and the friend sees \"%s\". "), *Mine, *Heard(TEXT("friend_clothes")));
		}
		if (Theirs != Heard(TEXT("my_clothes")) || Theirs.IsEmpty())
		{
			Doubt += FString::Printf(TEXT("the friend wears \"%s\", and the host sees \"%s\". "), *Heard(TEXT("my_clothes")), *Theirs);
		}
		Note = Doubt.IsEmpty() ? FString::Printf(TEXT("both see each other walk, in the same clothes on both screens; standing, the places differ by %.0f and %.0f cm"), Best, Off) : Doubt;
		return Doubt.IsEmpty() ? EResult::Yes : EResult::No;
	}
	return EResult::Going;
}

FBCPairCheck::EResult FBCPairCheck::Time()
{
	if (Part == 0)
	{
		Note = TEXT("the friend does not walk about");
		Order(TEXT("about ") + BCPairCheck::Text(Friend()->GetActorLocation()));
		Next();
	}
	else if (Part == 1)
	{
		LookAt(Friend()->GetActorLocation());
		if (T() > 5.0 && Took <= 0.0)
		{
			Took = 1.0;
			Picture(TEXT("time"));
		}
		if (IsDone())
		{
			const double Ping = HeardNumber(TEXT("ping"));
			const double Often = HeardNumber(TEXT("corrections"));
			const double Apart = FMath::Abs(World()->GetGameState()->GetServerWorldTimeSeconds() - FPlatformTime::Seconds() - HeardNumber(TEXT("clock"))) * 1000.0;
			Note = FString::Printf(TEXT("ping %.0f ms, the clocks of the two games are %.0f ms apart, and the host moves the friend back %.1f times a second while they walk about"), Ping, Apart, Often);
			Order(TEXT("picture time"));
			return Often >= 0.0 && Often <= 1.0 && Apart < 250.0 ? EResult::Yes : EResult::No;
		}
	}
	return EResult::Going;
}

FBCPairCheck::EResult FBCPairCheck::Shot()
{
	// First the host shoots and the friend looks on, then the other way round.
	const int32 Round = Part / 10;
	const int32 Now = Part % 10;
	const TCHAR* const Name = Round == 0 ? TEXT("shot_by_host") : TEXT("shot_by_friend");
	IBCAIService* People = IBCAIService::Get(World());
	IBCCombatantInterface* Arms = IBCCombatantInterface::Get(Round == 0 ? Me() : Friend());
	if (!People || !Arms)
	{
		return EResult::Going;
	}
	if (Now == 0)
	{
		Arms->GiveWeapon(TEXT("revolver"), 24, true);
		FVector Spot = Me()->GetActorLocation() - FVector(0.0, 0.0, 90.0) + Me()->GetActorForwardVector().GetSafeNormal2D() * 700.0;
		if (Round == 1)
		{
			// Not onto the first one.
			Spot += (Friend()->GetActorLocation() - Me()->GetActorLocation()).GetSafeNormal2D() * 250.0;
		}
		BCMissionWorld::HasFloor(World(), Spot);
		FBCAISpawn One;
		One.Transform = FTransform((Me()->GetActorLocation() - Spot).GetSafeNormal2D().Rotation(), Spot + FVector(0.0, 0.0, 95.0));
		One.Seed = 7300 + Round;
		One.Bravery = 0.3f;
		One.bPersistent = false;
		Target = People->SpawnNPC(One);
		Note = TEXT("nobody can be put into the street");
		if (!Target.IsValid())
		{
			return EResult::No;
		}
		Took = 0.0;
		Next();
	}
	else if (!Target.IsValid())
	{
		Note = FString::Printf(TEXT("%s: the one who was to be shot is gone"), Name);
		return EResult::No;
	}
	else if (Now == 1 && T() > 1.0)
	{
		Note = TEXT("the friend does not see the one who stands before the host");
		Order(TEXT("watch ") + BCPairCheck::Text(Target->GetActorLocation()));
		Next();
	}
	else if (Now == 2 && IsDone())
	{
		Note = FString::Printf(TEXT("%s: they do not fall"), Name);
		if (Round == 1)
		{
			Order(TEXT("shoot"));
		}
		Next();
	}
	else if (Now == 3)
	{
		LookAt(Target->GetActorLocation() + FVector(0.0, 0.0, 20.0));
		if (IsLow(*Target))
		{
			AllUp();
			Next();
		}
		else if (Round == 0)
		{
			Key(EKeys::RightMouseButton, true);
			Key(EKeys::LeftMouseButton, T() > 1.2 && FMath::Fmod(T() - 1.2, 0.9) < 0.15);
		}
		if (T() > 11.0)
		{
			AllUp();
			Note = Round == 0 ? FString(TEXT("the host shoots for ten seconds, and nobody falls"))
				: FString::Printf(TEXT("the friend shoots %d times at somebody seven metres away, and on the host nobody falls"), static_cast<int32>(HeardNumber(TEXT("shots"))));
			return EResult::No;
		}
	}
	else if (Now == 4 && T() > 3.0)
	{
		const bool bLow = Heard(TEXT("target_low")) == TEXT("1");
		const double Off = FVector::Dist2D(HipsOf(*Target), HeardPlace(TEXT("target")));
		if (!bLow || Off > BCPairCheck::SameFall)
		{
			Doubt += bLow ? FString::Printf(TEXT("%s: the bodies lie %.1f m apart on the two screens. "), Name, Off * 0.01) : FString::Printf(TEXT("%s: on the friend's screen they do not lie on the ground. "), Name);
		}
		(Round == 0 ? Most : Best) = Off;
		Picture(Name);
		Order(FString(TEXT("picture ")) + Name);
		Next();
	}
	else if (Now == 5 && T() > 1.0 && IsDone())
	{
		Arms->SetHolstered(true);
		if (Round == 0)
		{
			Part = 10;
			PartSince = FPlatformTime::Seconds();
			return EResult::Going;
		}
		Note = Doubt.IsEmpty() ? FString::Printf(TEXT("each shoots somebody, and the other sees them fall. The bodies lie %.0f and %.0f cm apart on the two screens"), Most, Best) : Doubt;
		return Doubt.IsEmpty() ? EResult::Yes : EResult::No;
	}
	return EResult::Going;
}

FBCPairCheck::EResult FBCPairCheck::Ride()
{
	UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(World());
	IBCVehicleInterface* Motor = Cast<IBCVehicleInterface>(Car.Get());
	if (!Vehicles)
	{
		return EResult::Going;
	}
	if (Part == 0)
	{
		FVector Where = Me()->GetActorLocation();
		float Yaw = 0.f;
		BCMissionWorld::Ground(World(), Where, EBCPlaceSlot::Road, Yaw, true);
		FBCVehicleSpawn Spawn;
		Spawn.Model = TEXT("ford_v8_sedan");
		Spawn.Transform = FTransform(FRotator(0.0, Yaw, 0.0), Where + FVector(0.0, 0.0, 30.0));
		Car = Vehicles->SpawnVehicle(Spawn);
		Note = TEXT("no car can be put into the street");
		if (!Car.IsValid())
		{
			return EResult::No;
		}
		Next();
		return EResult::Going;
	}
	if (!Motor)
	{
		Note = TEXT("the car is gone");
		return EResult::No;
	}
	if (Part == 1 && T() > 1.5)
	{
		// The wheel for the host. That E opens a car is a step of check_next.sh.
		const FVector Door = Motor->GetDoorTransform(0).GetLocation();
		Put(Me(), Door + (Door - Car->GetActorLocation()).GetSafeNormal2D() * 60.0, Car->GetActorLocation());
		Next();
	}
	else if (Part == 2 && T() > 0.7)
	{
		Motor->TryEnter(Me(), 0);
		Note = TEXT("the host does not get in");
		Next();
	}
	else if (Part == 3 && Motor->GetSeatPhase(0) == EBCSeatPhase::Seated)
	{
		const FVector Door = Motor->GetDoorTransform(1).GetLocation();
		Put(Friend(), Door + (Door - Car->GetActorLocation()).GetSafeNormal2D() * 60.0, Car->GetActorLocation());
		Next();
	}
	else if (Part == 4 && T() > 1.0)
	{
		Order(TEXT("enter ") + BCPairCheck::Text(Car->GetActorLocation() + FVector(0.0, 0.0, 60.0)));
		Note = TEXT("the friend presses E at the door and does not get in");
		Next();
	}
	else if (Part == 5)
	{
		const int32 Seat = Motor->FindSeatOf(Friend());
		FBCVehicleReadout Readout;
		Motor->GetReadout(Readout);
		if (Seat > 0 && Motor->GetSeatPhase(Seat) == EBCSeatPhase::Seated && IsDone())
		{
			Note = TEXT("both sit, and the engine does not start");
			if (Readout.bEngineOn)
			{
				From = Car->GetActorLocation();
				Took = 0.0;
				Key(EKeys::W, true);
				Next();
			}
		}
	}
	else if (Part == 6)
	{
		if (T() > 3.0 && Took <= 0.0)
		{
			Took = 1.0;
			Picture(TEXT("ride"));
			Order(TEXT("picture ride"));
		}
		if (T() > 4.0)
		{
			AllUp();
			Key(EKeys::SpaceBar, true);
			Next();
		}
	}
	else if (Part == 7 && T() > 3.5)
	{
		AllUp();
		const double Way = FVector::Dist2D(Car->GetActorLocation(), From);
		const double Off = FVector::Dist2D(Car->GetActorLocation(), HeardPlace(TEXT("car")));
		const double Beside = HeardNumber(TEXT("in_car"));
		const bool bSits = !Heard(TEXT("car")).IsEmpty() && Motor->FindSeatOf(Friend()) > 0;
		Note = FString::Printf(TEXT("the host drives %.0f m, the friend %s; the car stands %.0f cm apart on the two screens, and the friend sits %.0f cm from its middle"), Way * 0.01,
			bSits ? TEXT("comes along") : TEXT("is not in the car any more"), Off, Beside);
		return bSits && Way > 500.0 && Off < 100.0 && Beside < 200.0 ? EResult::Yes : EResult::No;
	}
	return EResult::Going;
}

FBCPairCheck::EResult FBCPairCheck::Bank()
{
	UBCMissionsComponent* Work = UBCMissionsComponent::Get(Player());
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World());
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(World());
	ABCPlayerState* Mine = Cast<ABCPlayerState>(Player()->PlayerState);
	const FName Job = BCTestMap::GetSliceMission(World());
	if (!Work || !Things || !Economy || !Mine)
	{
		return EResult::Going;
	}
	ABCMissionRun* Run = Work->FindRunOf(Mine);
	if (Part == 0)
	{
		MineBefore = Mine->Money;
		TheirsBefore = FriendState()->Money;
		Note = FString::Printf(TEXT("%s does not begin"), *Job.ToString());
		if (Work->StartMission(Job, Mine))
		{
			Next();
		}
		else if (T() > 20.0)
		{
			return EResult::No;
		}
		return EResult::Going;
	}
	if (Part == 1)
	{
		if (!Run || !Run->IsMember(FriendState()))
		{
			Note = TEXT("the friend is not in the job");
			return T() > 8.0 ? EResult::No : EResult::Going;
		}
		Stage = INDEX_NONE;
		Next();
	}
	const double Now = FPlatformTime::Seconds();
	if (Part == 2)
	{
		if (!Run || Run->Phase == EBCRunPhase::Passed || Run->Phase == EBCRunPhase::Over)
		{
			AllUp();
			Next();
			return EResult::Going;
		}
		if (Run->Phase == EBCRunPhase::Failed)
		{
			Note = TEXT("the job fails: ") + Run->Result.Text;
			return EResult::No;
		}
		const FBCStageDef* Def = Run->GetStage();
		if (!Def)
		{
			return EResult::Going;
		}
		if (Run->StageIndex != Stage)
		{
			AllUp();
			Stage = Run->StageIndex;
			StageSince = Now;
			StagePart = 0;
		}
		const double Since = Now - StageSince;
		Note = FString::Printf(TEXT("the job stops at \"%s\""), *Run->GetObjectiveText());
		const bool bSame = FCString::Atoi(*Heard(TEXT("stage"))) == Stage && Heard(TEXT("goal")) == Run->GetObjectiveText();
		if (Since < 4.0 && !bSame)
		{
			return EResult::Going;
		}
		if (StagePart == 0)
		{
			StagePart = 1;
			if (bSame)
			{
				++StagesAgreed;
			}
			else
			{
				Doubt += FString::Printf(TEXT("at \"%s\" the friend's screen says \"%s\". "), *Run->GetObjectiveText(), *Heard(TEXT("goal")));
			}
		}
		const FBCPlace* House = Things->FindPlace(TEXT("grapevine_bank"));
		if ((Def->Type != EBCStageType::HoldUp && Def->Type != EBCStageType::Rob) || !House)
		{
			// The way there and back, and the talking, are played by the test of the bank. Here only: does it go on for both?
			if (Since > 1.0)
			{
				Run->DebugCompleteStage(0);
			}
			return EResult::Going;
		}
		const FVector Middle = House->Transform.GetLocation();
		const bool bGuard = Def->Type == EBCStageType::HoldUp;
		APawn* Whom = Target.Get();
		if (StagePart == 1)
		{
			Whom = nullptr;
			for (TActorIterator<APawn> It(World()); It; ++It)
			{
				const IBCAIPerson* Person = Cast<IBCAIPerson>(*It);
				if (Person && Person->IsAliveAndUp() && Person->GetAIRole() == (bGuard ? EBCAIRole::Guard : EBCAIRole::Clerk) && House->Contains(It->GetActorLocation(), 0.f))
				{
					Whom = *It;
					break;
				}
			}
			Target = Whom;
			if (!Whom && Since < 8.0)
			{
				return EResult::Going;
			}
			if (IBCCombatantInterface* Arms = IBCCombatantInterface::Get(Me()))
			{
				Arms->GiveWeapon(TEXT("revolver"), 24, true);
			}
			const FVector There = Whom ? Whom->GetActorLocation() : Middle;
			const FBCMark* Counter = nullptr;
			for (const FBCMark& Mark : House->Marks)
			{
				if (!bGuard && Mark.Kind == TEXT("counter") && (!Counter || FVector::DistSquared(Mark.Location, There) < FVector::DistSquared(Counter->Location, There)))
				{
					Counter = &Mark;
				}
			}
			PutBoth(Counter ? Counter->Location : There + (Middle - There).GetSafeNormal2D() * 280.0 - FVector(0.0, 0.0, 60.0), There, 120.0);
			StagePart = 2;
			StageSince = Now;
			return EResult::Going;
		}
		if (StagePart == 2)
		{
			if (Whom)
			{
				LookAt(Whom->GetActorLocation() + FVector(0.0, 0.0, 25.0));
			}
			Key(EKeys::RightMouseButton, Since > 1.0);
			const FBCRobberyView* Robbery = Economy->GetRobberies().FindByPredicate([](const FBCRobberyView& View) { return View.Place == TEXT("grapevine_bank"); });
			if (bGuard && Since > 15.0)
			{
				Doubt += TEXT("the guard does not give up when a gun points at him. ");
				Run->DebugCompleteStage(0);
				StagePart = 4;
			}
			else if (!bGuard && ((Robbery && Robbery->Taken > 0 && Robbery->Taken >= FMath::RoundToInt64(Def->MinMoney * 100.0)) || Since > 45.0))
			{
				AllUp();
				Took = Robbery ? Robbery->Taken / 100.0 : 0.0;
				if (Took <= 0.0)
				{
					Note = TEXT("the clerk gives no money");
					return EResult::No;
				}
				Picture(TEXT("bank_money"));
				Order(TEXT("picture bank_money"));
				StagePart = 3;
				StageSince = Now;
			}
			return EResult::Going;
		}
		if (StagePart == 3 && Since > 1.0)
		{
			// Out of the door, along the street.
			const FVector Door = House->GetDoorLocation();
			const FVector Out = (Door - Middle).GetSafeNormal2D();
			PutBoth(Door + Out * 600.0 + FVector(-Out.Y, Out.X, 0.0) * 1350.0, Door, 150.0);
			StagePart = 4;
			StageSince = Now;
		}
		else if (StagePart == 4 && Since > 8.0)
		{
			Doubt += TEXT("with the money in the street the job did not go on by itself. ");
			Run->DebugCompleteStage(0);
			StageSince = Now;
		}
		return EResult::Going;
	}
	if (Part == 3 && T() > 4.0)
	{
		const int64 MineMore = Mine->Money - MineBefore;
		const int64 TheirsMore = FriendState()->Money - TheirsBefore;
		if (MineMore <= 0 || TheirsMore <= 0)
		{
			Doubt += TEXT("not both were paid. ");
		}
		if (FCString::Atoi64(*Heard(TEXT("money"))) != FriendState()->Money)
		{
			Doubt += FString::Printf(TEXT("the friend's own screen says $%.2f instead of $%.2f. "), FCString::Atoi64(*Heard(TEXT("money"))) / 100.0, FriendState()->Money / 100.0);
		}
		Note = Doubt + FString::Printf(TEXT("$%.2f from the bank; both in the job, the same goal on both screens at %d steps; the host has $%.2f more and the friend $%.2f"), Took, StagesAgreed, MineMore / 100.0, TheirsMore / 100.0);
		Picture(TEXT("bank_end"));
		Order(TEXT("picture bank_end"));
		return Doubt.IsEmpty() ? EResult::Yes : EResult::No;
	}
	return EResult::Going;
}

FBCPairCheck::EResult FBCPairCheck::Arrest()
{
	IBCLawInterface* Law = IBCLawInterface::Get(World());
	const APlayerState* Other = FriendState();
	if (!Law)
	{
		return EResult::Going;
	}
	const EBCCustody Custody = Law->GetCustody(Other);
	if (Part == 0)
	{
		Law->SetSuppressed(BCPairCheck::LawReason, false, Other);
		Law->SetHeat(Other, 1.6f);
		Law->SpawnPolice(TEXT("deputy"), Friend()->GetActorLocation(), 1);
		Note = TEXT("nobody arrests the friend, who has the hands up");
		Next();
	}
	else if (Part == 1 && T() > 2.0)
	{
		Order(TEXT("surrender"));
		Next();
	}
	else if (Part == 2)
	{
		LookAt(Friend()->GetActorLocation());
		if (Custody != EBCCustody::Free)
		{
			Took = T();
			Note = TEXT("the friend is in handcuffs and is never let go");
			Next();
		}
		else if (T() > 5.0 && Law->GetHeat(Other) < 0.5f)
		{
			Note = FString::Printf(TEXT("nobody came: the friend is free to go after %.0f s with the hands up"), T());
			return EResult::No;
		}
	}
	else if (Part == 3)
	{
		LookAt(Friend()->GetActorLocation());
		if (T() > 1.5 && Most <= 0.0)
		{
			Most = 1.0;
			Picture(TEXT("arrest"));
			Order(TEXT("picture arrest"));
		}
		if (Custody == EBCCustody::Free)
		{
			Best = T();
			Next();
		}
	}
	else if (Part == 4 && T() > 4.0)
	{
		const double Off = FVector::Dist2D(Friend()->GetActorLocation(), HeardPlace(TEXT("me")));
		if (Off > BCPairCheck::SamePlace)
		{
			Doubt = FString::Printf(TEXT("the friend stands %.1f m from where the host sees them. "), Off * 0.01);
		}
		FriendFrom = Friend()->GetActorLocation();
		Order(TEXT("walk ") + BCPairCheck::Text(FriendFrom + Friend()->GetActorForwardVector() * 3000.0));
		Next();
	}
	else if (Part == 5 && IsDone() && T() > 2.5)
	{
		const double Way = FVector::Dist2D(Friend()->GetActorLocation(), FriendFrom);
		if (Way < 100.0 && Measured < 3.0)
		{
			// Perhaps a wall: a quarter turn, and again.
			Measured = FMath::Max(0.0, Measured) + 1.0;
			Order(TEXT("walk ") + BCPairCheck::Text(FriendFrom + Friend()->GetActorForwardVector().RotateAngleAxis(90.0, FVector::UpVector) * 3000.0));
			PartSince = FPlatformTime::Seconds();
			return EResult::Going;
		}
		if (Way < 100.0)
		{
			Doubt += TEXT("the friend cannot walk afterwards. ");
		}
		if (Law->GetHeat(Other) >= 1.f)
		{
			Doubt += TEXT("the friend still has stars. ");
		}
		Law->SetSuppressed(BCPairCheck::LawReason, true, Other);
		Note = Doubt + FString::Printf(TEXT("handcuffs after %.0f s, free again %.0f s later, and walks %.1f m"), Took, Best, Way * 0.01);
		return Doubt.IsEmpty() && Best < 12.0 ? EResult::Yes : EResult::No;
	}
	return EResult::Going;
}

FBCPairCheck::EResult FBCPairCheck::Again()
{
	const UBCOnlineServiceBase* Online = UBCOnlineServiceBase::Get(World());
	if (!Online || !Me())
	{
		return EResult::Going;
	}
	if (Part == 0)
	{
		if (!FriendState())
		{
			return EResult::Going;
		}
		CastBefore = FriendState()->CastId;
		TheirsBefore = FriendState()->Money;
		Order(TEXT("leave"));
		Note = TEXT("the friend leaves, and still stands there on the host's screen");
		Next();
	}
	else if (Part == 1 && !Friend() && IsDone())
	{
		Took = T();
		Next();
	}
	else if (Part == 2 && T() > 3.0)
	{
		Picture(TEXT("again_gone"));
		Order(TEXT("join ") + Online->GetCode());
		Note = TEXT("the friend does not come in again");
		Next();
	}
	else if (Part == 3)
	{
		if (!Heard(TEXT("error")).IsEmpty())
		{
			Note = TEXT("the friend does not come in again. Their game says: ") + Heard(TEXT("error"));
		}
		if (Friend() && IsDone())
		{
			Best = T();
			Next();
		}
	}
	else if (Part == 4 && T() > 5.0)
	{
		if (!Friend() || !FriendState())
		{
			Note = TEXT("the friend came in and is gone again");
			return EResult::No;
		}
		const double Off = FVector::Dist2D(Friend()->GetActorLocation(), HeardPlace(TEXT("me")));
		if (FriendState()->CastId != CastBefore)
		{
			Doubt += FString::Printf(TEXT("they were %s and are %s now. "), *CastBefore.ToString(), *FriendState()->CastId.ToString());
		}
		if (FriendState()->Money != TheirsBefore)
		{
			Doubt += FString::Printf(TEXT("they had $%.2f and have $%.2f now. "), TheirsBefore / 100.0, FriendState()->Money / 100.0);
		}
		if (Off > BCPairCheck::SamePlace)
		{
			Doubt += FString::Printf(TEXT("they stand %.1f m from where the host sees them. "), Off * 0.01);
		}
		Note = Doubt + FString::Printf(TEXT("gone after %.0f s, in again %.0f s after asking"), Took, Best);
		Picture(TEXT("again_back"));
		Order(TEXT("picture again_back"));
		return Doubt.IsEmpty() ? EResult::Yes : EResult::No;
	}
	return EResult::Going;
}

#endif

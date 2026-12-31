#include "BCPeopleSubsystem.h"

#include "BCCsv.h"
#include "BCFall.h"
#include "BCBrainComponent.h"
#include "BCCrowdSubsystem.h"
#include "BCEventSubsystem.h"
#include "BCGangSubsystem.h"
#include "BCNPCActs.h"
#include "BCNPCCharacter.h"
#include "BCNPCController.h"
#include "BCPopulationBubble.h"
#include "BCReady.h"
#include "BCSight.h"
#include "BCTrafficSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "TimerManager.h"

bool UBCPeopleSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBCPeopleSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCPeopleSubsystem, STATGROUP_Tickables);
}

void UBCPeopleSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	BCReady::Watch(TEXT("people"), this, [this](FString& Words)
	{
		const APlayerController* Player = GetWorld()->GetFirstPlayerController();
		const APawn* Here = Player ? Player->GetPawn() : nullptr;
		int32 Full = 0;
		TArray<FString> Faults;
		for (const TWeakObjectPtr<ABCNPCCharacter>& Weak : People)
		{
			const ABCNPCCharacter* Person = Weak.Get();
			if (!Person)
			{
				continue;
			}
			++Full;
			const USkeletalMeshComponent* Mesh = Person->GetMesh();
			const TCHAR* Fault = !Mesh->GetSkeletalMeshAsset() ? TEXT(" has no body") : !Mesh->GetAnimInstance() ? TEXT(" does not move") : !BCFall::IsWhole(Mesh->GetPhysicsAsset()) ? TEXT(" cannot fall") : nullptr;
			if (Fault)
			{
				Faults.AddUnique(Person->GetIdentity().Look.ToString() + Fault);
			}
		}
		const UBCCrowdSubsystem* Crowd = GetWorld()->GetSubsystem<UBCCrowdSubsystem>();
		const int32 Near = Crowd && Here ? Crowd->Count(Here->GetActorLocation(), 15000.f) : 0;
		Words = FString::Printf(TEXT("%d whole people, %d passers-by within 150 m"), Full, Near) + (Faults.IsEmpty() ? FString() : TEXT(". ") + FString::Join(Faults, TEXT(", ")));
		return !Faults.IsEmpty() ? BCReady::EAnswer::No : Full + Near > 0 ? BCReady::EAnswer::Yes : BCReady::EAnswer::No;
	});
	const UBCPopulationAsset* Asset = GetPopulation();
	TArray<FSoftObjectPath> Paths;
	const auto Want = [&Paths](const FSoftObjectPath& Path)
	{
		if (!Path.IsNull())
		{
			Paths.AddUnique(Path);
		}
	};
	const bool bScreen = InWorld.GetNetMode() != NM_DedicatedServer;
	for (const FBCPersonLook& Look : Asset->Looks)
	{
		for (const FBCPersonDress& Clothes : Look.Dresses)
		{
			for (const TSoftObjectPtr<USkeletalMesh>& Piece : Clothes.Pieces) { Want(Piece.ToSoftObjectPath()); }
			for (const TSoftObjectPtr<UAnimBankData>& Bank : Clothes.CrowdAnims) { if (bScreen) { Want(Bank.ToSoftObjectPath()); } }
		}
		for (const TPair<FName, TSoftObjectPtr<UAnimSequence>>& Clip : Look.Clips) { Want(Clip.Value.ToSoftObjectPath()); }
		Want(Look.AnimClass.ToSoftObjectPath());
	}
	for (const FBCTrafficModel& Car : Asset->Vehicles)
	{
		Want(Car.Body.ToSoftObjectPath());
		// The parts are only drawn when there is no merged body.
		if (Car.Body.IsNull())
		{
			Want(Car.Parts.ToSoftObjectPath());
		}
		Want(Car.Wheel.ToSoftObjectPath());
	}
	Want(Asset->Nothing.ToSoftObjectPath());
	// The trees by which people think; without them the same rules run in code.
	for (const TCHAR* Tree : { TEXT("ST_Civilian"), TEXT("ST_Clerk"), TEXT("ST_Guard"), TEXT("ST_Police"), TEXT("ST_Gunman"), TEXT("ST_Companion") })
	{
		const FString Package = UBCAISettings::Get().StateTreeFolder / Tree;
		if (FPackageName::DoesPackageExist(Package))
		{
			Want(FSoftObjectPath(Package + TEXT(".") + Tree));
		}
	}
	if (bScreen)
	{
		TArray<FSoftObjectPath> Things;
		BCNPCActs::GetModels(Things);
		for (const FSoftObjectPath& Thing : Things)
		{
			// Not made yet is no mistake: they do it with empty hands.
			if (FPackageName::DoesPackageExist(Thing.GetLongPackageName()))
			{
				Want(Thing);
			}
		}
	}
	Want(UBCAISettings::Get().StandInMesh.ToSoftObjectPath());
	Want(UBCAISettings::Get().StandInCar.ToSoftObjectPath());
	if (Paths.Num() > 0)
	{
		Wardrobe = UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths, FStreamableDelegate());
	}
	UBCEventSubsystem* Events = bScreen ? UBCEventSubsystem::Get(this) : nullptr;
	for (const TCHAR* Name : { TEXT("BC.Event.CombatFX.Shot"), TEXT("BC.Event.CombatFX.Explosion"), TEXT("BC.Event.VehicleFX.Horn") })
	{
		const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(Name, false);
		if (Events && Tag.IsValid())
		{
			Ears.Emplace(Tag, Events->Listen(Tag, FBCEventDelegate::FDelegate::CreateUObject(this, &UBCPeopleSubsystem::OnBang)));
		}
	}
}

void UBCPeopleSubsystem::Deinitialize()
{
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Ear : Ears)
		{
			Events->StopListening(Ear.Key, Ear.Value);
		}
	}
	Ears.Reset();
	if (Wardrobe.IsValid())
	{
		Wardrobe->ReleaseHandle();
		Wardrobe.Reset();
	}
	Super::Deinitialize();
}

// ---- looks

UBCPopulationAsset* UBCPeopleSubsystem::GetPopulation() const
{
	if (!Population)
	{
		Population = UBCAISettings::Get().Population.LoadSynchronous();
	}
	if (!Population)
	{
		// The names are the contract; the bodies come with the asset.
		Population = NewObject<UBCPopulationAsset>(const_cast<UBCPeopleSubsystem*>(this));
		const auto Look = [this](const TCHAR* Id, bool bFemale, const FVector& Share)
		{
			FBCPersonLook& Entry = Population->Looks.AddDefaulted_GetRef();
			Entry.Id = Id;
			Entry.bFemale = bFemale;
			Entry.CrowdShare = Share;
		};
		Look(TEXT("man_town"), false, FVector(6, 4, 1));
		Look(TEXT("woman_town"), true, FVector(6, 4, 1));
		Look(TEXT("worker"), false, FVector(3, 2, 1));
		Look(TEXT("farmer"), false, FVector(0.5, 3, 5));
		Look(TEXT("woman_country"), true, FVector(0.5, 3, 4));
		Look(TEXT("hobo"), false, FVector(0.7, 0.6, 1));
		Look(TEXT("banker"), false, FVector(1, 0.3, 0));
		Look(TEXT("waitress"), true, FVector(0.4, 0.3, 0));
		Look(TEXT("preacher"), false, FVector(0.2, 0.2, 0.1));
		Look(TEXT("guard"), false, FVector::ZeroVector);
		Look(TEXT("deputy"), false, FVector::ZeroVector);
		Look(TEXT("police"), false, FVector::ZeroVector);
		Look(TEXT("ranger"), false, FVector::ZeroVector);
		Look(TEXT("hamer"), false, FVector::ZeroVector);
		Look(TEXT("gangster"), false, FVector::ZeroVector);
		Look(TEXT("moonshiner"), false, FVector::ZeroVector);
		Look(TEXT("doctor"), false, FVector::ZeroVector);

		const auto Car = [this](const TCHAR* Id, float Pace, float TopSpeed, const FVector& Half, const FVector& Share, std::initializer_list<uint32> Paints)
		{
			FBCTrafficModel& Entry = Population->Vehicles.AddDefaulted_GetRef();
			Entry.Id = Id;
			Entry.Pace = Pace;
			Entry.TopSpeed = TopSpeed;
			Entry.HalfSize = Half;
			Entry.Share = Share;
			for (const uint32 Paint : Paints)
			{
				Entry.Paints.Add(FColor(static_cast<uint8>(Paint >> 16), static_cast<uint8>(Paint >> 8), static_cast<uint8>(Paint)));
			}
		};
		Car(TEXT("ford_model_t"), 0.72f, 1500.f, FVector(165, 85, 95), FVector(3, 6, 7), {0x0d0d0e, 0x111110});
		Car(TEXT("ford_model_a"), 0.95f, 2200.f, FVector(191, 88, 92), FVector(7, 6, 5.5), {0x33402f, 0x1c2338, 0x4b3b2b, 0x141414, 0x5d5a4c});
		Car(TEXT("chevrolet_confederate"), 0.98f, 2300.f, FVector(197, 88, 87), FVector(4, 2, 1), {0x6e5a3f, 0x2b3f56, 0x3f2520, 0x55604a});
		Car(TEXT("plymouth"), 1.0f, 2400.f, FVector(208, 89, 83), FVector(3, 1.5, 1), {0x5a1c22, 0x274034, 0x23304d, 0x6c6858});
		Car(TEXT("ford_v8_sedan"), 1.08f, 2600.f, FVector(204, 90, 86), FVector(2, 1, 0.6), {0xa58f66, 0x1b1c1f, 0x26364a, 0x43151a, 0x2f3c30});
		Car(TEXT("packard"), 1.05f, 2600.f, FVector(265, 99, 94), FVector(1, 0.2, 0.1), {0x0f1013, 0x1b2338, 0x32120f, 0x2b2f28});
		Car(TEXT("buick_roadster"), 1.1f, 2700.f, FVector(217, 93, 75), FVector(1, 0.4, 0.3), {0xcfc19a, 0x6d1d1c, 0x2c4a45, 0xb5a36c});
		Car(TEXT("truck_flatbed"), 0.82f, 1700.f, FVector(260, 94, 99), FVector(2, 2, 3), {0x3c4a38, 0x5a2a1c, 0x2f3b4c, 0x6b6552});
		Car(TEXT("truck_mail"), 0.85f, 1600.f, FVector(257, 96, 114), FVector(0.6, 0.4, 0.3), {0x2f3a26});
		Population->Vehicles.Last().Base = FVector(-20, 0, 0);
		Car(TEXT("truck_oil"), 0.78f, 1600.f, FVector(260, 94, 99), FVector(0.5, 0.4, 1), {0x8a1c14, 0x1f4a2e});
		Car(TEXT("bus"), 0.86f, 1700.f, FVector(406, 114, 151), FVector(0.8, 0.1, 0.4), {0x23456b, 0x6a231c, 0x2d5038});
		Population->Vehicles.Last().Base = FVector(-170, 0, -4);
		// The 1920s: with the Model T about half of what drives by, as in 1932. The same numbers as in BCVehicles1920sTraffic.inl and bc/ai.py.
		Car(TEXT("ford_tt_truck"), 0.62f, 1107.f, FVector(234, 89, 97), FVector(0.4f, 2.2f, 4.5f), {0x15171a, 0x2c3a2e, 0x3a2018, 0x24303a});
		Car(TEXT("dodge_touring"), 0.84f, 1845.f, FVector(205, 82, 92), FVector(1.5f, 3, 4), {0x23282b, 0x2f3a2c, 0x33251c, 0x3d3a33});
		Car(TEXT("chevrolet_superior"), 0.86f, 1804.f, FVector(192, 82, 91), FVector(3, 4, 3), {0x2d4a5a, 0x3d4a35, 0x5a2a22, 0x55504a, 0x1a1b1d});
		Car(TEXT("essex_coach"), 0.9f, 2050.f, FVector(195, 82, 93), FVector(4, 3, 1.5f), {0x4a5238, 0x26364a, 0x4a2420, 0x4d463c, 0x17181a});
		Car(TEXT("mack_ac"), 0.55f, 1025.f, FVector(282, 104, 122), FVector(1.2f, 0.4f, 0.5f), {0x2a3d2c, 0x1f2c3c, 0x5a2018, 0x4b4a3e});
		Car(TEXT("studebaker_commander"), 1.f, 2600.f, FVector(215, 82, 92), FVector(2.4f, 1.4f, 0.6f), {0x3b1f22, 0x1f2f3c, 0x2c3a2c, 0x4f473a, 0x141517});
		Car(TEXT("cadillac_341"), 1.02f, 2600.f, FVector(246, 86, 92), FVector(1.1f, 0.25f, 0.1f), {0x1d3328, 0x121315, 0x2a1518, 0x1c2536, 0x4a4438});
		Car(TEXT("packard_roadster"), 1.1f, 2600.f, FVector(234, 86, 77), FVector(0.6f, 0.15f, 0.1f), {0xb7a77c, 0x7d1f1a, 0x25364a, 0x1c1d20, 0x6f7a66});
	}
	return Population;
}

const FBCPersonLook* UBCPeopleSubsystem::FindLook(FName Id) const
{
	const UBCPopulationAsset* Asset = GetPopulation();
	int32 Index = Asset->FindLook(Id);
	if (Index == INDEX_NONE && Id == TEXT("hamer"))
	{
		// Until he has a body of his own he looks like any Ranger, not like a passer-by.
		Index = Asset->FindLook(TEXT("ranger"));
	}
	if (Index == INDEX_NONE)
	{
		Index = Asset->FindLook(TEXT("man_town"));
	}
	return Asset->Looks.IsValidIndex(Index) ? &Asset->Looks[Index] : nullptr;
}

const FBCPersonLook* UBCPeopleSubsystem::FindDressedLook(FName Id) const
{
	const auto Has = [](const FBCPersonLook& Look)
	{
		return Look.Dresses.ContainsByPredicate([](const FBCPersonDress& Dress) { return Dress.Pieces.Num() > 0 && Dress.Pieces[0].LoadSynchronous() != nullptr; });
	};
	const FBCPersonLook* Wanted = FindLook(Id);
	if (!Wanted || Has(*Wanted))
	{
		return Wanted;
	}
	static TSet<FName> Said;
	if (!Said.Contains(Id))
	{
		Said.Add(Id);
		UE_LOG(LogBCAI, Error, TEXT("People: %s has no body. Somebody else's is shown. Run build_all.py: characters, ai"), *Id.ToString());
	}
	const FBCPersonLook* Other = nullptr;
	for (const FBCPersonLook& Look : GetPopulation()->Looks)
	{
		if (Has(Look) && (!Other || (Look.bFemale == Wanted->bFemale && Other->bFemale != Wanted->bFemale)))
		{
			Other = &Look;
		}
	}
	return Other ? Other : Wanted;
}

void UBCPeopleSubsystem::HideCovered(USkinnedMeshComponent& Mesh, const FBCPersonDress& Dress) const
{
	UMaterialInterface* Nothing = Dress.HiddenSlots.Num() ? GetPopulation()->Nothing.LoadSynchronous() : nullptr;
	for (const FName Slot : Dress.HiddenSlots)
	{
		const int32 Index = Nothing ? Mesh.GetMaterialIndex(Slot) : INDEX_NONE;
		if (Index != INDEX_NONE)
		{
			Mesh.SetMaterial(Index, Nothing);
		}
	}
}

void UBCPeopleSubsystem::TakeHat(USkeletalMeshComponent& Mesh, bool bOff) const
{
	UMaterialInterface* Nothing = bOff && GetPopulation() ? GetPopulation()->Nothing.LoadSynchronous() : nullptr;
	if (bOff && !Nothing)
	{
		return;
	}
	const TArray<FName> Slots = Mesh.GetMaterialSlotNames();
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		if (Slots[Index].ToString().StartsWith(TEXT("felt_hat")))
		{
			// Null: back to what the mesh itself wears.
			Mesh.SetMaterial(Index, Nothing);
		}
	}
}

bool UBCPeopleSubsystem::Dress(USkeletalMeshComponent& Leader, const FBCPersonLook& Look, uint32 Seed, TArray<TObjectPtr<USkeletalMeshComponent>>& Followers) const
{
	for (const TObjectPtr<USkeletalMeshComponent>& Old : Followers)
	{
		if (Old)
		{
			Old->DestroyComponent();
		}
	}
	Followers.Reset();
	const FBCPersonDress* Clothes = nullptr;
	USkeletalMesh* First = nullptr;
	// The one of the seed, or the next that is there.
	for (int32 Step = 0; Step < Look.Dresses.Num() && !First; ++Step)
	{
		Clothes = &Look.Dresses[(Seed + Step) % Look.Dresses.Num()];
		First = Clothes->Pieces.Num() ? Clothes->Pieces[0].LoadSynchronous() : nullptr;
	}
	Leader.EmptyOverrideMaterials();
	Leader.SetSkeletalMeshAsset(First);
	if (!First)
	{
		return false;
	}
	const auto Tint = [Seed](USkeletalMeshComponent& Mesh)
	{
		// Slot 0 is dirt on every person; 16 to 19 colour the clothes of townspeople.
		Mesh.SetCustomPrimitiveDataFloat(0, BCAI::HashRange(Seed, 63, 0.05f, 0.45f));
		for (int32 Index = 0; Index < 4; ++Index)
		{
			Mesh.SetCustomPrimitiveDataFloat(16 + Index, BCAI::Hash01(Seed, 61 + Index));
		}
	};
	HideCovered(Leader, *Clothes);
	Tint(Leader);
	for (int32 Index = 1; Index < Clothes->Pieces.Num(); ++Index)
	{
		USkeletalMesh* Mesh = Clothes->Pieces[Index].LoadSynchronous();
		if (!Mesh)
		{
			BCReady::Silent(FName(*Clothes->Pieces[Index].ToString()), TEXT("A piece of clothing or hair did not load: somebody in the street goes without it."));
			continue;
		}
		USkeletalMeshComponent* Piece = NewObject<USkeletalMeshComponent>(Leader.GetOwner());
		Piece->SetupAttachment(&Leader);
		Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Piece->SetSkeletalMeshAsset(Mesh);
		Piece->SetLeaderPoseComponent(&Leader);
		Piece->bUseBoundsFromLeaderPoseComponent = true;
		Piece->RegisterComponent();
		HideCovered(*Piece, *Clothes);
		Tint(*Piece);
		Followers.Add(Piece);
	}
	return true;
}

// ---- the list

void UBCPeopleSubsystem::Register(ABCNPCCharacter* Person)
{
	People.AddUnique(Person);
	if (Person->GetCrowdPerson() != INDEX_NONE)
	{
		ByPerson.Add(Person->GetCrowdPerson(), Person);
	}
}

void UBCPeopleSubsystem::Unregister(ABCNPCCharacter* Person)
{
	People.RemoveSwap(Person);
	if (Person != HandedOver && Person->IsActorBeingDestroyed() && GetWorld()->GetNetMode() != NM_Client)
	{
		BCSight::FAsk Ask;
		Ask.Ignore = Person;
		BCSight::Note(GetWorld(), *FString::Printf(TEXT("person (%s)"), *Person->GetSpawn().Look.ToString()), Person->GetActorLocation() - FVector(0.0, 0.0, 92.0), false, Ask);
	}
	const TWeakObjectPtr<ABCNPCCharacter>* Found = ByPerson.Find(Person->GetCrowdPerson());
	if (Found && (Found->Get() == Person || !Found->IsValid()))
	{
		ByPerson.Remove(Person->GetCrowdPerson());
	}
}

ABCNPCCharacter* UBCPeopleSubsystem::FindByPerson(int32 CrowdPerson) const
{
	const TWeakObjectPtr<ABCNPCCharacter>* Found = ByPerson.Find(CrowdPerson);
	return Found ? Found->Get() : nullptr;
}

ABCNPCCharacter* UBCPeopleSubsystem::FindById(FName Id) const
{
	for (const TWeakObjectPtr<ABCNPCCharacter>& Person : People)
	{
		if (Person.IsValid() && Person->GetPersonId() == Id)
		{
			return Person.Get();
		}
	}
	return nullptr;
}

void UBCPeopleSubsystem::FindNear(const FVector& Position, float Radius, TArray<ABCNPCCharacter*>& Out) const
{
	Out.Reset();
	for (const TWeakObjectPtr<ABCNPCCharacter>& Person : People)
	{
		if (Person.IsValid() && FVector::DistSquared(Person->GetActorLocation(), Position) < FMath::Square(static_cast<double>(Radius)))
		{
			Out.Add(Person.Get());
		}
	}
}

int32 UBCPeopleSubsystem::CountFromCrowd() const
{
	return ByPerson.Num();
}

int32 UBCPeopleSubsystem::CountFromCrowdNear(const FVector& Position, float Radius) const
{
	int32 Count = 0;
	for (const TPair<int32, TWeakObjectPtr<ABCNPCCharacter>>& Pair : ByPerson)
	{
		Count += Pair.Value.IsValid() && FVector::DistSquared(Pair.Value->GetActorLocation(), Position) < FMath::Square(static_cast<double>(Radius)) ? 1 : 0;
	}
	return Count;
}

bool UBCPeopleSubsystem::HasRoom(int32 Spare) const
{
	const UBCAISettings& Settings = UBCAISettings::Get();
	const AGameStateBase* Game = GetWorld()->GetGameState();
	const int32 Friends = Game ? FMath::Max(0, Game->PlayerArray.Num() - 1) : 0;
	const int32 Most = FMath::Min(Settings.CharactersTotal, Settings.CharactersAlone + Friends * Settings.CharactersPerFriend);
	if (People.Num() >= Most)
	{
		static double NextWord = 0.0;
		if (FPlatformTime::Seconds() > NextWord)
		{
			NextWord = FPlatformTime::Seconds() + 10.0;
			UE_LOG(LogBCAI, Log, TEXT("People: all %d places are taken, no more passers-by (police and jobs do not ask)"), Most);
		}
	}
	return IsDressed() && People.Num() < Most - Spare;
}

bool UBCPeopleSubsystem::IsDressed() const
{
	constexpr double LongestWait = 12.0;
	return !Wardrobe.IsValid() || Wardrobe->HasLoadCompleted() || Wardrobe->WasCanceled() || GetWorld()->GetTimeSeconds() > LongestWait;
}

// ---- for the eye

void UBCPeopleSubsystem::NoticeVoice(AActor* Speaker, float Seconds)
{
	if (!Speaker || GetWorld()->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	// Whoever stands beside the speaker listens; the speaker talks to a player when one is near, or else to the nearest person.
	const FVector Where = Speaker->GetActorLocation();
	TArray<ABCNPCCharacter*> Near;
	FindNear(Where, 550.f, Near);
	AActor* Listener = nullptr;
	double Best = FMath::Square(550.0);
	if (const AGameStateBase* State = GetWorld()->GetGameState())
	{
		for (const APlayerState* Player : State->PlayerArray)
		{
			APawn* Body = Player ? Player->GetPawn() : nullptr;
			const double Away = Body && Body != Speaker ? FVector::DistSquared(Body->GetActorLocation(), Where) : MAX_dbl;
			if (Away < Best)
			{
				Best = Away;
				Listener = Body;
			}
		}
	}
	const bool bToPlayer = Listener != nullptr;
	for (ABCNPCCharacter* Person : Near)
	{
		if (Person == Speaker)
		{
			continue;
		}
		const double Away = FVector::DistSquared(Person->GetActorLocation(), Where);
		if (!bToPlayer && Away < Best)
		{
			Best = Away;
			Listener = Person;
		}
		// Those beside the speaker always, the others now and then.
		if (Away < FMath::Square(260.0) || FMath::FRand() < 0.55f)
		{
			Person->NoticeVoice(Speaker, Seconds);
		}
	}
	if (ABCNPCCharacter* Person = Cast<ABCNPCCharacter>(Speaker))
	{
		Person->NoticeVoice(Listener, Seconds);
	}
	else if (IBCCharacterInterface* Partner = Cast<IBCCharacterInterface>(Speaker))
	{
		Partner->NoticeVoice(Listener, Seconds);
	}
	for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
	{
		IBCCharacterInterface* Partner = *It != Speaker && FVector::DistSquared(It->GetActorLocation(), Where) < FMath::Square(550.0) ? Cast<IBCCharacterInterface>(*It) : nullptr;
		if (Partner)
		{
			Partner->NoticeVoice(Speaker, Seconds);
		}
	}
}

void UBCPeopleSubsystem::Bang(const FVector& Where, float Reach, float Loud, const AActor* Source)
{
	Bangs.Broadcast(Where, Reach, Loud, Source);
	for (const TWeakObjectPtr<ABCNPCCharacter>& Item : People)
	{
		ABCNPCCharacter* Person = Item.Get();
		const float Away = Person && Person != Source ? static_cast<float>(FVector::Dist(Person->GetActorLocation(), Where)) : Reach;
		if (Away < Reach)
		{
			Person->NoticeBang(Where, Loud * FMath::Lerp(0.25f, 1.f, FMath::Square(1.f - Away / Reach)));
		}
	}
	if (const AGameStateBase* State = GetWorld()->GetGameState())
	{
		for (const APlayerState* Player : State->PlayerArray)
		{
			APawn* Body = Player ? Player->GetPawn() : nullptr;
			IBCCharacterInterface* Partner = Body && Body != Source ? Cast<IBCCharacterInterface>(Body) : nullptr;
			const float Away = Partner ? static_cast<float>(FVector::Dist(Body->GetActorLocation(), Where)) : Reach;
			if (Away < Reach)
			{
				Partner->NoticeBang(Where, Loud * FMath::Square(1.f - Away / Reach));
			}
		}
	}
}

void UBCPeopleSubsystem::OnBang(const FBCEvent& Event)
{
	const FString Kind = Event.Id.ToString();
	const AActor* Source = Event.Instigator.Get();
	const FVector Where = Event.Position.IsNearlyZero() && Source ? Source->GetActorLocation() : Event.Position;
	if (Kind.EndsWith(TEXT("Explosion")))
	{
		Bang(Where, 9000.f, 1.f, Source);
	}
	else if (Kind.EndsWith(TEXT("Shot")))
	{
		Bang(Where, 6000.f, 0.95f, Source);
	}
	else
	{
		Bang(Where, 1600.f, 0.5f, Source);
	}
}

void UBCPeopleSubsystem::HearHorns(float DeltaTime)
{
	HornTimer -= DeltaTime;
	const APlayerController* Viewer = HornTimer <= 0.f ? GetWorld()->GetFirstPlayerController() : nullptr;
	const UBCTrafficSubsystem* Traffic = Viewer && Viewer->IsLocalController() && Viewer->PlayerCameraManager ? GetWorld()->GetSubsystem<UBCTrafficSubsystem>() : nullptr;
	if (!Traffic)
	{
		return;
	}
	HornTimer = 0.25f;
	TArray<FBCAITrafficCar> Cars;
	Traffic->GetTraffic(Viewer->PlayerCameraManager->GetCameraLocation(), 4000.f, Cars);
	TSet<int32> Now;
	for (const FBCAITrafficCar& Car : Cars)
	{
		if (Car.bHorn)
		{
			Now.Add(Car.Id);
			if (!Hooting.Contains(Car.Id))
			{
				Bang(Car.Location, 1600.f, 0.5f, nullptr);
			}
		}
	}
	Hooting = MoveTemp(Now);
}

// ---- making people

ABCNPCCharacter* UBCPeopleSubsystem::Spawn(const FBCAISpawn& Spawn)
{
	return SpawnFromCrowd(Spawn, INDEX_NONE, FVector::ZeroVector);
}

ABCNPCCharacter* UBCPeopleSubsystem::SpawnFromCrowd(const FBCAISpawn& Spawn, int32 CrowdPerson, const FVector& Velocity)
{
	if (GetWorld()->GetNetMode() == NM_Client)
	{
		return nullptr;
	}
	// The transform stands on the ground; the character's origin is in its middle.
	FTransform Transform(FRotator(0.0, Spawn.Transform.Rotator().Yaw, 0.0), Spawn.Transform.GetLocation() + FVector(0.0, 0.0, 92.0));
	ABCNPCCharacter* Person = GetWorld()->SpawnActorDeferred<ABCNPCCharacter>(ABCNPCCharacter::StaticClass(), Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Person)
	{
		return nullptr;
	}
	Person->Setup(Spawn, CrowdPerson);
	Person->FinishSpawning(Transform);
	Person->GetCharacterMovement()->Velocity = Velocity;
	if (UBCBrainComponent* Brain = Person->GetBrain())
	{
		Brain->Start(Spawn);
	}
	if (CrowdPerson == INDEX_NONE && !bWithCar)
	{
		BCSight::FAsk Ask;
		Ask.Ignore = Person;
		BCSight::Note(GetWorld(), *FString::Printf(TEXT("person (%s)"), *Spawn.Look.ToString()), Spawn.Transform.GetLocation(), true, Ask);
	}
	if (Spawn.Role == EBCAIRole::Companion)
	{
		if (UBCGangSubsystem* Gang = GetWorld()->GetSubsystem<UBCGangSubsystem>())
		{
			Gang->Join(Person, Cast<APawn>(Spawn.Leader));
		}
	}
	return Person;
}

// ---- players

bool UBCPeopleSubsystem::IsCrew(const AActor* Actor)
{
	if (const IBCAIPerson* Person = Cast<IBCAIPerson>(Actor))
	{
		return Person->GetFaction() == EBCAIFaction::Gang;
	}
	if (const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Actor))
	{
		return Character->IsPlayerSide();
	}
	const APawn* Pawn = Cast<APawn>(Actor);
	return Pawn && Pawn->IsPlayerControlled();
}

void UBCPeopleSubsystem::GatherPlayers()
{
	if (PlayersFrame == GFrameCounter)
	{
		return;
	}
	PlayersFrame = GFrameCounter;
	Players.Reset();
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Controller = It->Get();
		if (!Controller)
		{
			continue;
		}
		FBCAIPlayer Player;
		Player.Controller = Controller;
		Player.State = Controller->PlayerState;
		const IBCPlayerInterface* PlayerInterface = Cast<IBCPlayerInterface>(Controller);
		Player.Character = PlayerInterface ? PlayerInterface->GetPlayerCharacter() : ToRawPtr(Controller->GetPawn());
		if (!Player.Character)
		{
			continue;
		}
		if (const IBCAITarget* Target = Cast<IBCAITarget>(Player.Character))
		{
			Player.bGunOut = Target->IsGunOut();
			Player.bAiming = Target->IsAiming();
			Player.bMasked = Target->IsMasked();
			Player.bDisguised = Target->IsDisguised();
			Player.bDown = Target->IsDowned();
			Player.bCrouching = Target->IsCrouching();
			Player.Vehicle = Target->GetCurrentVehicle();
		}
		else if (const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Player.Character))
		{
			Player.bGunOut = !Combatant->IsHolstered() && BCAI::FindGun(Combatant->GetEquipped());
			Player.bAiming = Combatant->IsAimingWeapon();
			Player.bDown = Combatant->GetCondition() != EBCCondition::Able;
		}
		const AActor* Moving = Player.Vehicle ? Player.Vehicle : Player.Character;
		Player.Position = Moving->GetActorLocation();
		Player.Velocity = Moving->GetVelocity();
		if (const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Player.Character))
		{
			Character->GetAimRay(Player.Eye, Player.AimDirection);
		}
		else
		{
			Player.Eye = Player.Character->GetPawnViewLocation();
			Player.AimDirection = Player.Character->GetBaseAimRotation().Vector();
		}
		Players.Add(Player);
	}
}

void UBCPeopleSubsystem::GetPlayers(TArray<FBCAIPlayer>& Out)
{
	GatherPlayers();
	Out = Players;
}

bool UBCPeopleSubsystem::FindNearestPlayer(const FVector& Position, FBCAIPlayer& Out)
{
	GatherPlayers();
	double Best = TNumericLimits<double>::Max();
	for (const FBCAIPlayer& Player : Players)
	{
		const double Squared = FVector::DistSquared(Player.Position, Position);
		if (Squared < Best)
		{
			Best = Squared;
			Out = Player;
		}
	}
	return Best < TNumericLimits<double>::Max();
}

// ---- housekeeping

void UBCPeopleSubsystem::Tick(float DeltaTime)
{
	CSV_SCOPED_TIMING_STAT(BC, People);
	Super::Tick(DeltaTime);
	HearHorns(DeltaTime);
	if (GetWorld()->GetNetMode() == NM_Client || !GetWorld()->HasBegunPlay())
	{
		return;
	}
	KeepBubbles();
	TidyTimer -= DeltaTime;
	if (TidyTimer <= 0.f)
	{
		TidyTimer = 0.5f;
		Tidy();
	}
}

void UBCPeopleSubsystem::KeepBubbles()
{
	for (auto It = Bubbles.CreateIterator(); It; ++It)
	{
		if (!IsValid(It.Key()) || !IsValid(It.Value()))
		{
			if (IsValid(It.Value()))
			{
				It.Value()->Destroy();
			}
			It.RemoveCurrent();
		}
	}
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Controller = It->Get();
		if (Controller && !Bubbles.Contains(Controller))
		{
			FActorSpawnParameters Parameters;
			Parameters.Owner = Controller;
			Parameters.ObjectFlags |= RF_Transient;
			if (ABCPopulationBubble* Bubble = GetWorld()->SpawnActor<ABCPopulationBubble>(Parameters))
			{
				Bubbles.Add(Controller, Bubble);
			}
		}
	}
}

void UBCPeopleSubsystem::Tidy()
{
	GatherPlayers();
	const UBCAISettings& Settings = UBCAISettings::Get();
	UBCCrowdSubsystem* Crowd = GetWorld()->GetSubsystem<UBCCrowdSubsystem>();
	TArray<ABCNPCCharacter*> Leaving;
	const auto IsSeen = [this](const ABCNPCCharacter* Person)
	{
		BCSight::FAsk Ask;
		Ask.Ignore = Person;
		return BCSight::IsSeen(GetWorld(), Person->GetActorLocation() - FVector(0.0, 0.0, 92.0), Ask);
	};
	for (int32 Index = People.Num() - 1; Index >= 0; --Index)
	{
		ABCNPCCharacter* Person = People[Index].Get();
		if (!Person)
		{
			People.RemoveAtSwap(Index);
			continue;
		}
		double Nearest = TNumericLimits<double>::Max();
		for (const FBCAIPlayer& Player : Players)
		{
			Nearest = FMath::Min(Nearest, FVector::Dist(Player.Position, Person->GetActorLocation()));
		}
		// Far from everybody, movement may be coarser.
		Person->SetPlayerDistance(Nearest);

		const EBCCondition Condition = Person->GetCondition();
		if (Condition == EBCCondition::Dead)
		{
			// The dead lie where they fell for a while: four minutes, or one once everybody has gone.
			const float Age = Person->GetBehaviorAge();
			if (((Age > 240.f && Nearest > 2500.0) || (Age > 60.f && Nearest > 6000.0)) && !IsSeen(Person))
			{
				Leaving.Add(Person);
			}
			continue;
		}
		Person->WatchGround();
		if (Person->GetSpawn().bPersistent || Person->GetHeldBy() || Person->GetRide() || Condition != EBCCondition::Able || Person->IsFallen())
		{
			continue;
		}
		const UBCBrainComponent* Brain = Person->GetBrain();
		const bool bCalm = !Brain || Brain->IsCalm();
		if (Person->GetCrowdPerson() != INDEX_NONE)
		{
			if ((bCalm && Nearest > Settings.DemoteRadius * UBCAISettings::GetFullRadius()) || Nearest > 11000.0 || (Brain && Brain->HasGoneInside()))
			{
				// A passer-by who walks on from the same spot in the same clothes is no change that anybody sees. All others stay real until nobody looks.
				const IBCCombatantInterface* Body = Person->GetCombatant();
				const bool bWhole = !Body || Body->GetHealth() > Body->GetMaxHealth() * 0.99f;
				if ((bCalm && bWhole && Crowd->CanHandOver(Person)) || !IsSeen(Person))
				{
					Leaving.Add(Person);
				}
			}
		}
		else if (Nearest > (bCalm ? 9000.0 : 16000.0) && !IsSeen(Person))
		{
			Leaving.Add(Person);
		}
	}
	for (ABCNPCCharacter* Person : Leaving)
	{
		if (Person->GetCrowdPerson() != INDEX_NONE && Person->GetCondition() != EBCCondition::Dead)
		{
			Crowd->Demote(Person);
		}
		else
		{
			Person->Destroy();
		}
	}
}

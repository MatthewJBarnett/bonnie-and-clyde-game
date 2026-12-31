#include "BCMissionProp.h"

#include "BCCollision.h"
#include "BCLog.h"
#include "BCMissionRun.h"
#include "BCMissionSettings.h"
#include "BCMissionWorld.h"
#include "BCModelAsset.h"
#include "BCReady.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Misc/PackageName.h"
#include "Net/UnrealNetwork.h"

ABCMissionProp::ABCMissionProp()
{
	bReplicates = true;
	SetNetUpdateFrequency(5.f);
	SetNetCullDistanceSquared(FMath::Square(18000.f));
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Base);
	Mesh->SetCollisionProfileName(BCCollision::Building);

	UseVolume = CreateDefaultSubobject<USphereComponent>(TEXT("UseVolume"));
	UseVolume->SetupAttachment(Base);
	UseVolume->SetRelativeLocation(FVector(0.0, 0.0, 60.0));
	UseVolume->InitSphereRadius(55.f);
	UseVolume->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Flame = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flame"));
	Flame->SetupAttachment(Base);
	Flame->SetRelativeLocation(FVector(0.0, 0.0, 55.0));
	Flame->SetIntensityUnits(ELightUnits::Candelas);
	Flame->SetIntensity(90.f);
	Flame->SetAttenuationRadius(1400.f);
	Flame->SetUseTemperature(true);
	Flame->SetTemperature(1900.f);
	Flame->SetSourceRadius(12.f);
	Flame->SetVisibility(false);
}

void ABCMissionProp::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABCMissionProp, Run);
	DOREPLIFETIME(ABCMissionProp, bBroken);
	DOREPLIFETIME_CONDITION(ABCMissionProp, Kind, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ABCMissionProp, Model, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ABCMissionProp, Label, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ABCMissionProp, Hold, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ABCMissionProp, Range, COND_InitialOnly);
}

void ABCMissionProp::Setup(ABCMissionRun* InRun, EBCMissionPropKind InKind, FName InModel, const FString& InLabel, float InHold, float InRange)
{
	Run = InRun;
	Kind = InKind;
	Model = InModel;
	Label = InLabel;
	Hold = InHold;
	Range = InRange;
}

void ABCMissionProp::BeginPlay()
{
	Super::BeginPlay();
	// Things too: a task may be to do something to one of them, and only what has a use volume is found by E.
	UseVolume->SetCollisionProfileName(BCCollision::UseVolume);
	UseVolume->SetSphereRadius(Kind == EBCMissionPropKind::Pickup ? 45.f : 75.f);
	UseVolume->SetRelativeLocation(FVector(0.0, 0.0, Kind == EBCMissionPropKind::Pickup ? 20.0 : Kind == EBCMissionPropKind::Thing ? 60.0 : 90.0));
	if (Kind == EBCMissionPropKind::Pickup)
	{
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	if (Kind != EBCMissionPropKind::Prompt)
	{
		LoadLook();
	}
	if (GetNetMode() != NM_DedicatedServer && Kind == EBCMissionPropKind::Thing && (Model == TEXT("campfire") || Model == TEXT("lantern")))
	{
		Flame->SetVisibility(true);
		Flame->SetIntensity(Model == TEXT("campfire") ? 160.f : 12.f);
		SetActorTickEnabled(true);
	}
	OnRep_Broken();
}

void ABCMissionProp::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// A flame: two slow waves and a fast one, different for every fire.
	const double Time = GetWorld()->GetTimeSeconds() + GetUniqueID() % 97;
	const double Wave = 0.86 + 0.08 * FMath::Sin(Time * 7.3) + 0.06 * FMath::Sin(Time * 17.9 + 1.3) + 0.05 * FMath::PerlinNoise1D(static_cast<float>(Time * 9.0));
	Flame->SetIntensity(static_cast<float>((Model == TEXT("campfire") ? 160.0 : 12.0) * Wave));
}

void ABCMissionProp::LoadLook()
{
	FStreamableManager& Streamer = UAssetManager::GetStreamableManager();
	const UBCMissionLook* Looks = UBCMissionSettings::Get().Look.LoadSynchronous();

	TSoftObjectPtr<UStaticMesh> Simple;
	if (Looks)
	{
		if (const TSoftObjectPtr<UStaticMesh>* Found = Looks->Things.Find(Model))
		{
			Simple = *Found;
		}
	}
	if (Simple.IsNull())
	{
		static const TCHAR* const Areas[] = { TEXT("props"), TEXT("items"), TEXT("weapons"), TEXT("furniture"), TEXT("nature"), TEXT("rail") };
		// The data and the workshop call it by different names.
		const FString Named = Model == TEXT("telephone_pole") ? FString(TEXT("telegraph_pole")) : Model.ToString().ToLower();
		for (const TCHAR* Area : Areas)
		{
			const FSoftObjectPath Path = UBCModelAsset::MakePath(Area, Named);
			if (FPackageName::DoesPackageExist(Path.GetLongPackageName()))
			{
				const TSoftObjectPtr<UBCModelAsset> Asset(Path);
				Streamer.RequestAsyncLoad(Path, FStreamableDelegate::CreateUObject(this, &ABCMissionProp::ShowModel, Asset));
				return;
			}
		}
		if (Looks)
		{
			Simple = Kind == EBCMissionPropKind::Pickup ? Looks->AnyItem : Looks->AnyProp;
		}
	}
	if (Simple.IsNull())
	{
		// Without a model: a sack to pick up, a crate to use. A bare cube only when nothing at all has been imported.
		BCReady::Silent(FName(*(TEXT("model of ") + Model.ToString())), TEXT("A sack or a crate stands in its place in a job."));
		const FSoftObjectPath Other = Kind == EBCMissionPropKind::Pickup ? UBCModelAsset::MakePath(TEXT("furniture"), TEXT("good_sack_flour")) : UBCModelAsset::MakePath(TEXT("props"), TEXT("crate"));
		if (FPackageName::DoesPackageExist(Other.GetLongPackageName()))
		{
			Streamer.RequestAsyncLoad(Other, FStreamableDelegate::CreateUObject(this, &ABCMissionProp::ShowModel, TSoftObjectPtr<UBCModelAsset>(Other)));
			return;
		}
		Simple = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cube.Cube")));
		Mesh->SetRelativeScale3D(Kind == EBCMissionPropKind::Pickup ? FVector(0.22, 0.16, 0.08) : FVector(0.6));
		Mesh->SetRelativeLocation(FVector(0.0, 0.0, Kind == EBCMissionPropKind::Pickup ? 4.0 : 30.0));
	}
	Streamer.RequestAsyncLoad(Simple.ToSoftObjectPath(), FStreamableDelegate::CreateUObject(this, &ABCMissionProp::ShowMesh, Simple));
}

void ABCMissionProp::ShowModel(TSoftObjectPtr<UBCModelAsset> Asset)
{
	if (const UBCModelAsset* Loaded = Asset.Get())
	{
		Loaded->CreateComponents(this, Base, Kind == EBCMissionPropKind::Pickup ? FName(BCCollision::PickupProfile) : FName(BCCollision::Building));
		OnRep_Broken();
	}
	else
	{
		BCReady::Silent(FName(*Asset.ToString()), TEXT("The model of a thing in a job did not load: there is a button and nothing to see."));
	}
}

void ABCMissionProp::ShowMesh(TSoftObjectPtr<UStaticMesh> Asset)
{
	if (UStaticMesh* Loaded = Asset.Get())
	{
		Mesh->SetStaticMesh(Loaded);
	}
	else
	{
		BCReady::Silent(FName(*Asset.ToString()), TEXT("The model of a thing in a job did not load: there is a button and nothing to see."));
	}
}

void ABCMissionProp::GetInteractOptions(const APawn* By, TArray<FBCInteractOption>& Out) const
{
	if (Kind == EBCMissionPropKind::Thing || bBroken || !Run || Run->Phase != EBCRunPhase::Playing || !Run->IsMember(BCMissionWorld::PlayerOf(By)))
	{
		return;
	}
	FBCInteractOption& Option = Out.AddDefaulted_GetRef();
	Option.Action = TEXT("mission.use");
	Option.Label = FText::FromString(Kind == EBCMissionPropKind::Pickup ? TEXT("Take") : Label);
	Option.Hold = Hold;
	Option.Range = Range;
	Option.Clip = Kind == EBCMissionPropKind::Pickup ? FName(TEXT("pickup")) : FName(TEXT("use"));
	Option.Order = -10;
}

FText ABCMissionProp::GetInteractName() const
{
	return Kind == EBCMissionPropKind::Pickup ? FText::FromString(Label) : FText::GetEmpty();
}

bool ABCMissionProp::GetInteractLocation(FVector& Out) const
{
	Out = GetActorLocation() + FVector(0.0, 0.0, Kind == EBCMissionPropKind::Prompt ? 110.0 : 30.0);
	return true;
}

bool ABCMissionProp::OnInteract(APawn* By, FName Action, int32 Payload, FText& OutMessage)
{
	if (!HasAuthority() || Action != TEXT("mission.use") || !Run || bBroken || !Run->IsMember(BCMissionWorld::PlayerOf(By)))
	{
		return false;
	}
	Run->HandleUse(this, By);
	return true;
}

float ABCMissionProp::ReceiveCombatDamage(const FBCDamageInfo& Info)
{
	if (!HasAuthority() || Kind != EBCMissionPropKind::Thing || bBroken)
	{
		return 0.f;
	}
	Health -= Info.Amount;
	if (Health <= 0.f)
	{
		Break(Info.Instigator);
	}
	return Info.Amount;
}

void ABCMissionProp::Break(AActor* By)
{
	if (HasAuthority() && !bBroken)
	{
		bBroken = true;
		OnRep_Broken();
		ForceNetUpdate();
	}
}

void ABCMissionProp::OnRep_Broken()
{
	if (!bBroken)
	{
		return;
	}
	SetActorEnableCollision(false);
	SetActorHiddenInGame(true);
	Flame->SetVisibility(false);
	SetActorTickEnabled(false);
}

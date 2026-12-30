#include "BCLawProps.h"

#include "BCEventSubsystem.h"
#include "BCLawSettings.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

namespace BCLawProps
{
	static FDoRepLifetimeParams Push()
	{
		FDoRepLifetimeParams Params;
		Params.bIsPushBased = true;
		return Params;
	}

	/** Uses the made asset if it exists, otherwise a plain shape scaled to about the right size. */
	static void SetMesh(UStaticMeshComponent* Component, const TSoftObjectPtr<UStaticMesh>& Asset, const TCHAR* Shape, const FVector& ShapeScale)
	{
		UStaticMesh* Mesh = Asset.IsNull() ? nullptr : Asset.LoadSynchronous();
		if (Mesh)
		{
			Component->SetStaticMesh(Mesh);
			return;
		}
		Component->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Shape));
		Component->SetRelativeScale3D(ShapeScale);
	}

	static const TCHAR* Cube = TEXT("/Engine/BasicShapes/Cube.Cube");
	static const TCHAR* Cylinder = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
}

// ---- Telephone box

ABCLawPhoneBox::ABCLawPhoneBox()
{
	bReplicates = true;
	SetNetUpdateFrequency(2.f);
	SetNetCullDistanceSquared(FMath::Square(20000.f));
	NetDormancy = DORM_DormantAll;
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	SetRootComponent(Body);
	Body->SetMobility(EComponentMobility::Movable);
	LooseWire = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LooseWire"));
	LooseWire->SetupAttachment(Body);
	LooseWire->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LooseWire->SetVisibility(false);
}

void ABCLawPhoneBox::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	const FDoRepLifetimeParams Params = BCLawProps::Push();
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawPhoneBox, Key, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawPhoneBox, Town, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawPhoneBox, bPole, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawPhoneBox, bCut, Params);
}

void ABCLawPhoneBox::Setup(FName InKey, FName InTown, bool bInPole)
{
	Key = InKey;
	Town = InTown;
	bPole = bInPole;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawPhoneBox, Key, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawPhoneBox, Town, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawPhoneBox, bPole, this);
}

void ABCLawPhoneBox::BeginPlay()
{
	Super::BeginPlay();
	bWasCut = bCut;
	ApplyLook();
	OnRep_Cut();
}

void ABCLawPhoneBox::ApplyLook()
{
	const UBCLawSettings* Settings = GetDefault<UBCLawSettings>();
	if (bPole)
	{
		BCLawProps::SetMesh(Body, Settings->PhonePoleMesh, BCLawProps::Cylinder, FVector(0.25, 0.25, 8.0));
		LooseWire->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, BCLawProps::Cylinder));
		LooseWire->SetWorldScale3D(FVector(0.012, 0.012, 6.0));
		LooseWire->SetWorldLocation(GetActorLocation() + GetActorRightVector() * 45.0 + FVector(0.0, 0.0, 350.0));
	}
	else
	{
		BCLawProps::SetMesh(Body, Settings->PhoneBoxMesh, BCLawProps::Cube, FVector(0.14, 0.3, 0.42));
		LooseWire->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, BCLawProps::Cylinder));
		LooseWire->SetWorldScale3D(FVector(0.01, 0.01, 0.9));
		LooseWire->SetWorldLocation(GetActorLocation() + GetActorForwardVector() * 12.0 - FVector(0.0, 0.0, 55.0));
	}
}

void ABCLawPhoneBox::SetCut(bool bNewCut)
{
	if (HasAuthority() && bCut != bNewCut)
	{
		FlushNetDormancy();
		bCut = bNewCut;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawPhoneBox, bCut, this);
		OnRep_Cut();
	}
}

void ABCLawPhoneBox::OnRep_Setup()
{
	if (HasActorBegunPlay())
	{
		ApplyLook();
	}
}

void ABCLawPhoneBox::OnRep_Cut()
{
	LooseWire->SetVisibility(bCut);
	// Arriving later must not replay the snap.
	if (bCut && !bWasCut && HasActorBegunPlay())
	{
		if (USoundBase* Sound = GetDefault<UBCLawSettings>()->WireCutSound.LoadSynchronous())
		{
			UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation());
		}
	}
	bWasCut = bCut;
}

// ---- Roadblock

ABCLawRoadblock::ABCLawRoadblock()
{
	bReplicates = true;
	SetNetUpdateFrequency(5.f);
	SetNetCullDistanceSquared(FMath::Square(40000.f));
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	for (int32 Index = 0; Index < 2; ++Index)
	{
		UStaticMeshComponent* Barrier = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Barrier%d"), Index));
		Barrier->SetupAttachment(Root);
		Barrier->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
		Barriers.Add(Barrier);

		UBoxComponent* Zone = CreateDefaultSubobject<UBoxComponent>(*FString::Printf(TEXT("BarrierZone%d"), Index));
		Zone->SetupAttachment(Root);
		Zone->SetBoxExtent(FVector(30.0, 160.0, 60.0));
		Zone->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
		BarrierZones.Add(Zone);

		UPointLightComponent* Lantern = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Lantern%d"), Index));
		Lantern->SetupAttachment(Root);
		// A red kerosene lantern: about 12 candela.
		Lantern->SetIntensityUnits(ELightUnits::Candelas);
		Lantern->SetIntensity(12.f);
		Lantern->SetLightColor(FLinearColor(1.f, 0.16f, 0.05f));
		Lantern->SetAttenuationRadius(1200.f);
		Lantern->SetCastShadows(false);
		Lanterns.Add(Lantern);
	}
	NailBoard = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NailBoard"));
	NailBoard->SetupAttachment(Root);
	NailBoard->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	NailZone = CreateDefaultSubobject<UBoxComponent>(TEXT("NailZone"));
	NailZone->SetupAttachment(Root);
	NailZone->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
}

void ABCLawRoadblock::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	const FDoRepLifetimeParams Params = BCLawProps::Push();
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawRoadblock, Width, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawRoadblock, OpenSide, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawRoadblock, bNails, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawRoadblock, Broken, Params);
}

void ABCLawRoadblock::Setup(float InWidth, int32 InOpenSide, bool bInNails)
{
	Width = FMath::Clamp(InWidth, 600.f, 1200.f);
	OpenSide = InOpenSide >= 0 ? 1 : -1;
	bNails = bInNails;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawRoadblock, Width, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawRoadblock, OpenSide, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawRoadblock, bNails, this);
}

void ABCLawRoadblock::BeginPlay()
{
	Super::BeginPlay();
	const UBCLawSettings* Settings = GetDefault<UBCLawSettings>();
	for (UStaticMeshComponent* Barrier : Barriers)
	{
		BCLawProps::SetMesh(Barrier, Settings->BarrierMesh, BCLawProps::Cube, FVector(0.12, 3.0, 0.9));
	}
	BCLawProps::SetMesh(NailBoard, Settings->NailBoardMesh, BCLawProps::Cube, FVector(0.3, 2.8, 0.04));
	OnRep_Layout();
	if (HasAuthority())
	{
		for (UBoxComponent* Zone : BarrierZones)
		{
			Zone->OnComponentBeginOverlap.AddDynamic(this, &ABCLawRoadblock::OnBarrierOverlap);
		}
		NailZone->OnComponentBeginOverlap.AddDynamic(this, &ABCLawRoadblock::OnNailOverlap);
	}
}

void ABCLawRoadblock::OnRep_Layout()
{
	// X runs along the road towards the oncoming car, Y across it.
	const FVector Places[2] = { FVector(900.0, -OpenSide * Width * 0.25, 45.0), FVector(1100.0, OpenSide * Width * 0.12, 45.0) };
	for (int32 Index = 0; Index < Barriers.Num() && Index < 2; ++Index)
	{
		const bool bStanding = (Broken & (1 << Index)) == 0;
		Barriers[Index]->SetRelativeLocation(Places[Index] + (bStanding ? FVector::ZeroVector : FVector(-120.0, 0.0, -38.0)));
		Barriers[Index]->SetRelativeRotation(bStanding ? FRotator::ZeroRotator : FRotator(82.0, 14.0, 0.0));
		BarrierZones[Index]->SetRelativeLocation(Places[Index]);
		Lanterns[Index]->SetRelativeLocation(Places[Index] + FVector(15.0, 0.0, 60.0));
		Lanterns[Index]->SetVisibility(bStanding);
	}
	const FVector NailPlace(320.0, OpenSide * Width * 0.3, 4.0);
	NailBoard->SetRelativeLocation(NailPlace);
	NailBoard->SetVisibility(bNails);
	NailZone->SetRelativeLocation(NailPlace + FVector(0.0, 0.0, 20.0));
	NailZone->SetBoxExtent(FVector(20.0, 140.0, 30.0));
}

void ABCLawRoadblock::OnBarrierOverlap(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep)
{
	if (!Other || Other->GetVelocity().Size() < 400.0 || !BCLaw::Find<IBCLawVehicleInterface>(Other))
	{
		return;
	}
	for (int32 Index = 0; Index < BarrierZones.Num(); ++Index)
	{
		if (BarrierZones[Index] == Overlapped && (Broken & (1 << Index)) == 0)
		{
			Broken |= static_cast<uint8>(1 << Index);
			MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawRoadblock, Broken, this);
			OnRep_Layout();
		}
	}
}

void ABCLawRoadblock::OnNailOverlap(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep)
{
	if (bNails)
	{
		if (IBCLawVehicleInterface* Car = BCLaw::Find<IBCLawVehicleInterface>(Other))
		{
			Car->BurstTyreNear(NailZone->GetComponentLocation());
		}
	}
}

// ---- Cell: 2.4 by 2.1 metres, 2.4 high

ABCLawCell::ABCLawCell()
{
	bReplicates = true;
	SetNetUpdateFrequency(4.f);
	SetNetCullDistanceSquared(FMath::Square(15000.f));
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	Bars = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Bars"));
	Bars->SetupAttachment(Root);
	Bars->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DoorHinge = CreateDefaultSubobject<USceneComponent>(TEXT("DoorHinge"));
	DoorHinge->SetupAttachment(Root);
	DoorHinge->SetRelativeLocation(FVector(120.0, -45.0, 0.0));
	DoorBars = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("DoorBars"));
	DoorBars->SetupAttachment(DoorHinge);
	DoorBars->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BarMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (BarMesh.Succeeded())
	{
		Bars->SetStaticMesh(BarMesh.Object);
		DoorBars->SetStaticMesh(BarMesh.Object);
	}

	struct FWall
	{
		FVector Centre;
		FVector Extent;
	};
	// Front (door side) is +X. Floor, ceiling, back, two sides, and the front either side of the door.
	const FWall Layout[] = {
		{ FVector(0.0, 0.0, -5.0), FVector(125.0, 110.0, 5.0) },
		{ FVector(0.0, 0.0, 245.0), FVector(125.0, 110.0, 5.0) },
		{ FVector(-122.0, 0.0, 120.0), FVector(4.0, 110.0, 120.0) },
		{ FVector(0.0, -108.0, 120.0), FVector(125.0, 4.0, 120.0) },
		{ FVector(0.0, 108.0, 120.0), FVector(125.0, 4.0, 120.0) },
		{ FVector(122.0, -77.0, 120.0), FVector(4.0, 32.0, 120.0) },
		{ FVector(122.0, 77.0, 120.0), FVector(4.0, 32.0, 120.0) }
	};
	int32 Number = 0;
	for (const FWall& Wall : Layout)
	{
		UBoxComponent* Box = CreateDefaultSubobject<UBoxComponent>(*FString::Printf(TEXT("Wall%d"), Number++));
		Box->SetupAttachment(Root);
		Box->SetRelativeLocation(Wall.Centre);
		Box->SetBoxExtent(Wall.Extent);
		Box->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		// Officers and friends see and shoot through bars.
		Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		Walls.Add(Box);
	}
	DoorBlock = CreateDefaultSubobject<UBoxComponent>(TEXT("DoorBlock"));
	DoorBlock->SetupAttachment(Root);
	DoorBlock->SetRelativeLocation(FVector(122.0, 0.0, 120.0));
	DoorBlock->SetBoxExtent(FVector(4.0, 45.0, 120.0));
	DoorBlock->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	DoorBlock->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
}

void ABCLawCell::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	const FDoRepLifetimeParams Params = BCLawProps::Push();
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawCell, bOpen, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawCell, bOwnWalls, Params);
}

void ABCLawCell::BeginPlay()
{
	Super::BeginPlay();
	// 22 mm round bars at 11 cm centres. The engine cylinder is 100 cm across and tall.
	const FVector Bar(0.022, 0.022, 2.4);
	for (double Y = -110.0; Y <= 110.1; Y += 11.0)
	{
		Bars->AddInstance(FTransform(FRotator::ZeroRotator, FVector(-122.0, Y, 120.0), Bar));
		if (FMath::Abs(Y) > 45.0)
		{
			Bars->AddInstance(FTransform(FRotator::ZeroRotator, FVector(122.0, Y, 120.0), Bar));
		}
	}
	for (double X = -115.0; X <= 116.0; X += 11.0)
	{
		Bars->AddInstance(FTransform(FRotator::ZeroRotator, FVector(X, -108.0, 120.0), Bar));
		Bars->AddInstance(FTransform(FRotator::ZeroRotator, FVector(X, 108.0, 120.0), Bar));
	}
	for (double Y = 2.0; Y <= 90.0; Y += 11.0)
	{
		DoorBars->AddInstance(FTransform(FRotator::ZeroRotator, FVector(2.0, Y, 120.0), Bar));
	}
	for (const double Z : { 8.0, 105.0, 232.0 })
	{
		DoorBars->AddInstance(FTransform(FRotator(0.0, 0.0, 90.0), FVector(2.0, 45.0, Z), FVector(0.03, 0.03, 0.9)));
	}
	bWasOpen = bOpen;
	OnRep_Open();
}

void ABCLawCell::SetOpen(bool bNewOpen)
{
	if (HasAuthority() && bOpen != bNewOpen)
	{
		bOpen = bNewOpen;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawCell, bOpen, this);
		OnRep_Open();
	}
}

void ABCLawCell::OnRep_Open()
{
	for (UBoxComponent* Wall : Walls)
	{
		Wall->SetCollisionEnabled(bOwnWalls ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	}
	Bars->SetVisibility(bOwnWalls);
	DoorBars->SetVisibility(bOwnWalls);
	DoorBlock->SetCollisionEnabled(bOwnWalls && !bOpen ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	DoorHinge->SetRelativeRotation(FRotator(0.0, bOpen ? 100.0 : 0.0, 0.0));
	if (bOpen != bWasOpen && HasActorBegunPlay())
	{
		if (USoundBase* Sound = GetDefault<UBCLawSettings>()->CellDoorSound.LoadSynchronous())
		{
			UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation());
		}
	}
	bWasOpen = bOpen;
}

#include "BCAudioWorldComponent.h"

#include "BCAudioPlayerComponent.h"
#include "BCAudioSettings.h"
#include "BCEventSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "BCRadioProgramme.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"

UBCAudioWorldComponent::UBCAudioWorldComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.5f;
	SetIsReplicatedByDefault(true);
}

void UBCAudioWorldComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCAudioWorldComponent, Sounds, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCAudioWorldComponent, Bulletin, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCAudioWorldComponent, OnAir, Params);
}

float UBCAudioWorldComponent::GetServerTime() const
{
	const AGameStateBase* State = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	return State ? static_cast<float>(State->GetServerWorldTimeSeconds()) : 0.f;
}

void UBCAudioWorldComponent::Listen(const TCHAR* Tag)
{
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	const FGameplayTag Found = FGameplayTag::RequestGameplayTag(FName(Tag), false);
	if (Events && Found.IsValid())
	{
		Handles.Emplace(Found, Events->Listen(Found, FBCEventDelegate::FDelegate::CreateUObject(this, &UBCAudioWorldComponent::OnEvent)));
	}
}

void UBCAudioWorldComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!GetOwner()->HasAuthority())
	{
		SetComponentTickEnabled(false);
		return;
	}
	// Child tags arrive too. A module that is not in the build has no tags, and is simply not heard from.
	Listen(TEXT("BC.Event.Law.Alarm"));
	Listen(TEXT("BC.Event.Robbery.Alarm"));
	Listen(TEXT("BC.Event.Law.Heat"));
	Listen(TEXT("BC.Event.Law.Cleared"));
	Listen(TEXT("BC.Event.Weather.Warning"));
	StationsFrom = GetServerTime() + 8.f;
	GivePlayersTheirComponent();
}

void UBCAudioWorldComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Handle : Handles)
		{
			Events->StopListening(Handle.Key, Handle.Value);
		}
	}
	Handles.Reset();
	Super::EndPlay(Reason);
}

void UBCAudioWorldComponent::GivePlayersTheirComponent()
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Player = It->Get();
		if (Player && Player->PlayerState && !Player->FindComponentByClass<UBCAudioPlayerComponent>())
		{
			UBCAudioPlayerComponent* Component = NewObject<UBCAudioPlayerComponent>(Player, TEXT("BCAudioPlayer"));
			Component->RegisterComponent();
		}
	}
}

FBCRadioProgramme& UBCAudioWorldComponent::GetProgramme()
{
	if (!Programme.IsValid())
	{
		Programme = MakeShared<FBCRadioProgramme>();
	}
	Programme->Load(this);
	return *Programme;
}

void UBCAudioWorldComponent::RunStations()
{
	const float Now = GetServerTime();
	if (Now < StationsFrom)
	{
		return;
	}
	FBCRadioProgramme& Sending = GetProgramme();
	bool bChanged = false;
	for (const FBCRadioStation& Station : Sending.GetStations())
	{
		const int32 At = OnAir.IndexOfByPredicate([&Station](const FBCOnAir& Entry) { return Entry.Station == Station.Id; });
		if (At != INDEX_NONE && Now < OnAir[At].StartTime + OnAir[At].Seconds)
		{
			continue;
		}
		FBCOnAir Next;
		if (Sending.Choose(this, Station, Next))
		{
			// A breath between two items, in which the start reaches everybody. At the very first moment they are in the middle of something.
			Next.StartTime = At == INDEX_NONE ? Now - FMath::FRandRange(0.f, Next.Seconds * 0.5f) : Now + 1.f;
			if (At == INDEX_NONE)
			{
				OnAir.Add(Next);
			}
			else
			{
				OnAir[At] = Next;
			}
			bChanged = true;
		}
		else if (At != INDEX_NONE)
		{
			OnAir.RemoveAt(At);
			bChanged = true;
		}
	}
	if (bChanged)
	{
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCAudioWorldComponent, OnAir, this);
	}
}

void UBCAudioWorldComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	GivePlayersTheirComponent();

	RunStations();

	const float Now = GetServerTime();
	for (int32 At = Sounds.Items.Num() - 1; At >= 0; --At)
	{
		const FBCWorldSound& Item = Sounds.Items[At];
		if ((Item.EndTime > 0.f && Now > Item.EndTime) || (Item.bAnchored && !IsValid(Item.Anchor)))
		{
			Sounds.Items.RemoveAt(At);
			Sounds.MarkArrayDirty();
			MARK_PROPERTY_DIRTY_FROM_NAME(UBCAudioWorldComponent, Sounds, this);
		}
	}

	if (Now > Bulletin.StartTime + UBCAudioSettings::Get().BulletinGap || Bulletin.StartTime < 0.f)
	{
		const int32 Next = Waiting.IndexOfByPredicate([Now](const FWaiting& Item) { return Now >= Item.From; });
		if (Next != INDEX_NONE)
		{
			Bulletin.Kind = Waiting[Next].Kind;
			// A moment ahead, so that every machine starts it at the same second
			Bulletin.StartTime = Now + 1.5f;
			LastBulletin.Add(Bulletin.Kind, Now);
			Waiting.RemoveAt(Next);
			MARK_PROPERTY_DIRTY_FROM_NAME(UBCAudioWorldComponent, Bulletin, this);
		}
	}
}

void UBCAudioWorldComponent::StartWorldSound(FName Id, FName Sound, const FVector& Location, AActor* Anchor, float Seconds, float Volume)
{
	if (!GetOwner()->HasAuthority() || Id.IsNone() || Sound.IsNone())
	{
		return;
	}
	FBCWorldSound* Item = Sounds.Items.FindByPredicate([Id](const FBCWorldSound& Other) { return Other.Id == Id; });
	if (!Item)
	{
		if (Sounds.Items.Num() >= MaxWorldSounds)
		{
			return;
		}
		Item = &Sounds.Items.AddDefaulted_GetRef();
	}
	Item->Id = Id;
	Item->Sound = Sound;
	Item->Location = FVector_NetQuantize(Anchor ? Anchor->GetActorLocation() : Location);
	Item->Anchor = Anchor;
	Item->bAnchored = Anchor != nullptr;
	Item->Volume = FMath::Clamp(Volume, 0.f, 2.f);
	Item->StartTime = GetServerTime();
	Item->EndTime = Seconds > 0.f ? Item->StartTime + Seconds : 0.f;
	Sounds.MarkItemDirty(*Item);
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCAudioWorldComponent, Sounds, this);
}

void UBCAudioWorldComponent::StopWorldSound(FName Id)
{
	if (GetOwner()->HasAuthority() && Sounds.Items.RemoveAll([Id](const FBCWorldSound& Item) { return Item.Id == Id; }) > 0)
	{
		Sounds.MarkArrayDirty();
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCAudioWorldComponent, Sounds, this);
	}
}

void UBCAudioWorldComponent::SetVehicleStation(AActor* Vehicle, FName Station)
{
	if (!IsValid(Vehicle))
	{
		return;
	}
	const FName Id(*FString::Printf(TEXT("radio_%s"), *Vehicle->GetName()));
	if (Station.IsNone())
	{
		StopWorldSound(Id);
	}
	else
	{
		StartWorldSound(Id, FName(*(TEXT("station:") + Station.ToString())), Vehicle->GetActorLocation(), Vehicle, 0.f, 1.f);
	}
}

FName UBCAudioWorldComponent::GetVehicleStation(const AActor* Vehicle) const
{
	if (Vehicle)
	{
		for (const FBCWorldSound& Item : Sounds.Items)
		{
			if (Item.Anchor == Vehicle)
			{
				FString Name = Item.Sound.ToString();
				if (Name.RemoveFromStart(TEXT("station:")))
				{
					return FName(*Name);
				}
			}
		}
	}
	return NAME_None;
}

void UBCAudioWorldComponent::PostBulletin(FName Kind)
{
	if (!GetOwner()->HasAuthority() || Kind.IsNone())
	{
		return;
	}
	const float Now = GetServerTime();
	const float* Last = LastBulletin.Find(Kind);
	const bool bWaits = Waiting.ContainsByPredicate([Kind](const FWaiting& Item) { return Item.Kind == Kind; });
	if (bWaits || (Last && Now - *Last < 600.f) || Waiting.Num() >= 4)
	{
		return;
	}
	FWaiting Item;
	Item.Kind = Kind;
	Item.From = Now + (Kind == TEXT("blizzard") ? 0.f : UBCAudioSettings::Get().BulletinDelay);
	Waiting.Add(Item);
}

void UBCAudioWorldComponent::OnEvent(const FBCEvent& Event)
{
	const FName Tag = Event.Id.GetTagName();
	// The robbery raises its alarm on the server only; as a world sound everybody hears the bell. A silent button stays silent.
	const bool bBell = Tag == TEXT("BC.Event.Robbery.Alarm") && FMath::RoundToInt32(Event.Amount) == static_cast<int32>(EBCAlarm::Bell);
	if (Tag == TEXT("BC.Event.Law.Alarm") || bBell)
	{
		// One bell a place, however many people call
		const FName Id(*FString::Printf(TEXT("alarm_%d_%d"), FMath::RoundToInt32(Event.Position.X / 3000.0), FMath::RoundToInt32(Event.Position.Y / 3000.0)));
		StartWorldSound(Id, TEXT("alarm_bell"), Event.Position + FVector(0.0, 0.0, 350.0), nullptr, UBCAudioSettings::Get().AlarmSeconds);
		PostBulletin(TEXT("robbery"));
	}
	else if (Tag == TEXT("BC.Event.Law.Heat"))
	{
		bool bKnown = false;
		if (Event.Amount >= 3.f)
		{
			Chased.Add(Event.Name, &bKnown);
			if (!bKnown)
			{
				PostBulletin(TEXT("chase"));
			}
		}
	}
	else if (Tag == TEXT("BC.Event.Law.Cleared"))
	{
		if (Chased.Remove(Event.Name) > 0 && Chased.IsEmpty())
		{
			PostBulletin(TEXT("quiet"));
		}
	}
	else if (Tag == TEXT("BC.Event.Weather.Warning") && Event.Name == TEXT("DustStorm"))
	{
		PostBulletin(TEXT("blizzard"));
	}
}

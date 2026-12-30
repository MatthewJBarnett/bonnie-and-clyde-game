#pragma once

#include "BCTypes.h"
#include "Components/ActorComponent.h"
#include "Engine/NetSerialization.h"
#include "Interfaces/BCAudioInterface.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "GameplayTagContainer.h"
#include "BCAudioWorldComponent.generated.h"

class APlayerController;
class FBCRadioProgramme;
class UBCAudioPlayerComponent;

/** A sound that goes on in the world. */
USTRUCT()
struct FBCWorldSound : public FFastArraySerializerItem
{
	GENERATED_BODY()

	UPROPERTY() FName Id;
	/** A sound of the bank, or station:<id>. */
	UPROPERTY() FName Sound;
	UPROPERTY() FVector_NetQuantize Location = FVector_NetQuantize(ForceInitToZero);
	/** Null here while the actor is not relevant on this machine: then it is silent. */
	UPROPERTY() TObjectPtr<AActor> Anchor = nullptr;
	UPROPERTY() bool bAnchored = false;
	UPROPERTY() float Volume = 1.f;
	/** Server world time, so that everybody is at the same second of it. */
	UPROPERTY() float StartTime = 0.f;

	/** Server only. 0 for ever. */
	float EndTime = 0.f;
};

USTRUCT()
struct FBCWorldSoundArray : public FFastArraySerializer
{
	GENERATED_BODY()

	UPROPERTY() TArray<FBCWorldSound> Items;

	bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParams)
	{
		return FFastArraySerializer::FastArrayDeltaSerialize<FBCWorldSound, FBCWorldSoundArray>(Items, DeltaParams, *this);
	}
};

template <>
struct TStructOpsTypeTraits<FBCWorldSoundArray> : public TStructOpsTypeTraitsBase2<FBCWorldSoundArray>
{
	enum
	{
		WithNetDeltaSerializer = true
	};
};

/** Breaking news: which, and when it goes on the air. */
USTRUCT()
struct FBCBulletin
{
	GENERATED_BODY()

	UPROPERTY() FName Kind;
	/** Server world time. */
	UPROPERTY() float StartTime = -1.f;
};

/** What one station of radio.json sends now. */
USTRUCT()
struct FBCOnAir
{
	GENERATED_BODY()

	UPROPERTY() FName Station;
	/** A script of radio.json, or a sound of the bank. */
	UPROPERTY() FName Item;
	/** Server world time. */
	UPROPERTY() float StartTime = 0.f;
	UPROPERTY() float Seconds = 0.f;
};

/** Ongoing sounds and the radio, for everybody. Lives on the game state; created on the server and replicated. */
UCLASS()
class BCAUDIO_API UBCAudioWorldComponent : public UActorComponent, public IBCAudioWorldInterface
{
	GENERATED_BODY()

public:
	UBCAudioWorldComponent();

	static constexpr int32 MaxWorldSounds = 96;

	// IBCAudioWorldInterface
	virtual void StartWorldSound(FName Id, FName Sound, const FVector& Location, AActor* Anchor = nullptr, float Seconds = 0.f, float Volume = 1.f) override;
	virtual void StopWorldSound(FName Id) override;
	virtual void SetVehicleStation(AActor* Vehicle, FName Station) override;
	virtual FName GetVehicleStation(const AActor* Vehicle) const override;
	virtual void PostBulletin(FName Kind) override;

	/** Any machine. */
	const TArray<FBCWorldSound>& GetWorldSounds() const { return Sounds.Items; }
	const FBCBulletin& GetBulletin() const { return Bulletin; }
	const TArray<FBCOnAir>& GetOnAir() const { return OnAir; }
	/** The texts and stations. Loaded when somebody first asks. */
	FBCRadioProgramme& GetProgramme();
	float GetServerTime() const;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void Listen(const TCHAR* Tag);
	void OnEvent(const FBCEvent& Event);
	void GivePlayersTheirComponent();

	UPROPERTY(Replicated) FBCWorldSoundArray Sounds;
	UPROPERTY(Replicated) FBCBulletin Bulletin;
	/** One entry for each station that is on the air. Changes about once a minute each. */
	UPROPERTY(Replicated) TArray<FBCOnAir> OnAir;

	void RunStations();
	TSharedPtr<FBCRadioProgramme> Programme;
	/** Stations begin once the saved game has been read. */
	float StationsFrom = 0.f;

	struct FWaiting
	{
		FName Kind;
		float From = 0.f;
	};
	TArray<FWaiting> Waiting;
	TMap<FName, float> LastBulletin;
	TArray<TPair<FGameplayTag, FDelegateHandle>> Handles;
	/** Outlaws whose chase has been on the air already. */
	TSet<FName> Chased;
};

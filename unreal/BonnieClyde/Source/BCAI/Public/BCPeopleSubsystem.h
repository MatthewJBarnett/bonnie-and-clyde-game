#pragma once

#include "BCAITypes.h"
#include "BCAISettings.h"
#include "GameplayTagContainer.h"
#include "Interfaces/BCAIInterface.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCPeopleSubsystem.generated.h"

class ABCNPCCharacter;
class ABCPopulationBubble;
class APlayerController;
class APlayerState;
class USkeletalMeshComponent;
class USkinnedMeshComponent;
struct FBCEvent;
struct FStreamableHandle;

/** What the AI needs to know about one human player. Gathered once a frame on the server. */
struct FBCAIPlayer
{
	APlayerController* Controller = nullptr;
	APlayerState* State = nullptr;
	/** The person, also while driving. */
	APawn* Character = nullptr;
	APawn* Vehicle = nullptr;
	FVector Position = FVector::ZeroVector;
	FVector Velocity = FVector::ZeroVector;
	FVector Eye = FVector::ZeroVector;
	FVector AimDirection = FVector::ForwardVector;
	bool bGunOut = false;
	bool bAiming = false;
	bool bMasked = false;
	bool bDisguised = false;
	bool bDown = false;
	bool bCrouching = false;
};

/** Makes, finds and tidies away every person who is not a player, within the server's budget. */
UCLASS()
class BCAI_API UBCPeopleSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Never null: a plain list of looks stands in until the asset has been built. */
	UBCPopulationAsset* GetPopulation() const;
	const FBCPersonLook* FindLook(FName Id) const;
	/** The same, but somebody who has a body: another look of the same sex when this one has none. */
	const FBCPersonLook* FindDressedLook(FName Id) const;
	/** Any machine. Puts the clothes chosen by Seed on Leader and on components that follow it. False when there is no body for this look. */
	/** On this machine: under a low roof. The hat is a slot of the mesh whose name begins with felt_hat. */
	void TakeHat(USkeletalMeshComponent& Mesh, bool bOff) const;
	bool Dress(USkeletalMeshComponent& Leader, const FBCPersonLook& Look, uint32 Seed, TArray<TObjectPtr<USkeletalMeshComponent>>& Followers) const;
	void HideCovered(USkinnedMeshComponent& Mesh, const FBCPersonDress& Dress) const;

	// Any machine.
	void Register(ABCNPCCharacter* Person);
	void Unregister(ABCNPCCharacter* Person);
	/** Becomes a passer-by again on the same spot in this moment: nobody disappears. */
	const ABCNPCCharacter* HandedOver = nullptr;
	/** Made at the wheel of a car that is made with them. */
	bool bWithCar = false;
	const TArray<TWeakObjectPtr<ABCNPCCharacter>>& GetPeople() const { return People; }
	ABCNPCCharacter* FindByPerson(int32 CrowdPerson) const;
	ABCNPCCharacter* FindById(FName Id) const;
	void FindNear(const FVector& Position, float Radius, TArray<ABCNPCCharacter*>& Out) const;

	// Server.
	ABCNPCCharacter* Spawn(const FBCAISpawn& Spawn);
	ABCNPCCharacter* SpawnFromCrowd(const FBCAISpawn& Spawn, int32 CrowdPerson, const FVector& Velocity);
	/** Spare: so many places have to stay free, for the police and for those who drive. Whoever is only there to fill a street asks with Reserve. */
	bool HasRoom(int32 Spare = 0) const;
	static constexpr int32 Reserve = 12;
	/** Any machine. Clothes, clips and cars are in memory: whoever is made before that waits for the disk, and the picture with them. At most a few seconds after the start. */
	bool IsDressed() const;
	int32 CountFromCrowd() const;
	int32 CountFromCrowdNear(const FVector& Position, float Radius) const;
	void GetPlayers(TArray<FBCAIPlayer>& Out);
	/** False when there is nobody. */
	bool FindNearestPlayer(const FVector& Position, FBCAIPlayer& Out);
	/** A player, a partner or a gang member. */
	static bool IsCrew(const AActor* Actor);
	/** Any machine, for the eye only: heads turn to a voice. */
	void NoticeVoice(AActor* Speaker, float Seconds);
	/** Any machine: every bang that makes people start, for horses. */
	FBCBangHeard Bangs;

private:
	void GatherPlayers();
	/** Shots and explosions as each machine hears them: people near the camera start and look. */
	void OnBang(const FBCEvent& Event);
	void Bang(const FVector& Where, float Reach, float Loud, const AActor* Source);
	/** Horns of ambient cars, which raise no event. */
	void HearHorns(float DeltaTime);
	void Tidy();
	void KeepBubbles();

	UPROPERTY(Transient) mutable TObjectPtr<UBCPopulationAsset> Population;
	UPROPERTY(Transient) TMap<TObjectPtr<APlayerController>, TObjectPtr<ABCPopulationBubble>> Bubbles;

	TArray<TWeakObjectPtr<ABCNPCCharacter>> People;
	TMap<int32, TWeakObjectPtr<ABCNPCCharacter>> ByPerson;
	TArray<FBCAIPlayer> Players;
	uint64 PlayersFrame = 0;
	/** Bodies, clothes, clips and cars of the whole population: held in memory, so that nobody waits for the disk when a stranger comes round the corner. */
	TSharedPtr<FStreamableHandle> Wardrobe;
	float TidyTimer = 0.f;
	float HornTimer = 0.f;
	TSet<int32> Hooting;
	TArray<TPair<FGameplayTag, FDelegateHandle>> Ears;
};

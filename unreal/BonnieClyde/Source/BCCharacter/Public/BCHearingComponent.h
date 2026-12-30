#pragma once

#include "BCTypes.h"
#include "GameplayTagContainer.h"
#include "Components/ActorComponent.h"
#include "Interfaces/BCHearingInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "BCHearingComponent.generated.h"

class APawn;
class APlayerController;
class APlayerState;

/** The ears of one player. Everybody gets it, because friends see and hear how somebody copes. */
USTRUCT()
struct FBCPlayerEars
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<APlayerState> Player = nullptr;
	/** Server time at which the ringing is over. One number is all there is to send, once per bang. */
	UPROPERTY() float ClearAt = 0.f;
	UPROPERTY() bool bCotton = false;
	UPROPERTY() bool bHands = false;
};

/** On the game state: who hears how well. The server listens for bangs; what is left of them is worked out from one number on every machine. */
UCLASS()
class BCCHARACTER_API UBCHearingComponent : public UActorComponent, public IBCHearingInterface, public IBCInteractionProviderInterface
{
	GENERATED_BODY()

public:
	UBCHearingComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// ---- IBCHearingInterface
	virtual float GetDeafness(const AActor* Person) const override;
	virtual float GetRinging(const AActor* Person) const override;
	virtual bool HasCotton(const APlayerState* Player) const override;
	virtual bool CanHear(const AActor* Person) const override;
	virtual void Bang(const FVector& At, float Decibels, AActor* By, bool bBlast) override;
	virtual bool ToggleCotton(APlayerState* Player) override;

	// ---- IBCInteractionProviderInterface: nobody can be talked to who hears nothing
	virtual void AddOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const override;
	virtual bool RunAction(const FBCInteractTarget& Target, APawn* By, FName Action, int32 Payload, FText& OutMessage, bool& bOutWorked) override;

	/** Server: hands over the ears, while nothing else is in them. */
	void SetHands(APlayerState* Player, bool bOver);

	static APlayerState* PlayerOf(const AActor* Person);

private:
	/** What the server knows about anybody. */
	struct FStrain
	{
		double ClearAt = 0.0;
		/** The same before the last bang, and when that was: whoever is deafened by a shot has heard that shot. */
		double Before = 0.0;
		double BangAt = -10.0;
	};

	void OnShot(const FBCEvent& Event);
	void OnBlast(const FBCEvent& Event);
	void OnWhistle(const FBCEvent& Event);
	double Now() const;
	/** Decibels added by the walls around this point: 0 in the open, up to 11 in a small room or a tunnel. */
	float Closeness(const FVector& At, const AActor* By);
	/** Decibels that hands, cotton or a good crouch keep out. */
	float Shelter(const APawn* Person, const FBCPlayerEars* Mine, bool bBlast) const;
	void Strain(APawn* Person, float Decibels);
	const FBCPlayerEars* FindEars(const APlayerState* Player) const;
	FBCPlayerEars& EditEars(APlayerState* Player);

	UPROPERTY(Replicated) TArray<FBCPlayerEars> Ears;

	TMap<TWeakObjectPtr<const AActor>, FStrain> Strains;
	TArray<TPair<FGameplayTag, FDelegateHandle>> Listeners;
	FVector ClosenessAt = FVector::ZeroVector;
	double ClosenessUntil = 0.0;
	float ClosenessWas = 0.f;
	float CleanIn = 0.f;
	bool bProvides = false;
};

/** On each player controller, added by the server: the key that puts the hands over the ears. */
UCLASS()
class BCCHARACTER_API UBCEarsInputComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBCEarsInputComponent();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	UFUNCTION(Server, Reliable) void ServerHands(bool bOver);

private:
	bool bAsked = false;
	double NextAsk = 0.0;
};

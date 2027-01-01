#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Interfaces/BCCharacterInterface.h"
#include "BCPartyComponent.generated.h"

class AAIController;
class ABCCharacter;
class ABCPlayerController;

/**
 * On the game state. Decides on the server who plays whom: the partner of a solo player, switching, a guest taking over the partner,
 * coming back after death, and keeping a character for somebody whose connection dropped.
 */
UCLASS()
class BCCHARACTER_API UBCPartyComponent : public UActorComponent, public IBCPartyInterface
{
	GENERATED_BODY()

public:
	UBCPartyComponent();

	static UBCPartyComponent* Get(const UObject* WorldContext);

	// Server
	void OnPlayerPossessed(ABCPlayerController* Player, ABCCharacter* Person);
	void ChangeCast(ABCPlayerController* Player, FName CastId, bool bStory = false);
	void SwitchToPartner(ABCPlayerController* Player, bool bStory = false);
	void OrderPartner(ABCCharacter* By, EBCPartnerOrder Order, const FVector& Place);
	void HoldForReturn(ABCPlayerController* Player, ABCCharacter* Person);

	// IBCPartyInterface
	virtual void GetParty(TArray<APawn*>& Out) const override;
	virtual APawn* GetPartner() const override;
	virtual FString GetSwitchProblem(const APlayerState* Player, bool bStory = false) const override;
	virtual void Respawn(APawn* Person, bool bCustody) override;
	virtual bool Reclaim(AController* Player, const FString& Key) override;
	virtual bool IsHeld(const FString& Key) const override;
	virtual void ExtendHold(const FString& Key, float Seconds) override;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	struct FHeld
	{
		FString Key;
		TWeakObjectPtr<ABCCharacter> Person;
		FName CastId;
		double Until = 0.0;
	};

	static FString MakeKey(const AController* Player);
	int32 CountPlayers() const;
	ABCPlayerController* FindOnlyPlayer() const;
	/** The nearest place to this one where somebody can stand and walk away. The same one when nothing is known about the ground yet. */
	FVector FindRoomNear(const FVector& Place, const ABCCharacter& Person) const;
	void SetUpNewPlayer(ABCPlayerController* Player);
	void UpdatePartner();
	ABCCharacter* SpawnPartner(ABCCharacter* Leader, FName CastId);
	/** Puts the partner's mind into a person. */
	void GiveMind(ABCCharacter* Person, APawn* Leader);
	void TakeMind(ABCCharacter* Person);
	void Dismiss(ABCCharacter* Person);
	/** Says no to the player, with the reason. */
	bool MaySwitch(ABCPlayerController* Player, bool bStory) const;
	FName FreeCast(FName Wish, FName Not) const;

	UPROPERTY(Transient) TObjectPtr<ABCCharacter> Partner;

	TArray<FHeld> Held;
	TArray<TWeakObjectPtr<ABCPlayerController>> NewPlayers;
	float CheckTimer = 0.f;
};

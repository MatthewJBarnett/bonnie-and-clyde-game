#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "BCAudioPlayerComponent.generated.h"

class AActor;
class APawn;
class APlayerController;
class UInputComponent;

/** The way from one player to the server for the radio, and the keys for radio and microphone. On the player controller, so only its owner has it. */
UCLASS()
class BCAUDIO_API UBCAudioPlayerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBCAudioPlayerComponent();

	/** Turns the dial of the car this player sits in. */
	UFUNCTION(Server, Reliable) void ServerNextStation();

	/** Any machine that has this player: their person, and the car around them or null. */
	static APawn* GetPerson(const APlayerController* Player);
	static AActor* GetVehicle(const APlayerController* Player);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void BindKeys();
	void OnRadioNext();
	void OnTalkStart();
	void OnTalkEnd();
	void Talk(bool bOn);

	TWeakObjectPtr<UInputComponent> BoundTo;
	double LastTurn = -10.0;
	bool bTalking = false;
};

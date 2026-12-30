#pragma once

#include "BCVehicle.h"
#include "Components/ActorComponent.h"
#include "BCVehicleUserComponent.generated.h"

class ABCTrain;
class APlayerController;

/**
 * The link between a player and the vehicles: reads the controls on the player's machine and carries requests and moves to the server.
 * UBCVehicleSubsystem puts one on every player controller. The server believes none of it: every request is checked against the seats.
 */
UCLASS()
class BCVEHICLES_API UBCVehicleUserComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBCVehicleUserComponent();

	/** The local player's, or null. */
	static UBCVehicleUserComponent* GetLocal(const UWorld* World);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	bool IsHornHeld() const { return bHornHeld; }

	/** Replaces the keys for this frame. */
	void Override(const FBCDriveInput& Input);

	UFUNCTION(Server, Unreliable) void ServerMove(ABCVehicle* Vehicle, const FBCVehicleMove& Move);
	/** Seat 255 lets the server pick the nearest. */
	UFUNCTION(Server, Reliable) void ServerEnter(ABCVehicle* Vehicle, uint8 Seat);
	UFUNCTION(Server, Reliable) void ServerExit();
	/** Seat 255 is the next free one. */
	UFUNCTION(Server, Reliable) void ServerSeat(uint8 Seat);
	UFUNCTION(Server, Reliable) void ServerHorn(bool bOn);
	UFUNCTION(Server, Reliable) void ServerLights(bool bOn);
	UFUNCTION(Server, Reliable) void ServerEngine(bool bOn);
	UFUNCTION(Server, Reliable) void ServerTrain(ABCTrain* Train, int8 Regulator, bool bWhistle);

private:
	APlayerController* GetPlayer() const;
	/** The character, never the car. */
	APawn* GetPerson() const;
	/** Server: the car this player drives. */
	ABCVehicle* GetDriven() const;
	/** Server: at most so many reliable requests a second. */
	bool Allow();
	float Read(FName Action) const;
	bool Pressed(FName Action);

	FBCDriveInput Overridden;
	uint64 OverrideFrame = 0;
	TMap<FName, bool> Held;
	bool bWasInVehicle = false;
	bool bHornHeld = false;
	int32 MovesThisSecond = 0;
	double MoveSecond = 0.0;
	float RequestTokens = 12.f;
	double RequestTime = 0.0;
};

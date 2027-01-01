#pragma once

#include "BCVehicle.h"
#include "Components/ActorComponent.h"
#include "Interfaces/BCUIInterface.h"
#include "BCVehicleUserComponent.generated.h"

class ABCTrain;
class APlayerController;

/**
 * The link between a player and the vehicles: reads the controls on the player's machine and carries requests and moves to the server.
 * UBCVehicleSubsystem puts one on every player controller. The server believes none of it: every request is checked against the seats.
 */
UCLASS()
class BCVEHICLES_API UBCVehicleUserComponent : public UActorComponent, public IBCUIProvider
{
	GENERATED_BODY()

public:
	UBCVehicleUserComponent();

	/** The local player's, or null. */
	static UBCVehicleUserComponent* GetLocal(const UWorld* World);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// ---- IBCUIProvider: what somebody beside the driver can do
	virtual void GetUIPrompts(const APlayerController* Player, TArray<FBCUIPrompt>& Out) const override;
	/** Where they left their car: after a cell, a doctor or a long walk nobody should have to look for it. */
	virtual void GetUIMarkers(const APlayerController* Player, TArray<FBCUIMarker>& Out) const override;

	bool IsHornHeld() const { return bHornHeld; }

	/** Replaces the keys for this frame. */
	void Override(const FBCDriveInput& Input);

	UFUNCTION(Server, Unreliable) void ServerMove(ABCVehicle* Vehicle, const FBCVehicleMove& Move);
	/** Seat 255 lets the server pick the nearest. */
	UFUNCTION(Server, Reliable) void ServerEnter(ABCVehicle* Vehicle, uint8 Seat);
	UFUNCTION(Server, Reliable) void ServerExit();
	/** On the way to a door or in it: walks off, or the key was pressed again. */
	UFUNCTION(Server, Reliable) void ServerBreakOff();
	/** Seat 255 is the next free one. */
	UFUNCTION(Server, Reliable) void ServerSeat(uint8 Seat);
	UFUNCTION(Server, Reliable) void ServerHorn(bool bOn);
	UFUNCTION(Server, Reliable) void ServerLights(bool bOn);
	UFUNCTION(Server, Reliable) void ServerEngine(bool bOn);
	/** The handbrake key of everybody but the driver: help whoever is down in the same car as long as it is held, or put a bandage on somebody who is hurt. */
	UFUNCTION(Server, Reliable) void ServerCare(bool bOn);
	/** After loading: where the car stands that this player drove last. */
	UFUNCTION(Client, Reliable) void ClientLeftCar(FVector_NetQuantize Where);
	/** The door stayed shut, and why. */
	UFUNCTION(Client, Reliable) void ClientRefused(const FString& Why);
	/** Sat down in a car without its key: what happens now, and how long it takes. */
	UFUNCTION(Client, Reliable) void ClientNoKey(float Seconds, bool bStolen);
	UFUNCTION(Server, Reliable) void ServerTrain(ABCTrain* Train, int8 Regulator, bool bWhistle);

private:
	APlayerController* GetPlayer() const;
	/** The character, never the car. */
	APawn* GetPerson() const;
	/** Server: the car this player drives. */
	ABCVehicle* GetDriven() const;
	/** Server: at most so many reliable requests a second. */
	bool Allow();
	/** Who in the car needs help most: first somebody who is down, then whoever has lost most blood, which can be Person. */
	APawn* FindPatient(const ABCVehicle& Vehicle, const APawn* Person, bool& bOutDown) const;
	/** Something to put on a wound, out of the pockets of this player. */
	FName FindBandage() const;
	float Read(FName Action) const;
	bool Pressed(FName Action);

	FBCDriveInput Overridden;
	uint64 OverrideFrame = 0;
	TMap<FName, bool> Held;
	bool bWasInVehicle = false;
	/** On the way to a door, or getting in. */
	bool bCame = false;
	/** On this machine: the car they sat in last, and where it was when last seen. What becomes of it afterwards they do not know until they are back there. */
	TWeakObjectPtr<const ABCVehicle> LeftCar;
	FVector LeftAt = FVector::ZeroVector;
	bool bLeftCar = false;
	/** Server: this player knows where the car is, or has sat in one since. */
	bool bToldCar = false;
	double NextCarLook = 0.0;
	void TellCar();
	bool bHornHeld = false;
	/** Seconds on the pedal of a car whose engine stands. */
	float WantsEngine = 0.f;
	bool bCareHeld = false;
	/** Server: who is being helped up. */
	TWeakObjectPtr<APawn> Caring;
	double NextBandage = 0.0;
	int32 MovesThisSecond = 0;
	double MoveSecond = 0.0;
	float RequestTokens = 12.f;
	double RequestTime = 0.0;
};

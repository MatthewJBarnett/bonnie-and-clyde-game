#pragma once

#include "BCMinigameTypes.h"
#include "GameFramework/Actor.h"
#include "BCMinigameSession.generated.h"

class FBCMinigamePainter;
class IBCCharacterInterface;
class UBCMinigamePlayerComponent;
class UBCMinigameSynth;
class UBCModelAsset;
class UStaticMeshComponent;

/**
 * One game being played at one place in the shared world. The server runs it. Everything others can see is in Shared and in the State of the
 * subclass, so whoever comes near or joins late sees the game as it is. What only one player may know goes through Tell.
 */
UCLASS(Abstract, NotPlaceable)
class BCMINIGAMES_API ABCMinigameSession : public AActor
{
	GENERATED_BODY()

public:
	ABCMinigameSession();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Minigame") FBCMinigameShared Shared;

	// ---- Everyone
	bool IsPlaying() const { return Shared.Phase == EBCMinigamePhase::Playing; }
	bool IsOver() const { return Shared.Phase > EBCMinigamePhase::Playing; }
	/** Seat of this player, or -1. */
	int32 FindSeat(const APlayerState* Player) const;
	APawn* GetSeatPawn(int32 Seat) const;
	/** The server's clock as this machine knows it. */
	double GetNow() const;
	/** Another player could sit down now. */
	bool CanJoin(const APlayerState* Player) const;
	/** Multiplier of the cast member in this seat, 1 for computer players. */
	float GetMod(int32 Seat, FName Key) const;
	/** 1 to 5 from cast.json; 3 when unknown. */
	int32 GetSkill(int32 Seat, const TCHAR* Skill) const;

	/** SafeCrack, Poker... */
	FName GetGameName() const;

	virtual FString GetJoinPrompt() const;
	/** What a friend who only stands beside it can do, or empty. */
	virtual FString GetHelpPrompt() const { return FString(); }
	/** They stand beside it, do not play, and somebody plays whom they can help now. */
	bool CanHelp(const APlayerState* Player) const;
	virtual int32 GetMaxPlayers() const { return 1; }
	/** Players and computer players together. */
	virtual int32 GetMaxSeats() const { return 8; }
	virtual EBCMinigameHold GetHold() const { return EBCMinigameHold::Full; }
	/** Field of view while playing; 0 leaves the camera alone. */
	virtual float GetView(const UBCMinigamePlayerComponent& Me) const { return 0.f; }
	/** One line about the controls. */
	virtual FString GetHelp(bool bGamepad) const { return FString(); }

	/** On the player's own machine, every frame. */
	virtual void LocalTick(UBCMinigamePlayerComponent& Me, const FBCMinigameInput& Input, float DeltaSeconds) {}
	/** The player's own overlay. Watchers only see the world and the notice. */
	virtual void Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const {}
	/** Marks on the map and in the world for this player. */
	virtual void GetMarks(const APlayerState* Player, TArray<TPair<FVector, FString>>& Out) const {}

	/** Server: cents each player puts down; 0 when no money is involved. Everybody else reads Shared.BuyIn. */
	virtual int64 GetBuyIn() const { return 0; }
	/** Server: cents this player would have back if they walked away now. The saved game remembers it, so that a lost line does not cost the stake. */
	virtual int64 GetKeep(int32 Seat) const;
	/** Server: names the money of one player at one table. It is paid back once. */
	FString GetTicket(int32 Seat) const { return Privates.IsValidIndex(Seat) ? Privates[Seat].Ticket : FString(); }

	// ---- Server
	/** False when it cannot be played here. */
	bool Open(const FBCMinigameRequest& InRequest, FBCMinigameDone InDone);
	bool Join(APlayerState* Player);
	bool Help(APlayerState* Player);
	void Leave(APlayerState* Player);
	void Break();
	void ReceiveAct(APlayerState* Player, const FBCMinigameAct& Act);
	void ReceiveStick(APlayerState* Player, const FBCMinigameStick& Stick);

protected:
	// ---- For the games. Server unless it says otherwise.
	/** Checks the request and fills the state. The seats of Players and Opponents exist already. */
	virtual bool Setup() { return true; }
	virtual void ServerTick(float DeltaSeconds) {}
	virtual void HandleAct(int32 Seat, const FBCMinigameAct& Act) {}
	virtual void HandleStick(int32 Seat, const FBCMinigameStick& Stick) {}
	/** Somebody sat down after the start. */
	virtual void OnJoined(int32 Seat) {}
	/** Called before the seat is emptied and its stack paid out. */
	virtual void OnLeft(int32 Seat) {}
	/** A friend helps. Returns the seconds until somebody can do it again, or 0 when it was not possible. */
	virtual float OnHelped(const FString& Name) { return 0.f; }
	/** Time ran out. */
	virtual void OnDeadline() { Finish(false); }
	/** Always called once: put back what was lent. */
	virtual void OnEnded() {}
	virtual void MarkState() {}
	/** Every machine but a dedicated server, every frame: things in the world and sounds. */
	virtual void CosmeticTick(float DeltaSeconds) {}
	/** Which of the eight chairs around the middle this person takes; -1 leaves them where they are. */
	virtual int32 GetChair(int32 Seat) const { return INDEX_NONE; }
	/** Clip of the animation set that loops during the game. */
	virtual FName GetClip(int32 Seat) const { return NAME_None; }

	void Finish(bool bSuccess);
	void Say(const FString& Text);
	/** Sends one player something the others may not see. The same data is not sent twice. */
	void Tell(int32 Seat, uint8 Kind, const TArray<uint8>& Data);
	/** A noise that others can hear and may wonder about. */
	void MakeNoise(int32 Seat, float Metres);
	void RaiseEvent(const TCHAR* Tag, int32 Seat, AActor* EventTarget, FName Name, float Amount) const;
	/** The time in an act, never further from now than the lag that is allowed for. */
	double FairTime(const FBCMinigameAct& Act) const;
	/** Round trip of a player in seconds, at most half a second. */
	float GetPing(int32 Seat) const;
	int32 AddOpponent(const FBCMinigameOpponent& Opponent);
	/** Somebody walks away from a wager that is running: the stake stays, with another seat. */
	void Forfeit(int32 Seat);
	/** Moves every stack to one seat. */
	void TakeAll(int32 Winner);
	int32 CountSeats(bool bPlayers) const;
	/** 0 to 1 from the opponent's own skill or the difficulty. */
	float GetOpponentSkill(int32 Seat) const;
	int32 FirstPlayer() const;
	/** Server: the body that sat down. Known also when its player has lost the connection and nobody else can tell whose it is. */
	APawn* GetHeldPawn(int32 Seat) const;
	const FString& GetSeatName(int32 Seat) const { return Shared.Seats[Seat].Name; }

	// ---- Any machine
	/**
	 * A piece in the world on this machine only. Model is a name in SourceArt/minigames, or "area/name" for another folder; Part is empty for the whole model.
	 * Until the model exists a plain block of Size (cm) stands in.
	 */
	UStaticMeshComponent* Piece(FName Key, const TCHAR* Model, const TCHAR* Part, const FVector& Size, const FLinearColor& Colour);
	void HidePieces(const TCHAR* Prefix);
	/** Direction of a chair from the middle, relative to the session. */
	float GetChairYaw(int32 Chair) const;
	UBCMinigameSynth* GetSynth();
	/** The component of the person at this machine if they play in this session. */
	UBCMinigamePlayerComponent* GetLocalPlayer() const;

	UPROPERTY(VisibleAnywhere, Category = "Minigame") TObjectPtr<USceneComponent> Root;
	/** Chairs, facing the middle. Default subobjects, so that people attached to them are found on every machine. */
	UPROPERTY(VisibleAnywhere, Category = "Minigame") TArray<TObjectPtr<USceneComponent>> Places;

	FBCMinigameRequest Request;
	FRandomStream Random;

private:
	/** Server memory about a seat. */
	struct FPrivate
	{
		int64 PaidIn = 0;
		int64 Credit = 0;
		int64 PaidOut = 0;
		float Skill = 0.5f;
		FName Id;
		FString Ticket;
		TWeakObjectPtr<APawn> Person;
		bool bMadeBody = false;
		bool bSat = false;
		FTransform StoodAt;
		int32 Window = 0;
		int32 Requests = 0;
		int32 Sticks = 0;
	};

	void Settle(int32 Seat, bool bRefund);
	void Hold(int32 Seat, bool bHold);
	void CheckPlayers();
	void Close(EBCMinigamePhase Phase);
	void ArrangeChairs();
	bool AllowRequest(int32 Seat, bool bStick);
	void EmptySeat(int32 Seat);
	APawn* FindBody(const FBCMinigameOpponent& Opponent) const;

	TArray<FPrivate> Privates;
	TArray<FBCMinigamePlayerResult> Gone;
	FBCMinigameDone Done;
	double CloseAt = 0.0;
	float CheckIn = 0.f;
	bool bReported = false;
	/** It was begun at a thing, and ends with it. */
	bool bHasTarget = false;
	uint8 Arranged = 0;

	UPROPERTY(Transient) TMap<FName, TObjectPtr<UStaticMeshComponent>> Pieces;
	/** Null for models that do not exist yet. */
	UPROPERTY(Transient) TMap<FName, TObjectPtr<UBCModelAsset>> Models;
	UPROPERTY(Transient) TObjectPtr<UBCMinigameSynth> Synth;
};

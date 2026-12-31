#pragma once

#include "BCBallistics.h"
#include "BCWeaponParts.h"
#include "BCWeaponTypes.h"
#include "Components/ActorComponent.h"
#include "BCCombatComponent.generated.h"

class ABCThrownItem;
class ACharacter;
class AController;
class APlayerController;
class UAbilitySystemComponent;
class UBCCombatSubsystem;
class UDamageType;
class USceneComponent;
class UStaticMeshComponent;
struct FBCPose;

/**
 * Everything one person can do in a fight: weapons, shooting, reloading, blows, grabs, throws, wounds, giving up.
 *
 * The owner's machine predicts shots, reloads, stances and swings and shows them at once. The server decides ammunition, hits, wounds and conditions.
 * Everybody else sees replicated state: what is held, what the body is doing since when, and how many shots were fired and where the last one went.
 */
UCLASS(ClassGroup = "BC", meta = (BlueprintSpawnableComponent))
class BCCOMBAT_API UBCCombatComponent : public UActorComponent, public IBCCombatantInterface
{
	GENERATED_BODY()

public:
	UBCCombatComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// ---- IBCCombatantInterface: input
	virtual void SetTrigger(bool bHeld) override;
	virtual void SetAiming(bool bHeld) override;
	virtual void SetBlocking(bool bHeld) override;
	virtual void SetBlindFire(bool bHeld) override;
	virtual void RequestReload() override;
	virtual void RequestMelee(bool bHeavy) override;
	virtual void RequestGrapple() override;
	virtual void RequestSurrender(bool bHandsUp) override;
	virtual void SelectWeapon(FName Weapon) override;
	virtual void CycleWeapon(int32 Direction) override;
	virtual void SetHolstered(bool bHolstered) override;
	virtual void RequestDropWeapon() override;
	virtual void RequestPickUpWeapon() override;
	virtual FRotator ApplyAimAssist(const FRotator& Look, float DeltaSeconds) override;

	// ---- IBCCombatantInterface: state
	virtual EBCCondition GetCondition() const override { return Condition; }
	virtual float GetHealth() const override;
	virtual float GetMaxHealth() const override;
	virtual FName GetEquipped() const override;
	virtual bool IsHolstered() const override { return HasBit(BCStateBit::Holstered); }
	virtual bool IsAimingWeapon() const override { return HasBit(BCStateBit::Aiming) && Condition == EBCCondition::Able; }
	virtual bool IsBlocking() const override { return HasBit(BCStateBit::Blocking); }
	virtual bool IsReloading() const override;
	virtual bool IsBeingHeld() const override { return bIsHeld; }
	virtual AActor* GetGrapplePartner() const override { return GrapplePartner; }
	virtual float GetMoveScale() const override;
	virtual float GetSuppression() const override { return SuppressionRep / 255.f; }
	virtual float GetSpreadDegrees() const override;
	virtual EBCSight GetSight() const override;
	virtual float GetAimZoom() const override;
	virtual int32 GetClip() const override;
	virtual int32 GetReserve() const override;
	virtual void GetLoadout(TArray<FBCLoadoutEntry>& Out) const override;
	virtual float GetWoundLevel() const override;
	virtual FBCCombatActionEvent& OnCombatAction() override { return ActionEvent; }
	virtual FBCConditionEvent& OnConditionChanged() override { return ConditionEvent; }
	virtual FBCHitConfirmEvent& OnHitConfirmed() override { return HitConfirmEvent; }
	virtual FBCHurtEvent& OnHurt() override { return HurtEvent; }

	// ---- IBCCombatantInterface: server
	virtual void GiveWeapon(FName Weapon, int32 Rounds, bool bEquip) override;
	virtual void GiveAmmo(FName Weapon, int32 Rounds) override;
	virtual bool TakeWeapon(FName Weapon) override;
	virtual void SetLoadout(const TArray<FBCLoadoutEntry>& Entries, FName NewEquipped) override;
	virtual float ReceiveDamage(const FBCDamageInfo& Info) override;
	virtual void Heal(float Amount) override;
	virtual void RestoreHealth(float Health) override;
	virtual void SetMaxHealth(float NewMax, bool bRefill) override;
	virtual void SetArmor(float Share) override;
	virtual void SetDamageTakenScale(FName Source, float Scale) override;
	virtual void Revive(float Health) override;
	virtual void Kill(AActor* By) override;
	virtual void KnockOut(float Seconds, AActor* By) override;
	virtual void Surrender(AActor* To) override;
	virtual void EndSurrender() override;
	virtual void DropEquipped() override;
	virtual EBCAttackResult AttackTarget(AActor* Target, float Skill, bool bBlind) override;
	virtual void StopAttack() override;

	// ---- for the rest of this module
	UAbilitySystemComponent* GetAbilities() const;
	ACharacter* GetPerson() const;
	/** Steered by the player of this machine, also while they drive. */
	bool IsLocal() const;
	/** A human or one of their gang. */
	bool IsPlayerSide() const;
	/** Server. Somebody else who plays, able and within 60 m: only they can help one up. The computer's partner does not count. */
	bool HasFriendNear() const;
	bool IsFriend(const UBCCombatComponent* Other) const;
	bool CanAct() const;
	/** CanAct, or an outlaw who lies bleeding with a pistol in the hand: what is in it may still be fired, badly. */
	bool CanShoot() const;
	bool HasBit(uint16 Bit) const;
	FVector GetFeet() const;
	/** Multiplier from cast.json for this person; 1 when there is none. Skills are under "skill.shooting" and so on, 0 when there is none. */
	float CastMod(FName Key, float Default = 1.f) const;
	void BuildPose(FBCPose& Out) const;
	uint8 EquippedIndex() const;
	FBCWeaponDef GetWeapon() const { return Tuned(EquippedIndex()); }

	/** From the abilities, on the owner's machine and on the server. */
	void SetInputBit(uint16 Bit, bool bOn);
	void PressTrigger(bool bHeld);
	bool BeginReload();
	void CancelReload();
	bool BeginMelee(bool bHeavy);
	bool PressGrapple();
	bool BeginThrow();
	void EndThrow(bool bCancelled);

	/** The thrower's machine: hands over the local copy of a throw. */
	ABCThrownItem* TakeGhost(uint16 ThrowId);

	/** Server. */
	void Ignite(AActor* By, float Seconds);
	void Gas(AActor* By);
	void Suppress(float Amount, AActor* By);
	bool PickUp(uint8 Weapon, uint8 Mods, int32 Clip, int32 Loose, bool bOnlyAmmo);

	bool IsInCar() const { return GetVehicle() != nullptr; }

protected:
	UFUNCTION(Server, Reliable, WithValidation) void ServerFire(const FBCShotRequest& Shot);
	UFUNCTION(Server, Reliable, WithValidation) void ServerThrow(const FBCThrowRequest& Request);
	UFUNCTION(Server, Reliable) void ServerEquip(uint8 Weapon);
	UFUNCTION(Server, Reliable) void ServerSetHolstered(bool bOn);
	UFUNCTION(Server, Reliable) void ServerSetBlind(bool bOn);
	UFUNCTION(Server, Reliable) void ServerSurrender(bool bHandsUp);
	UFUNCTION(Server, Reliable) void ServerDrop();
	UFUNCTION(Server, Reliable) void ServerPickUp();
	UFUNCTION(Client, Reliable) void ClientSetHolstered(bool bOn);
	/** To whoever starts to steer this person: how the gun is carried, and the number of the last shot, so that their first one counts. */
	UFUNCTION(Client, Reliable) void ClientTakeOver(bool bOn, uint16 LastShotId);
	/** Wound is where a bullet struck, or zero: the shooter's blood is drawn from it. */
	UFUNCTION(Client, Unreliable) void ClientHit(bool bFinished, bool bHead, bool bVehicle, FVector_NetQuantize Wound);
	UFUNCTION(Client, Unreliable) void ClientHurt(FVector_NetQuantize From, float Amount);
	UFUNCTION(Client, Unreliable) void ClientAction(EBCCombatAction Action, float Duration, uint8 Variant);

	UFUNCTION() void OnRep_Equipped();
	UFUNCTION() void OnRep_Condition();
	UFUNCTION() void OnRep_Echo();
	UFUNCTION() void OnRep_Action();
	UFUNCTION() void OnOwnerDamaged(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser);

private:
	struct FPendingShot
	{
		uint16 Id = 0;
		uint8 Weapon = 0;
	};
	struct FReloadState
	{
		bool bActive = false;
		uint8 Weapon = 0;
		double End = 0.0;
		double NextRound = 0.0;
		float Each = 0.f;
		int32 Left = 0;
		/** The hands were free for it at some time: from then on running, jumping or getting in ends it. */
		bool bCalm = false;
		TWeakObjectPtr<AActor> Seat;
	};
	struct FAiState
	{
		TWeakObjectPtr<AActor> Target;
		double Since = 0.0;
		double Seen = -100.0;
		double NextLook = 0.0;
		double Wait = 0.0;
		double NextError = 0.0;
		FVector2D Error = FVector2D::ZeroVector;
		int32 Burst = 0;
		/** The first bullet at a player goes over their head: it says that somebody shoots, and from where. */
		bool bFirstGone = false;
		bool bClear = false;
		bool bFriendInWay = false;
	};

	UBCCombatSubsystem* Sub() const;
	bool IsServer() const;
	double Now() const;
	double ServerNow() const;
	double ViewTime() const;
	APlayerController* GetOwningPlayer() const;
	/** Nothing in the hands, nothing under way, no player: ten times a second will do. */
	bool IsQuiet() const;
	AActor* GetVehicle() const;
	FBCWeaponDef Tuned(uint8 Weapon) const;
	int32 FindSlot(uint8 Weapon) const;
	void MarkSlots();
	void SetAction(EBCCombatAction Action, float Duration, uint8 Variant, bool bOwnerKnows);
	void SetCondition(EBCCondition New, AActor* By);
	void ApplyCondition(AActor* By);
	void SetWoundBit(uint16 Bit, bool bOn);
	void EquipNow(uint8 Weapon);
	void EquipBest();
	float ComputeSpread(const FBCWeaponDef& Weapon) const;
	float ReloadSpeed() const;

	FVector GetShoulder() const;
	void FindCover(FBCCoverInfo& Out) const;
	FVector GetShotOrigin(const FVector& Aim) const;
	FVector GetAimDirection(FVector& Origin) const;
	FVector GetMuzzle(const FBCWeaponDef& Weapon, const FVector& Fallback) const;
	void GatherIgnored(TArray<AActor*>& Out) const;
	/** False when a car seat cannot shoot that way. */
	bool InFireArc(const FVector& Direction) const;
	void Holster(bool bOn, bool bQuiet = false);
	EBCSight FindSight() const;
	/** Where the player looks from, and where to. */
	void GetLook(FVector& Eye, FVector& Ahead) const;
	/** Rounds that are in the gun stay in it, and none is lost. */
	void StopReload();
	void ApplyHealth(bool bHeal, float Amount);
	bool HasEndlessAmmo() const { return !IsPlayerSide(); }

	void WatchOwner();
	void TickTrigger();
	void FireLocal();
	/** Traces every pellet, shows what this machine sees, and on the server deals the damage. */
	void Shoot(const FBCWeaponDef& Weapon, uint8 WeaponIndex, uint16 ShotId, const FVector& Origin, const FVector& Direction, float Spread, double Time);
	void DealHits(const FBCWeaponDef& Weapon, const TArray<FBCBulletPath>& Paths, const FVector& Direction);
	void NearMisses(const FBCWeaponDef& Weapon, const FVector& From, const FVector& To, double Time);
	/** Server: no wall between the person and the place they say the shot or throw starts. */
	bool IsOriginClear(const FVector& Origin) const;
	bool ServerAcceptShot(const FBCShotRequest& Shot, const FBCWeaponDef& Weapon);
	void Recoil(const FBCWeaponDef& Weapon);
	void TickRecoil(float DeltaTime);
	void ShowEcho(const FBCShotEcho& Echo, int32 Shots);

	void TickReload();
	void FinishReload();
	bool FireNow(const FVector& Origin, const FVector& Direction, float Spread);
	void TickMelee();
	void ResolveMelee();
	void TickGrapple(float DeltaTime);
	void ReleaseGrapple(bool bShove);
	void TickThrow();
	bool ThrowVelocity(const FVector& Direction, float Power, FVector& Out) const;
	void ServerStep(float DeltaTime);
	void TickThreat();
	void UpdateModels();
	void UpdateModel(TObjectPtr<UStaticMeshComponent>& Model, FBCWeaponParts& Pieces, uint8& Shown, uint8 Wanted, bool bHand);
	void ShowBurning(float DeltaTime);
	void PoseWeapon(const FBCWeaponDef& Weapon);
	/** Where the case leaves the gun. */
	FVector GetEject(const FBCWeaponDef& Weapon, const FVector& Muzzle, const FVector& Direction) const;

	// ---- Replicated to all
	UPROPERTY(ReplicatedUsing = OnRep_Equipped) uint8 Equipped = 0;
	/** The long gun on the back; 0 for none. */
	UPROPERTY(Replicated) uint8 Stowed = 0;
	UPROPERTY(ReplicatedUsing = OnRep_Condition) EBCCondition Condition = EBCCondition::Able;
	UPROPERTY(Replicated) uint16 WoundBits = 0;
	UPROPERTY(Replicated) TObjectPtr<AActor> GrapplePartner = nullptr;
	UPROPERTY(Replicated) bool bIsHeld = false;
	UPROPERTY(ReplicatedUsing = OnRep_Wound) FBCWoundEcho WoundEcho;
	// ---- To everyone but the owner, who predicts them
	UPROPERTY(Replicated) uint16 InputBits = 0;
	UPROPERTY(ReplicatedUsing = OnRep_Echo) FBCShotEcho ShotEcho;
	UPROPERTY(ReplicatedUsing = OnRep_Action) FBCActionState ActionState;
	// ---- To the owner only
	UPROPERTY(Replicated) TArray<FBCWeaponSlot> Slots;
	/** Loose rounds by calibre, indexed with EBCAmmo. */
	UPROPERTY(Replicated) TArray<int32> Reserve;
	/** The last shot or throw the server has dealt with; later ones are still on their way. */
	UPROPERTY(Replicated) uint16 AckedShot = 0;
	UPROPERTY(Replicated) uint8 SuppressionRep = 0;

	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> HandModel;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> BackModel;
	UPROPERTY(Transient) TObjectPtr<USceneComponent> LeftGrip;
	FBCWeaponParts HandParts;
	FBCWeaponParts BackParts;
	/** When the model in the hand appeared, and when the reload being shown began and how long it takes. */
	double HandSince = 0.0;
	/** The weapon in the hand has no model: a plain box is shown, held by PoseWeapon. */
	bool bBoxInHand = false;
	double ReloadSince = -100.0;
	float ReloadLength = 0.f;
	uint8 HandShown = 0;
	/** What the hand is reaching for, and when it is there. */
	uint8 HandComing = 0;
	double HandComes = 0.0;
	uint8 BackShown = 0;

	FBCCombatActionEvent ActionEvent;
	FBCConditionEvent ConditionEvent;
	FBCHitConfirmEvent HitConfirmEvent;
	FBCHurtEvent HurtEvent;

	// ---- Owner's prediction
	TArray<FPendingShot> Pending;
	uint16 NextShotId = 0;
	int32 PredictedEquip = INDEX_NONE;
	double PredictedEquipUntil = 0.0;
	bool bTrigger = false;
	bool bFiredThisPress = false;
	bool bTapWaiting = false;
	double TriggerTime = 0.0;
	double NextShot = 0.0;
	FVector2D RecoilWaiting = FVector2D::ZeroVector;
	FVector2D RecoilApplied = FVector2D::ZeroVector;
	/** Where the last step of the recoil left the view: whatever is different afterwards was the hand. */
	FRotator RecoilLeft = FRotator::ZeroRotator;
	bool bRecoilRuns = false;
	int32 BurstShot = 0;
	double BurstTime = -100.0;
	bool bThrowing = false;
	double ThrowStart = 0.0;
	TMap<uint16, TWeakObjectPtr<ABCThrownItem>> Ghosts;
	TWeakObjectPtr<AActor> AssistTarget;
	double AssistSince = 0.0;
	double AssistAsked = -10.0;

	// ---- Both
	float Bloom = 0.f;
	double LastShot = -100.0;
	double EquipReady = 0.0;
	FReloadState Reload;
	int32 Combo = 0;
	double LastSwing = -100.0;
	double NextSwing = 0.0;
	uint8 EchoSeen = 0;
	uint8 ActionSeen = 0;
	double Born = 0.0;
	/** Who steered this person last: partners change hands, and people reconnect. */
	TWeakObjectPtr<APlayerController> LastPlayer;

	// ---- Server
	bool bEverArmed = false;
	double ShotBudget = 1.0;
	double BudgetTime = 0.0;
	uint8 LastBudgetWeapon = 0;
	double HitTime = 0.0;
	bool bHeavySwing = false;
	int32 SwingStep = 0;
	double BlockStart = -100.0;
	double StaggerUntil = 0.0;
	/** Server. When a bullet last threw them over: a burst does not do it with every round. */
	double ShotDownAt = -10.0;
	double KnockedUntil = 0.0;
	double LegUntil = 0.0;
	/** Server: when a friend last hit us, and when that began. */
	double FriendShotFirst = -100.0;
	double FriendShotLast = -100.0;
	double ArmUntil = 0.0;
	double GassedUntil = 0.0;
	double BurnUntil = 0.0;
	double NextBurn = 0.0;
	double NextGasHurt = 0.0;
	double NextThreat = 0.0;
	/** When this person was last hurt, and when they feel better again. */
	double HurtAt = -100.0;
	uint8 WoundSeen = 0;
	/** Whoever sits at this machine: since when the gun in the hand has been of no use. */
	double UnusedSince = 0.0;
	/** Server. Blood on every other machine. */
	void TellWound(const FBCDamageInfo& Info);
	/** A gun that nobody needs any more goes away by itself. */
	void TickPutAway();
	UFUNCTION() void OnRep_Wound();
	double NextMend = 0.0;
	double NextNoise = 0.0;
	float Choke = 0.f;
	bool bChoking = false;
	float Suppression = 0.f;
	double SuppressedAt = -100.0;
	/** The smallest of DamageScales. */
	float DamageTakenScale = 1.f;
	mutable double SightTime = -1.0;
	mutable EBCSight Sight = EBCSight::Nothing;
	mutable TWeakObjectPtr<AActor> SparedWho;
	mutable double SparedSince = 0.0;
	TMap<FName, float> DamageScales;
	TWeakObjectPtr<AActor> Burner;
	double GrabbedAt = 0.0;
	FAiState Ai;

	mutable TWeakObjectPtr<UAbilitySystemComponent> Abilities;
	float FlameDebt = 0.f;
};

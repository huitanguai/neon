// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ModularCharacter.h"
#include "Delegates/DelegateCombinations.h"
#include "Perception/AISightTargetInterface.h"
#include "RootMotion/VMM_Types.h"
#include "Character/NeonCharacterDefines.h"
#include "AbilitySystemInterface.h"
#include "Animation/AnimMontage.h"
#include "Buff/BuffItem/NeonBuffBase.h"
#include "Character/NeonDamageHandlerInterface.h"
#include "NeonCharacterBase.generated.h"

class UNeonBuffBase;
class USkillMaterialMappingComponent;
class UCharacterAppearanceComponent;
class ULyraAbilitySystemComponent;
class UNeonProjectileComponent;
class ULyraHealthComponent;
class UNeonHitComponent;
class ACharacter;
class UHitReactionComponent;
class UCapsuleComponent; 
class UNeonGameplayAbility_Dive;


DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCharacterDeathEvent, ACharacter*, Character);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCharacterGaitSignature, ACharacter*, Character);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCharacterStanceSignature, ACharacter*, Character);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FFaceRotationSignature, const float, DeltaSeconds, const FRotator, ControlRotation);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCharacterRotationModeSignature, const ECharacterRotationMode, CharacterRotationMode, const ECharacterRotationMode, LastCharacterRotationMode);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCharacterDiveCapsuleChangeEvent, AActor*, OwningActor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCharacterDiveStepEvent, AActor*, OwningActor, ECharacterDiveStep, DiveStep);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCharacterLocomotionStateUpdateDelegate, ACharacter*, Character);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCharacterMovementStanceChangeDelegate, FGameplayTag, LastStanceTag, FGameplayTag, NewStanceTag);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCharacterInputTagEvent, ACharacter*, Character, FGameplayTag, InputTag);

/**
 *  Base Character for Player、AI and Bot
 */
UCLASS()
class NEONGAME_API ANeonCharacterBase : public AModularCharacter, public IAISightTargetInterface, public IAbilitySystemInterface, public INeonDamageHandlerInterface
{
	GENERATED_BODY()
public:
	ANeonCharacterBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PreReplication(IRepChangedPropertyTracker& ChangedPropertyTracker) override;
	virtual void OnRep_ReplicatedMovement() override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	virtual void PostInitProperties() override;
	virtual ERoleType GetRoleType() override{
		return RoleType;
	}

	UFUNCTION(BlueprintCallable)
	ERoleType K2_GetRoleType() {
		return RoleType;
	}
	
	virtual bool CanWeaponReceiveHitNotify() override
	{
		return true;
	}
protected:
	/** Name of the AbilitySystem component. Use this name if you want to use a different class (with ObjectInitializer.SetDefaultSubobjectClass). */
	static FName AbilitySystemComponentName;
	
	UPROPERTY(VisibleAnywhere, Category = "Lyra|ASC")
	TObjectPtr<ULyraAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY()
	TObjectPtr<class ULyraHealthSet> HealthSet;
	// Combat attribute set used by this actor.
	UPROPERTY()
	TObjectPtr<class ULyraCombatSet> CombatSet;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonCharacter")
	ERoleType RoleType = ERoleType::Default;

#pragma region Damage
public:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "task")
	int32 ActorId = 0;

	UFUNCTION(BlueprintCallable, Category = "NeonCharacter")
	virtual bool IsAlive() const override;

	UFUNCTION(BlueprintCallable, Category = "NeonCharacter")
	ULyraHealthComponent* GetHealthComponent() const;

	//UFUNCTION(BlueprintCallable, Category = "NeonCharacter")
	//UNeonHitComponent* GetHitComponent() const;

	UFUNCTION(BlueprintCallable, Category = "NeonCharacter")
	UHitReactionComponent* GetHitReactionComponent();

	UPROPERTY(BlueprintAssignable, Category = "NeonCharacter")
	FCharacterDeathEvent OnCharacterDeath;

	
	UPROPERTY(BlueprintAssignable, Category = "NeonCharacter")
	FCharacterDeathEvent OnCharacterResurrect;
	
	UFUNCTION(BlueprintCallable, Category = "NeonCharacter")
	float GetHealth();

	// 部位是否可配枪穿透
	virtual bool IsBodyPartCanBePenetrate(int32 HitLevel, const FName& BoneName) override;

	// 部位是否可以添加燃烧buff
	virtual bool CanApplyBurningBuff(const FName& BoneName) override;

	// 是否处于倒地状态
	UFUNCTION(BlueprintCallable)
	virtual bool IsDowned() const;
	
protected:
	void SetHealth(float NewValue);
#pragma endregion
public:
	//GC广播RPC接口
	UFUNCTION(NetMulticast, UnReliable)
	void MulticastExecuteGameplayCue(const FGameplayTag& GameplayCueTag, 
								   const FGameplayCueParameters& Parameters);
    	
	UFUNCTION(NetMulticast, UnReliable)
	void MulticastAddGameplayCue(const FGameplayTag& GameplayCueTag, 
							   const FGameplayCueParameters& Parameters);
    	
	UFUNCTION(NetMulticast, UnReliable)
	void MulticastRemoveGameplayCue(const FGameplayTag& GameplayCueTag);	
		

#pragma region Buff
	void AddBuff(UNeonBuffBase* Buff);
	void RemoveBuff(UNeonBuffBase* Buff);
protected:
	UPROPERTY(ReplicatedUsing = OnRep_CurrentOwnedBuffs)
	TArray<FBuffReplicationData> CurrentOwnedBuffs;
	
	//client flag
	UPROPERTY()
	TMap<ENeonBuffType,TObjectPtr<UNeonBuffBase>> ClientCurrentOwnedBuffsMap;
	UFUNCTION()
	void OnRep_CurrentOwnedBuffs();
	void ClearBuffWhenActorDestroy();

	// 当前总收到增伤系数
	UPROPERTY(ReplicatedUsing = OnRep_CurrentDamageTakenMultiplier)
	float CurrentDamageTakenMultiplier = 1.0f;

	// 当前总制造增伤系数
	UPROPERTY(ReplicatedUsing = OnRep_CurrentDamageDealtMultiplier)
	float CurrentDamageDealtMultiplier = 1.0f;

	UFUNCTION()
	void OnRep_CurrentDamageTakenMultiplier();

	UFUNCTION()
	void OnRep_CurrentDamageDealtMultiplier();

	// 更新总增伤系数
	void UpdateDamageMultiplier();
public:
	// 获取当前增伤系数
	UFUNCTION(BlueprintPure)
	float GetCurrentDamageMultiplier() const { return CurrentDamageTakenMultiplier; }

	UFUNCTION(BlueprintNativeEvent)
	void NotifyCharacterBuffStatusChange(FBuffStatusNotify StatusNotify);

	UFUNCTION(BlueprintCallable)
	void SetCurrentDealtDamageMultiplier(float InDamageMultiplier = 1.f);

	FORCEINLINE TMap<ENeonBuffType,TObjectPtr<UNeonBuffBase>> GetClientCurrentOwnedBuffsMap() const { return ClientCurrentOwnedBuffsMap; }

	// 获取当前造成伤害增伤系数
	UFUNCTION(BlueprintPure)
	FORCEINLINE float GetCurrentDealtDamageMultiplier() const { return CurrentDamageDealtMultiplier; }
#pragma endregion

#pragma region Equipment
public:
	UFUNCTION(BlueprintPure)
	bool GetCurrentPlayerIsEmptyHand(); 
#pragma endregion	

protected:
	virtual void CharacterDead();
	
	virtual void CharacterResurrect();

	// whether alive
	bool bIsAlive = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Lyra|Character", Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<ULyraHealthComponent> HealthComponent;

	//UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Neon|Character", Meta = (AllowPrivateAccess = "true"))
	//TObjectPtr<UNeonHitComponent> HitComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Neon|Character", Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UHitReactionComponent> HitReactionComponent;

	// 设置被AI视觉检测时所用的碰撞通道
	UPROPERTY(EditDefaultsOnly, Category = "Neon|Perception")
	TEnumAsByte<ECollisionChannel> DefaultSightCollisionChannel;

	// 设置哪些骨骼或者Socket被看到时，就算AI视觉检测到（建议不要使用太多，以免影响性能）
	UPROPERTY(EditDefaultsOnly, Category = "Neon|Perception")
	TArray<FName> SightPerceptionSockets;


	// todo 添加对自己的伤害，后续会取消此临时GE
	UFUNCTION(BlueprintCallable, Category = "NeonCharacter")
	void ApplyDamageToSelf(const FNeonDamageContext& DamageContext, float Damage);

	// 倒地生命值扣减
	void ApplyDownedDamageToSelf(const FNeonDamageContext& DamageContext, float Damage);

	virtual UAISense_Sight::EVisibilityResult CanBeSeenFrom(const FCanBeSeenFromContext& Context, FVector& OutSeenLocation, int32& OutNumberOfLoSChecksPerformed, int32& OutNumberOfAsyncLosCheckRequested, float& OutSightStrength, int32* UserData = nullptr, const FOnPendingVisibilityQueryProcessedDelegate* Delegate = nullptr) override;
	
	virtual FNeonDamageResult ReceiveDamage(const FNeonDamageContext& DamageContext) override;

	/** 是否能触发一次免死 */
	bool CanTriggerCheatDeath();
public:

	/** Movement component used for movement logic in various movement modes (walking, falling, etc), containing relevant settings and functions to control movement. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Character, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UMotionWarpingComponent> MotionWarpingComponent;

	virtual void Jump() override;

#pragma region Rotation

public:

	/** Array of tags that can be used for grouping and categorizing. Can also be accessed from scripting. Combat, Relaxed, UnEasy, Velocity, etc. */
	UPROPERTY(EditAnywhere, ReplicatedUsing = OnRep_CharacterRotationMode)
	ECharacterRotationMode CharacterRotationMode = ECharacterRotationMode::Pivotal;

	/** Cached the rotation mode */
	uint64 UpdateCharacterRotationModeFrame = 0;
	ECharacterRotationMode LastCharacterRotationMode = ECharacterRotationMode::Pivotal;

	/** Replicated version of character control rotation. Read-only on simulated proxies! */
	UPROPERTY(ReplicatedUsing = OnRep_ControlRotation)
	uint32 ControlRotationPack;

	/** Cache controller rotation converted by network compressed packets, @See::OnRep_ControlRotation */
	FRotator SimulateControlRotation;

	/** Called when Character Rotation Mode is replicated */
	UFUNCTION()
	virtual void OnRep_CharacterRotationMode();

	/** Handles replicated character control rotation properties on simulated proxies. */
	UFUNCTION()
	virtual void OnRep_ControlRotation();

	/**
	 *The modification of application character rotation mode is usually applied by non-local end.
	 *
	 * @param InCharacterRotationMode	Character rotation mode index.
	 */
	virtual bool OnCharacterRotationModeChanged(const ECharacterRotationMode InCharacterRotationMode, bool bNotify = true);

	/**
	 *The modification of application character rotation is usually applied by non-local end.
	 *
	 * @param InCompressionRotationYaw	Compressed 16-byte rotated yaw.
	 */
	void OnCharacterRotationYawChanged(uint16 InRotationYaw);

public:

	/** Updates Pawn's rotation to the given rotation, assumed to be the Controller's ControlRotation. Respects the bUseControllerRotation* settings. */
	virtual void FaceRotation(FRotator InControlRotation, float InDeltaTime = 0.f) override;

	UFUNCTION(BlueprintCallable)
	virtual bool SetRotationMode4GameplayTag(const FGameplayTag& RotationModeGameplayTag);
	UFUNCTION(BlueprintCallable)
	virtual bool SetRotationMode4GameplayTagEx(const FGameplayTag& RotationModeGameplayTag, bool bForce = true);
	virtual bool OnRotationModeChanged(const FGameplayTag& RotationModeGameplayTag, bool bNotify = true);

	/** Return the rotation mode is Pivotal */
	UFUNCTION(BlueprintPure, Category = Rotation)
	virtual bool IsPivotalRotationMode4GameplayTag();
	/** Return the rotation mode is Targeted */
	UFUNCTION(BlueprintPure, Category = Rotation)
	virtual bool IsTargetedRotationMode4GameplayTag();

	FORCEINLINE const FGameplayTag& GetCurrentRotationModeGameplayTag() const { return CurrentRotationModeGameplayTag; }
	FORCEINLINE const FGameplayTag& GetLastRotationModeGameplayTag() const { return LastRotationModeGameplayTag; }
	FORCEINLINE const FGameplayTag& GetDesiredRotationModeGameplayTag() const { return DesiredRotationModeGameplayTag; }

	FGameplayTag DefaultPivotalGameplayTag = FGameplayTag::RequestGameplayTag(TEXT("Locomotion.RotationMode.Pivotal"));
	FGameplayTag CurrentRotationModeGameplayTag;
	FGameplayTag LastRotationModeGameplayTag;
	// 当前帧期望的旋转模式
	FGameplayTag DesiredRotationModeGameplayTag;
	uint64 RotationModeGameplayTagChangeFrame = 0;

	// 当前帧旋转模式是否发生改变
	bool bRotationModeGameplayTagChanged = false;
	// 当前帧旋转模式置脏
	bool bRotationModeGameplayTagDirty = false;
	// 是否跳过VMM旋转模式改变
	bool bSkipVMMRotationModeChanged = false;

	virtual TArray<FGameplayTag> GetRotationModeGameplayTags();
public:

	/** Called rotation mode type changed */
	FCharacterRotationModeSignature CharacterRotationModeDelegate;

	/** Called face rotation changed */
	FFaceRotationSignature FaceRotationDelegate;

	/** Returns the current character controller rotation */
	FRotator GetLookingRotation();
	
	const FRotator GetCharacterRotation() const;

	/** Returns the current character control rotation */
	UFUNCTION(BlueprintPure, Category = "Rotation", meta = (DisplayName = "Get Looking Rotation"))
	FRotator K2_GetLookingRotation() { return GetLookingRotation(); }

	/** Returns the current character rotation, which is smooth relative to actor rotation */
	UFUNCTION(BlueprintPure, Category = "Rotation", meta = (DisplayName = "Get Character Rotation"))
	FRotator K2_GetCharacterRotation() { return GetCharacterRotation(); }

protected:
	// 是否使用默认的旋转模式Tag
	UPROPERTY(EditDefaultsOnly)
	uint8 bUseDefaultRotationModeGameplayTag : 1 = true;

#pragma endregion


#pragma region Stance
public:
	/** Character stance delegates */
	FCharacterStanceSignature CharacterStanceDelegate;

	/** @return true if this character is currently able to crouch (and is not currently crouched) */
	virtual bool CanCrouch() const override;

	UPROPERTY(EditAnywhere, Category = Stance, meta = (Categories = "Locomotion.Stance.Stand"))
	FGameplayTag DefaultStanceGameplayTag = FGameplayTag::RequestGameplayTag(TEXT("Locomotion.Stance.Stand"));;
	FGameplayTag CurrentStanceGameplayTag;
	FGameplayTag LastStanceGameplayTag;
	// 当前帧期望的姿态
	FGameplayTag DesiredStanceGameplayTag;
	// 当前帧姿态是否发生改变
	bool bStanceGameplayTagChanged = false;
	// 当前帧姿态置脏
	bool bStanceGameplayTagDirty = false;
	// 是否跳过VMM姿态改变
	bool bSkipVMMStanceChanged = false;

	// For VMM
	virtual TArray<FGameplayTag> GetStanceGameplayTags();

	UFUNCTION(BlueprintCallable)
	virtual bool SetStance4GameplayTag(FGameplayTag NewStance);

	UFUNCTION(BlueprintPure)
	FORCEINLINE FGameplayTag GetCurrentStanceGameplayTag_Safe() const { return CurrentStanceGameplayTag;}


	FORCEINLINE const FGameplayTag& GetCurrentStanceGameplayTag() const
	{
		return CurrentStanceGameplayTag;
	}

	FORCEINLINE const FGameplayTag& GetLastStanceGameplayTag() const 
	{
		return LastStanceGameplayTag;
	}

	FORCEINLINE const FGameplayTag& GetDesiredStanceGameplayTag() const
	{
		return DesiredStanceGameplayTag;
	}

	virtual void OnStanceGameplayTagChanged(FGameplayTag NewStance);
	
	FCharacterMovementStanceChangeDelegate OnStanceChangedDelegate;
protected:
	/**
	 * Called when Character crouches. Called on non-owned Characters through bIsCrouched replication.
	 * @param	HalfHeightAdjust		difference between default collision half-height, and actual crouched capsule half-height.
	 * @param	ScaledHalfHeightAdjust	difference after component scale is taken in to account.
	 */
	virtual void OnStartCrouch(float InHalfHeightAdjust, float InScaledHalfHeightAdjust) override;

	/**
	 * Called when Character stops crouching. Called on non-owned Characters through bIsCrouched replication.
	 * @param	HalfHeightAdjust		difference between default collision half-height, and actual crouched capsule half-height.
	 * @param	ScaledHalfHeightAdjust	difference after component scale is taken in to account.
	 */
	virtual void OnEndCrouch(float InHalfHeightAdjust, float InScaledHalfHeightAdjust) override;

	// 是否使用默认姿态GameplayTag
	UPROPERTY(EditDefaultsOnly)
	uint8 bUseDefaultStanceGameplayTag : 1 = true;

private:
	uint8 bHasBlueprintSetStanceFunc : 1 = false;
	uint8 bHasBlueprintGetStanceFunc : 1 = false;
#pragma endregion


#pragma region Gait
protected:
	/** Represents the gait of locomotion speed */
	UPROPERTY(Transient)
	FGameplayTag DefaultGaitGameplayTag = FGameplayTag::RequestGameplayTag(TEXT("Locomotion.Gait.Walk"));

	// 当前帧期望的步态效果
	FGameplayTag DesiredGaitGameplayTag;
	/** Represents the gait of locomotion speed, 0 is walk, 1 is run, 2 is sprint */
	FGameplayTag CurrentGaitGameplayTag;
	/** Cached last gait axis */
	FGameplayTag LastGaitGameplayTag;
	/** Cached last pressed gait axis */
	FGameplayTag PressedGaitGameplayTag;

	UPROPERTY(EditAnywhere)
	bool bLocomotionLogDebug = false;

	// 是否使用默认的步态Tag
	UPROPERTY(EditDefaultsOnly)
	uint8 bUseDefaultGaitGameplayTag : 1 = true;
	
public:
	// 当前帧步态是否发生改变
	bool bGaitGameplayTagChanged = false;
	// 当前帧步态置脏
	bool bGaitGameplayTagDirty = false;
	// 是否跳过VMM内部驱动改变
	bool bSkipVMMGaitChanged = false;
	/** Character gait delegates */
	FCharacterGaitSignature CharacterGaitDelegate;

public:
	UFUNCTION(BlueprintCallable)
	virtual void SetGait4GameplayTag(const FGameplayTag& GaitGameplayTag, bool bGaitDelegate = true);
	virtual void OnGaitGameplayTagChanged(const FGameplayTag& GaitGameplayTag, bool bGaitDelegate = true);

	/** Return current gait axis */
	FORCEINLINE const FGameplayTag& GetCurrentGaitGameplayTag() const { return CurrentGaitGameplayTag; }

	/** Return last gait axis */
	FORCEINLINE const FGameplayTag& GetLastGaitGameplayTag() const { return LastGaitGameplayTag; }

	FORCEINLINE const FGameplayTag& GetDesiredGaitGameplayTag() const { return DesiredGaitGameplayTag; }
	
	virtual TArray<FGameplayTag> GetGaitGameplayTags();
#pragma endregion


#pragma region AnimationState
protected:

	virtual const FGameplayTag& GetLocomotionGaitModeWalk();
	virtual const FGameplayTag& GetLocomotionRotationModePivotal();
	
	virtual void RegisterAnimationTagCallback() { }
	virtual void UnRegisterAnimationTagCallback() { }
	virtual void OnAnimationStateGameplayTagNewOrRemovedCallback(const FGameplayTag InTag, int32 NewCount) { }

	TMap<FGameplayTag, FGameplayTagEventInfo> GameplayTagEventInfos;
	
	bool bRegisterAnimationTag = false;
	UPROPERTY(BlueprintReadWrite, ReplicatedUsing = OnRep_NeonCharacterState, Category="AnimationState")
	FNeonCharacterState NeonCharacterState;
	
	UFUNCTION()
	virtual void OnRep_NeonCharacterState(const FNeonCharacterState& OldState) { }
public:
	UFUNCTION(BlueprintCallable)
	bool NeonFindFloor(FVector& OutLocation, float CheckHeight = 0.f);

	bool NeonFindFloor(FVector& OutLocation, float CheckHeight, FHitResult& HitResult);

	UFUNCTION(BlueprintCallable)
	void ChangeNeonCharacterState(bool bIsAddState,const ENeonCharacterState State);

	const FNeonCharacterState& GetNeonCharacterState() const { return NeonCharacterState; }
	FNeonCharacterState& GetNeonCharacterState()  { return NeonCharacterState; }

	FCharacterLocomotionStateUpdateDelegate CharacterLocomotionStateUpdateDelegate;
	
	FTimerHandle TimerHandle0_001;
	// 每一帧都Tick, 在TimeManger中Tick
	UFUNCTION()
	virtual void OnTimer0_001();
#pragma	endregion AnimationState

#pragma region Montange
public:
	UFUNCTION(BlueprintCallable, Category = "NeonCharacter Montage")
	void StopAllMontage(float BlendOut = 0.f);

	UFUNCTION(BlueprintCallable, Category = "NeonCharacter Montage")
	void StopAllMontagesByGroupNameAndMontage(FName InGroupName, UAnimMontage* MontageToPlay);
	
	UFUNCTION(BlueprintCallable, Category = "NeonCharacter Montage")
	void StopAllMontagesByGroupName(FName InGroupName, const FMontageBlendSettings& BlendOutSettings);

	UFUNCTION(BlueprintCallable, Category = "NeonCharacter Montage")
	void StopMontagesBySlotName(FName InSlotName, const FMontageBlendSettings& BlendOutSettings);

	UFUNCTION(BlueprintCallable, Category = "NeonCharacter Montage")
	void StopCurActiveMontage(float InBlendOutTime = -1.f, bool bInterrupt = true);

	UFUNCTION(BlueprintCallable, Category = "NeonCharacter Montage")
	void StopDesiredActiveMontage(UAnimSequenceBase* InAnimSequence, float InBlendOutTime = -1.f, bool bInterrupt = true);
	
#pragma endregion Montange

#pragma region Input
protected:
	FVector2D LastInputMove;
public:
	UFUNCTION(BlueprintCallable)
	FVector2D GetLastInputMove() const { return LastInputMove; }
	UFUNCTION(BlueprintCallable)
	void SetLastInputMove(FVector2D InLastInputMove);

	UPROPERTY(BlueprintAssignable)
	FCharacterInputTagEvent CharacterInputTagEvent;
#pragma endregion Input

#pragma region Prone
public:
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category="Prone")
	TObjectPtr<UCapsuleComponent> ProneCapsule;
	
	UCapsuleComponent* GetProneCapsuleCollisionComponent()
	{
		return ProneCapsule;
	}

	UFUNCTION(BlueprintPure, Category = "Pawn")
	virtual FRotator GetPronePlaneRotator();

	float LastCalcPlaneRotatorTime = 0.f;
	FRotator CachedPlaneRotator;
	FVector CachedPlaneNormal;
	FRotator GetCurrentPlaneRotator();
	FRotator GetCurrentPlaneRotatorWithLookDir(FRotator TargetRotation);
	FRotator GetProneCollisionOffsetRotator(FRotator TargetRotation);
#pragma endregion

#pragma region Dive
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dive")
	TSubclassOf<UNeonGameplayAbility_Dive> DiveAbilityClass;

	UFUNCTION(BlueprintCallable, Category = "Dive|Delegates")
	void BroadcastCharacterDiveCapsuleChangeEvent()
	{
		CharacterDiveCapsuleChangeEvent.Broadcast(this);
	}
	UFUNCTION(BlueprintCallable, Category = "Dive|Delegates")
	void BroadcastCharacterDiveStepEvent(ECharacterDiveStep DiveStep)
	{
		CharacterDiveStepEvent.Broadcast(this, DiveStep);
	}

	UPROPERTY(BlueprintAssignable)
	FCharacterDiveCapsuleChangeEvent CharacterDiveCapsuleChangeEvent;
	UPROPERTY(BlueprintAssignable)
	FCharacterDiveStepEvent CharacterDiveStepEvent;

	FVector DymamicAdjustMeshOffset = FVector::ZeroVector;

	UPROPERTY(ReplicatedUsing = OnRep_DiveCollisionHorizontaMeshOffset)
	FVector DiveCollisionHorizontaMeshOffset = FVector::ZeroVector;

	void SetDiveCollisionHorizontaMeshOffset(FVector Offset);
	UFUNCTION()
	void OnRep_DiveCollisionHorizontaMeshOffset(FVector& OldDiveCollisionHorizontaMeshOffset);
	UFUNCTION()
	void OnCharacterDiveStepEvent(AActor* Actor, ECharacterDiveStep DiveStep);
#pragma endregion

#pragma region Locomotion
public:
	UFUNCTION(BlueprintCallable)
	virtual void OnEnterLevelTrap(AActor* Actor, const FLevelTrapInfo& LevelTrapInfo);
	UFUNCTION(BlueprintCallable)
	virtual void OnLeaveLevelTrap(AActor* Actor, const FLevelTrapInfo& LevelTrapInfo);

	// Get Locomotion Tags Container For DT To Match Dataset. Blueprint Override Use
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Locomotion")
	FGameplayTagContainer GetLocomotionTags() ;

	// Get Locomotion Tags Container For DT To Match Dataset.
	virtual FGameplayTagContainer GetLocomotionTags_Implementation() ;

	UPROPERTY(EditDefaultsOnly, Category = Tags, meta = (Categories = "PathFollowing"))
	FGameplayTagContainer PathRequestBlockedTags;

	UPROPERTY(EditDefaultsOnly, Category = Tags, meta = (Categories = "PathFollowing"))
	FGameplayTagContainer StopRequestBlockedTags;

	bool IsPathRequestBlocked() const;

	bool IsStopRequestBlocked() const;


#pragma endregion

	
#pragma region SpawnActorClientUnque
public:
	UFUNCTION(BlueprintCallable,Client,Reliable)
	void SpawnActorClient(UClass* InClass, 
	FVector Location, 
	FRotator Rotation);


#pragma endregion

#pragma region GhostTrigger
public:
	UFUNCTION(BlueprintCallable, Category = "GhostTrigger")
	void SetShouldMuffleWeapon(bool bInShouldMuffleWeapon)
	{
		bShouldMuffleWeapon = bInShouldMuffleWeapon;
	}

	UFUNCTION(BlueprintPure, Category = "GhostTrigger")
	bool GetShouldMuffleWeapon() const
	{
		return bShouldMuffleWeapon;
	}

private:
	bool bShouldMuffleWeapon = false;

#pragma endregion
#pragma endregion

public:
	// ConfigStruct: 比如 FNeonAICharacterConfigTableRow 或 FNeonHeroConfig
	template<typename ConfigStructType>
	void InitAttributeSetFromConfigRow(UAttributeSet* AttributeSet,const ConfigStructType* ConfigRow,float HealthMultiplier = 1.f)
	{
	    if (!AttributeSet || !ConfigRow) return;
		
	    UStruct* ConfigStruct = ConfigStructType::StaticStruct();
	    UClass*  SetClass     = AttributeSet->GetClass();
	    for (TFieldIterator<FProperty> It(SetClass, EFieldIteratorFlags::IncludeSuper); It; ++It)
	    {
	        FProperty* Property = *It;
	        FStructProperty* StructProp = CastField<FStructProperty>(Property);
	        if (!StructProp || StructProp->Struct != FGameplayAttributeData::StaticStruct()) continue;

	        const FName   AttributeName = Property->GetFName();       // MaxHealth / Health / BaseDamage ...
	        const FString AttrNameStr   = AttributeName.ToString();
	        FProperty* ConfigProp = ConfigStruct->FindPropertyByName(AttributeName);
	        if (!ConfigProp) continue;

	        FNumericProperty* NumericConfigProp = CastField<FNumericProperty>(ConfigProp);
	        if (!NumericConfigProp || !NumericConfigProp->IsFloatingPoint()) continue;

	        const void* ConfigValuePtr = NumericConfigProp->ContainerPtrToValuePtr<void>(ConfigRow);
	        float Value = NumericConfigProp->GetFloatingPointPropertyValue(ConfigValuePtr);
	        if (AttrNameStr.Contains(TEXT("Health")))
	        {
	            Value *= HealthMultiplier;
	        }
	        FGameplayAttributeData* DataPtr = StructProp->ContainerPtrToValuePtr<FGameplayAttributeData>(AttributeSet);
	        if (!DataPtr) continue;
	    	
	        DataPtr->SetBaseValue(Value);
	        DataPtr->SetCurrentValue(Value);
	        UE_LOG(LogTemp, Log, TEXT("InitAttributeSetFromConfigRow: Set %s::%s = %.2f"),*SetClass->GetName(), *AttrNameStr, Value);
	    }
	}
};

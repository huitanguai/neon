// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "GameplayCueInterface.h"
#include "GameplayTagAssetInterface.h"
#include "Base/Character/NeonCharacterBase.h"
#include "NeonCharacterDefines.h"
#include "AbilitySystem/LyraAbilitySet.h"
#include "Teams/LyraTeamAgentInterface.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_3CSkill.h"

#include "LyraCharacter.generated.h"

class ULyraEquipmentInstance;
class UGroomComponent;
class ULyraAbilitySet;
class USteamAudioSourceComponent;
class ULyraHealthSet;
class UNeonAIInteractionTargetComponent;
class UGameplayCameraComponent;
class UNeonWeaponStateComponent;
class ULyraEquipmentManagerComponent;
class AActor;
class AController;
class ALyraPlayerController;
class ALyraPlayerState;
class FLifetimeProperty;
class IRepChangedPropertyTracker;
class UAbilitySystemComponent;
class UInputComponent;
class ULyraAbilitySystemComponent;
class ULyraCameraComponent;
class ULyraHealthComponent;
class UNeonHitComponent;
class UNeonBackpackComponent;
class ULyraInventoryManagerComponent;
class ULyraPawnExtensionComponent;
class UNeonHeroHitComponent;
class UObject;
struct FFrame;
struct FGameplayTag;
struct FGameplayTagContainer;
class UNeonShootWeaponInstance;
class ULyraExperienceDefinition;
class UGameplayAbility;
struct FAbilityEndedData;
struct FLinearColor;
class UAkAudioEvent;

static TAutoConsoleVariable<bool> CVarNeonCharacterDestroy(
	TEXT("NeonCharacter.DestroyCharacter"),
	true,
	TEXT(" 角色死亡是否销毁Character，切勿在死亡过程中使用.\n"),
	ECVF_Scalability | ECVF_RenderThreadSafe
);

//委托定义
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWeaponStateComponentBeginPlay, UNeonWeaponStateComponent*, WeaponStateComponent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInputInitialized);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCharacterStandEvent, AActor*, OwningActor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSetPlayerColor, ALyraCharacter*, Character, FLinearColor, Color);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFootstep,UAkAudioEvent*,AudioEvent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnCharacterGunHoldStateChanged, ALyraCharacter*, Character, bool, bHold,bool, bForceExit);

/**
 * FLyraReplicatedAcceleration: Compressed representation of acceleration
 */
USTRUCT()
struct FLyraReplicatedAcceleration
{
	GENERATED_BODY()

	UPROPERTY()
	uint8 AccelXYRadians = 0;	// Direction of XY accel component, quantized to represent [0, 2*pi]

	UPROPERTY()
	uint8 AccelXYMagnitude = 0;	//Accel rate of XY component, quantized to represent [0, MaxAcceleration]

	UPROPERTY()
	int8 AccelZ = 0;	// Raw Z accel rate component, quantized to represent [-MaxAcceleration, MaxAcceleration]
};

/** The type we use to send FastShared movement updates. */
USTRUCT()
struct FSharedRepMovement
{
	GENERATED_BODY()

	FSharedRepMovement();

	bool FillForCharacter(ACharacter* Character);
	bool Equals(const FSharedRepMovement& Other, ACharacter* Character) const;

	bool NetSerialize(FArchive& Ar, class UPackageMap* Map, bool& bOutSuccess);

	UPROPERTY(Transient)
	FRepMovement RepMovement;

	UPROPERTY(Transient)
	float RepTimeStamp = 0.0f;

	UPROPERTY(Transient)
	uint8 RepMovementMode = 0;

	UPROPERTY(Transient)
	bool bProxyIsJumpForceApplied = false;

	UPROPERTY(Transient)
	bool bIsCrouched = false;
};




template<>
struct TStructOpsTypeTraits<FSharedRepMovement> : public TStructOpsTypeTraitsBase2<FSharedRepMovement>
{
	enum
	{
		WithNetSerializer = true,
		WithNetSharedSerialization = true,
	};
};

/**
 * ALyraCharacter
 *
 *	The base character pawn class used by this project.
 *	Responsible for sending events to pawn components.
 *	New behavior should be added via pawn components when possible.
 */
UCLASS(Config = Game, Meta = (ShortTooltip = "The base character pawn class used by this project."))
class NEONGAME_API ALyraCharacter : public ANeonCharacterBase, public IGameplayCueInterface, public IGameplayTagAssetInterface, public ILyraTeamAgentInterface
{
	GENERATED_BODY()

public:

	ALyraCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UGroomComponent> GroomEyeBrows;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UGroomComponent> GroomHair;

	UFUNCTION(BlueprintCallable, Category = "Lyra|Character")
	ALyraPlayerController* GetLyraPlayerController() const;

	UFUNCTION(BlueprintCallable, Category = "Lyra|Character")
	ALyraPlayerState* GetLyraPlayerState() const;

	UFUNCTION(BlueprintCallable, Category = "Lyra|Character")
	ULyraAbilitySystemComponent* GetLyraAbilitySystemComponent() const;
	//virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	virtual void GetOwnedGameplayTags(FGameplayTagContainer& TagContainer) const override;
	virtual bool HasMatchingGameplayTag(FGameplayTag TagToCheck) const override;
	virtual bool HasAllMatchingGameplayTags(const FGameplayTagContainer& TagContainer) const override;
	virtual bool HasAnyMatchingGameplayTags(const FGameplayTagContainer& TagContainer) const override;

	void ToggleCrouch();

	//~AActor interface
	virtual void PreInitializeComponents() override;
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Reset() override;
	void OnReSpawn();
	void EnableMovementAndCollision();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreReplication(IRepChangedPropertyTracker& ChangedPropertyTracker) override;
	virtual void Tick( float DeltaSeconds ) override;
	//~End of AActor interface

	//~APawn interface
	virtual void NotifyControllerChanged() override;
	virtual void DestroyPlayerInputComponent() override { }
	virtual void NotifyRestarted() override;
	//~End of APawn interface

	//~ILyraTeamAgentInterface interface
	virtual void SetGenericTeamId(const FGenericTeamId& NewTeamID) override;
	virtual FGenericTeamId GetGenericTeamId() const override;
	virtual FOnLyraTeamIndexChangedDelegate* GetOnTeamIndexChangedDelegate() override;
	//~End of ILyraTeamAgentInterface interface

	/** RPCs that is called on frames when default property replication is skipped. This replicates a single movement update to everyone. */
	UFUNCTION(NetMulticast, unreliable)
	void FastSharedReplication(const FSharedRepMovement& SharedRepMovement);

	// Last FSharedRepMovement we sent, to avoid sending repeatedly.
	FSharedRepMovement LastSharedReplication;

	UPROPERTY()
	TMap<TObjectPtr<const ULyraAbilitySet>, FLyraAbilitySet_GrantedHandles> GrantedAbilitySets;

	virtual bool UpdateSharedReplication();
	
///---------------------------后续移动到NeonCharacter-----begin-----------------------------------
	void AddControllerInput(FRotator Value, EViewControlReason Reason);
	virtual void AddControllerPitchInput(float Val) override;
	virtual void AddControllerYawInput(float Val) override;
	virtual void AddControllerRollInput(float Val) override;
	void OperatePressGun(const float& DeltaYaw,const float& DeltaPitch);
	void OperateCrossHair(const float& DeltaYaw,const float& DeltaPitch);
	
	void SetWeaponStateComponent(UNeonWeaponStateComponent* WeaponStateComponent);

	UFUNCTION(BlueprintCallable, BlueprintPure)
	UNeonWeaponStateComponent* GetWeaponStateComponent();

	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FOnWeaponStateComponentBeginPlay OnWeaponStateComponentBeginPlay;

	UFUNCTION(BlueprintCallable, BlueprintPure)
	ULyraEquipmentManagerComponent* GetEquipmentManagerComponent();

	UFUNCTION(BlueprintCallable, BlueprintPure)
	USkeletalMeshComponent* GetActiveWeaponShowSkeletalMesh();

	UFUNCTION(BlueprintCallable, BlueprintPure)
	ULyraEquipmentInstance* GetMainHandActiveEquipmentInstance();

	UFUNCTION(BlueprintCallable, BlueprintPure)
	void GetMainHandShootWeaponFireSocketPosData(FVector& OutPos,FVector& OutDir);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void ChangeGunHoldState(bool bHold,bool bForceExit = false);
	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FOnCharacterGunHoldStateChanged OnCharacterGunHoldStateChanged;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float GunHoldAlpha = 0.f;

	UFUNCTION(BlueprintNativeEvent)
	void TryActivateGunHoldAbility();
	
	UFUNCTION(BlueprintNativeEvent)
	void ChangeGunFireState(bool bFire);

	UFUNCTION(BlueprintNativeEvent)
	void ChangeGunADSState(bool bAds);

	UFUNCTION(BlueprintNativeEvent)
	void ChangePreFireState(bool bPreFire);

	UFUNCTION(BlueprintNativeEvent)
	void AddGunShootIgnoreActor(AActor* IgnorActor);

	UFUNCTION(BlueprintNativeEvent)
	void RemoveGunShootIgnoreActor(AActor* IgnorActor);
	
	TArray<TWeakObjectPtr<AActor>>& GetGunShootIgnoreActors();
	///---------------------------后续移动到NeonCharacter--------end--------------------------------

	ULyraPawnExtensionComponent* GetLyraPawnExtensionComponent() const { return PawnExtComponent; };

	UFUNCTION(BlueprintCallable, BlueprintPure)
	ULyraHealthSet* GetLyraHealthSet() const
	{
		return HealthSet;
	}
protected:
	TWeakObjectPtr<UNeonWeaponStateComponent> NeonWeaponStateComponent;
	
	TWeakObjectPtr<ULyraEquipmentManagerComponent> EquipmentManagerComponent;
	
	TArray<TWeakObjectPtr<AActor>> GunShootIgnoreActors;

	virtual void OnAbilitySystemInitialized();
	virtual void OnAbilitySystemUninitialized();

	virtual void PossessedBy(AController* NewController) override;
	virtual void UnPossessed() override;

	virtual void OnRep_Controller() override;
	virtual void OnRep_PlayerState() override;

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	void InitializeGameplayTags();

	virtual void FellOutOfWorld(const class UDamageType& dmgType) override;

	// Begins the death sequence for the character (disables collision, disables movement, etc...)
	UFUNCTION()
	virtual void OnDeathStarted(AActor* OwningActor);

	// Ends the death sequence for the character (detaches controller, destroys pawn, etc...)
	UFUNCTION()
	virtual void OnDeathFinished(AActor* OwningActor);

	void DisableMovementAndCollision();
	void DestroyDueToDeath();
	void Uninit();

	// Called when the death sequence for the character has completed
	UFUNCTION(BlueprintImplementableEvent, meta=(DisplayName="OnDeathFinished"))
	void K2_OnDeathFinished();

	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode) override;
	void SetMovementModeTag(EMovementMode MovementMode, uint8 CustomMovementMode, bool bTagEnabled);

	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

	virtual bool CanJumpInternal_Implementation() const;

private:
	void OnExperienceLoaded(const ULyraExperienceDefinition* /*CurrentExperience*/);
	
	UPROPERTY()
	bool bAbilitySystemInitialized = false;

	UPROPERTY()
	bool bAbilityPawnAvatarSet = false;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Lyra|Character", Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<ULyraPawnExtensionComponent> PawnExtComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Lyra|Character", Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UNeonAIInteractionTargetComponent> AIInteractionTargetComponent;
	
	UPROPERTY(Transient, ReplicatedUsing = OnRep_ReplicatedAcceleration)
	FLyraReplicatedAcceleration ReplicatedAcceleration;

	UPROPERTY(ReplicatedUsing = OnRep_MyTeamID)
	FGenericTeamId MyTeamID;

	UPROPERTY()
	FOnLyraTeamIndexChangedDelegate OnTeamChangedDelegate;

protected:
	// Called to determine what happens to the team ID when possession ends
	virtual FGenericTeamId DetermineNewTeamAfterPossessionEnds(FGenericTeamId OldTeamID) const
	{
		// This could be changed to return, e.g., OldTeamID if you want to keep it assigned afterwards, or return an ID for some neutral faction, or etc...
		return FGenericTeamId::NoTeam;
	}

private:
	UFUNCTION()
	void OnControllerChangedTeam(UObject* TeamAgent, int32 OldTeam, int32 NewTeam);

	UFUNCTION()
	void OnRep_ReplicatedAcceleration();

	UFUNCTION()
	void OnRep_MyTeamID(FGenericTeamId OldTeamID);

public:
	UPROPERTY(BlueprintAssignable)
	FOnInputInitialized OnInputInitialized;

	float LastLandedTime = 0.f;

	FOnFootstep OnFootstep;
#pragma region Debug
public:
	void TickDebugDrawCharacter();

	void TickDebugDrawDir();
	void TickDebugDrawInfo();
	void TickDebugDrawLocation();
	void TickDebugDrawServerPlayer();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lyra | DebugDraw")
	FVector DrawOffsetActorLocation = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lyra | DebugDraw")
	float ControlRotationZ = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lyra | DebugDraw")
	float PawnRotationZ = 50;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lyra | DebugDraw")
	float LastMovementZ = 80;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lyra | DebugDraw")
	float PawnDirArrowLength = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lyra | DebugDraw")
	float PawnDirArrowSize = 200.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lyra | DebugDraw")
	float PawnDirArrowThickness = 5;
	
	UPROPERTY(Replicated)
	FVector ServerCharacterLocation;
	UPROPERTY(Replicated)
	FRotator ServerCharacterRotator;
	// DOREPLIFETIME_ACTIVE_OVERRIDE
#pragma endregion

#pragma region Rotation
public:
	virtual TArray<FGameplayTag> GetRotationModeGameplayTags() override;
	virtual bool OnRotationModeChanged(const FGameplayTag& InRotationModeGameplayTag, bool bNotify = true) override;
	virtual bool SetRotationMode4GameplayTag(const FGameplayTag& InRotationModeGameplayTag) override;
	UFUNCTION(Server, Reliable, Category = "LyraCharacter | 3C")
	void ServerSetRotationMode4GameplayTag(const FGameplayTag& InRotationModeGameplayTag);

	void SetRlx2AdsWaitFire(bool NewValue);
	bool GetRlx2AdsWaitFire() const;
	void ResetAndStartRlx2AdsBlockFire(float BlockDuration);
	void StopRlx2AdsBlockFireTimer();
protected:
	FTimerHandle RemoveRlx2AdsBlockFireTimer;
	UPROPERTY()
	bool bRlx2AdsWaitFire = false;
#pragma endregion

#pragma region Gait
public:
	virtual TArray<FGameplayTag> GetGaitGameplayTags() override;
	virtual void OnGaitGameplayTagChanged(const FGameplayTag& InGaitGameplayTag, bool bGaitDelegate = true) override;
	virtual void SetGait4GameplayTag(const FGameplayTag& InGaitGameplayTag, bool bGaitDelegate = true) override;
	UFUNCTION(Server, Reliable, Category = "LyraCharacter | 3C")
	void ServerSetGait4GameplayTag(const FGameplayTag& InGaitGameplayTag, bool bGaitDelegate);
#pragma endregion

#pragma region Stance
public:
	virtual TArray<FGameplayTag> GetStanceGameplayTags() override;
	virtual void OnStanceGameplayTagChanged(FGameplayTag InStanceGameplayTag) override;
	virtual bool SetStance4GameplayTag(FGameplayTag InStanceGameplayTag) override;
	UFUNCTION(Server, Reliable, Category = "LyraCharacter | 3C")
	void ServerSetStance4GameplayTag(const FGameplayTag& InStanceGameplayTag);
#pragma endregion

#pragma region Dive
	void PlayDiveEffects(const FHitResult& HitResult, bool bEffect, FName SocketName, float AttachTime, UAkAudioEvent* AkAudioEvent);

	UFUNCTION(Server, UnReliable, Category = "LyraCharacter | 3C")
	void ServerPlayDiveEffects(const FHitResult& HitResult, bool bEffect, FName SocketName, float AttachTime, UAkAudioEvent* AkAudioEvent);

	UFUNCTION(NetMulticast, UnReliable)
	void MulticastPlayDiveEffects(const FHitResult& HitResult, bool bEffect, FName SocketName, float AttachTime, UAkAudioEvent* AkAudioEvent);
#pragma endregion
	
#pragma region AnimationState
	virtual void OnTimer0_001() override;

	virtual bool IsPivotalRotationMode4GameplayTag()
	{
		return Super::IsPivotalRotationMode4GameplayTag();
	}
	
	virtual bool IsTargetedRotationMode4GameplayTag()
	{
		return Super::IsTargetedRotationMode4GameplayTag();
	}

	virtual void RegisterAnimationTagCallback() override;
	void RegisteroAbilityTag2LocostateTagCallback();
	void RegisteroOwnedTag2LocostateTagCallback();
	void Register1PAnimationTagCallback();
	void Register3PAnimationTagCallback();
	virtual void UnRegisterAnimationTagCallback() override;
	virtual void OnAnimationStateGameplayTagNewOrRemovedCallback(const FGameplayTag OwnedTag, int32 NewCount) override;
	virtual void Landed(const FHitResult& Hit) override;
	UFUNCTION()
	void OnWeaponStartFire(UNeonShootWeaponInstance* WeaponInstance);
	UFUNCTION()
	void OnWeaponStopFire(UNeonShootWeaponInstance* WeaponInstance);

	// 关卡障碍
	virtual void OnEnterLevelTrap(AActor* Actor, const FLevelTrapInfo& LevelTrapInfo) override;
	virtual void OnLeaveLevelTrap(AActor* Actor, const FLevelTrapInfo& LevelTrapInfo) override;

	UPROPERTY()
	FLevelTrapInfo LastLevelTrapInfo;

	void TryEndSprint();
	bool TryActivateSprint();

	void StartSprintLockAfterADSExit(float DurationSeconds = 2.0f);

	UFUNCTION()
	void OnSprintLockAfterADSExitTimer();

	UFUNCTION()
	void OnAbilityActivatedCallback(UGameplayAbility* Ability);
	UFUNCTION()
	void OnAbilityEnded(const FAbilityEndedData& AbilityEndedData);
	
	void TickAnimationState();
	UFUNCTION(Server, unreliable, Category="AnimationState | Character")
	void RPCNeonCharacterState(FNeonCharacterState InNeonCharacterState);

	virtual void OnRep_NeonCharacterState(const FNeonCharacterState& OldState) override;

	UPROPERTY(EditAnywhere, Category = "AnimationState | Roll")
	float RollCharacterCapsuleRadius = 50.f;
	UPROPERTY(EditAnywhere, Category = "AnimationState | Roll")
	float RollCharacterCapsuleHalfHeight = 50.f;
	UPROPERTY(EditAnywhere, Category = "AnimationState | Roll")
	float RollCharacterMeshOffset1P = -45.f;
	UPROPERTY(EditAnywhere, Category = "AnimationState | Roll")
	float RollCharacterMeshOffset3P = -45.f;
	float InitCharacterCapsuleRadius = 50.f;
	float InitCharacterCapsuleHalfHeight = 95.f;
	FVector InitCharacterMeshRelativeLocation;

	UPROPERTY(EditAnywhere, Category = "AnimationState | State") 
	float VelocityIsNearlyZeroThreshold = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "AnimationState | Sprint")
	bool bHoldSprint = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimationState | Sprint")
	FGameplayTag InputTagSprint;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimationState | Sprint")
	FGameplayTag EventTagSprint;

	bool bInputPressSprint = false;

	UPROPERTY(BlueprintAssignable)
	FCharacterStandEvent CharacterStandEvent;

	FDelegateHandle OnAbilityActivatedCallbackHandle;
	FDelegateHandle OnAbilityEndedHandle;

	// 客户端/服务器在激活/结束技能时影响3C的处理
	UPROPERTY(EditAnywhere, Category = "AnimationState | DataTablePath")
	FSoftObjectPath HeroAbilityTag2LocostateDataTablePath;
	UPROPERTY(EditAnywhere, Category = "AnimationState | DataTablePath")
	FSoftObjectPath HeroOwnedTag2LocostateDataTablePath;
	TMap<FGameplayTag, FHeroMutualExclusionLocostateTableRow> HeroAbilityTag2LocostateMap;
	TMap<FGameplayTag, FHeroMutualExclusionLocostateTableRow> HeroOwnedTag2LocostateMap;
	void OnClientAbilityActivated(ULyraGameplayAbility* Ability, const FHeroMutualExclusionLocostateTableRow& HeroAbilityTag2Locostate);
	void OnDSAbilityActivated(ULyraGameplayAbility* Ability, const FHeroMutualExclusionLocostateTableRow& HeroAbilityTag2Locostate);
	
	void OnClientAbilityEnded(const FAbilityEndedData& AbilityEndedData, const FHeroMutualExclusionLocostateTableRow& HeroAbilityTag2Locostate);
	void OnDSAbilityEnded(const FAbilityEndedData& AbilityEndedData, const FHeroMutualExclusionLocostateTableRow& HeroAbilityTag2Locostate);

	void OnClientAnimationStateGameplayTagNewOrRemovedCallback(const FGameplayTag OwnedTag, int32 NewCount);
	void OnDSAnimationStateGameplayTagNewOrRemovedCallback(const FGameplayTag OwnedTag, int32 NewCount);

	double DiveEndTime = 0.f;
	double GetDiveEndTime()
	{
		return DiveEndTime;
	}
	void SetDiveEndTime(double t)
	{
		DiveEndTime = t;
	}
	double DiveTimeAfterProneEnd = 0.f;
	void SetDiveTimeAfterProneEnd(double t)
	{
		DiveTimeAfterProneEnd = t;
	}
	double GetDiveTimeAfterProneEnd()
	{
		return DiveTimeAfterProneEnd;
	}

	FTimerHandle PawnResetTimerHandle;
	FTimerHandle SprintLockAfterADSExitTimerHandle;

	// 玩家状态信息字符串
	FString GetPawnStateInfoString() const;
	// 重置玩家状态
	void PawnReset();
	void RealPawnReset();
	UFUNCTION(Server, Reliable)
	void ServerPawnReset();
	UFUNCTION()
	void OnTimerPawnReset();
#pragma endregion AnimationState

#pragma region respawn
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lyra|Respawn")
	float RespawnRadius = 2000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lyra|Respawn")
	int RespawnFindFloorNum = 5;
#pragma endregion

#pragma region Backpack
public:
	UFUNCTION(BlueprintCallable)
	UNeonBackpackComponent* GetBackpackComponent();
protected:
	TWeakObjectPtr<UNeonBackpackComponent> NeonBackpackComponent;
public:
#pragma endregion

#pragma region InventoryManager
public:
	UFUNCTION(BlueprintCallable)
	ULyraInventoryManagerComponent* GetInventoryManagerComponent();
protected:
	TWeakObjectPtr<ULyraInventoryManagerComponent> LyraInventoryManagerComponent;
public:
#pragma endregion

#pragma region Hit
public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UNeonHeroHitComponent> NeonHeroHitComponent;

#pragma endregion

#pragma region 玩家修改颜色
public:
	UPROPERTY(BlueprintAssignable)
	FOnSetPlayerColor OnSetPlayerColor;
public:
#pragma endregion


#pragma region Hero
	
	void ClearData();
	UFUNCTION(Reliable, NetMulticast)
	void RPC_MulticastCollisionEnabled(ECollisionEnabled::Type NewType);
#pragma endregion

#pragma region Locomotion
public:

	// Get Locomotion Tags Container For DT To Match Dataset.
	virtual FGameplayTagContainer GetLocomotionTags_Implementation() override;

#pragma endregion


#pragma region AI Interaction
public:
	UFUNCTION(BlueprintCallable)
	UNeonAIInteractionTargetComponent* GetAIInteractionTargetComponent() const { return AIInteractionTargetComponent;}
	
	void SetAIInteractionTargetComponent(UNeonAIInteractionTargetComponent* InAIInteractionTargetComponent)
	{
		AIInteractionTargetComponent = InAIInteractionTargetComponent;
	}
#pragma  endregion

	
};

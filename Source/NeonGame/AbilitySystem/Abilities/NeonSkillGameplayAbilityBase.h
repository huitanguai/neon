// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonGameplayAbility.h"
#include "UIExtensionSystem.h"
#include "Camera/CameraManager/NeonCameraMode.h"
#include "Camera/CameraManager/NeonCam_ThirdPerson.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Messages/LyraVerbMessage.h"
#include "NeonSkillGameplayAbilityBase.generated.h"

class UAbilityTask_WaitInputPress;
class UNeonGameplayEffect_Charge;
class UAbilityTask_WaitInputRelease;
class UUserWidget;

USTRUCT(Blueprintable)
struct FCameraType
{
	GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    TMap<ECameraEffectType, TObjectPtr<UCurveBase>> CurveMap;
};

/**
 * NeonSkill 技能基类
 */
UCLASS()
class NEONGAME_API UNeonSkillGameplayAbilityBase : public UNeonGameplayAbility
{
	GENERATED_BODY()
	
public:
	UNeonSkillGameplayAbilityBase(const FObjectInitializer& ObjectInitializer);
	
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	virtual void CancelAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateCancelAbility) override;
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	virtual void OnRemoveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	virtual bool OnTick(float DeltaTime) override;
	
	virtual bool CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const override;
	virtual bool CheckCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const override;
	virtual const FGameplayTagContainer* GetCooldownTags() const override;

	FActiveGameplayEffectHandle InternalApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, float CooldownDuration) const;
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void BroadcastStartCooldownDuration(float CooldownDuration, float ElapsedTime = 0.f) const;

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void BroadcastClearCooldownDuration();
	
	void BroadcastActivationStateChanged(bool bInIsActive);

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void InitAbilityConfig();

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, meta = (DisplayName = "WaitInputReleaseCallBack"))
	void K2_WaitInputReleaseCallBack(float TimeHeld);
	
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, meta = (DisplayName = "WaitInputPressCallBack"))
	void K2_WaitInputPressCallBack(float TimeHeld);
	
	UFUNCTION()
	void WaitInputReleaseCallBack(float TimeHeld);
	
	UFUNCTION()
	void WaitInputPressCallBack(float TimeWaited);
	
	void OnAbilityFailedCallback(const UGameplayAbility* Ability, const FGameplayTagContainer& GameplayTags);

	UFUNCTION(BlueprintImplementableEvent)
	void NotifyAbilityActivateFailed(const FGameplayTagContainer& GameplayTags);

	void BindNotifyAbilityFailedDelegate();
	
	/** 技能接口 拿到当前的动画实例 */
	UFUNCTION(BlueprintCallable,Category = "Ability")
	UAnimInstance* GetAnimInstanceFromActorInfo() const;
	
	/** 绑定玩家死亡/重生事件 */
	void BindCharacterLifeEvents();
	void UnbindCharacterLifeEvents();
	
	/** 死亡开始事件 */
	UFUNCTION()
	virtual void OnDeathStartedEvent(AActor* OwningActor);
	
	/** 死亡结束事件 */
	UFUNCTION()
	virtual void OnDeathFinishedEvent(AActor* OwningActor);
	
	/** 重生事件 */
	UFUNCTION()
	virtual void OnCharacterRespawn(FGameplayTag MessageTag, const FLyraVerbMessage& Message);
	
	UFUNCTION(BlueprintImplementableEvent, Category = Ability, DisplayName = "OnDeathStartedEvent", meta=(ScriptName = "OnDeathStartedEvent"))
	void K2_OnDeathStartedEvent(AActor* OwningActor);
	
	UFUNCTION(BlueprintImplementableEvent, Category = Ability, DisplayName = "OnDeathFinishedEvent", meta=(ScriptName = "OnDeathFinishedEvent"))
	void K2_OnDeathFinishedEvent(AActor* OwningActor);
	
	UFUNCTION(BlueprintImplementableEvent, Category = Ability, DisplayName = "OnCharacterRespawn", meta=(ScriptName = "OnCharacterRespawn"))
	void K2_OnCharacterRespawn(FGameplayTag MessageTag, const FLyraVerbMessage& Message);
	
public:
	/** 技能冷却时间 */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Config")
	float SkillCD = 30.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Cooldown")
	TObjectPtr<UAnimMontage> CooldownEndMontage;
	
	/** 冷却/充能恢复事件Tag, 在DT_HeroSkillData处也需配置该值 */
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config", meta = (Categories = "Ability.Message"))
	FGameplayTag DurationMessageTag;

	/** 技能激活Tag, 在DT_HeroSkillData处也需配置该值 */
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|Activation", meta = (Categories = "Ability.Message.Activation"))
	FGameplayTag ActivationMessageTag;

	/** 决定此技能的冷却何时开始 */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Config|Cooldown", meta = (EditCondition = "!bRechargeable", EditConditionHides))
	TEnumAsByte<EAbilityCooldownPolicy> CooldownPolicy = CustomCooldown;
	
	/** UI准备就绪的Tag, NeonSkillCDWidgetBase.as中的NotifyAbilityUIReady里广播UI准备就绪事件 */
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "Config")
	FGameplayTag UIReadyMessageTag;

protected:
	UPROPERTY(BlueprintReadWrite)
	FUIExtensionHandle HUDExtensionHandler;

	FDelegateHandle NotifyAbilityFailedDelegateHandle;

	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitInputRelease> WaitInputRelease;
	
	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitInputPress> WaitInputPress;

#pragma region Charge
public:
	/**
	 * 监听充能次数的变化以及充能GE的添加/移除
	 * 应用充能次数GE
	 * @param CurrentCharges 当前添加的充能次数 注意是添加的次数不是总次数
	 */
	void InitChargeTracking(int32 CurrentCharges) const;
	
	/** 初始化充能状态(充能次数以及恢复GE) */
	void InitChargeState();

	/**
	 * 
	 * @param CurrentCharges 当前充能次数
	 * @param RechargeDuration 	充能总时间
	 * @param ElapsedTime   	已经充能的时间
	 * @param DelayTime			开始充能的延迟时间
	 */
	void InitChargeSystem(int32 CurrentCharges, float RechargeDuration, float ElapsedTime);

	/**
	 * 监听UI准备就绪的消息 在NeonSkillCDWidgetBase.as中的NotifyAbilityUIReady里广播
	 * @param MessageTag 
	 * @param Message 
	 */
	UFUNCTION()
	void HandleUIReadyEvent(FGameplayTag MessageTag, const FLyraVerbMessage& VerbMessage);
	
	/** 
	 * 当 Ability 被授予给 Owner 时调用。
	 * 用于重置冷却、充能追踪等运行时必须干净的状态。
	 */
	void ResetAbilityState();

	/**
	 * ServerOnly
	 * 应用充能恢复GE并且监听该GE的EffectRemove回调
	 * @param RechargeDuration 充能恢复持续总时间
	 * @param ElapsedTime 已经充能的时间
	 */
	void StartRecharge(float RechargeDuration, float ElapsedTime = 0.f) const;
	
	/** 应用充能恢复GE */
	void ApplyRechargeEffect(float RechargeDuration) const;

	/** 充能GA监听CooldownGE的EffectRemove事件, ServerOnly */
	void ListenForRechargeEnded() const;
	
	void RegisterCooldownTagRemoveEvent(const FGameplayAbilityActorInfo* ActorInfo);
	void UnregisterCooldownTagRemoveEvent(const FGameplayAbilityActorInfo* ActorInfo);
	void OnCooldownTagNewOrRemovedCallback(const FGameplayTag InTag, int32 NewCount);
	void ResetDelegateHandles();

	/** 读取上一次角色死亡时技能的冷却以及充能数据 */
	void RestoreAbilityStateFromPersistence();

	/** 计算充能恢复剩余时间 */
	void CalculateChargeStateFromTimestamp(float StartTimeStamp, float CurrentTime, float InSkillCD, float& OutRemainingTime, int32& OutRechargeCount);

	/** CooldownGE的EffectRemove回调, 可以继承重写, 也可以重写OnAbilityCDReady */
	UFUNCTION()
	void OnRechargeEffectRemoved(const FGameplayEffectRemovalInfo& GameplayEffectRemovalInfo) const;
	
	/** 恢复充能次数 */
	void RestoreCharge(const int32 RestoreCount = 1) const;
	
	/** 充能次数是否已满 */
	bool HasReachedMaxCharges() const;

	UFUNCTION(BlueprintImplementableEvent)
	void OnAbilityCDReady();
	
	/** 监听充能次数GE添加 */
	void ListenForChargeEffectAdded() const;

	/** 更新充能次数 */
	void UpdateCurrentChargesFromGE(const int32 NewCharges) const;

	/** 监听充能次数改变以及移除回调 */
	void ListenForChargeEffectChangeAndRemoved() const;

	UFUNCTION()
	void OnChargeEffectAdded(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayEffectSpec& GameplayEffectSpec, FActiveGameplayEffectHandle ActiveGameplayEffectHandle) const;
	
	/** 充能次数消耗完, 充能GE会被移除 */
	UFUNCTION()
	void OnChargeEffectRemoved(const FGameplayEffectRemovalInfo& GameplayEffectRemovalInfo) const;

	/** 充能次数恢复/消耗的回调 */
	UFUNCTION()
	void OnChargeStackChange(FActiveGameplayEffectHandle ActiveGameplayEffectHandle, int NewStackCount, int PreviousStackCount) const;

	/** 通知充能次数修改回调 */
	void OnChargeCountChanged(const int32 NewCharges) const;
	
	/** ServerOnly */
	void OnRechargeStarted(float RechargeDuration, float ElapsedTime = 0.f) const;

	/** 是否在充能中 */
	bool IsRecharging() const;
	
	FActiveGameplayEffectHandle GetChargeEffectHandle() const;
	FActiveGameplayEffectHandle GetRechargeEffectHandle() const;

	/** 通过GETag获取对应激活的GE */
	FActiveGameplayEffectHandle GetActiveGameplayEffectHandleWithTag(FGameplayTag InEffectTag) const;

	UFUNCTION(BlueprintPure)
	int32 GetMaxCharges() const { return MaxCharges; }
	
	UFUNCTION(BlueprintPure)
	int32 GetCurrentCharges() const;

public:
	/** 是否可充能 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Charge")
	bool bRechargeable = false;

	/** 初始充能次数 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Charge", meta = (EditCondition = "bRechargeable", EditConditionHides))
	int32 InitialCharges = 0;
	
	/** 最大充能次数（0表示不启用） 默认启用>=2 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Charge", meta = (EditCondition = "bRechargeable", EditConditionHides))
	int32 MaxCharges = 0;

	/** 充能次数事件Tag, 在DT_HeroSkillData处也需配置该值 */
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|Charge", meta = (Categories = "Ability.Message.Charge", EditCondition = "bRechargeable", EditConditionHides))
	FGameplayTag ChargeChangedMessageTag;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Charge", meta = (EditCondition = "bRechargeable", EditConditionHides))
	TSubclassOf<UNeonGameplayEffect_Charge> ChargeEffectClass;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Charge", meta = (EditCondition = "bRechargeable", EditConditionHides))
	TEnumAsByte<EAbilityCostPolicy> CostPolicy = ApplyCostOnEndAbility;

	/** 
	 * 如果为真, 意味着是死亡复活已经恢复了充能状态, 而不是初始化充能状态
	 */
	bool bHasRestoredChargeState = false;

protected:
	UPROPERTY()
	mutable FActiveGameplayEffectHandle CooldownEffectHandle;

	mutable FOnActiveGameplayEffectRemoved_Info* CooldownGERemovedDelegate;
	
private:
	FGameplayMessageListenerHandle ListenUIReadyHandle;
	FGameplayMessageListenerHandle CharacterRespawnListenerHandle;
#pragma endregion 
	
#pragma region CameraEffect
public:
	UFUNCTION(BlueprintCallable)
	void InitCameraMode(TArray<FCameraType> CurveArray, TSubclassOf<UNeonCameraMode> CameraModeClass);
	
	/** 按外层 map id 激活对应的 CameraShake (调用 CameraModeInstance.CameraShakeNotify) */
	UFUNCTION(BlueprintCallable)
	void ActivateCameraShakeByMapId(int32 MapId);
	
	/** 清理属于指定外层 map id 的 TimerHandle */
	UFUNCTION(BlueprintCallable)
	void ClearCameraHandlesByMapId(int32 MapId);
	
private:
	// 相机效果数据库
	TArray<FCameraShakeDataBase> CameraEffectDataBase;
#pragma endregion


#pragma region PredictedInputCache
public:
	// 阻挡标签容器
	UPROPERTY(EditDefaultsOnly, Category = "InputBuffering")
	FGameplayTagContainer BufferingBlockedTags;
	//是否可以监听预输入
	UPROPERTY(EditDefaultsOnly, Category = "InputBuffering")
	bool bIsListenPredictionInput = false;
	//可以在该技能执行期间预输入的GA类
	UPROPERTY(EditDefaultsOnly, Category = "InputBuffering")
	TSubclassOf<UGameplayAbility> PredictionInputAbilityClass;
	
#pragma endregion
};

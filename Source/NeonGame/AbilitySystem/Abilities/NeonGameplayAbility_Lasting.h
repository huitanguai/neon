// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonSkillGameplayAbilityBase.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Interaction/LyraInteractionDurationMessage.h"
#include "NeonGameplayAbility_Lasting.generated.h"

struct FLyraVerbMessage;

/**
 * 持续性GA基类, 所有生命周期不与角色绑定的持续性技能GA均应继承自此类 即角色死亡后仍然持续生效的技能
 * GA逻辑不应该在内部实现, 而是通过Component/Actor等实现, GA只负责激活和结束
 * 例如: 持续10s的轰炸/扔出去的地雷等
 * 充能GA不应用CD, 而是使用充能次数, 无需继承此类
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_Lasting : public UNeonSkillGameplayAbilityBase
{
	GENERATED_BODY()
	
public:
	UNeonGameplayAbility_Lasting(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	
	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	virtual void OnRemoveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	/** 不允许子类重载! */
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override final;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	/** C++侧的核心执行入口 ActivateAbility 将会调用此函数 */
	virtual void NativeActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) { };
	
protected:
	/** 死亡复活后尝试重新恢复GA的激活状态 */
	virtual void TryRestoreActiveState();
	/** 注册监听器, GA结束时会触发OnLastingAbilityEnded回调 */
	void RegisterAbilityEndListener();
	/** 取消注册监听器 */
	void UnregisterAbilityEndListener();
	void OnLastingAbilityEnded(FGameplayTag Channel, const FLyraInteractionDurationMessage& Message);
	
private:
	// 当前Ability是否正处于激活状态
	bool bIsActivating = false;
	FGameplayMessageListenerHandle ListenerHandle;
};

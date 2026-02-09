#pragma once
#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Condition/NeonAIInjuredCondition.h"
#include "AbilitySystem/Abilities/AI/NeonAIAbilityTypes.h"
#include "NeonAIAbilityBase.generated.h"

class UNeonAbilityTask_PlayMontageWaitForEvent;
class UNeonAICharacterMovementComponent;
class UNeonAIConditionEventBase;

UCLASS(Blueprintable)
class UNeonAIAbilityBase : public ULyraGameplayAbility
{
	GENERATED_BODY()

public:
	UNeonAIAbilityBase();

	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	virtual void OnRemoveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	virtual void PreActivate(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, FOnGameplayAbilityEnded::FDelegate* OnGameplayAbilityEndedDelegate, const FGameplayEventData* TriggerEventData = nullptr) override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	
	virtual bool TargetCheckPass(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const
	                             FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const;

	UFUNCTION(BlueprintImplementableEvent, Category = Ability)
	bool K2_TargetCheckPass(FGameplayAbilityActorInfo ActorInfo, const FGameplayAbilitySpecHandle Handle, FGameplayTagContainer& RelevantTags) const;

	UFUNCTION(BlueprintCallable)
	bool PauseBrain(const FString& Reason = "AI Ability") const;

	UFUNCTION(BlueprintCallable)
	bool ResumeBrain(const FString& Reason = "AI Ability") const;

	UFUNCTION()
	virtual void OnOwnerDead(ACharacter* Character);
	
	UFUNCTION(BlueprintCallable, Category="NeonAI|Ability")
	ANeonAICharacter* GetNeonAICharacter() const;

	UFUNCTION(BlueprintCallable, Category="NeonAI|Ability")
	UNeonAICharacterMovementComponent* GetNeonAICharacterMovementComponent() const;

	UFUNCTION(BlueprintCallable, Category="NeonAI|Ability")
	ANeonAIController* GetNeonAIController() const;

	UFUNCTION(BlueprintCallable, Category="NeonAI|Ability")
	virtual const AActor* GetTargetActor() const;

	UFUNCTION(BlueprintCallable, Category="NeonAI|Ability")
	UNeonAIInteractionTargetComponent* GetTargetInteractionComponent() const;

	const FGameplayEventData* GetEventData() const
	{
		if (CurrentEventData.EventTag.IsValid())
		{
			return &CurrentEventData;
		}
		return nullptr;
	}

	UFUNCTION(BlueprintCallable, Category="NeonAI|Ability")
	FORCEINLINE void MarkActivateFailed()
	{
		bActivateFailed = true;
	}

protected:
	// 更新运行时数据
	void TryUpdateRuntimeOverrideInfo(const FGameplayAbilitySpecHandle& Handle, const FGameplayAbilityActorInfo* ActorInfo, bool bForceUpdate = false) const;
	
	UFUNCTION(BlueprintCallable)
	const FNeonUnifiedDamageConfig& GetDamageConfig() const;

	UFUNCTION(BlueprintCallable)
	bool ShouldCheckTargetInteractionComponent() const;

	// 禁用控制器寻路组件的阻塞检测
	UFUNCTION(BlueprintCallable)
	bool TryDisableControllerMoveBlockDetection();

	// 启用控制器寻路组件的阻塞检测
	UFUNCTION(BlueprintCallable)
	bool TryEnableControllerMoveBlockDetection();

	// 当后台条件触发了
	UFUNCTION(BlueprintNativeEvent)
	void OnConditionEventSucceed(FNeonAIConditionEventSucceedInfo Info);

protected:
	// 触发技能的条件事件实例配置
	UPROPERTY(EditAnywhere, Instanced, Category = "Condition")
	TArray<TObjectPtr<UNeonAIConditionEventBase>> AbilityTriggerConditionEvents;

	// 触发技能的条件事件实例（动态创建）
	UPROPERTY()
	TArray<TObjectPtr<UNeonAIConditionEventBase>> AbilityTriggerConditionEventsObject;
	
	// 技能运行时覆盖信息
	UPROPERTY(Transient, BlueprintReadWrite)
	mutable TOptional<FNeonAIAbilityRuntimeOverrideInfo> RuntimeOverrideInfo;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Behavior")
	uint8 bPauseBrain : 1 = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Behavior")
	uint8 bDisableMoveBlockDetection : 1 = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActivateCheck")
	uint8 bCheckTargetActor : 1;

	// 是否在激活时检查目标是否有交互组件，并限制Token
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActivateCheck")
	uint8 bCheckTargetInteractionComponent : 1 = true;
	
	// 是否在激活失败时立即返回Token，无视Token冷却
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActivateCheck")
	uint8 bReturnTokenImmediatelyWhenActivateFailed : 1 = false;

	// 是否在激活时检查技能优先级
	uint8 bCheckAbilityPriority : 1 = true;
	
	mutable uint8 bHasCachedActorInfo : 1 = false;

	mutable uint8 bHasPausedBrain : 1 = false;

	uint8 bHasDisabledMoveBlockDetection : 1 = false;
	
	uint8 bActivateFailed : 1 = false;

	uint8 bTestAbilityActivated : 1 = false;

private:
	uint8 bHasBlueprintTargetCheck : 1 = false;
	
};


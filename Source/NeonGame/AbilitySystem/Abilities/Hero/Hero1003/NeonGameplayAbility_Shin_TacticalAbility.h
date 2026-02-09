// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/NeonSkillGameplayAbilityBase.h"
#include "Player/NeonPlayerController.h"
#include "NeonGameplayAbility_Shin_TacticalAbility.generated.h"

class ANeonAIBotCharacterBase;
class UAbilityTask_WaitInputPress;
class ULyraHealthComponent;
class ULyraHealthSet;
class UInputMappingContext;
class UNeonGameplayGlobalGameSetting;
class ABaitPlayerController;
class ULyraPawnData;
class UAbilityTask_WaitInputRelease;
class ACharacter;

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_Shin_TacticalAbility : public UNeonSkillGameplayAbilityBase
{
	GENERATED_BODY()
	
public:
	// 长短按区分时间
	UPROPERTY(BlueprintReadWrite, VisibleAnywhere, Category = "Config")
	float SwitchTime = 0.5f;

	// 诱饵引爆最短响应时间
	UPROPERTY(BlueprintReadWrite, VisibleAnywhere, Category = "Config")
	float MinDetonationTime = 2.f;

	// 诱饵持续时间
	UPROPERTY(BlueprintReadWrite, VisibleAnywhere, Category = "Config")
	float BaitSustainTime = 10.f;

	// 生成诱饵时检测前方障碍物的距离
	UPROPERTY(BlueprintReadWrite, VisibleAnywhere, Category = "Config")
	float SpawnLength = 200.f;

	// 生成诱饵时检测前方平台的最大高度
	UPROPERTY(BlueprintReadWrite, VisibleAnywhere, Category = "Config", meta=(ClampMin="5", UIMin="5"))
	float MaxTryHeightAbove = 60.f;

	// 生成诱饵时检测前方下斜坡的最高落差
	UPROPERTY(BlueprintReadWrite, VisibleAnywhere, Category = "Config")
	float MaxTryHeightBelow = 100.f;

	// 诱饵类
	UPROPERTY(BlueprintReadWrite, VisibleAnywhere, Category = "Config")
	TSubclassOf<ANeonAIBotCharacterBase> BaitClass;

	// 球体检测半径
	UPROPERTY(BlueprintReadWrite, VisibleAnywhere, Category = "Config")
	float TraceSphereRadius = 10.f;

	// 射线检测后退步长
	UPROPERTY(BlueprintReadWrite, VisibleAnywhere, Category = "Config")
	float StepBackDistance = 20.f;

	// 诱饵生成的最近距离
	UPROPERTY(BlueprintReadWrite, VisibleAnywhere, Category = "Config")
	float MinSpawnDistance = 50.f;

	// 向上检测的步数
	UPROPERTY(BlueprintReadWrite, VisibleAnywhere, Category = "Config")
	int32 TraceAboveSteps = 5;

	// 诱饵移动目标选点最大距离
	UPROPERTY(BlueprintReadWrite, VisibleAnywhere, Category = "Config")
	float MaxTargetLocDistance = 1000.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config")
	TSubclassOf<UNeonGameplayAbility> RemoteExplodeBaitGAClass;

	// 激活的时间
	UPROPERTY(BlueprintReadOnly)
	float ActivatedTime = 0.f;

	// 诱饵的Character, 客户端没有
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ANeonAIBotCharacterBase> BaitCharacter;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ULyraAbilitySystemComponent> AbilitySystemComponent;

	// 诱饵生成位置
	UPROPERTY(BlueprintReadWrite)
	mutable FTransform BaitSpawnTransform;

	// 诱饵移动的目标位置
	UPROPERTY(BlueprintReadWrite)
	mutable FVector BaitTargetLocation;
	
public:
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	/** 该技能已经激活且再次按下输入时触发, 所以只有激活后按Q键会触发 */
	virtual void InputPressed(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) override;
	
	/**
	 * Notify触发时去尝试生成诱饵
	 */
	UFUNCTION(BlueprintCallable)
	void OnNotifyBeginTriggered();

	// 诱饵开始移动
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void BaitStartMove(ALyraCharacter* InBaitCharacter, const FVector& TargetLocation);
	
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void PlayDroneFlyAnimMontage(ALyraCharacter* InBaitCharacter);

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void OnSpawnBaitFailed();

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	FTransform GetBaitSpawnTransform(bool& bIsSuccess) const;

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	FVector GetBaitTargetLocation() const;

	/** 尝试远程引爆诱饵 */
	UFUNCTION(BlueprintImplementableEvent)
	void TryRemoteExplodeBait(float TimeHeld);

	UFUNCTION(BlueprintImplementableEvent)
	void StartSpawnBaitLogic(const FTransform& SpawnTransform, const FVector& InTargetLocation);

	ANeonAIBotCharacterBase* GetBaitCharacter() const { return BaitCharacter; };
	
protected:
	/** 绑定在TargetSetDelegate, 会多次触发 */
	UFUNCTION()
	void OnSpawnTransformReplicatedCallback(const FGameplayAbilityTargetDataHandle& TargetDataHandle, FGameplayTag Tag);

	/** 诱饵成功生成时触发 */
	UFUNCTION(BlueprintImplementableEvent)
	void OnBaitSpawnedSuccess();

private:
	UFUNCTION(BlueprintCallable)
	void SpawnBaitCharacter(const FTransform& SpawnTransform, const FVector& InTargetLocation);

	UFUNCTION(BlueprintCallable)
	bool TryGetSpawnTransform() const;

private:
	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitInputRelease> WaitInputReleaseAfterPress;
};

// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/NeonSkillGameplayAbilityBase.h"
#include "NeonGameplayAbility_Slash.generated.h"

class UNeonAbilityTask_PlayMontageAndWaitWithNotify;
class ACharacter;
enum class ERootMotionFinishVelocityMode : uint8;
struct FNeonAbilityNetEvent;
/**
 *	角色技能AS继承父类GA
 *	开放AS接口，创建Task
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_Slash : public UNeonSkillGameplayAbilityBase
{
	GENERATED_BODY()

	
public:

	UNeonGameplayAbility_Slash(const FObjectInitializer& ObjectInitializer);


	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void InputPressed(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	
	UFUNCTION(BlueprintImplementableEvent)
	void OnAbilityNetWorkCompCallBack(const FNeonAbilityNetEvent& EventData);
	
	//已弃用
	UFUNCTION(BlueprintImplementableEvent)
	void TraceTargetPoint();

	UFUNCTION(BlueprintCallable)
	UAbilityTask_ApplyRootMotionMoveToForce* ApplyRootMotionMoveToForce_AS(
		UGameplayAbility* OwningAbility, FName TaskInstanceName, FVector TargetLocation, float Duration,
		bool bSetNewMovementMode, EMovementMode MovementMode, bool bRestrictSpeedToExpected,
		UCurveVector* PathOffsetCurve, ERootMotionFinishVelocityMode VelocityOnFinishMode, FVector SetVelocityOnFinish,
		float ClampVelocityOnFinish);


	UFUNCTION(BlueprintCallable)
	TArray<ACharacter*> SpawnDamageTraceCollision(const FVector& Start , const float& Radius = 1000.f,bool bIsDrawCollision = false);

	UFUNCTION(BlueprintCallable)
	UNeonAbilityTask_PlayMontageAndWaitWithNotify* CreatePlayMontageAndWaitWithNotify_AS(
		UGameplayAbility* OwningAbility,FName TaskInstanceName,UAnimMontage* MontageToPlay,float Rate = 1.f,
		FName StartSection = NAME_None,bool bStopWhenAbilityEnds = true,float AnimRootMotionTranslationScale = 1.f,
		float StartTimeSeconds = 0.f,bool bAllowInterruptAfterBlendOut = false);

	UFUNCTION(BlueprintCallable)
	void RemoveGameplayTag(const FGameplayTag& Tag);
	
	
};

// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/AI/NeonAIAbilityBase.h"
#include "NeonGameplayAbility_Advance.generated.h"

struct FCollisionObjectQueryParams;

class UAnimMontage;
UCLASS()
class NEONGAME_API UNeonGameplayAbility_Advance : public UNeonAIAbilityBase
{
	GENERATED_BODY()

public:
	//ActivateTask_PlayMontageAndWait，ActivateTask_MoveToLocation 已弃用，AS中直接调用ReadyForActivation()即可
	UFUNCTION(BlueprintCallable)
	void ActivateTask_PlayMontageAndWait(class UAbilityTask_PlayMontageAndWait* Task);
	
	//ActivateTask_PlayMontageAndWait，ActivateTask_MoveToLocation 已弃用，AS中直接调用ReadyForActivation()即可
	UFUNCTION(BlueprintCallable)
	void ActivateTask_MoveToLocation(class UAbilityTask_MoveToLocation* Task);
	
	UFUNCTION(BlueprintCallable)
	FRotator FindLookAtRotation_AS(const FVector& Start, const FVector& Target);

	UFUNCTION(BlueprintCallable)
	TArray<ACharacter*> SpawnDamageTraceCollision(const FVector& Start , const float& Radius = 1000.f,bool bIsDrawCollision = false);

	UFUNCTION(BlueprintCallable)
	UNeonAbilityTask_PlayMontageAndWaitWithNotify* CreatePlayMontageAndWait_AS(
		UGameplayAbility* OwningAbility,
		FName TaskInstanceName,
		UAnimMontage* MontageToPlay,
		float Rate = 1.f,
		FName StartSection = NAME_None,
		bool bStopWhenAbilityEnds = true,
		float AnimRootMotionTranslationScale = 1.f,
		float StartTimeSeconds = 0.f,
		bool bAllowInterruptAfterBlendOut = false);

	UFUNCTION(BlueprintCallable)
	UAbilityTask_ApplyRootMotionMoveToActorForce* ApplyRootMotionMoveToActorForce_AS(
		UGameplayAbility* OwningAbility, FName TaskInstanceName, AActor* TargetActor, FVector TargetLocationOffset,
		ERootMotionMoveToActorTargetOffsetType OffsetAlignment, float Duration, UCurveFloat* TargetLerpSpeedHorizontal,
		UCurveFloat* TargetLerpSpeedVertical, bool bSetNewMovementMode, EMovementMode MovementMode,
		bool bRestrictSpeedToExpected, UCurveVector* PathOffsetCurve, UCurveFloat* TimeMappingCurve,
		ERootMotionFinishVelocityMode VelocityOnFinishMode, FVector SetVelocityOnFinish, float ClampVelocityOnFinish,
		bool bDisableDestinationReachedInterrupt, float ReachedDestinationDistance/* = 50.0f*/);

	UFUNCTION(BlueprintCallable)
	UAbilityTask_ApplyRootMotionMoveToForce* ApplyRootMotionMoveToForce_AS(
		UGameplayAbility* OwningAbility, FName TaskInstanceName, FVector TargetLocation, float Duration,
		bool bSetNewMovementMode, EMovementMode MovementMode, bool bRestrictSpeedToExpected,
		UCurveVector* PathOffsetCurve, ERootMotionFinishVelocityMode VelocityOnFinishMode, FVector SetVelocityOnFinish,
		float ClampVelocityOnFinish);
	
	

};

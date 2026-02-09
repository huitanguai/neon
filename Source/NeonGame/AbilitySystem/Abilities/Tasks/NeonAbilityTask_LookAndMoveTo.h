// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask.h"
#include "NeonAbilityTask_LookAndMoveTo.generated.h"

class UCurveVector;
class UCurveFloat;
/** 旋转模式枚举 */
UENUM(BlueprintType)
enum class EMoveAndRotateMode : uint8
{
	FaceMovement    UMETA(DisplayName = "面向移动方向"),
	FaceTargetLocation UMETA(DisplayName = "始终面向目标点"),
	FaceFixedRotation  UMETA(DisplayName = "面向固定角度"),
	None               UMETA(DisplayName = "不处理旋转")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMoveAndRotateDelegate);

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonAbilityTask_RotateAndMoveTo : public UAbilityTask
{
	GENERATED_BODY()

public:
	UNeonAbilityTask_RotateAndMoveTo(const FObjectInitializer& ObjectInitializer);

	/**
	 * @param Duration 移动总时长 (0代表由速度决定)
	 * @param CompletionRange 距离目标点多远视为完成
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability|Tasks", meta = (DisplayName = "MoveAndRotateTo", HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "TRUE"))
	static UNeonAbilityTask_RotateAndMoveTo* CreateRotateAndMoveTask(
		UGameplayAbility* OwningAbility, 
		FVector TargetLocation, 
		EMoveAndRotateMode RotationMode, 
		FRotator FixedRotation,
		float Duration = 0.5f, 
		float CompletionRange = 50.f,
		float RotationSpeed = 10.f,
		UCurveVector* MovementCurve = nullptr);

	UPROPERTY(BlueprintAssignable)
	FMoveAndRotateDelegate OnCompleted;

	UPROPERTY(BlueprintAssignable)
	FMoveAndRotateDelegate OnInterrupted;

	UPROPERTY(BlueprintAssignable)
	FMoveAndRotateDelegate OnTimedOut;

	virtual void Activate() override;
	virtual void TickTask(float DeltaTime) override;
	virtual void OnDestroy(bool bInOwnerFinished) override;

protected:
	FVector DestLocation;
	EMoveAndRotateMode RotMode;
	FRotator DestRotation;
	float MoveDuration;
	float AcceptanceRadius;
	float RotInterpSpeed;
    
	UPROPERTY()
	TObjectPtr<UCurveVector> LerpCurve;

private:
	uint16 RootMotionSourceID;
	float ElapsedTime;
};

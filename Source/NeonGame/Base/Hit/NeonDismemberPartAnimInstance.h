// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/PoseSnapshot.h"
#include "NeonDismemberPartAnimInstance.generated.h"

/**
 *  断肢动画实例
 */
UCLASS()
class NEONGAME_API UNeonDismemberPartAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
public:
	UNeonDismemberPartAnimInstance(const FObjectInitializer& ObjectInitializer);
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	UPROPERTY(BlueprintReadOnly, Category = "DismemberPart")
	struct FPoseSnapshot Detached_Snapshot;

protected:
	bool IsEnablePhys = false;
};

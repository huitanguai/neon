// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SlowDescentDataAsset.generated.h"

class UGameplayAbility;
/**
 * 
 */
UCLASS()
class NEONGAME_API USlowDescentDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	
	UPROPERTY(EditDefaultsOnly,Category = "DrawDebugCollision")
	bool bIsDrawCollision = false;

	UPROPERTY(EditDefaultsOnly,Category = "Tick")
	float CustomTickInterval = 0.1f;

	//被动2 判断高度(高度低于这个数值则会激活)
	UPROPERTY(BlueprintReadOnly,EditDefaultsOnly,Category = "Params")
	float TraceHeght = 500.f;
	//被动1 判断高度(高度大于这个数值则激活)
	UPROPERTY(BlueprintReadOnly,EditDefaultsOnly,Category = "Params")
	float SlowDescentTraceHeght = 500.f;

	//网络延迟判断差距值（可不应用） 
	UPROPERTY(EditDefaultsOnly,Category = "Params")
	float NetDelay = 20.f;

	//下落速度小于EmergenceDescentFallingVelocity时，开启紧急缓降（被动2）
	UPROPERTY(EditDefaultsOnly,Category = "Params")
	float EmergenceDescentFallingVelocity = -1000.f;
	
	//缓降GA 被动1
	UPROPERTY(EditDefaultsOnly,Category = "Params|GA")
	TSubclassOf<UGameplayAbility> SlowDescentGameplayAbility;

	//紧急缓降GA 被动2
	UPROPERTY(EditDefaultsOnly,Category = "Params|GA")
	TSubclassOf<UGameplayAbility> EmergencyDescentGameplayAbility;
	
};

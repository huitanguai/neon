// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "NeonAIOverloadCapabilityLibrary.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonAIOverloadCapabilityLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:
	/**
	 * 获取处理重载能力的实例
	 * @param InProcessAI 获取对象
	 * @return 重载能力实例
	 */
	UFUNCTION(BlueprintCallable)
	static const UNeonAIOverloadCapabilityInstance* GetOverloadCapability(AActor* InProcessAI);
	
	/**
	 * 
	 * @param InProcessAI 处理重载能力的AI
	 * @param InAffiliationTag 处理重载能力对应的归属类型状态Tag
	 * @return 
	 */
	UFUNCTION(BlueprintCallable)
	static bool CanUseOverloadCapability(AActor* InProcessAI, FGameplayTag InAffiliationTag);

	/**
	 * 获取重载能力的配置
	 * @param InProcessAI 处理重载能力的AI
	 * @return 重载能力的配置
	 */
	UFUNCTION(BlueprintCallable)
	static FNeonAIOverloadCapabilityConfig GetCurrentOverloadCapabilityConfig(AActor* InProcessAI);
	
	/**
	 * 获取优先级最高重载能力的配置
	 * @param InProcessAI 处理重载能力的AI
	 * @return 重载能力的配置
	 */
	UFUNCTION(BlueprintCallable)
	static FNeonAIOverloadCapabilityConfig GetOverloadCapabilityConfigOfHighestPriority(AActor* InProcessAI);
};

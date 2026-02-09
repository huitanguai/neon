// Fill out your copyright notice in the Description page of Project Settings.
// 定义一些游戏玩法相关公共数据
#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "NeonAIActorTypes.generated.h"

class UGameplayEffect;
class UAbilitySystemComponent;

USTRUCT(BlueprintType)
struct FDamageEffectParams
{
	GENERATED_BODY()

	FDamageEffectParams(){}

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UObject> WorldContextObject { nullptr };

	UPROPERTY(BlueprintReadWrite)
	TSubclassOf<UGameplayEffect> DamageGameplayEffectClass { nullptr };

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UAbilitySystemComponent> SourceASComponent { nullptr };

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UAbilitySystemComponent> TargetASComponent { nullptr };
};
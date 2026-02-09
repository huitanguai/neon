// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "Character/NeonCharacterDefines.h"
#include "Subsystems/WorldSubsystem.h"
#include "NeonDamageManagerSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnDamageApplied, AActor*, Target, 
	const FNeonDamageContext&, DamageContext, const FNeonDamageResult&, DamageResult);

class ALyraCharacter;
/**
 * 伤害系统
 */
UCLASS()
class NEONGAME_API UNeonDamageManagerSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// 获取实例
	static UNeonDamageManagerSubsystem* Get(const UObject* WorldContextObject);

	// 应用伤害 [旧版实现都使用GE造成伤害，新版实现已直接造成伤害为主，跳过GE这一层]
	UFUNCTION(BlueprintCallable, Category = "Damage")
	FNeonDamageResult ApplyDamage(AActor* Target, const FNeonDamageContext& DamageContext);

	// 伤害应用事件
	UPROPERTY(BlueprintAssignable)
	FOnDamageApplied OnDamageApplied;

	// 伤害产生死亡事件
	UPROPERTY(BlueprintAssignable)
	FOnDamageApplied OnDamageKilled;

protected:
	// 处理ASC Actor的伤害
	//FNeonDamageResult HandleASCDamage(AActor* Target, const FNeonDamageContext& DamageContext);

	// 处理非ASC Actor的伤害
	//FNeonDamageResult HandleNonASCDamage(AActor* Target, const FNeonDamageContext& DamageContext);

	// 新版伤害机制
	FNeonDamageResult ApplyDamageInner(AActor* Target, const FNeonDamageContext& DamageContext);
};

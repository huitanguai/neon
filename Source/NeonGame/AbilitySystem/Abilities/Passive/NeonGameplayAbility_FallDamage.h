// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/NeonSkillGameplayAbilityBase.h"
#include "Engine/DataAsset.h"
#include "NeonGameplayAbility_FallDamage.generated.h"

USTRUCT(BlueprintType)
struct FFallDamageZone
{
	GENERATED_BODY()

	// 该区域的最小高度（米）
	UPROPERTY(EditDefaultsOnly)
	float MinHeight = 0.0f;

	// 该区域的最大高度（米）
	UPROPERTY(EditDefaultsOnly)
	float MaxHeight = 0.0f;

	// 伤害计算的斜率
	UPROPERTY(EditDefaultsOnly)
	float DamageSlope = 1.0f;

	// 伤害计算的基础值
	UPROPERTY(EditDefaultsOnly)
	float DamageBase = 0.0f;
};

UCLASS()
class NEONGAME_API UNeonFallDamageDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	// 安全落地高度
	UPROPERTY(EditDefaultsOnly, Category = "Fall Damage")
	float SafeHeight = 5.0f;

	// 直接死亡高度
	UPROPERTY(EditDefaultsOnly, Category = "Fall Damage")
	float DeathHeight = 25.0f;

	// 空中死亡高度
	UPROPERTY(EditDefaultsOnly, Category = "Fall Damage")
	float AerialDeathHeight = 40.0f;

	// 伤害区域配置
	UPROPERTY(EditDefaultsOnly, Category = "Fall Damage")
	TArray<FFallDamageZone> DamageZones;

	// 触发Ragdoll的高度
	UPROPERTY(EditDefaultsOnly, Category = "Fall Damage")
	float RagdollTriggerHeight = 12.f;
};

class ACharacter;
/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_FallDamage : public UNeonSkillGameplayAbilityBase
{
	GENERATED_BODY()
	UNeonGameplayAbility_FallDamage(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	                             const FGameplayEventData* TriggerEventData) override;

	virtual bool OnTick(float DeltaTime) override;

	void HandleFallDamage(float FallHeight) const;

	UPROPERTY(EditDefaultsOnly, Category = "Configuration")
	TObjectPtr<UNeonFallDamageDataAsset> FallDamageConfig;

	void ApplyFallDamage(float Damages) const;

	void TriggerRagdoll();

	struct FFallTrackingState
	{
		bool bIsFalling = false;
		float StartHeight = 0.0f;
		float MaxHeight = 0.0f;
		float LastZ = 0.0f;
		float FallingTime = 0.0f;
		bool bRagdollTriggered = false;

		void Reset()
		{
			bIsFalling = false;
			StartHeight = 0.0f;
			MaxHeight = 0.0f;
			LastZ = 0.0f;
			FallingTime = 0.0f;
			bRagdollTriggered = false;
		}
	};

	FFallTrackingState TrackingState;
};

// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Buff/BuffItem/NeonBuffBase.h"
#include "Engine/DataAsset.h"
#include "NeonWeaponDefine.h"
#include "GameplayTagContainer.h"
#include "Character/NeonCharacterDefines.h"
#include "NeonWeaponDataAsset.generated.h"

class UAnimSequence;

USTRUCT()
struct FCameraTagMapping
{
	GENERATED_BODY()

	// 用于检测的状态
	UPROPERTY(EditDefaultsOnly)
	ENeonCharacterState State;
	
	// 瞄准状态下的相机Tag
	UPROPERTY(EditDefaultsOnly)
	FGameplayTag AimingCameraTag;
};

/**
 * * 武器数据配置
 */
UCLASS(BlueprintType, Blueprintable, Category = "Neon|Weapon")
class  UNeonWeaponDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UNeonWeaponDataAsset();
	
	// 伤害Tag
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Neon|Damage")
	FGameplayTag DamageTypeTag;

	// 伤害值、血量计算参数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Neon|Damage")
	float Damage = 5.0f;

	// 公共的业务伤害字段
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Neon|Damage")
	FNeonCommonDamageConfig CommonDamageConfig;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Neon|Buff")
	bool bIsApplyBurnBuff = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Neon|Buff",meta = (EditCondition = "bIsApplyBurnBuff"))
	FBuffConfig BurnBuffConfig;

#pragma region Overlay
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Overlay")
	bool bEnableIK = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Overlay")
	bool bEnableOverlayPose = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overlay")
	FName LeftHandGrabSocketName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overlay")
	TObjectPtr<class USkeletalMesh> PreviewSkeletalMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Overlay", meta=(EditCondition="bEnableOverlayPose", ForceInlineRow))
	TMap<TObjectPtr<UAnimSequence>, FWeaponOverlayPoseData> OverlayPoses;
#pragma endregion Overlay

#pragma region Camera
	// 默认瞄准相机Tag
	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	FGameplayTag DefaultAimingCameraTag;

	// 状态对应的相机Tag映射
	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	TArray<FCameraTagMapping> CameraTagMappings;
#pragma endregion Camera

	// 是否为技能武器实例
	UPROPERTY(EditDefaultsOnly, Category = "Extension")
	bool bIsSkillWeaponInst = false;

	// 是否允许开镜(ADS)
	UPROPERTY(EditDefaultsOnly, Category = "Extension")
	bool bEnableADS = true;
};

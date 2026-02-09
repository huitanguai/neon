// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SkeletalMeshValidationSettings.generated.h"

/**
 * 骨骼网格体面数限制规则
 */
USTRUCT(BlueprintType)
struct FSkeletalMeshPolyCountRule
{
	GENERATED_BODY()

	// 路径匹配模式（支持通配符）
	UPROPERTY(EditAnywhere, Category = "Validation")
	FString PathPattern;

	// 最大三角面数限制
	UPROPERTY(EditAnywhere, Category = "Validation", meta = (ClampMin = "0"))
	int32 MaxTriangleCount = 50000;

	// 规则描述
	UPROPERTY(EditAnywhere, Category = "Validation")
	FString Description;

	FSkeletalMeshPolyCountRule()
	{
		PathPattern = TEXT("/Game/*");
		MaxTriangleCount = 50000;
		Description = TEXT("Default Rule");
	}
};

/**
 * 骨骼网格体验证设置
 */
UCLASS(Config = EditorValidation, DefaultConfig, BlueprintType)
class NEONEDITOR_API USkeletalMeshValidationSettings : public UObject
{
	GENERATED_BODY()

public:
	USkeletalMeshValidationSettings();

	// ========== 面数检查配置 ==========

	// 是否启用面数检查
	UPROPERTY(Config, EditDefaultsOnly, Category = "Poly Count Validation")
	bool bEnablePolyCountCheck = true;

	// 面数规则列表（按优先级排序，第一个匹配的规则生效）
	UPROPERTY(Config, EditDefaultsOnly, Category = "Poly Count Validation",
		meta = (TitleProperty = "Description"))
	TArray<FSkeletalMeshPolyCountRule> PolyCountRules;

	// 面数违规时的处理方式：true=报错（拦截），false=警告
	UPROPERTY(Config, EditDefaultsOnly, Category = "Poly Count Validation")
	bool bPolyCountAsError = true;

	// ========== Nanite检查配置 ==========

	// 是否启用Nanite检查
	UPROPERTY(Config, EditDefaultsOnly, Category = "Nanite Validation")
	bool bEnableNaniteCheck = true;

	// Nanite违规时的处理方式：true=报错（拦截），false=警告
	UPROPERTY(Config, EditDefaultsOnly, Category = "Nanite Validation")
	bool bNaniteAsError = true;

	// ========== UV利用率检查配置 ==========

	// 是否启用UV利用率检查
	UPROPERTY(Config, EditDefaultsOnly, Category = "UV Utilization Validation")
	bool bEnableUVUtilizationCheck = true;

	// UV利用率最小阈值（0.0-1.0）
	UPROPERTY(Config, EditDefaultsOnly, Category = "UV Utilization Validation",
		meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MinUVUtilizationThreshold = 0.2f;

	// UV通道检查配置（勾选要检查的通道）
	UPROPERTY(Config, EditDefaultsOnly, Category = "UV Utilization Validation")
	bool bCheckUVChannel0 = true;

	UPROPERTY(Config, EditDefaultsOnly, Category = "UV Utilization Validation")
	bool bCheckUVChannel1 = true;

	UPROPERTY(Config, EditDefaultsOnly, Category = "UV Utilization Validation")
	bool bCheckUVChannel2 = false;

	UPROPERTY(Config, EditDefaultsOnly, Category = "UV Utilization Validation")
	bool bCheckUVChannel3 = false;

	// UV检查模式：true=任意一个通道满足即可（OR关系），false=所有选中通道都必须满足（AND关系）
	UPROPERTY(Config, EditDefaultsOnly, Category = "UV Utilization Validation")
	bool bUVCheckModeAnyPass = true;

	// UV利用率低时的处理方式：true=报错，false=仅警告
	UPROPERTY(Config, EditDefaultsOnly, Category = "UV Utilization Validation")
	bool bUVUtilizationAsError = false;

	// 获取路径对应的面数限制
	int32 GetMaxTriangleCountForPath(const FString& AssetPath) const;

	// 获取需要检查的UV通道列表
	TArray<int32> GetUVChannelsToCheck() const;
};
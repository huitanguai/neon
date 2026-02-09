// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "StaticMeshValidationSettings.generated.h"

/**
 * 网格体面数规则配置
 */
USTRUCT(BlueprintType)
struct NEONEDITOR_API FMeshTriangleRule
{
	GENERATED_BODY()

	FMeshTriangleRule()
		: MaxTriangles(50000)
		, bEnabled(true)
	{}

	FMeshTriangleRule(const FString& InCategory, int32 InMaxTriangles, const TArray<FString>& InPathPatterns)
		: Category(InCategory)
		, MaxTriangles(InMaxTriangles)
		, PathPatterns(InPathPatterns)
		, bEnabled(true)
	{}

	FMeshTriangleRule(const FString& InCategory, int32 InMaxTriangles, const TArray<FString>& InPathPatterns, const FString& InDescription)
		: Category(InCategory)
		, MaxTriangles(InMaxTriangles)
		, PathPatterns(InPathPatterns)
		, bEnabled(true)
		, Description(InDescription)
	{}

	// 模型类别名称
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Triangle Rule")
	FString Category;

	// 最大面数限制
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Triangle Rule", meta = (ClampMin = "0"))
	int32 MaxTriangles;

	// 路径匹配模式（支持多个路径模式）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Triangle Rule")
	TArray<FString> PathPatterns;

	// 是否启用此规则
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Triangle Rule")
	bool bEnabled;

	// 描述说明
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Triangle Rule")
	FString Description;
};

/**
 * 静态网格体验证配置类
 */
UCLASS(Config = EditorValidation, DefaultConfig, BlueprintType)
class NEONEDITOR_API UStaticMeshValidationSettings : public UObject
{
	GENERATED_BODY()

public:
	UStaticMeshValidationSettings();

	// ========== 面数检查配置 ==========
	
	// 是否启用面数检查
	UPROPERTY(Config, EditDefaultsOnly, Category = "Triangle Count Validation")
	bool bEnableTriangleCountCheck = true;

	// 面数规则列表
	UPROPERTY(Config, EditDefaultsOnly, Category = "Triangle Count Validation",
		meta = (TitleProperty = "Category"))
	TArray<FMeshTriangleRule> TriangleRules;

	// 超出面数时的处理方式：true=报错阻止提交，false=仅警告
	UPROPERTY(Config, EditDefaultsOnly, Category = "Triangle Count Validation")
	bool bTriangleCountAsError = true;

	// ========== Nanite 检查配置 ==========

	// 是否启用Nanite强制检查
	UPROPERTY(Config, EditDefaultsOnly, Category = "Nanite Validation")
	bool bEnforceNanite = true;

	// Nanite例外路径列表（如Effects文件夹）
	UPROPERTY(Config, EditDefaultsOnly, Category = "Nanite Validation")
	TArray<FString> NaniteExceptionPaths;

	// VAT模型识别关键词
	UPROPERTY(Config, EditDefaultsOnly, Category = "Nanite Validation")
	TArray<FString> VATKeywords;

	// 未开启Nanite时的处理方式：true=报错阻止提交，false=仅警告
	UPROPERTY(Config, EditDefaultsOnly, Category = "Nanite Validation")
	bool bNaniteAsError = true;

	// ========== UV 利用率检查配置 ==========

	// 是否启用UV利用率检查
	UPROPERTY(Config, EditDefaultsOnly, Category = "UV Utilization Validation")
	bool bEnableUVCheck = true;

	// UV利用率最小阈值（0.0-1.0）
	UPROPERTY(Config, EditDefaultsOnly, Category = "UV Utilization Validation",
		meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MinUVUtilization = 0.2f;

	// UV通道检查配置（勾选要检查的通道）
	UPROPERTY(Config, EditDefaultsOnly, Category = "UV Utilization Validation")
	bool bCheckUVChannel0 = true;

	UPROPERTY(Config, EditDefaultsOnly, Category = "UV Utilization Validation")
	bool bCheckUVChannel1 = true;

	UPROPERTY(Config, EditDefaultsOnly, Category = "UV Utilization Validation")
	bool bCheckUVChannel2 = true;

	UPROPERTY(Config, EditDefaultsOnly, Category = "UV Utilization Validation")
	bool bCheckUVChannel3 = true;

	// UV检查模式：true=任意一个通道满足即可（OR关系），false=所有选中通道都必须满足（AND关系）
	UPROPERTY(Config, EditDefaultsOnly, Category = "UV Utilization Validation")
	bool bUVCheckModeAnyPass = true;

	// UV利用率低时的处理方式：true=报错，false=仅警告（建议false）
	UPROPERTY(Config, EditDefaultsOnly, Category = "UV Utilization Validation")
	bool bUVUtilizationAsError = false;
	
	/**公共接口*/
	// 根据资产路径查找匹配的面数规则
	const FMeshTriangleRule* FindTriangleRuleForPath(const FString& AssetPath) const;

	// 检查路径是否在Nanite例外列表中
	bool IsPathInNaniteException(const FString& AssetPath) const;

	// 检查是否为VAT模型
	bool IsVATMesh(const FString& AssetName) const;

	// 获取需要检查的UV通道列表
	TArray<int32> GetUVChannelsToCheck() const;

private:
	// 初始化默认配置
	void InitializeDefaultSettings();
};
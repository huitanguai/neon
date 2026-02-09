// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "EditorValidator.h"
#include "EditorValidator_SkeletalMesh.generated.h"

class USkeletalMeshValidationSettings;
class USkeletalMesh;

/**
 * 骨骼网格体资产验证器
 * 负责验证：
 * 1. 面数限制
 * 2. Nanite开关检查
 * 3. UV利用率检查
 */
UCLASS()
class NEONEDITOR_API UEditorValidator_SkeletalMesh : public UEditorValidator
{
	GENERATED_BODY()

public:
	UEditorValidator_SkeletalMesh();

protected:
	//~ Begin UEditorValidator Interface
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const override;
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
	//~ End UEditorValidator Interface

private:
	// 验证面数
	bool ValidatePolyCount(USkeletalMesh* SkeletalMesh, const FString& AssetPath);

	// 验证Nanite设置
	bool ValidateNaniteSettings(USkeletalMesh* SkeletalMesh, const FString& AssetPath);

	// 验证UV利用率
	bool ValidateUVUtilization(USkeletalMesh* SkeletalMesh, const FString& AssetPath);

	// 计算UV利用率
	float CalculateUVUtilization(USkeletalMesh* SkeletalMesh, int32 UVChannel);

	// 验证设置
	UPROPERTY()
	TObjectPtr<const USkeletalMeshValidationSettings> ValidationSettings;
};

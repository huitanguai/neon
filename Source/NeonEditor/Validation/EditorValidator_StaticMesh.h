// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "EditorValidator.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshValidationSettings.h"
#include "EditorValidator_StaticMesh.generated.h"

UCLASS()
class NEONEDITOR_API UEditorValidator_StaticMesh : public UEditorValidator
{
	GENERATED_BODY()

public:
	UEditorValidator_StaticMesh();

protected:
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const override;
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;

private:
	// 验证配置,声明然后在构造函数中赋初值
	UPROPERTY()
	TObjectPtr<const UStaticMeshValidationSettings> ValidationSettings;

	// 验证方法——1、三角面数；2、是否开启了Nanite设置；3、验证UV利用率
	bool ValidateTriangleCount(UStaticMesh* StaticMesh, const FString& AssetPath);
	bool ValidateNaniteSettings(UStaticMesh* StaticMesh, const FString& AssetPath);
	bool ValidateUVUtilization(UStaticMesh* StaticMesh, const FString& AssetPath);
	
	// 辅助函数：检查是否使用半透明材质
	static bool HasTranslucentMaterial(UStaticMesh* StaticMesh);
};
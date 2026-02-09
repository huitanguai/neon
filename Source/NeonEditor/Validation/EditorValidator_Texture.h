// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "EditorValidator.h"
#include "Engine/Texture2D.h"
#include "TextureValidationSettings.h"
#include "EditorValidator_Texture.generated.h"

UCLASS()
class NEONEDITOR_API UEditorValidator_Texture : public UEditorValidator
{
	GENERATED_BODY()

public:
	UEditorValidator_Texture();

protected:
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const override;
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;

private:
	// 验证配置，声明然后在构造函数中赋初值
	UPROPERTY()
	TObjectPtr<const UTextureValidationSettings> ValidationSettings;

	// 验证方法
	bool ValidateTextureStreaming(UTexture2D* Texture2D, const FString& AssetPath);
	bool ValidateVirtualTextureStreaming(UTexture2D* Texture2D, const FString& AssetPath);
	bool ValidatePowerOfTwo(UTexture2D* Texture2D, const FString& AssetPath);
	bool ValidateTextureSize(UTexture2D* Texture2D, const FString& AssetPath);
	bool ValidatePixelUtilization(UTexture2D* Texture2D, const FString& AssetPath);
};

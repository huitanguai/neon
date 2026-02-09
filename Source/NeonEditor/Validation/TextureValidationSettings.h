// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/TextureDefines.h"
#include "TextureValidationSettings.generated.h"

/**
 * 纹理验证配置类
 */
UCLASS(Config = EditorValidation, DefaultConfig, BlueprintType)
class NEONEDITOR_API UTextureValidationSettings : public UObject
{
	GENERATED_BODY()

public:
	UTextureValidationSettings();

	// ========== Texture Streaming 检查配置 ==========
	
	// 是否启用Texture Streaming检查
	UPROPERTY(Config, EditDefaultsOnly, Category = "Texture Streaming Validation")
	bool bEnableTextureStreamingCheck = true;

	// Texture Streaming排除的LOD Group（VAT、16Bit、UI等）
	UPROPERTY(Config, EditDefaultsOnly, Category = "Texture Streaming Validation",
		meta = (Bitmask, BitmaskEnum = "/Script/Engine.TextureGroup"))
	TArray<uint8> StreamingExcludedGroups;

	// Texture Streaming违规时的处理方式：true=报错，false=警告
	UPROPERTY(Config, EditDefaultsOnly, Category = "Texture Streaming Validation")
	bool bTextureStreamingAsError = true;

	// ========== Virtual Texture Streaming (SVT) 检查配置 ==========

	// 是否启用SVT检查
	UPROPERTY(Config, EditDefaultsOnly, Category = "Virtual Texture Streaming Validation")
	bool bEnableSVTCheck = true;

	UPROPERTY(Config, EditDefaultsOnly, Category = "Virtual Texture Streaming Validation")
	TArray<FString> WorldGroupCheckPath;
	
	// 需要开启SVT的LOD Group（主要是World Group）
	UPROPERTY(Config, EditDefaultsOnly, Category = "Virtual Texture Streaming Validation",
		meta = (Bitmask, BitmaskEnum = "/Script/Engine.TextureGroup"))
	TArray<uint8> SVTRequiredGroups;

	// SVT违规时的处理方式：true=报错，false=警告
	UPROPERTY(Config, EditDefaultsOnly, Category = "Virtual Texture Streaming Validation")
	bool bSVTAsError = true;

	// ========== 2的幂次检查配置 ==========

	// 是否启用2的幂次检查
	UPROPERTY(Config, EditDefaultsOnly, Category = "Power of Two Validation")
	bool bEnablePowerOfTwoCheck = true;

	// 2的幂次检查排除的LOD Group（UI、VAT、16Bit Data等）
	UPROPERTY(Config, EditDefaultsOnly, Category = "Power of Two Validation",
		meta = (Bitmask, BitmaskEnum = "/Script/Engine.TextureGroup"))
	TArray<uint8> PowerOfTwoExcludedGroups;

	// 2的幂次检查白名单路径（这些路径下的纹理跳过2次幂检查）
	UPROPERTY(Config, EditDefaultsOnly, Category = "Power of Two Validation",meta = (DisplayName = "Power of Two Whitelist Paths",ToolTip = "纹理路径白名单，这些路径下的纹理将跳过2次幂检查，支持通配符 * 和 ?"))
	TArray<FString> PowerOfTwoWhitelistPaths;

	// 2的幂次违规时的处理方式：true=报错，false=警告
	UPROPERTY(Config, EditDefaultsOnly, Category = "Power of Two Validation")
	bool bPowerOfTwoAsError = true;

	// ========== 4K规格检查配置 ==========

	// 是否启用4K规格检查
	UPROPERTY(Config, EditDefaultsOnly, Category = "Texture Size Validation")
	bool bEnableTextureSizeCheck = true;

	// 最大纹理宽度（默认4096）
	UPROPERTY(Config, EditDefaultsOnly, Category = "Texture Size Validation", meta = (ClampMin = "1"))
	int32 MaxTextureWidth = 4096;

	// 最大纹理高度（默认4096）
	UPROPERTY(Config, EditDefaultsOnly, Category = "Texture Size Validation", meta = (ClampMin = "1"))
	int32 MaxTextureHeight = 4096;

	// 超过4K规格时的处理方式：true=报错，false=警告
	UPROPERTY(Config, EditDefaultsOnly, Category = "Texture Size Validation")
	bool bTextureSizeAsError = false; // 默认警告

	// ========== 像素利用率检查配置 ==========

	// 是否启用像素利用率检查（默认开启）
	UPROPERTY(Config, EditDefaultsOnly, Category = "Pixel Utilization Validation")
	bool bEnablePixelUtilizationCheck = true;

	// 最小像素利用率阈值（默认5%）
	UPROPERTY(Config, EditDefaultsOnly, Category = "Pixel Utilization Validation",
		meta = (ClampMin = "0.01", ClampMax = "1.0", DisplayName = "Min Utilization Threshold"))
	float MinPixelUtilizationThreshold = 0.05f;

	// Alpha阈值，用于确定有效像素（默认0.01，即1%）
	UPROPERTY(Config, EditDefaultsOnly, Category = "Pixel Utilization Validation",
		meta = (ClampMin = "0.0", ClampMax = "1.0", DisplayName = "Alpha Threshold"))
	float PixelAlphaThreshold = 0.0f;

	// 像素利用率违规时的处理方式：true=报错，false=警告
	UPROPERTY(Config, EditDefaultsOnly, Category = "Pixel Utilization Validation")
	bool bPixelUtilizationAsError = false; // 默认警告

	/**公共接口*/

	// 检查纹理组是否在Streaming排除列表中
	bool IsTextureGroupExcludedFromStreaming(TextureGroup Group) const;

	// 检查纹理组是否需要开启SVT
	bool IsTextureGroupRequiredForSVT(TextureGroup Group) const;

	// 检查纹理组是否在2的幂次检查排除列表中
	bool IsTextureGroupExcludedFromPowerOfTwo(TextureGroup Group) const;

	// 检查资产路径是否在2的幂次检查白名单中
	bool IsAssetPathInPowerOfTwoWhitelist(const FString& AssetPath) const;

private:
	// 初始化默认配置
	void InitializeDefaultSettings();
};

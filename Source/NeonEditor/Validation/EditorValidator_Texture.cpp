// Copyright 2025-2026 LuoYiyan. All Rights Reserved.
#if WITH_EDITOR
#include "EditorValidator_Texture.h"
#include "DataValidationChangelist.h"
#include "Engine/Texture2D.h"
#include "Utilities/TextureValidationLibrary.h"
#include "EUBFunctionLibrary.h"
#include "GenericPlatform/GenericApplication.h"

UEditorValidator_Texture::UEditorValidator_Texture()
	: Super()
{
	ValidationSettings = GetDefault<UTextureValidationSettings>();
}

//重写函数CanValidateAsset_Implementation
bool UEditorValidator_Texture::CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const
{
	const bool bIsTexture2D = InAsset && InAsset->IsA<UTexture2D>();
	const bool bIsChangelist = Cast<UDataValidationChangelist>(InAsset) != nullptr;
	
	return Super::CanValidateAsset_Implementation(InAsset) && bIsTexture2D && !bIsChangelist;
}

//重写函数ValidateLoadedAsset_Implementation
EDataValidationResult UEditorValidator_Texture::ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context)
{
	UTexture2D* Texture2D = Cast<UTexture2D>(InAsset);
	if (!Texture2D)
	{
		this->AssetFails(InAsset, FText::FromString(TEXT("无法转换为Texture2D类型")));
		return GetValidationResult();
	}

	if (!ValidationSettings)
	{
		this->AssetFails(InAsset, FText::FromString(TEXT("无法获取纹理验证设置")));
		return GetValidationResult();
	}

	const FString AssetPath = InAssetData.PackageName.ToString();
	bool bAllChecksPassed = true;

	// 1. Texture Streaming检查
	if (ValidationSettings->bEnableTextureStreamingCheck)
	{
		if (!ValidateTextureStreaming(Texture2D, AssetPath))
		{
			bAllChecksPassed = false;
		}
	}

	// 2. Virtual Texture Streaming (SVT)检查
	if (ValidationSettings->bEnableSVTCheck)
	{
		if (!ValidateVirtualTextureStreaming(Texture2D, AssetPath))
		{
			bAllChecksPassed = false;
		}
	}

	// 3. 2的幂次检查
	if (ValidationSettings->bEnablePowerOfTwoCheck)
	{
		if (!ValidatePowerOfTwo(Texture2D, AssetPath))
		{
			bAllChecksPassed = false;
		}
	}

	// 4. 纹理尺寸检查
	if (ValidationSettings->bEnableTextureSizeCheck)
	{
		if (!ValidateTextureSize(Texture2D, AssetPath))
		{
			bAllChecksPassed = false;
		}
	}

	// 5. 像素利用率检查
	if (ValidationSettings->bEnablePixelUtilizationCheck)
	{
		if (!ValidatePixelUtilization(Texture2D, AssetPath))
		{
			bAllChecksPassed = false;
		}
	}

	if (bAllChecksPassed)
	{
		this->AssetPasses(InAsset);
	}

	return GetValidationResult();
}

bool UEditorValidator_Texture::ValidateTextureStreaming(UTexture2D* Texture2D, const FString& AssetPath)
{
	const TextureGroup LODGroup = UTextureValidationLibrary::GetTextureLODGroup(Texture2D);
	
	// 检查是否在排除列表中
	if (ValidationSettings->IsTextureGroupExcludedFromStreaming(LODGroup))
	{
		return true; // 排除的Group不需要检查
	}

	// 检查是否开启了Texture Streaming
	if (!UTextureValidationLibrary::IsTextureStreamingEnabled(Texture2D))
	{
		const FString GroupName = UTextureValidationLibrary::TextureGroupToString(LODGroup);
		const FString ErrorMessage = FString::Printf(
			TEXT("纹理未开启Texture Streaming：%s (Group: %s)"),
			*AssetPath,
			*GroupName
		);

		if (ValidationSettings->bTextureStreamingAsError)
		{
			this->AssetFails(Texture2D, FText::FromString(ErrorMessage));
			return false;
		}
		else
		{
			this->AssetWarning(Texture2D, FText::FromString(ErrorMessage));
		}
	}

	return true;
}

bool UEditorValidator_Texture::ValidateVirtualTextureStreaming(UTexture2D* Texture2D, const FString& AssetPath)
{
	const TextureGroup LODGroup = UTextureValidationLibrary::GetTextureLODGroup(Texture2D);
	
	// 检查是否需要开启SVT
	if (!ValidationSettings->IsTextureGroupRequiredForSVT(LODGroup))
	{
		return true; // 不需要开启SVT的Group跳过检查
	}

	bool bInWorldGroupPath = false;
	for (const FString &CheckPath: ValidationSettings->WorldGroupCheckPath)
	{
		if (AssetPath.MatchesWildcard(CheckPath))
		{
			bInWorldGroupPath = true;
			break;
		}
	}
	if (!bInWorldGroupPath)
	{
		return true;
	}

	// 检查是否开启了Virtual Texture Streaming
	if (!UTextureValidationLibrary::IsVirtualTextureStreamingEnabled(Texture2D))
	{
		const FString GroupName = UTextureValidationLibrary::TextureGroupToString(LODGroup);
		const FString ErrorMessage = FString::Printf(
			TEXT("World Group纹理未开启Virtual Texture Streaming：%s (Group: %s)"),
			*AssetPath,
			*GroupName
		);

		if (ValidationSettings->bSVTAsError)
		{
			this->AssetFails(Texture2D, FText::FromString(ErrorMessage));
			return false;
		}
		else
		{
			this->AssetWarning(Texture2D, FText::FromString(ErrorMessage));
		}
	}

	return true;
}

bool UEditorValidator_Texture::ValidatePowerOfTwo(UTexture2D* Texture2D, const FString& AssetPath)
{
	const TextureGroup LODGroup = UTextureValidationLibrary::GetTextureLODGroup(Texture2D);

	// 检查是否在排除列表中
	if (ValidationSettings->IsTextureGroupExcludedFromPowerOfTwo(LODGroup))
	{
		return true; // 排除的Group不需要检查
	}

	// 检查是否在白名单路径中
	if (ValidationSettings->IsAssetPathInPowerOfTwoWhitelist(AssetPath))
	{
		return true; // 白名单路径跳过2次幂检查
	}

	// 检查是否符合2的幂次
	if (!UTextureValidationLibrary::IsPowerOfTwo(Texture2D))
	{
		const FString GroupName = UTextureValidationLibrary::TextureGroupToString(LODGroup);
		const FString ErrorMessage = FString::Printf(
			TEXT("纹理尺寸不符合2的幂次要求：%s (%dx%d, Group: %s)"),
			*AssetPath,
			Texture2D->GetSizeX(),
			Texture2D->GetSizeY(),
			*GroupName
		);

		if (ValidationSettings->bPowerOfTwoAsError)
		{
			this->AssetFails(Texture2D, FText::FromString(ErrorMessage));
			return false;
		}
		else
		{
			this->AssetWarning(Texture2D, FText::FromString(ErrorMessage));
		}
	}

	return true;
}

bool UEditorValidator_Texture::ValidateTextureSize(UTexture2D* Texture2D, const FString& AssetPath)
{
	// 检查是否超过最大尺寸限制
	if (UTextureValidationLibrary::IsTextureSizeExceeded(Texture2D, 
		ValidationSettings->MaxTextureWidth, ValidationSettings->MaxTextureHeight))
	{
		const FString ErrorMessage = FString::Printf(
			TEXT("纹理尺寸超过%dx%d限制：%s (%dx%d)"),
			ValidationSettings->MaxTextureWidth,
			ValidationSettings->MaxTextureHeight,
			*AssetPath,
			Texture2D->GetSizeX(),
			Texture2D->GetSizeY()
		);

		if (ValidationSettings->bTextureSizeAsError)
		{
			this->AssetFails(Texture2D, FText::FromString(ErrorMessage));
			return false;
		}
		else
		{
			this->AssetWarning(Texture2D, FText::FromString(ErrorMessage));
		}
	}

	return true;
}

bool UEditorValidator_Texture::ValidatePixelUtilization(UTexture2D* Texture2D, const FString& AssetPath)
{
	// 检查纹理像素利用率
	float ActualUtilization = 0.0f;
	FIntRect BoundingBox;
	
	const bool bPassesUtilizationCheck = UTextureValidationLibrary::CheckPixelUtilization(
		Texture2D, 
		ValidationSettings->MinPixelUtilizationThreshold,
		ValidationSettings->PixelAlphaThreshold,
		ActualUtilization,
		BoundingBox
	);

	if (!bPassesUtilizationCheck)
	{
		const FString ErrorMessage = FString::Printf(
			TEXT("纹理像素利用率过低：%s (实际: %.1f%%, 要求: %.1f%%, 包围盒: %dx%d)"),
			*AssetPath,
			ActualUtilization * 100.0f,
			ValidationSettings->MinPixelUtilizationThreshold * 100.0f,
			BoundingBox.Max.X - BoundingBox.Min.X + 1,
			BoundingBox.Max.Y - BoundingBox.Min.Y + 1
		);

		if (ValidationSettings->bPixelUtilizationAsError)
		{
			this->AssetFails(Texture2D, FText::FromString(ErrorMessage));
			return false;
		}
		else
		{
			this->AssetWarning(Texture2D, FText::FromString(ErrorMessage));
		}
	}

	return true;
}

#endif
// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#include "Validation/TextureValidationSettings.h"

UTextureValidationSettings::UTextureValidationSettings()
{
	InitializeDefaultSettings();
}

void UTextureValidationSettings::InitializeDefaultSettings()
{
	
}

bool UTextureValidationSettings::IsTextureGroupExcludedFromStreaming(TextureGroup Group) const
{
	const uint8 GroupValue = static_cast<uint8>(Group);
	return StreamingExcludedGroups.Contains(GroupValue);
}

bool UTextureValidationSettings::IsTextureGroupRequiredForSVT(TextureGroup Group) const
{
	const uint8 GroupValue = static_cast<uint8>(Group);
	return SVTRequiredGroups.Contains(GroupValue);
}

bool UTextureValidationSettings::IsTextureGroupExcludedFromPowerOfTwo(TextureGroup Group) const
{
	const uint8 GroupValue = static_cast<uint8>(Group);
	return PowerOfTwoExcludedGroups.Contains(GroupValue);
}

bool UTextureValidationSettings::IsAssetPathInPowerOfTwoWhitelist(const FString& AssetPath) const
{
	// 检查资产路径是否匹配任何白名单路径
	for (const FString& WhitelistPath : PowerOfTwoWhitelistPaths)
	{
		if (AssetPath.MatchesWildcard(WhitelistPath))
		{
			return true;
		}
	}
	return false;
}

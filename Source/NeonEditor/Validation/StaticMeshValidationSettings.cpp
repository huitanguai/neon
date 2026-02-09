// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#include "StaticMeshValidationSettings.h"

UStaticMeshValidationSettings::UStaticMeshValidationSettings()
{
	InitializeDefaultSettings();
}

void UStaticMeshValidationSettings::InitializeDefaultSettings()
{
	// 所有配置项都已在头文件默认值或配置文件中定义
	// 无需在构造函数中设置任何默认值
}

const FMeshTriangleRule* UStaticMeshValidationSettings::FindTriangleRuleForPath(const FString& AssetPath) const
{
	for (const FMeshTriangleRule& Rule : TriangleRules)
	{
		if (!Rule.bEnabled)
			continue;

		for (const FString& Pattern : Rule.PathPatterns)
		{
			if (AssetPath.MatchesWildcard(Pattern))
			{
				return &Rule;
			}
		}
	}
	return nullptr;
}

bool UStaticMeshValidationSettings::IsPathInNaniteException(const FString& AssetPath) const
{
	for (const FString& ExceptionPath : NaniteExceptionPaths)
	{
		if (AssetPath.MatchesWildcard(ExceptionPath))
		{
			return true;
		}
	}
	return false;
}

bool UStaticMeshValidationSettings::IsVATMesh(const FString& AssetName) const
{
	for (const FString& Keyword : VATKeywords)
	{
		if (AssetName.Contains(Keyword, ESearchCase::IgnoreCase))
		{
			return true;
		}
	}
	return false;
}

TArray<int32> UStaticMeshValidationSettings::GetUVChannelsToCheck() const
{
	TArray<int32> ChannelsToCheck;
	
	if (bCheckUVChannel0) ChannelsToCheck.Add(0);
	if (bCheckUVChannel1) ChannelsToCheck.Add(1);
	if (bCheckUVChannel2) ChannelsToCheck.Add(2);
	if (bCheckUVChannel3) ChannelsToCheck.Add(3);
	
	return ChannelsToCheck;
}

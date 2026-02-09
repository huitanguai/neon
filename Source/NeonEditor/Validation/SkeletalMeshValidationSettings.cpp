// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#include "Validation/SkeletalMeshValidationSettings.h"

USkeletalMeshValidationSettings::USkeletalMeshValidationSettings()
{
	// 配置从DefaultEditorValidation.ini加载，不需要代码初始化
}

int32 USkeletalMeshValidationSettings::GetMaxTriangleCountForPath(const FString& AssetPath) const
{
	// 遍历规则，返回第一个匹配的规则的面数限制
	for (const FSkeletalMeshPolyCountRule& Rule : PolyCountRules)
	{
		if (AssetPath.MatchesWildcard(Rule.PathPattern))
		{
			return Rule.MaxTriangleCount;
		}
	}

	// 如果没有匹配的规则，返回默认值
	return 50000;
}

TArray<int32> USkeletalMeshValidationSettings::GetUVChannelsToCheck() const
{
	TArray<int32> Channels;
	if (bCheckUVChannel0) Channels.Add(0);
	if (bCheckUVChannel1) Channels.Add(1);
	if (bCheckUVChannel2) Channels.Add(2);
	if (bCheckUVChannel3) Channels.Add(3);
	return Channels;
}

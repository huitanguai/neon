// Copyright 2025-2026 LuoYiyan . All Rights Reserved.

#include "Tools/AudioConfigSheet/AudioConfigDataAsset.h"
#include <angelscript.h>


TSoftClassPtr<UAnimNotify> UAudioConfigDataAsset::GetAnimNotifyClassByAnimationName(const FString& AnimationName) const
{
	int32 UnderscoreIndex = AnimationName.Find(TEXT("_"));
	if (UnderscoreIndex != INDEX_NONE && UnderscoreIndex >= 0)
	{
		FString Prefix = AnimationName.Left(UnderscoreIndex);
		if (!Prefix.IsEmpty())
		{
			for (const FMonsterAudioMapping& Mapping : MonsterAudioMappings)
			{
				if (Mapping.MonsterPrefix.Equals(Prefix, ESearchCase::IgnoreCase))
				{
					return Mapping.AnimNotifyClass;
				}
			}
		}
		return nullptr;
	}
	return nullptr;
	
}





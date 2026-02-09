// Fill out your copyright notice in the Description page of Project Settings.

#include "MontageAutoSlotDataAsset.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/Skeleton.h"

UMontageAutoSlotDataAsset::UMontageAutoSlotDataAsset()
{
	DefaultSlotName = FName("FullBodySlot");

	// 全身动画插槽
	SlotKeywordMappings.Add(FName("FullBodySlot"), FSlotKeywordsConfig({
		// FName("Death"), FName("Skill"), FName("Ultimate"),
		// FName("Dash"), FName("Roll"), FName("Attack"),
		// FName("HitMiddle"), FName("HitHeavy"), FName("Respawn")
	}));

	// 下半身移动插槽
	SlotKeywordMappings.Add(FName("LowerBodySlot"), FSlotKeywordsConfig({
		// FName("Idle"), FName("Walk"), FName("Run"), FName("Sprint"),
		// FName("Start"), FName("Stop"), FName("Jump"), FName("Land")
	}));
	
	// 转换动画插槽
	SlotKeywordMappings.Add(FName("LocomotionTransitionSlot"), FSlotKeywordsConfig({
		// FName("Transition"), FName("GaitTransition")
	}));

	// 上半身动画插槽
	SlotKeywordMappings.Add(FName("UpperBodySlot"), FSlotKeywordsConfig({
		FName("Reload")
		// , FName("Interaction"), FName("Heal")
	}));

	// 开火动画插槽 (叠加)
	SlotKeywordMappings.Add(FName("UpperPre1AdditiveSlot"), FSlotKeywordsConfig({
		// FName("Fire"), FName("Aim")
	}));

	// 受击动画插槽 (叠加)
	SlotKeywordMappings.Add(FName("UpperPost1AdditiveSlot"), FSlotKeywordsConfig({
		// FName("Hit"), FName("Stagger")
	}));

	// 部位专用插槽
	SlotKeywordMappings.Add(FName("NeckSlot"), FSlotKeywordsConfig({
		// FName("HitNeck"), FName("NeckHit")
	}));

	SlotKeywordMappings.Add(FName("LeftHandSlot"), FSlotKeywordsConfig({
		// FName("LeftHand"), FName("LeftSkill")
	}));

	SlotKeywordMappings.Add(FName("RightHandSlot"), FSlotKeywordsConfig({
		// FName("RightHand"), FName("RightSkill")
	}));
}

FName UMontageAutoSlotDataAsset::GetSlotNameByNaming(const FString& MontageName) const
{
	TArray<FString> MontageTokens;
	MontageName.ParseIntoArray(MontageTokens, TEXT("_"), true);

	for (const auto& SlotMapping : SlotKeywordMappings)
	{
		const FName& SlotName = SlotMapping.Key;
		const FSlotKeywordsConfig& KeywordsConfig = SlotMapping.Value;

		for (const FName& Keyword : KeywordsConfig.Keywords)
		{
			FString KeywordStr = Keyword.ToString();

			// 检查单词匹配
			for (const FString& Token : MontageTokens)
			{
				if (Token.Equals(KeywordStr, ESearchCase::IgnoreCase))
				{
					return SlotName;
				}
			}

			// 检查组合词匹配
			if (KeywordStr.Contains(TEXT("_")))
			{
				TArray<FString> KeywordTokens;
				KeywordStr.ParseIntoArray(KeywordTokens, TEXT("_"), true);

				bool bAllTokensMatch = true;
				for (const FString& KeywordToken : KeywordTokens)
				{
					bool bTokenFound = false;
					for (const FString& MontageToken : MontageTokens)
					{
						if (MontageToken.Equals(KeywordToken, ESearchCase::IgnoreCase))
						{
							bTokenFound = true;
							break;
						}
					}
					if (!bTokenFound)
					{
						bAllTokensMatch = false;
						break;
					}
				}

				if (bAllTokensMatch)
				{
					return SlotName;
				}
			}
		}
	}

	return DefaultSlotName;
}

FName UMontageAutoSlotDataAsset::GetValidatedSlotName(const FString& MontageName, USkeleton* Skeleton) const
{
	if (!Skeleton)
	{
		return GetSlotNameByNaming(MontageName);
	}

	FName ProposedSlotName = GetSlotNameByNaming(MontageName);

	if (DoesSkeletonHaveSlot(Skeleton, ProposedSlotName))
	{
		return ProposedSlotName;
	}

	// 使用骨架中的第一个可用插槽作为保底
	const TArray<FAnimSlotGroup>& SlotGroups = Skeleton->GetSlotGroups();
	if (SlotGroups.Num() > 0)
	{
		return SlotGroups[0].GroupName;
	}

	return NAME_None;
}

bool UMontageAutoSlotDataAsset::DoesSkeletonHaveSlot(USkeleton* Skeleton, const FName& SlotName) const
{
	if (!Skeleton || SlotName == NAME_None)
	{
		return false;
	}

	const TArray<FAnimSlotGroup>& SlotGroups = Skeleton->GetSlotGroups();
	for (const FAnimSlotGroup& SlotGroup : SlotGroups)
	{
		for (const FName& GroupSlotName : SlotGroup.SlotNames)
		{
			if (GroupSlotName == SlotName)
			{
				return true;
			}
		}
	}

	return false;
}
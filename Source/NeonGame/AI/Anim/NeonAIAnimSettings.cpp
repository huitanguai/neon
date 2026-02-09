#include "NeonAIAnimSettings.h"
#include "GameplayTagsManager.h"

const FGameplayTag& UNeonAIAnimSettings::GetGaitTagWalk()
{
	const UNeonAIAnimSettings* Settings = Get();
	if (nullptr == Settings)
	{
		return FGameplayTag::EmptyTag;
	}
	return Settings->GaitTag_Walk;
}

const FGameplayTag& UNeonAIAnimSettings::GetGaitTagRun()
{
	const UNeonAIAnimSettings* Setting = Get();
	if (nullptr == Setting)
	{
		return FGameplayTag::EmptyTag;
	}
	return Setting->GaitTag_Run;
}

const FGameplayTag& UNeonAIAnimSettings::GetGaitTagSprint()
{
	const UNeonAIAnimSettings* Settings = Get();
	if (nullptr == Settings)
	{
		return FGameplayTag::EmptyTag;
	}
	return Settings->GaitTag_Sprint;
}

const FGameplayTag& UNeonAIAnimSettings::GetStanceTagRelax1()
{
	const UNeonAIAnimSettings* Settings = Get();
	if (nullptr == Settings)
	{
		return FGameplayTag::EmptyTag;
	}
	return Settings->StanceTag_Relax1;
}

const FGameplayTag& UNeonAIAnimSettings::GetStanceTagRelax2()
{
	const UNeonAIAnimSettings* Settings = Get();
	if (nullptr == Settings)
	{
		return FGameplayTag::EmptyTag;
	}
	return Settings->StanceTag_Relax2;
}

const FGameplayTag& UNeonAIAnimSettings::GetStanceTagRelax3()
{
	const UNeonAIAnimSettings* Settings = Get();
	if (nullptr == Settings)
	{
		return FGameplayTag::EmptyTag;
	}
	return Settings->StanceTag_Relax3;
}

const FGameplayTag& UNeonAIAnimSettings::GetStanceTagCombat1()
{
	const UNeonAIAnimSettings* Settings = Get();
	if (nullptr == Settings)
	{
		return FGameplayTag::EmptyTag;
	}
	return Settings->StanceTag_Combat1;
}

const FGameplayTag& UNeonAIAnimSettings::GetStanceTagCombat2()
{
	const UNeonAIAnimSettings* Settings = Get();
	if (nullptr == Settings)
	{
		return FGameplayTag::EmptyTag;
	}
	return Settings->StanceTag_Combat2;
}

const FGameplayTag& UNeonAIAnimSettings::GetStanceTagCombat3()
{
	const UNeonAIAnimSettings* Settings = Get();
	if (nullptr == Settings)
	{
		return FGameplayTag::EmptyTag;
	}
	return Settings->StanceTag_Combat3;
}

const FGameplayTag& UNeonAIAnimSettings::GetStanceTagInjured1()
{
	const UNeonAIAnimSettings* Settings = Get();
	if (nullptr == Settings)
	{
		return FGameplayTag::EmptyTag;
	}
	return Settings->StanceTag_Injured1;
}

const FGameplayTag& UNeonAIAnimSettings::GetStanceTagInjured2()
{
	const UNeonAIAnimSettings* Settings = Get();
	if (nullptr == Settings)
	{
		return FGameplayTag::EmptyTag;
	}
	return Settings->StanceTag_Injured2;
}

const FGameplayTag& UNeonAIAnimSettings::GetStanceTagInjured3()
{
	const UNeonAIAnimSettings* Settings = Get();
	if (nullptr == Settings)
	{
		return FGameplayTag::EmptyTag;
	}
	return Settings->StanceTag_Injured3;
}

// 获取旋转模式标签
const FGameplayTag& UNeonAIAnimSettings::GetRotationModeTagTargeted()
{
	const UNeonAIAnimSettings* Settings = Get();
	if (nullptr == Settings)
	{
		return FGameplayTag::EmptyTag;
	}
	return Settings->RotationModeTag_Targeted;
}

const FGameplayTag& UNeonAIAnimSettings::GetRotationModeTagPivotal()
{
	const UNeonAIAnimSettings* Settings = Get();
	if (nullptr == Settings)
	{
		return FGameplayTag::EmptyTag;
	}
	return Settings->RotationModeTag_Pivotal;
}

#if WITH_EDITOR
// 根据Leaf名称查找对应的Tag
FGameplayTag FindTagByLeafName(const TArray<FGameplayTag>& TagArray, const FString& LeafName)
{
	for (const FGameplayTag& Tag : TagArray)
	{
		if (Tag.GetTagLeafName() == LeafName)
		{
			return Tag;
		}
	}
	return FGameplayTag::EmptyTag;
}

// 获取所有姿态和步态的组合
TArray<FString> UNeonAIAnimSettings::GetAllStanceGaitCombinations()
{
	TArray<FString> Combinations;
	
	const UNeonAIAnimSettings* Settings = Get();
	if (nullptr == Settings)
	{
		return Combinations;
	}
	
	// 收集所有姿态标签（包含多个Relax/Combat变体）
	TArray<FGameplayTag> StanceTags;
	StanceTags.Add(Settings->StanceTag_Relax1);
	StanceTags.Add(Settings->StanceTag_Relax2);
	StanceTags.Add(Settings->StanceTag_Relax3);
	StanceTags.Add(Settings->StanceTag_Combat1);
	StanceTags.Add(Settings->StanceTag_Combat2);
	StanceTags.Add(Settings->StanceTag_Combat3);
	StanceTags.Add(Settings->StanceTag_Injured1);
	StanceTags.Add(Settings->StanceTag_Injured2);
	StanceTags.Add(Settings->StanceTag_Injured3);
	//StanceTags.Add(Settings->StanceTag_Injured4);
	
	// 收集所有步态标签
	TArray<FGameplayTag> GaitTags;
	GaitTags.Add(Settings->GaitTag_Walk);
	GaitTags.Add(Settings->GaitTag_Run);
	GaitTags.Add(Settings->GaitTag_Sprint);
	
	// 生成所有组合
	for (const FGameplayTag& StanceTag : StanceTags)
	{
		if (!StanceTag.IsValid())
			continue;
			
		FString StanceLeafName = StanceTag.GetTagLeafName().ToString();
		if (StanceLeafName.IsEmpty())
			continue;
			
		for (const FGameplayTag& GaitTag : GaitTags)
		{
			if (!GaitTag.IsValid())
				continue;
				
			FString GaitLeafName = GaitTag.GetTagLeafName().ToString();
			if (GaitLeafName.IsEmpty())
				continue;
				
			FString Combination = FString::Printf(TEXT("%s.%s"), *StanceLeafName, *GaitLeafName);
			Combinations.Add(Combination);
		}
	}
	
	return Combinations;
}

// 解析组合字符串为两个Tag
bool UNeonAIAnimSettings::ParseStanceGaitCombination(const FString& Combination, FGameplayTag& OutStanceTag, FGameplayTag& OutGaitTag)
{
	OutStanceTag = FGameplayTag::EmptyTag;
	OutGaitTag = FGameplayTag::EmptyTag;
	
	if (Combination.IsEmpty())
	{
		return false;
	}
	
	// 分割组合字符串
	TArray<FString> Parts;
	Combination.ParseIntoArray(Parts, TEXT("."), true);
	
	if (Parts.Num() != 2)
	{
		return false;
	}
	
	const UNeonAIAnimSettings* Settings = Get();
	if (nullptr == Settings)
	{
		return false;
	}
	
	// 收集所有姿态标签（包含多个Relax/Combat变体）
	TArray<FGameplayTag> StanceTags;
	StanceTags.Add(Settings->StanceTag_Relax1);
	StanceTags.Add(Settings->StanceTag_Relax2);
	StanceTags.Add(Settings->StanceTag_Relax3);
	StanceTags.Add(Settings->StanceTag_Combat1);
	StanceTags.Add(Settings->StanceTag_Combat2);
	StanceTags.Add(Settings->StanceTag_Combat3);
	StanceTags.Add(Settings->StanceTag_Injured1);
	StanceTags.Add(Settings->StanceTag_Injured2);
	StanceTags.Add(Settings->StanceTag_Injured3);
	//StanceTags.Add(Settings->StanceTag_Injured4);
	
	// 收集所有步态标签
	TArray<FGameplayTag> GaitTags;
	GaitTags.Add(Settings->GaitTag_Walk);
	GaitTags.Add(Settings->GaitTag_Run);
	GaitTags.Add(Settings->GaitTag_Sprint);
	
	// 查找对应的Tag
	OutStanceTag = FindTagByLeafName(StanceTags, Parts[0]);
	OutGaitTag = FindTagByLeafName(GaitTags, Parts[1]);
	
	return OutStanceTag.IsValid() && OutGaitTag.IsValid();
}

// 创建组合字符串
FString UNeonAIAnimSettings::CreateStanceGaitCombination(const FGameplayTag& StanceTag, const FGameplayTag& GaitTag)
{
	if (!StanceTag.IsValid() || !GaitTag.IsValid())
	{
		return FString();
	}
	
	FString StanceLeafName = StanceTag.GetTagLeafName().ToString();
	FString GaitLeafName = GaitTag.GetTagLeafName().ToString();
	
	if (StanceLeafName.IsEmpty() || GaitLeafName.IsEmpty())
	{
		return FString();
	}
	
	return FString::Printf(TEXT("%s.%s"), *StanceLeafName, *GaitLeafName);
}
#endif

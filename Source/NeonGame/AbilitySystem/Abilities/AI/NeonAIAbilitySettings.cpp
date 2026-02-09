#include "NeonAIAbilitySettings.h"

namespace NeonAIAbilityTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_ActivateFail_Priority, "Ability.AI.ActivateFail.Priority", "Ability failed to activate because of priority");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_ActivateFail_TargetCheck, "Ability.AI.ActivateFail.TargetCheck", "Ability failed to activate because of target check");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_ActivateFail_MontageSlotCheck, "Ability.AI.ActivateFail.MontageSlotCheck", "Ability failed to activate because of montage slot check");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_ActivateFail_MontageChoose, "Ability.AI.ActivateFail.MontageChoose", "Ability failed to activate because of montage choose");
}

ENeonAIAbilityPriorityType UNeonAIAbilitySettings::GetCurrentAbilityPriority(const FGameplayTagContainer& InAbilityDefaultTag)
{
	const UNeonAIAbilitySettings* GlobalSettings = GetDefault<UNeonAIAbilitySettings>();
	if (nullptr == GlobalSettings)
	{
		return ENeonAIAbilityPriorityType::MAX;
	}

	const TArray<FGameplayTag> AbilityTags =  InAbilityDefaultTag.GetGameplayTagArray();
	for (const FGameplayTag& Tag : AbilityTags)
	{
		if (GlobalSettings->AbilityPriorityTagSettings.Contains(Tag))
		{
			return GlobalSettings->AbilityPriorityTagSettings[Tag];
		}
	}
	
	TArray<ENeonAIAbilityPriorityType>	OutTypes;
	GlobalSettings->AbilityPriorityTagCommonSettings.GenerateKeyArray(OutTypes);
	TArray<FGameplayTagContainer>		OutContains;
	GlobalSettings->AbilityPriorityTagCommonSettings.GenerateValueArray(OutContains);

	for (const FGameplayTag& Tag : AbilityTags)
	{
		for (int32 i = 0; i < OutContains.Num(); i++)
		{
			if (OutContains[i].HasTagExact(Tag))
			{
				return OutTypes[i];
			}
		}
	}
	return ENeonAIAbilityPriorityType::MAX;

}

ENeonAIAbilityPriorityRule UNeonAIAbilitySettings::GetAbilityPriorityRuleBetweenAbilities(const FGameplayTagContainer& InCurAbilityDefaultTag, const FGameplayTagContainer& InNextAbilityDefaultTag)
{
	const UNeonAIAbilitySettings* GlobalSettings = GetDefault<UNeonAIAbilitySettings>();
	if (nullptr == GlobalSettings)
	{
		return ENeonAIAbilityPriorityRule::Interupt;
	}

	if (InCurAbilityDefaultTag.IsEmpty())
	{
		return ENeonAIAbilityPriorityRule::Interupt;
	}

	
	const ENeonAIAbilityPriorityType Type1 = UNeonAIAbilitySettings::GetCurrentAbilityPriority(InCurAbilityDefaultTag);
	
	if (GlobalSettings->AbilityPriorityCommonRules.Contains(Type1))
	{
		const ENeonAIAbilityPriorityType Type2 = UNeonAIAbilitySettings::GetCurrentAbilityPriority(InNextAbilityDefaultTag);
		if (GlobalSettings->AbilityPriorityCommonRules[Type1].AIAbilityPriorityMap.Contains(Type2))
		{
			return GlobalSettings->AbilityPriorityCommonRules[Type1].AIAbilityPriorityMap[Type2];
		}
	}

	return ENeonAIAbilityPriorityRule::Interupt;
}

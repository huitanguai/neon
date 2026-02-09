#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"
#include "AI/NeonAISettings.h"
#include "NeonAIAbilitySettings.generated.h"

namespace  NeonAIAbilityTags
{
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_ActivateFail_Priority);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_ActivateFail_TargetCheck);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_ActivateFail_MontageSlotCheck);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_ActivateFail_MontageChoose);
}

UENUM(BlueprintType)
enum class ENeonAIAbilityPriorityRule : uint8
{
	Interupt	UMETA(DisplayName = "打断",		ToolTip = "后发的技能会让正在进行的技能结束"),
	Blocked		UMETA(DisplayName = "被阻塞",	ToolTip = "后发的技能会释放失败,正在进行的技能正常进行。"),
	Waiting		UMETA(DisplayName = "进等待",	ToolTip = "后发的技能进入等待池, 等正在进行的技能结束后再进行, 等待池只有一个位置, 后来的技能会替代掉先进入等待池的技能")
};

UENUM(BlueprintType)
enum class ENeonAIAbilityPriorityType : uint8
{
	PassiveLevel1	UMETA(DisplayName = "一级被动技能"),
	PassiveLevel2	UMETA(DisplayName = "二级被动技能"),
	PassiveLevel3	UMETA(DisplayName = "三级被动技能"),
	ActiveLevel1	UMETA(DisplayName = "一级主动技能"),
	ActiveLevel2	UMETA(DisplayName = "二级主动技能"),
	ActiveLevel3	UMETA(DisplayName = "三级主动技能"),
	MAX				UMETA(Hidden)//如果没有配置优先级关系，就不走技能缓冲池逻辑
};

USTRUCT(BlueprintType, Blueprintable)
struct FNeonAIAbilityPrioritySettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere,BlueprintReadWrite, Category = AbilityPriority)
	TMap<ENeonAIAbilityPriorityType, ENeonAIAbilityPriorityRule> AIAbilityPriorityMap;

};

UCLASS(DisplayName = AbilitySettings)
class UNeonAIAbilitySettings : public UNeonAIModuleSettings
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	static const UNeonAIAbilitySettings* Get()
	{
		return GetDefault<UNeonAIAbilitySettings>();
	}

	UPROPERTY(EditAnywhere, config, Category = Anim)
	TArray<FName> CommonAnimationSlotNames;

	UPROPERTY(EditAnywhere, config, Category = Ability)
	FGameplayTag KillSelfAbilityTriggerTag;

	UPROPERTY(EditAnywhere, config, Category = AbilityPriority, meta = (ToolTip = "当释放技能时，会进行判断，查询对应的优先级规则。第一层对应的是要释放的技能的优先级"))
	TMap<ENeonAIAbilityPriorityType, FNeonAIAbilityPrioritySettings>	AbilityPriorityCommonRules;
	 

	UPROPERTY(EditAnywhere, config, Category = AbilityPriority, meta = (ToolTip = "通用配置，如果没有在AbilityConfig中配置特殊的对应关系，则根据tag选择优先级类型。"))
	TMap<ENeonAIAbilityPriorityType, FGameplayTagContainer>				AbilityPriorityTagCommonSettings;

	UPROPERTY(EditAnywhere, config, Category = AbilityPriority, meta = (ToolTip = "特殊配置，如果技能配置了这个tag，将忽略通用配置的对应关系。"))
	TMap<FGameplayTag,ENeonAIAbilityPriorityType>						AbilityPriorityTagSettings;

	// 等待池技能重试次数（0 表示只在当前技能结束时尝试一次，不再重试）
	UPROPERTY(EditAnywhere, config, Category = AbilityPriority, meta = (ClampMin = "0"))
	int32 AbilityPriorityWaitingRetryCount = 1;
	
	UPROPERTY(EditAnywhere, Category="Event", config)
	FGameplayTagContainer InjuredEventTags;

	UPROPERTY(EditAnywhere, Category="Event", config)
	FGameplayTagContainer AttackHitEventTags;

	UPROPERTY(EditAnywhere, Category="Event", config)
	FGameplayTagContainer AttackStartEventTags;
	
	UFUNCTION(BlueprintPure, Category = AbilityPriority)
	static ENeonAIAbilityPriorityType GetCurrentAbilityPriority(const FGameplayTagContainer& InAbilityDefaultTag);

	UFUNCTION(BlueprintPure, Category = AbilityPriority)
	static ENeonAIAbilityPriorityRule GetAbilityPriorityRuleBetweenAbilities(const FGameplayTagContainer& InCurAbilityDefaultTag, const FGameplayTagContainer& InNextAbilityDefaultTag);
private:

	UFUNCTION()
	static TArray<FString> GetCommonAnimationSlotOptions()
	{
		TArray<FString> AnimationSlotNames;

		for (const FName& SlotName : UNeonAIAbilitySettings::Get()->CommonAnimationSlotNames)
		{
			if (SlotName != NAME_None)
			{
				AnimationSlotNames.Add(SlotName.ToString());
			}
		}
		return AnimationSlotNames;
	}
};

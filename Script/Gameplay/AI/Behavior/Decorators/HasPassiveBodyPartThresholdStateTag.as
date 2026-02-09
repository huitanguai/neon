// 行为树装饰器：检测 ASC 是否拥有「部位血量阈值被动」触发后添加的状态Tag。
// 用法：把本 Decorator 挂到需要条件判断的节点上，并在细节面板里把 StateTagToCheck 设置为
//      UNeonGameplayAbility_PassiveBodyPartThreshold 中配置的 StateTagToAdd。
UCLASS(meta = (DisplayName = "是否拥有部位阈值被动状态Tag", Category = "NeonAI|Ability"))
class UNeonAIBTDecorator_HasPassiveBodyPartThresholdStateTag : UNeonBTDecorator_BlueprintBase
{
    // 需要检测的状态 Tag（对应 UNeonGameplayAbility_PassiveBodyPartThreshold::StateTagToAdd）
    UPROPERTY(EditAnywhere, Category = "Config", meta = (Categories = "GameplayTag"))
    FGameplayTag StateTagToCheck;

    default NodeName = "是否拥有部位阈值被动状态Tag";

    UFUNCTION(BlueprintOverride)
    bool PerformConditionCheckAI(AAIController OwnerController, APawn ControlledPawn)
    {
        bool bHasTag = NeonAbilitySystem::HasMatchingTags(ControlledPawn, StateTagToCheck);

        if (!IsValid(ControlledPawn))
        {
            return false;
        }

        if (!StateTagToCheck.IsValid())
        {
            return false;
        }

        // 这里使用已暴露给蓝图/AS 的函数库封装（UNeonAbilitySystemBlueprintLibrary -> NeonAbilitySystem）。
        // 约定：StateTagToAdd 是加到 Owner 的 ASC 上（AddLooseGameplayTag），因此检查 ControlledPawn 即可。
        return bHasTag;
    }
}


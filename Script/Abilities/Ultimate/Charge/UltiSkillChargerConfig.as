
// 单条完整的充能规则条目，策划将在一个列表中编辑这个
USTRUCT()
struct FChargeRuleEntry
{
    /** 规则适用品质, 金色or银色 */
    UPROPERTY(EditAnywhere, Category="Rule Condition")
    EItemQuality Quality;

    /**
     * 规则适用技能ID。
     * 建议使用0作为“任意技能”的默认规则
     */
    UPROPERTY(EditAnywhere, Category="Rule Condition", meta=(DisplayName="Skill ID (0 for Default)"))
    int32 SkillID;

    /** 规则适用大招持有数量 */
    UPROPERTY(EditAnywhere, Category="Rule Condition")
    int32 UltimateCount;

    /** 在满足上述所有条件时，触发的充能器行为列表 */
    UPROPERTY(EditAnywhere, Category="Rule Action")
    TArray<ENeonUltiChargeAction> ChargeActions;
    
    // 备注字段
    UPROPERTY(EditAnywhere, Category="Rule Meta")
    FString Description;
};


// 大招充能器数据配置
UCLASS()
class UUltiSkillChargerConfig : UDataAsset
{
    // 充能保持时间, 少于该时间将充能失败, 与品质相关
	UPROPERTY(EditAnywhere, Category="Config")
    TMap<EItemQuality, float> ChargeTime;

    // 大招充能器动画选择表
    UPROPERTY(EditAnywhere, Category = "Config")
    TObjectPtr<UChooserTable> CHT_UltiChargerMontage;

    UPROPERTY(EditAnywhere, Category = "Config")
    FGameplayTag UsingEventTag;

    // Key:品质, Val:充能器配置 
    UPROPERTY(EditAnywhere, Category="Charger Rule")
    TArray<FChargeRuleEntry> RuleEntries;

    /** 一个空的静态数组，用于在查找失败时返回一个安全的引用 */
    const TArray<ENeonUltiChargeAction> EmptyActions;

    UFUNCTION(BlueprintCallable, Category="Charger")
    TArray<ENeonUltiChargeAction> GetChargeActions(EItemQuality Quality, int32 SkillID, int32 UltimateCount)
    {
        // 精确匹配
        for (const FChargeRuleEntry& Entry : RuleEntries)
        {
            if (Entry.Quality == Quality && Entry.SkillID == SkillID && Entry.UltimateCount == UltimateCount)
            {
                // 立即返回
                return Entry.ChargeActions;
            }
        }

        // 模糊匹配
        if (SkillID != 0)
        {
            for (const FChargeRuleEntry& Entry : RuleEntries)
            {
                if (Entry.Quality == Quality && Entry.SkillID == 0 && Entry.UltimateCount == UltimateCount)
                {
                    return Entry.ChargeActions;
                }
            }
        }

        // 都没找到, 返回空值
        return EmptyActions;
    }

    UFUNCTION(BlueprintCallable)
    float GetChargeTime(EItemQuality Quality) const
    {
        float OutTime = 3.0f;
        ChargeTime.Find(Quality, OutTime);
        return OutTime;
    }
};
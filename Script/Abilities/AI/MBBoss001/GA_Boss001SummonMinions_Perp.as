// MBBoss001召唤小怪前置（触发技能条件配置）
struct FBoss001SummonMinions_TriggerConditionConfig
{
    // 部位名字配置
    UPROPERTY()
    TArray<FName> PartNames;

    // 条件类型
    UPROPERTY()
    EBoss001SummonMinions_TriggerConditionType ConditionType;

    // 部位破坏数量
    UPROPERTY(Meta = (EditCondition = "ConditionType == EBoss001SummonMinions_TriggerConditionType::PartNumberDestroyed"))
    int32 PartNumberDestroyed;

    // 部位破坏百分比
    UPROPERTY(Meta = (ClampMin = 0.f, ClampMax = 1.f, EditCondition = "ConditionType == EBoss001SummonMinions_TriggerConditionType::PartPercentageDestroyed"))
    float PartPercentageDestroyed;
}

// MBBoss001 召唤小怪前置（记录部位条件数据）
struct FBoss001SummonMinions_Perp_PartConditionData
{
    bool bTriggerConditionSucceed = false;
}

// MBBoss001 召唤小怪前置
UCLASS(meta = (DisplayName = "MBBoss001召唤小怪前置"))
class UGA_Boss001SummonMinions_Perp_AS : UGA_Boss001MontageWithPassive_AS
{
    // 触发技能的条件配置
    UPROPERTY(Category = "Config")
    TArray<FBoss001SummonMinions_TriggerConditionConfig> TriggerConditionConfigs;

    // 记录部位条件数据
    TArray<FBoss001SummonMinions_Perp_PartConditionData> PartConditionDatas;

    UPROPERTY(NotEditable)
    private TObjectPtr<UNeonAIMBBoss001Component> MBBoss001Component;

    UFUNCTION(BlueprintOverride)
    void OnAbilityAdded()
    {
       MBBoss001Component = GetOwningActorFromActorInfo().GetComponentByClass(UNeonAIMBBoss001Component);
       if (IsValid(MBBoss001Component.Get()))
       {
            MBBoss001Component.Get().PartStateChangeDelegate.AddUFunction(this, n"OnPartStateChange");
       }

       for (const FBoss001SummonMinions_TriggerConditionConfig& ConditionConfig : TriggerConditionConfigs)
       {
            FBoss001SummonMinions_Perp_PartConditionData ConditionData;
            PartConditionDatas.Add(ConditionData);
       }
    }

    UFUNCTION(BlueprintOverride)
    void OnAbilityRemoved()
    {
        MBBoss001Component.Get().PartStateChangeDelegate.UnbindObject(this);
    }
    
    // 当怪物的某个部位破坏了
    UFUNCTION()
    private void OnPartStateChange(FName PartName, bool bLive)
    {
        bool bConditionSucceed = false;
        for (int32 i = 0; i < TriggerConditionConfigs.Num(); i++)
        {
            if (!PartConditionDatas.IsValidIndex(i))
            {
                continue;
            }

            FBoss001SummonMinions_Perp_PartConditionData& PartConditionData = PartConditionDatas[i];
            FBoss001SummonMinions_TriggerConditionConfig ConditionConfig = TriggerConditionConfigs[i];

            int32 PartDestroyedCount = 0;
            int32 MaxPartDestroyedNumber = ConditionConfig.PartNames.Num();
            
            if (MaxPartDestroyedNumber == 0)
            {
                continue;
            }

            bool bAllPartValid = true;
            for (FName PartSocket : ConditionConfig.PartNames)
            {
                if (!MBBoss001Component.Get().GetPartIsValid(PartSocket))
                {
                    PartDestroyedCount++;
                    bAllPartValid = false;
                }
            }

            // 如果已经触发了条件，但是它已经恢复了部位则可以重复触发条件
            if (PartConditionData.bTriggerConditionSucceed && bAllPartValid)
            {
                PartConditionData.bTriggerConditionSucceed = false;
            }

            // 如果条件已经触发过了则无法触发条件
            if (PartConditionData.bTriggerConditionSucceed)
            {
                continue;
            }

            if (PartDestroyedCount == 0)
            {
                continue;
            }

            if (ConditionConfig.ConditionType == EBoss001SummonMinions_TriggerConditionType::PartNumberDestroyed)
            {
                if (PartDestroyedCount >= ConditionConfig.PartNumberDestroyed)
                {
                    bConditionSucceed = true;
                    PartConditionData.bTriggerConditionSucceed = true;
                    break;
                }
            }
            else if (ConditionConfig.ConditionType == EBoss001SummonMinions_TriggerConditionType::PartPercentageDestroyed)
            {
                float Percentage = Math::CeilToFloat(PartDestroyedCount) / MaxPartDestroyedNumber;
                if (Percentage >= ConditionConfig.PartPercentageDestroyed)
                {
                    bConditionSucceed = true;
                    PartConditionData.bTriggerConditionSucceed = true;
                    break;
                }
            }
            else if (ConditionConfig.ConditionType == EBoss001SummonMinions_TriggerConditionType::PartAllDestroyed)
            {
                if (MaxPartDestroyedNumber == PartDestroyedCount)
                {
                    bConditionSucceed = true;
                    PartConditionData.bTriggerConditionSucceed = true;
                    break;
                }
            }
        }

        if (bConditionSucceed)
        {
            GetLyraAbilitySystemComponentFromActorInfo().TryActivateAbilityByClass(GetClass());
        }
    }

}
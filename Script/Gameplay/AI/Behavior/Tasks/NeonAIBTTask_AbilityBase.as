UCLASS(Abstract)
class UNeonAIBTTask_AbilityBase : UNeonBTTask_BlueprintBase
{
    default bShowPropertyDetails = false;

    UPROPERTY(EditAnywhere, DisplayName = "技能动画蒙太奇配置", Category = "Montage Config")
    TArray<FNeonAIAbilityAnimMontageConfig> AnimMontages;

    UPROPERTY(EditAnywhere, DisplayName = "技能伤害配置", Category = "Damage Config")
    FNeonUnifiedDamageConfig DamageConfig;
    default DamageConfig.Damage = -1.f;

    UPROPERTY(EditAnywhere, DisplayName = "技能是否会被装饰器打断", Category = "Base")
    bool bCancelAbilityWhenAbort = false;

    UPROPERTY(EditAnywhere, DisplayName = "是否受技能Token限制", Category = "Base")
    bool bEnableAbilityTokenLimit = true;

    // 已激活的技能句柄
    UPROPERTY(Transient, NotVisible)
    FGameplayAbilitySpecHandle ActivatedAbilityHandle;

    // 准备激活的技能句柄，为技能等待而准备
    UPROPERTY(Transient, NotVisible)
    FGameplayAbilitySpecHandle PreparedAbilityHandle;

    // 缓存的技能系统组件
    UPROPERTY(Transient, NotVisible)
    TWeakObjectPtr<UNeonAIAbilitySystemComponent> CachedNeonAIASC;

    bool ActivateAbility(AAIController OwnerController, APawn ControlledPawn, FGameplayAbilitySpecHandle AbilityHandle)
    {
        ULyraAbilitySystemComponent LASC = NeonAI::GetLyraAbilitySystemComponent(ControlledPawn);
        UNeonAIAbilitySystemComponent NeonAIASC = Cast<UNeonAIAbilitySystemComponent>(LASC);
        if (!IsValid(NeonAIASC))
        {
            Log(f"NeonAIBTTask_AbilityBase::ActivateAbility {ControlledPawn.GetName()} LASC is not NeonAIAbilitySystemComponent");
            return false;
        }
        if (!NeonAIASC.IsAbilitySpecHandleValid(AbilityHandle))
        {
            Log(f"NeonAIBTTask_AbilityBase::ActivateAbility {ControlledPawn.GetName()} AbilityHandle is not valid");
            return false;
        }
        PreparedAbilityHandle = AbilityHandle;
        CachedNeonAIASC = NeonAIASC;
        //NeonAIASC.AddAbilityRuntimeOverrideInfo(AbilityHandle)
        FNeonAIAbilityRuntimeOverrideInfo AbilityOverrideInfo;
        AbilityOverrideInfo.MontageConfigs = AnimMontages;
        AbilityOverrideInfo.DamageConfig = DamageConfig;
        AbilityOverrideInfo.bCheckTargetInteractionComponent = !bEnableAbilityTokenLimit;
        NeonAIASC.AddAbilityRuntimeOverrideInfo(AbilityHandle, AbilityOverrideInfo);

        UGameplayAbility InstancedAbility = nullptr;
        bool bSuccess = NeonAIASC.TryActivateAbilityAndReturnInstancedAbility(AbilityHandle, false, InstancedAbility, MakeGameplayEventData());
        if (!bSuccess)
        {
            Log(f"NeonAIBTTask_AbilityBase::ActivateAbility {ControlledPawn.GetName()} Failed to activate ability");
            return false;
        }
        ActivatedAbilityHandle = AbilityHandle;
        
        if (IsValid(InstancedAbility))
        {
            Log(f"NeonAIBTTask_AbilityBase::ActivateAbility {ControlledPawn.GetName()} InstancedAbility({InstancedAbility.GetName()})");

            ULyraGameplayAbility LyraInstancedAbility = Cast<ULyraGameplayAbility>(InstancedAbility);
            if (IsValid(LyraInstancedAbility))
            {
                if (AbilitySystem::IsGameplayAbilityActive(LyraInstancedAbility))
                {
                    LyraInstancedAbility.OnAbilityEnded.AddUFunction(this, n"OnAbilityEnd");
                }
                else
                {
                    Warning(f"NeonAIBTTask_AbilityBase::ActivateAbility {ControlledPawn.GetName()} InstancedAbility({InstancedAbility.GetName()}) is not active");
                    return false;
                }
            }
            else
            {
                Log(f"NeonAIBTTask_AbilityBase::ActivateAbility {ControlledPawn.GetName()} InstancedAbility is not LyraGameplayAbility");
            }
        }
        else
        {
            Log(f"NeonAIBTTask_AbilityBase::ActivateAbility {ControlledPawn.GetName()} InstancedAbility is invalid");
        }

        return true;
    }

    UFUNCTION()
    void OnAbilityEnd()
    {
        Log(f"NeonAIBTTask_AbilityBase::OnAbilityEnd");
        if (IsValid(CachedNeonAIASC.Get()))
        {
            CachedNeonAIASC.Get().ClearAbilityRuntimeOverrideInfo(ActivatedAbilityHandle);
        }

        if (IsTaskAborting())
        {
            // 非Abort强制结束技能时才执行FinishAbort，避免执行两次
            if (!bCancelAbilityWhenAbort)
            {
                FinishAbort();
            }
        }
        else if (IsTaskExecuting())
        {
            FinishExecute(true);
        }
        else
        {
            Log("NeonAIBTTask_AbilityBase::OnAbilityEnd is not executing or aborting");
        }
    }

    UFUNCTION(BlueprintOverride)
    void AbortAI(AAIController OwnerController, APawn ControlledPawn)
    {
        if (bCancelAbilityWhenAbort)
        {
            ULyraAbilitySystemComponent LASC = NeonAI::GetLyraAbilitySystemComponent(ControlledPawn);
            if (IsValid(LASC))
            {
                LASC.CancelAbilityByHandle(ActivatedAbilityHandle);
                UNeonAIAbilitySystemComponent NeonAIASC = Cast<UNeonAIAbilitySystemComponent>(LASC);
                FGameplayTagContainer ActivatedAbilityTags = NeonAIASC.GetAbilityTagsBySpecHandle(PreparedAbilityHandle);
                //如果当前等待释放技能是当前tag，就释放技能
                if(GameplayTag::EqualEqual_GameplayTagContainer(NeonAIASC.GetCurrentWaitingAbilityPriorityTags(),ActivatedAbilityTags))
                {
                    NeonAIASC.ResetCurrentWaitingAbilityPriorityTags();
                }
            }
            FinishAbort();
        }
    }

    UFUNCTION(BlueprintOverride)
    void FinishedAI(AAIController OwnerController, APawn ControlledPawn)
    {
        FName PawnName = IsValid(ControlledPawn) ? ControlledPawn.GetName() : n"InvalidPawn";
        Log(f"NeonAIBTTask_AbilityBase::FinishedAI {PawnName}");
    }

    UFUNCTION()
    FGameplayEventData MakeGameplayEventData()
    {
        FGameplayEventData EventData;
        return EventData;
    }


    UFUNCTION(BlueprintOverride)
    void TickAI(AAIController OwnerController, APawn ControlledPawn, float DeltaSeconds)
    {
        ULyraAbilitySystemComponent LASC = NeonAI::GetLyraAbilitySystemComponent(ControlledPawn);
        UNeonAIAbilitySystemComponent NeonAIASC = Cast<UNeonAIAbilitySystemComponent>(LASC);
        FGameplayTagContainer ActivatedAbilityTags = NeonAIASC.GetAbilityTagsBySpecHandle(PreparedAbilityHandle);
        //如果当前等待释放技能是当前tag，就释放技能
        if(GameplayTag::EqualEqual_GameplayTagContainer(NeonAIASC.GetCurrentWaitingAbilityPriorityTags(),ActivatedAbilityTags))
        {
            NeonAIASC.UseWaitingAbilityPriorityTags();
            if (!ActivateAbility(OwnerController, ControlledPawn, PreparedAbilityHandle))
            {
                FinishAbort();
                return;
            }
        }
    }


}
UCLASS(meta = (DisplayName = "Use Ability By Tags", Category = "NeonAI | UseAbility"))
class UNeonAIBTTask_UseAbilityByTags : UNeonAIBTTask_AbilityBase
{
    // 技能标签
    UPROPERTY(EditAnywhere)
    FGameplayTagContainer AbilityTags;
    

    UFUNCTION(BlueprintOverride)
    void ExecuteAI(AAIController OwnerController, APawn ControlledPawn)
    {
        const FName DebugName = IsValid(ControlledPawn) ? ControlledPawn.GetName() :
                                IsValid(OwnerController) ? OwnerController.GetName() : n"None";

        if (AbilityTags.IsEmpty())
        {
            Log(f"NeonAIBTTask_AbilityBase::ExecuteAI {DebugName} AbilityTags is empty");
            FinishExecute(false);
        }
        else
        {
            ULyraAbilitySystemComponent LASC = NeonAI::GetLyraAbilitySystemComponent(ControlledPawn);
            UNeonAIAbilitySystemComponent NeonAIASC = Cast<UNeonAIAbilitySystemComponent>(LASC);
            if (!IsValid(NeonAIASC))
            {
                Log(f"NeonAIBTTask_AbilityBase::ExecuteAI {DebugName} NeonAIASC is not valid");
                FinishExecute(false);
                return;
            }

            FGameplayAbilitySpecHandle SelectedAbilitySpecHandle;

            bool bSelectAbilitySuccess = NeonAIASC.RandomGetAbilitySpecHandleByTags(AbilityTags, SelectedAbilitySpecHandle);
            if (!bSelectAbilitySuccess)
            {
                Log(f"NeonAIBTTask_AbilityBase::ExecuteAI {DebugName} RandomGetAbilitySpecHandleByTags failed");
                FinishExecute(false);
                return;
            }

            if (!ActivateAbility(OwnerController, ControlledPawn, SelectedAbilitySpecHandle))
            {
                //@FZJ:技能等待池的逻辑需要维持现有的task，而非结束之后再激活，所以有此改动
                if(NeonAIASC.GetActivateAbilityPriorityRule(AbilityTags) == ENeonAIAbilityPriorityRule::Waiting)
                {
                     Log(f"NeonAIBTTask_AbilityBase::ExecuteAI {DebugName} ActivateAbility waiting");
                    return;
                }
                Log(f"NeonAIBTTask_AbilityBase::ExecuteAI {DebugName} ActivateAbility failed");
                FinishExecute(false);
                return;
            }
        }
    }




}

UCLASS(meta = (DisplayName = "Use Ability By Class", Category = "NeonAI | UseAbility"))
class UNeonAIBTTask_UseAbilityByClass : UNeonAIBTTask_AbilityBase
{
    // 技能类
    UPROPERTY(EditAnywhere, Category = "Ability Class")
    TSubclassOf<UGameplayAbility> AbilityClass;

    // 没有该技能时，是否直接分配技能
    UPROPERTY(EditAnywhere, Category = "Initialize")
    bool bCanGiveAbility = true;

    // UPROPERTY(NotVisible)
    // bool bShowAbilityClassInEditor = true;

    UFUNCTION(BlueprintOverride)
    void ExecuteAI(AAIController OwnerController, APawn ControlledPawn)
    {
        const FName DebugName = IsValid(ControlledPawn) ? ControlledPawn.GetName() :
                                IsValid(OwnerController) ? OwnerController.GetName() : n"None";
        if (!AbilityClass.IsValid())
        {
            FinishExecute(false);
            Log(f"NeonAIBTTask_UseAbilityByClass::ExecuteAI {DebugName} AbilityClass is invalid");
            return;
        }

        ULyraAbilitySystemComponent LASC = NeonAI::GetLyraAbilitySystemComponent(ControlledPawn);
        UNeonAIAbilitySystemComponent NeonAIASC = Cast<UNeonAIAbilitySystemComponent>(LASC);
        if (!IsValid(NeonAIASC))
        {
            Log(f"NeonAIBTTask_UseAbilityByClass::ExecuteAI {DebugName} NeonAIASC is invalid");
            FinishExecute(false);
            return;
        }

        if (!LASC.HasAbility(AbilityClass))
        {
            if (!bCanGiveAbility)
            {
                Log(f"NeonAIBTTask_UseAbilityByClass::ExecuteAI {DebugName} LASC does not have ability {AbilityClass.Get().GetName()}");
                FinishExecute(false);
                return;
            }
            LASC.GiveAbility(AbilityClass, 1, -1, nullptr);
            Log(f"NeonAIBTTask_UseAbilityByClass::ExecuteAI {DebugName} LASC gave ability {AbilityClass.Get().GetName()}");
        }

            

        FGameplayAbilitySpecHandle AbilitySpecHandle;
        if (!NeonAIASC.GetAbilitySpecHandleByClass(AbilityClass, AbilitySpecHandle))
        {
            Log(f"NeonAIBTTask_UseAbilityByClass::ExecuteAI {DebugName} NeonAIASC does not have ability {AbilityClass.Get().GetName()}");
            FinishExecute(false);
            return;
        }
        
        if (!ActivateAbility(OwnerController, ControlledPawn, AbilitySpecHandle))
        {
            //@FZJ:技能等待池的逻辑需要维持现有的task，而非结束之后再激活，所以有此改动
            FGameplayTagContainer ActivatedAbilityTags = NeonAIASC.GetAbilityTagsBySpecHandle(PreparedAbilityHandle);
            if(NeonAIASC.GetActivateAbilityPriorityRule(ActivatedAbilityTags) == ENeonAIAbilityPriorityRule::Waiting)
            {
                    Log(f"NeonAIBTTask_AbilityBase::ExecuteAI {DebugName} ActivateAbility waiting");
                return;
            }
            Log(f"NeonAIBTTask_UseAbilityByClass::ExecuteAI {DebugName} ActivateAbility failed");
            FinishExecute(false);
            return;
        }
    }
 
}
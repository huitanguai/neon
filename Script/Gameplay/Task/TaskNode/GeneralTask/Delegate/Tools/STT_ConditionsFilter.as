
enum EConditionRule
{
    // 每一个Condition都返回True则通过
    And                  UMETA(DisplayName = "And"),
    // 任意Condition返回True则通过
    Or                  UMETA(DisplayName = "Or"),
};

UCLASS(Meta = (DisplayName = "委托条件过滤器", Category = "任务系统|通用任务|委托|工具"))
class USTT_ConditionsFilter : USTT_TaskBase
{
    UPROPERTY(DisplayName = "监听器-待过滤委托")
    TArray<FStateTreeDelegateListener> PeddingFilterDelegates;

    UPROPERTY(DisplayName = "是否条件判定成功后不再判定")
    bool bConditionDispatcher_True_Once = true;

    UPROPERTY(DisplayName = "是否条件判定失败后不再判定")
    bool bConditionDispatcher_False_Once = false;

    UPROPERTY(DisplayName = "触发器-条件判定成功")
    FStateTreeDelegateDispatcher ConditionDispatcher_True;

    UPROPERTY(DisplayName = "触发器-条件判定失败")
    FStateTreeDelegateDispatcher ConditionDispatcher_False;

    UPROPERTY(DisplayName = "判定规则")
    EConditionRule ConditionRule = EConditionRule::And;

    UPROPERTY(meta = (BaseStruct = "/Script/NeonGame.TaskStateTreeConditionBase"), DisplayName = "条件")
    TArray<FInstancedStruct> ConditionInstance;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Super::LatentEnterState(Transition);

        FStateTreeDynamicDelegate DynDelegate1;
        DynDelegate1.BindUFunction(this, FName("DynDelegate1"));
        for (auto It : PeddingFilterDelegates)
        {
            BindDelegate(It, DynDelegate1);
        }
    }

    UFUNCTION(BlueprintOverride)
    void LatentTick(float DeltaTime)
    {
    }

    UFUNCTION()
    void DynDelegate1()
    {
        System::SetTimer(this, "DynDelegate1_Delay", 0.01f, false);
    }

    UFUNCTION()
    void DynDelegate1_Delay()
    {
        bool bSuccess = false;

        switch (ConditionRule)
        {
            case EConditionRule::And:
                bSuccess = UTaskBlueprintFunctionLibrary_ST::TestAllConditions(ConditionInstance);
                break;
            case EConditionRule::Or:
                bSuccess = UTaskBlueprintFunctionLibrary_ST::TestAnyConditions(ConditionInstance);
                break;
        }

        if (bSuccess)
        {
            BroadcastDelegate(ConditionDispatcher_True);
            if (bConditionDispatcher_True_Once)
            {
                for (auto It : PeddingFilterDelegates)
                {
                    UnbindDelegate(It);
                }
            }
        }
        else
        {
            BroadcastDelegate(ConditionDispatcher_False);
            if (bConditionDispatcher_False_Once)
            {
                for (auto It : PeddingFilterDelegates)
                {
                    UnbindDelegate(It);
                }
            }
        }
    }
}
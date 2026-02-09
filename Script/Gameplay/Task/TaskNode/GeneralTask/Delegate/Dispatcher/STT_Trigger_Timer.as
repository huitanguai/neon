UCLASS(Meta = (DisplayName = "触发器-Timer", Category = "任务系统|通用任务|委托|触发器"))
class USTT_Trigger_Timer : USTT_TaskBase
{
    UPROPERTY(DisplayName = "默认开启计时器")
    bool bDefaultActiveTimer = true;

    UPROPERTY(DisplayName = "计时倍率（支持负数）")
    float Rate = 1;

    UPROPERTY(DisplayName = "计时时间")
    float TotalTime = 60.f; 

    UPROPERTY(DisplayName = "间隔触发时间")
    int32 TriggerCD = 1;

    UPROPERTY(DisplayName = "监听器-开启计时器")
    FStateTreeDelegateListener StartListener;

    UPROPERTY(DisplayName = "监听器-暂停计时器")
    FStateTreeDelegateListener StopListener;

    UPROPERTY(DisplayName = "监听器-重启计时器")
    FStateTreeDelegateListener RestartListener;

    UPROPERTY(DisplayName = "监听器-清空计时进度")
    FStateTreeDelegateListener ClearListener;

    UPROPERTY( DisplayName = "计时完毕触发器")
    FStateTreeDelegateDispatcher TotalDispatcher;

    UPROPERTY(DisplayName = "计时间隔触发器")
    FStateTreeDelegateDispatcher CDDispatcher;

    UPROPERTY(Category = "OutPut", DisplayName = "当前时间(单位:秒)")
    int32 ReceivedTimes = 0;

    bool bActiveTimer = true;
    float TickAccumulator = 0.0f;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Super::LatentEnterState(Transition);
        bActiveTimer = bDefaultActiveTimer;
        TickAccumulator = 0.0f;
    
        FStateTreeDynamicDelegate DynDelegate1;
        DynDelegate1.BindUFunction(this, FName("OnStart"));
        BindDelegate(StartListener, DynDelegate1);

        FStateTreeDynamicDelegate DynDelegate2;
        DynDelegate2.BindUFunction(this, FName("OnStop"));
        BindDelegate(StopListener, DynDelegate2);

        FStateTreeDynamicDelegate DynDelegate3;
        DynDelegate3.BindUFunction(this, FName("OnRestart"));
        BindDelegate(RestartListener, DynDelegate3);

        FStateTreeDynamicDelegate DynDelegate4;
        DynDelegate4.BindUFunction(this, FName("OnClear"));
        BindDelegate(ClearListener, DynDelegate4);
    }

    UFUNCTION(BlueprintOverride)
    void LatentTick(float DeltaTime)
    {
        if (!bActiveTimer)
        {
            return;
        }

        TickAccumulator += DeltaTime * Rate;

        // 消费 TickAccumulator 的所有 TriggerCD
        while (Math::Abs(TickAccumulator) >= TriggerCD)
        {
            int32 Delta = Rate > 0 ? TriggerCD : -TriggerCD;
            ReceivedTimes += Delta;
            TickAccumulator -= Delta;

            ReceivedTimes = Math::Max(ReceivedTimes, 0);

            BroadcastDelegate(CDDispatcher);

            // 完成检测放在循环里
            if (ReceivedTimes >= TotalTime)
            {
                BroadcastDelegate(TotalDispatcher);
                bActiveTimer = false;

                if (bAutoFinish)
                {
                    FinishTask(true);
                }

                return;
            }
        }
    }   

    // 开启计时器
    UFUNCTION()
    void OnStart()
    {
        bActiveTimer = true;
    }

    // 暂停计时器
    UFUNCTION()
    void OnStop()
    {
        bActiveTimer = false;
    }

    // 重启计时器（适用于正计时或倒计时）
    UFUNCTION()
    void OnRestart()
    {
        ReceivedTimes = 0;
        TickAccumulator = 0.0f;
        bActiveTimer = true;
    }

    // 清空计时但不自动开启
    UFUNCTION()
    void OnClear()
    {
        ReceivedTimes = 0;
        TickAccumulator = 0.0f;
    }
}
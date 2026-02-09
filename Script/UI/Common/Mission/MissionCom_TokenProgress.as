delegate void FOnCheckPermissionReq();
delegate void FOnConsumeTokenReq();
delegate void FOnTokenProcessFinished(bool bWasSuccessful);

class UMissionCom_TokenProgress : UUserWidget
{
    // --- 子控件绑定 ---
    UPROPERTY(BindWidget)
    private UMissionCom_Authentication Authentication;

    UPROPERTY(BindWidget)
    private UMissionCom_Authentication_Start AS;

    UPROPERTY(BindWidget)
    private UMissionCom_Authentication_Loading AL;

    UPROPERTY(BindWidget)
    private UMissionCom_Authentication_Complete AC;

    UPROPERTY(BindWidget)
    private UMissionCom_Authentication_Warning AW;

    UPROPERTY()
    FOnTokenProcessFinished OnProcessFinished;

    // --- 状态控制 ---
    private float StateStartTime = 0.0f;
    private const float MinStateDuration = 1.0f; // 每个阶段强制最少停留 1.0 秒
    private FTimerHandle DelayTransitionHandle;

    // --- 对外暴露的事件 ---
    UPROPERTY()
    FOnCheckPermissionReq OnCheckPermissionRequired;

    UPROPERTY()
    FOnConsumeTokenReq OnConsumeTokenRequired;

    // =============================================================
    // 1. 入口函数
    // =============================================================
    UFUNCTION()
    void StartUnlockProcess()
    {
        ResetAllVisibility();
        Authentication.SetVisibility(ESlateVisibility::Visible);
        
        // 绑定 Authentication 的 Start 结束事件
        FWidgetAnimationDynamicEvent AnimDelegate;
        AnimDelegate.BindUFunction(this, n"OnIntroFinished");
        Authentication.BindToAnimFinishedBy(EMO_ProgressAnimType::Start, AnimDelegate);

        Authentication.PlayAnimBy(EMO_ProgressAnimType::Start);
    }

    // =============================================================
    // 2. Auth Intro 结束 -> 播放 Loop -> 查权限
    // =============================================================
    UFUNCTION()
    void OnIntroFinished()
    {
        Authentication.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Start);
        Authentication.PlayAnimBy(EMO_ProgressAnimType::Refresh);

        // 记录开始检查权限的时间
        StateStartTime = System::GetGameTimeInSeconds();

        if (OnCheckPermissionRequired.IsBound())
            OnCheckPermissionRequired.ExecuteIfBound();
        else
            ReceivePermissionResult(false);
    }

    // =============================================================
    // 3. 【接收权限结果】时间补差
    // =============================================================
    UFUNCTION(BlueprintCallable)
    void ReceivePermissionResult(bool bHasToken)
    {
        float Elapsed = System::GetGameTimeInSeconds() - StateStartTime;
        float Remaining = MinStateDuration - Elapsed;

        if (Remaining > 0.0f)
        {
            // 如果逻辑跑太快，开个定时器补齐剩余时间
            System::SetTimer(this, FString("DeferredPermissionResult"), Remaining, false);
            // 暂存结果
            this.bLastPermissionResult = bHasToken; 
        }
        else
        {
            HandlePermissionTransition(bHasToken);
        }
    }

    private bool bLastPermissionResult;
    UFUNCTION()
    void DeferredPermissionResult()
    {
        HandlePermissionTransition(bLastPermissionResult);
    }

    void HandlePermissionTransition(bool bHasToken)
    {
        Authentication.SetVisibility(ESlateVisibility::Collapsed);

        if (bHasToken)
        {
            AS.SetVisibility(ESlateVisibility::Visible);
            
            // 开启新阶段，重置计时
            StateStartTime = System::GetGameTimeInSeconds();

            FWidgetAnimationDynamicEvent AnimDelegate;
            AnimDelegate.BindUFunction(this, n"OnStartAnimFinished");
            AS.BindToAnimFinishedBy(EMO_ProgressAnimType::Start, AnimDelegate);

            AS.PlayAnimBy(EMO_ProgressAnimType::Start);
        }
        else
        {
            PlayWarningFlow();
        }
    }

    // =============================================================
    // 4. Start 结束 -> 进 Loading -> 请求消耗
    // =============================================================
    UFUNCTION()
    void OnStartAnimFinished()
    {
        AS.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Start);
        AS.SetVisibility(ESlateVisibility::Collapsed);

        AL.SetVisibility(ESlateVisibility::Visible);
        AL.PlayAnimBy(EMO_ProgressAnimType::Start); 

        // 记录消耗逻辑开始的时间
        StateStartTime = System::GetGameTimeInSeconds();

        if (OnConsumeTokenRequired.IsBound())
            OnConsumeTokenRequired.ExecuteIfBound();
    }

    // =============================================================
    // 5. 【接收消耗结果】
    // =============================================================
    UFUNCTION(BlueprintCallable)
    void ReceiveConsumeResult(bool bSuccess)
    {
        float Elapsed = System::GetGameTimeInSeconds() - StateStartTime;
        float Remaining = MinStateDuration - Elapsed;

        if (Remaining > 0.0f)
        {
            this.bLastConsumeResult = bSuccess;
            System::SetTimer(this, FString("DeferredConsumeResult"), Remaining, false);
        }
        else
        {
            HandleConsumeTransition(bSuccess);
        }
    }

    private bool bLastConsumeResult;
    UFUNCTION()
    void DeferredConsumeResult()
    {
        HandleConsumeTransition(bLastConsumeResult);
    }

    void HandleConsumeTransition(bool bSuccess)
    {
        AL.SetVisibility(ESlateVisibility::Collapsed);

        if (bSuccess)
        {
            FWidgetAnimationDynamicEvent AnimDelegate;
            AnimDelegate.BindUFunction(this, n"OnACStartAnimFinished");
            AC.BindToAnimFinishedBy(EMO_ProgressAnimType::Start, AnimDelegate);
            AC.SetVisibility(ESlateVisibility::Visible);
            AC.PlayAnimBy(EMO_ProgressAnimType::Start);
        }
        else
        {
            PlayWarningFlow();
        }
    }

    UFUNCTION()
    private void OnACStartAnimFinished()
    {
        AC.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Start);
        if (OnProcessFinished.IsBound())
            OnProcessFinished.ExecuteIfBound(true);
    }

    // =============================================================
    // 6. 警告流程及通用函数
    // =============================================================
    void PlayWarningFlow()
    {
        AW.SetVisibility(ESlateVisibility::Visible);
        FWidgetAnimationDynamicEvent AnimDelegate;
        AnimDelegate.BindUFunction(this, n"OnWarningIntroFinished");
        AW.BindToAnimFinishedBy(EMO_ProgressAnimType::Start, AnimDelegate);
        AW.PlayAnimBy(EMO_ProgressAnimType::Start);
    }

    UFUNCTION()
    void OnWarningIntroFinished()
    {
        AW.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Start);
        FWidgetAnimationDynamicEvent AnimDelegate;
        AnimDelegate.BindUFunction(this, n"OnWarningOutFinished");
        AW.BindToAnimFinishedBy(EMO_ProgressAnimType::Out, AnimDelegate);
        AW.PlayAnimBy(EMO_ProgressAnimType::Out);
    }

    UFUNCTION()
    void OnWarningOutFinished()
    {
        AW.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Out);
        AW.SetVisibility(ESlateVisibility::Collapsed);

        // --- 通知外部，流程以“失败”结束 ---
        if (OnProcessFinished.IsBound())
            OnProcessFinished.ExecuteIfBound(false);
    }

    void ResetAllVisibility()
    {
        if(Authentication != nullptr) Authentication.SetVisibility(ESlateVisibility::Collapsed);
        if(AS != nullptr) AS.SetVisibility(ESlateVisibility::Collapsed);
        if(AL != nullptr) AL.SetVisibility(ESlateVisibility::Collapsed);
        if(AC != nullptr) AC.SetVisibility(ESlateVisibility::Collapsed);
        if(AW != nullptr) AW.SetVisibility(ESlateVisibility::Collapsed);
    }
}
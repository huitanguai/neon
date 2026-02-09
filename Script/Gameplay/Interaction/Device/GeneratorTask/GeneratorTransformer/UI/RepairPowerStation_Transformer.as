
delegate void FTransformerBarGoFast(bool bIsFull);
class URepairPowerStation_Transformer : UUserWidget
{
    UPROPERTY(BindWidget)
    private URepairPowerStation_Dial WBPDial;
    UPROPERTY(BindWidget)
    private URepairPowerStation_Dial WBPDialShadow01;
    UPROPERTY(BindWidget)
    private URepairPowerStation_Dial WBPDialShadow02;
    UPROPERTY(BindWidget)
    private UBorder BorderPointer;
    UPROPERTY(BindWidget)
    private UProgressBar ProgressBar;
    UPROPERTY(BindWidget)
    private UBorder BorderBarColor;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimRight;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimError;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut;

    UGeneratorTransformerConfig DeviceCfg;
    FTransformerBarGoFast OnBarFinish;

    TArray<int32> CorrectPlace;
    //标记转动方向
    bool bIsForward = true;
    //是否接收玩家输入
    bool bCanActive = false;
    bool bGameSuccess = false;
    bool bRunning = false;
    bool bPlayerActive = false;

    float Speed = 1;

    UFUNCTION(BlueprintOverride)
    void OnInitialized()
    {
        FWidgetAnimationDynamicEvent StartAnimFinish;
        StartAnimFinish.BindUFunction(this, n"OnStartAnimFinish");
        BindToAnimFinishedBy(EMO_ProgressAnimType::Start, StartAnimFinish);
    }

    UFUNCTION()
    void OnStartAnimFinish()
    {//游戏开始
        bCanActive = true;
        bGameSuccess = false;
        bRunning = true;
        Speed = DeviceCfg.PtrSpeed * 0.03f;
        auto TimerHandle = System::SetTimer(this, "OnGameRunning", 0.03f, false);
    }

    UFUNCTION()
    void OnGameRunning()
    {
        if(!bRunning) return;
        if(bPlayerActive)
        {
            float CurAngle = GetCurAngle();
            if(CurAngle > 322)
            {
                bIsForward = false;
            }
            if(CurAngle <= 0)
            {
                CurAngle = 0;
                bIsForward = true;
            }

            if(bIsForward)
            {
                CurAngle = CurAngle + Speed;
            }
            else
            {
                CurAngle = CurAngle - Speed;
            }

            BorderPointer.SetRenderTransformAngle(CurAngle);
        }
        auto TimerHandle = System::SetTimer(this, "OnGameRunning", 0.03f, false);
    }

    UFUNCTION()
    void OnErrorAnimFinish()
    {
        if(bGameSuccess) return;
        PlayAnimationReverse(AnimError);
        WBPDial.ResetAll();
        WBPDialShadow01.ResetAll();
        WBPDialShadow02.ResetAll();
        bCanActive = true;
        bRunning = true;
        auto TimerHandle = System::SetTimer(this, "OnGameRunning", 0.03f, false);
    }

    /** 有按键按下-小游戏 */
    int32 KeyPress(const FGameplayTag& InputTag)
    {
        if(!bCanActive) return -1;
        if(DeviceCfg.PlayTag == InputTag)
        {
            if(JudgeSuccess())
            {//小游戏正确
                bCanActive = false;
                bGameSuccess = true;
                bRunning = false;
                return 1;
            }
            else
            {//小游戏正确错误
                bCanActive = false;
                bRunning = false;
                return 0;
            }   
        }
        return -1;
    }

    void StopRun(bool bSetAngle = false, float Angle = 0, bool Dir = false)
    {
        if(bSetAngle)
        {
            BorderPointer.SetRenderTransformAngle(Angle);
            bIsForward = Dir;
        }
        bRunning = false;
    }

    float GetCurAngle()
    {
        return BorderPointer.GetRenderTransformAngle();
    }

    bool GetCurDir()
    {
        return bIsForward;
    }

    bool JudgeSuccess()
    {
        int32 CurAngle = int32(BorderPointer.GetRenderTransformAngle());
        int32 Index = Math::CeilToInt(CurAngle / 35.77f);
        if(Index <= 0) Index = 1;
        if(Index > 9) Index = 9;
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{this.GetName()} ::GameKeyPress CurAngle:{CurAngle} Index:{Index}");

        if(CorrectPlace.Contains(Index))
        {
            return true;
        }
        return false;
    }

    void UpdataProgressBar(float Persent)
    {
        ProgressBar.SetPercent(Persent);
        if(IsValid(DeviceCfg))
        {
           // UpdateColor();
        }
    }

    void UpdateColor()
    {
        if(!IsValid(DeviceCfg)) return;
        if(ProgressBar.Percent > 0.333f)
        {
            BorderBarColor.SetContentColorAndOpacity(FLinearColor::White);
        }
        else
        {
            BorderBarColor.SetContentColorAndOpacity(DeviceCfg.LowColor);
        }
    }

    float GoTimer,PerTick;
    void GoFull()
    {
        BorderBarColor.SetContentColorAndOpacity(FLinearColor::White);
        GoTimer = 1;
        PerTick = 0.2;
        auto TimerHandle = System::SetTimer(this, "OnGoBar", 0.05f, false);
    }

    void GoEmpty()
    {
        BorderBarColor.SetContentColorAndOpacity(FLinearColor::White);
        GoTimer = 0;
        PerTick = -0.2;
        auto TimerHandle = System::SetTimer(this, "OnGoBar", 0.05f, false);
    }

    UFUNCTION()
    void OnGoBar()
    {
        float Cur = ProgressBar.Percent;
        Cur = Cur + PerTick;
        if(PerTick > 0)
        {
            if(Cur < 1)
            {
                auto TimerHandle = System::SetTimer(this, "OnGoBar", 0.05f, false);
            }
            else
            {
                if(OnBarFinish.IsBound())
                {
                    OnBarFinish.Execute(true);
                }
            }

        }
        else
        {
            if(Cur > 0)
            {
                auto TimerHandle = System::SetTimer(this, "OnGoBar", 0.05f, false);
            }
            else
            {
                if(OnBarFinish.IsBound())
                {
                    OnBarFinish.Execute(false);
                }
                PerTick = 0;
            }
        }
        UpdataProgressBar(Cur);
    }

    void ResetGame()
    {
        if(!bGameSuccess) return;
        PlayAnimationReverse(AnimRight);
        WBPDial.ResetAll();
        WBPDialShadow01.ResetAll();
        WBPDialShadow02.ResetAll();
        OnStartAnimFinish();
    }

    /*
    Start->AnimStart
    Refresh->AnimRight
    Press->AnimError
    Out->AnimOut
    */
    void PlayAnimBy(const EMO_ProgressAnimType& InType)
    {
        if(InType == EMO_ProgressAnimType::Start)
            PlayAnimation(AnimStart);
        else if(InType == EMO_ProgressAnimType::Refresh)
            PlayAnimation(AnimRight);
        else if(InType == EMO_ProgressAnimType::Press)
            PlayAnimation(AnimError);
        else if(InType == EMO_ProgressAnimType::Out)
            PlayAnimation(AnimOut);
    }

    /*
    Start->AnimStart
    Refresh->AnimRight
    Press->AnimError
    Out->AnimOut
    */
    void BindToAnimFinishedBy(const EMO_ProgressAnimType& InType,  FWidgetAnimationDynamicEvent InDelegate)
    {
        if(InType == EMO_ProgressAnimType::Start)
            BindToAnimationFinished(AnimStart, InDelegate);
        else if(InType == EMO_ProgressAnimType::Refresh)
            BindToAnimationFinished(AnimRight, InDelegate);
        else if(InType == EMO_ProgressAnimType::Press)
            BindToAnimationFinished(AnimError, InDelegate);
        else if(InType == EMO_ProgressAnimType::Out)
            BindToAnimationFinished(AnimOut, InDelegate);
    }

    /*
    Start->AnimStart
    Refresh->AnimRight
    Press->AnimError
    Out->AnimOut
    */
    void UnbindAllFromAnimFinishedBy(const EMO_ProgressAnimType& InType)
    {
        if(InType == EMO_ProgressAnimType::Start)
            UnbindAllFromAnimationFinished(AnimStart);
        else if(InType == EMO_ProgressAnimType::Refresh)
            UnbindAllFromAnimationFinished(AnimRight);
        else if(InType == EMO_ProgressAnimType::Press)
            UnbindAllFromAnimationFinished(AnimError);
        else if(InType == EMO_ProgressAnimType::Out)
            UnbindAllFromAnimationFinished(AnimOut);
    }

    void SetCorrectIndex(TArray<int32> List)
    {//初始化正确队列
        for(auto i : List)
        {
            for(int32 j = 0; j < DeviceCfg.IconLength; j++)
            {
                CorrectPlace.AddUnique(i + j);
            }
        }

        for(auto i : List)
        {
            WBPDial.SelectIcon(i);
            WBPDialShadow01.SelectIcon(i);
            WBPDialShadow02.SelectIcon(i);
        }
    }

    void SetCorrectAngle(int32 Angle)
    {
        BorderPointer.SetRenderTransformAngle(Angle);
    }
};

event void FCountDownFinish();
class UMissionCom_Countdown : UUserWidget
{
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtCountdown;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut;

    //倒计时结束广播
    UPROPERTY()
    FCountDownFinish OnCountDownFinish;

    int32 Timer;
    float TickTime;
    private bool bIsPause = false;  //是否暂停

    void UpdateTextProgress(int32 TextProgress)
    {//如为自动，增加动画？Timer?
        TxtCountdown.SetText(FText::AsNumber(TextProgress, FNumberFormattingOptions()));
    }

    //自动播放，结束时播放AnimOut 0->100单位s
    void AutoProgress(int32 TotalTime, float PerTick = 1.0f)
    {
        Timer = TotalTime;
        TickTime = PerTick;
        auto Handle = System::SetTimer(this, "OnTextProgress", TickTime, false);
        UpdateTextProgress(Timer);
    }

    UFUNCTION()
    void OnTextProgress()
    {
        if(!bIsPause)
        {
            Timer--;
            UpdateTextProgress(Timer);
            if(Timer > 0)
            {
                auto Handle = System::SetTimer(this, "OnTextProgress", TickTime, false);
            }
            else
            {
                if(OnCountDownFinish.IsBound())
                {
                    OnCountDownFinish.Broadcast();
                }
                PlayAnimation(AnimOut);
            }
        }
        else
        {
            auto Handle = System::SetTimer(this, "OnTextProgress", TickTime, false);
        }
    }

    void SetIsPause(bool InIsPause)
    {
        bIsPause = InIsPause;
    }

    void PlayAnimBy(const EMO_ProgressAnimType& InType)
    {
        if(InType == EMO_ProgressAnimType::Start)
            PlayAnimation(AnimStart);
        else if(InType == EMO_ProgressAnimType::Out)
            PlayAnimation(AnimOut);
        
    }

    void BindToAnimFinishedBy(const EMO_ProgressAnimType& InType,  FWidgetAnimationDynamicEvent InDelegate)
    {
        if(InType == EMO_ProgressAnimType::Start)
            BindToAnimationFinished(AnimStart, InDelegate);
        else if(InType == EMO_ProgressAnimType::Out)
            BindToAnimationFinished(AnimOut, InDelegate);
    }

    void UnbindAllFromAnimFinishedBy(const EMO_ProgressAnimType& InType)
    {
        if(InType == EMO_ProgressAnimType::Start)
            UnbindAllFromAnimationFinished(AnimStart);
        else if(InType == EMO_ProgressAnimType::Out)
            UnbindAllFromAnimationFinished(AnimOut);
    }
};
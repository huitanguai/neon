event void FLoadingFinish();

class UMissionCom_Loading : UUserWidget
{
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtLoading;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut;

    int32 Timer;
    float PerTick;

    UPROPERTY()
    FLoadingFinish OnLoadingFinish;

    void UpdateTextProgress(int32 TextProgress)
    {//如为自动，增加动画？Timer?
        TxtLoading.SetText(FText::AsNumber(TextProgress, FNumberFormattingOptions()));
    }

    //自动播放，结束时播放AnimOut 0->100单位s
    void AutoProgress(float Duration)
    {
        Timer = 0;
        PerTick = Duration / 100.0f;
        auto Handle = System::SetTimer(this, "OnTextProgress", PerTick, false);
        UpdateTextProgress(Timer);
    }

    UFUNCTION()
    void OnTextProgress()
    {
        Timer++;
        if(Timer < 100)
        {
            auto Handle = System::SetTimer(this, "OnTextProgress", PerTick, false);
            UpdateTextProgress(Timer);
        }
        else
        {
            if(OnLoadingFinish.IsBound())
            {
                OnLoadingFinish.Broadcast();
            }
            PlayAnimation(AnimOut);
        }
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
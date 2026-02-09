class UMissionCom_Authentication_Start : UUserWidget
{
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimLoop;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut;
    UPROPERTY(BindWidget)
	private UCommonTextBlock TxtTips01;
    UPROPERTY(BindWidget)
	private UCommonTextBlock TxtTips02;
    UPROPERTY(BlueprintReadWrite)
    FString Tips01TextID;
    UPROPERTY(BlueprintReadWrite)
    FString Tips02TextID;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        SetTips01Text(Tips01TextID);
        SetTips02Text(Tips02TextID);
    }

    void SetTips01Text(FString TextID)
    {
        TxtTips01.SetText(NeonL10N::GetCodeText(TextID));
    }
    void SetTips02Text(FString TextID)
    {
        TxtTips02.SetText(NeonL10N::GetCodeText(TextID));
    }

    /*
    Start->AnimStart
    Refresh->AnimLoop
    Out->AnimOut
    */
    void PlayAnimBy(const EMO_ProgressAnimType& InType)
    {
        StopAllAnimations();
        if(InType == EMO_ProgressAnimType::Start)
            PlayAnimation(AnimStart);
        else if(InType == EMO_ProgressAnimType::Refresh)
            PlayAnimation(AnimLoop);
        else if(InType == EMO_ProgressAnimType::Out)
            PlayAnimation(AnimOut);
        
    }

    void PlayLoopAnim()
    {
        PlayAnimation(AnimLoop, 0.0f, 0);
    }

    /*
    Start->AnimStart
    Refresh->AnimLoop
    Out->AnimOut
    */
    void BindToAnimFinishedBy(const EMO_ProgressAnimType& InType,  FWidgetAnimationDynamicEvent InDelegate)
    {
        if(InType == EMO_ProgressAnimType::Start)
            BindToAnimationFinished(AnimStart, InDelegate);
        else if(InType == EMO_ProgressAnimType::Refresh)
            BindToAnimationFinished(AnimLoop, InDelegate);
        else if(InType == EMO_ProgressAnimType::Out)
            BindToAnimationFinished(AnimOut, InDelegate);
    }

    /*
    Start->AnimStart
    Refresh->AnimLoop
    Out->AnimOut
    */
    void UnbindAllFromAnimFinishedBy(const EMO_ProgressAnimType& InType)
    {
        if(InType == EMO_ProgressAnimType::Start)
            UnbindAllFromAnimationFinished(AnimStart);
        else if(InType == EMO_ProgressAnimType::Refresh)
            UnbindAllFromAnimationFinished(AnimLoop);
        else if(InType == EMO_ProgressAnimType::Out)
            UnbindAllFromAnimationFinished(AnimOut);
    }
};

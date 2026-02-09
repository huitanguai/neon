class UMissionCom_Back : UUserWidget
{
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut;

    /*
    Start->AnimStart
    Out->AnimOut
    */
    void PlayAnimBy(const EMO_ProgressAnimType& InType)
    {
        StopAllAnimations();
        if(InType == EMO_ProgressAnimType::Start)
            PlayAnimation(AnimStart);
        else if(InType == EMO_ProgressAnimType::Out)
            PlayAnimation(AnimOut);
    }

    /*
    Start->AnimStart
    Out->AnimOut
    */
    void BindToAnimFinishedBy(const EMO_ProgressAnimType& InType,  FWidgetAnimationDynamicEvent InDelegate)
    {
        if(InType == EMO_ProgressAnimType::Start)
            BindToAnimationFinished(AnimStart, InDelegate);
        else if(InType == EMO_ProgressAnimType::Out)
            BindToAnimationFinished(AnimOut, InDelegate);
    }

    /*
    Start->AnimStart
    Out->AnimOut
    */
    void UnbindAllFromAnimFinishedBy(const EMO_ProgressAnimType& InType)
    {
        if(InType == EMO_ProgressAnimType::Start)
            UnbindAllFromAnimationFinished(AnimStart);
        else if(InType == EMO_ProgressAnimType::Out)
            UnbindAllFromAnimationFinished(AnimOut);
    }
};
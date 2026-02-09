class UMissionCom_Completed : UUserWidget
{
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtTips;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;


    void SetTipsText(FString TextL10NCode)
    {
        TxtTips.SetText(NeonL10N::GetCodeText(TextL10NCode));
    }


    void PlayAnimBy(const EMO_ProgressAnimType& InType)
    {
        if(InType == EMO_ProgressAnimType::Start)
            PlayAnimation(AnimStart); 
    }

    void BindToAnimFinishedBy(const EMO_ProgressAnimType& InType,  FWidgetAnimationDynamicEvent InDelegate)
    {
        if(InType == EMO_ProgressAnimType::Start)
            BindToAnimationFinished(AnimStart, InDelegate);
    }

    void UnbindAllFromAnimFinishedBy(const EMO_ProgressAnimType& InType)
    {
        if(InType == EMO_ProgressAnimType::Start)
            UnbindAllFromAnimationFinished(AnimStart);
    }
};
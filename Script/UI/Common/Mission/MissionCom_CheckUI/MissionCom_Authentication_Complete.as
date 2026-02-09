class UMissionCom_Authentication_Complete : UUserWidget
{
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;
    UPROPERTY(BindWidget)
	private UCommonTextBlock TxtTips;
    UPROPERTY(BlueprintReadWrite)
    FString TipsTextID;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        SetTipsText(TipsTextID);
    }

    void SetTipsText(FString TextID)
    {
        TxtTips.SetText(NeonL10N::GetCodeText(TextID));
    }

    /*
    Start->AnimStart
    */
    void PlayAnimBy(const EMO_ProgressAnimType& InType)
    {
        if(InType == EMO_ProgressAnimType::Start)
            PlayAnimation(AnimStart);
        
    }

    /*
    Start->AnimStart
    */
    void BindToAnimFinishedBy(const EMO_ProgressAnimType& InType,  FWidgetAnimationDynamicEvent InDelegate)
    {
        if(InType == EMO_ProgressAnimType::Start)
            BindToAnimationFinished(AnimStart, InDelegate);
    }

    /*
    Start->AnimStart
    */
    void UnbindAllFromAnimFinishedBy(const EMO_ProgressAnimType& InType)
    {
        if(InType == EMO_ProgressAnimType::Start)
            UnbindAllFromAnimationFinished(AnimStart);
    }
};
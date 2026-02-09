class UMissionCom_Tips : UUserWidget
{
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtTips;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart_Right;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut_Right;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart_Error;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut_Error;

    bool bTipsState;
    bool bIsStart = false;

    void SetTipsText(FString TextID)
    {
        TxtTips.SetText(NeonL10N::GetCodeText(TextID));
    }

    //此处只能播放Start动画，播放结束动画：
    void PlayAnimBy(const EMO_ProgressAnimType& InType, bool bIsRight, FString TipsTextID)
    {
        if(InType == EMO_ProgressAnimType::Start && (!bIsStart))
        {
            TxtTips.SetText(NeonL10N::GetCodeText(TipsTextID));
            if(bIsRight)
            {
                PlayAnimation(AnimStart_Right);
            }
            else
            {
                PlayAnimation(AnimStart_Error);
            }
            bTipsState = bIsRight;
            bIsStart = true;
        }
    }

    void PlayAnimEnd(bool bIsSucc = false)
    {//bIsSucc用作校验，确保对应正确的开始结束动画
        if(!bIsStart) return;
        if(bTipsState != bIsSucc) return;
        if(bTipsState)
        {
            PlayAnimation(AnimOut_Right);
        }
        else
        {
            PlayAnimation(AnimOut_Error);
        }
        bIsStart = false;
    }

    /*
    Start->AnimStart_Right
    Refresh->AnimStart_Error
    Press->AnimOut_Right
    Out->AnimOut_Error
    */
    void BindToAnimFinishedBy(const EMO_ProgressAnimType& InType,  FWidgetAnimationDynamicEvent InDelegate)
    {
        if(InType == EMO_ProgressAnimType::Start)
            BindToAnimationFinished(AnimStart_Right, InDelegate);
        else if(InType == EMO_ProgressAnimType::Refresh)
            BindToAnimationFinished(AnimStart_Error, InDelegate);
        else if(InType == EMO_ProgressAnimType::Press)
            BindToAnimationFinished(AnimOut_Right, InDelegate);
        else if(InType == EMO_ProgressAnimType::Out)
            BindToAnimationFinished(AnimOut_Error, InDelegate);
    }

    /*
    Start->AnimStart_Right
    Refresh->AnimStart_Error
    Press->AnimOut_Right
    Out->AnimOut_Error
    */
    void UnbindAllFromAnimFinishedBy(const EMO_ProgressAnimType& InType)
    {
        if(InType == EMO_ProgressAnimType::Start)
            UnbindAllFromAnimationFinished(AnimStart_Right);
        else if(InType == EMO_ProgressAnimType::Refresh)
            UnbindAllFromAnimationFinished(AnimStart_Error);
        else if(InType == EMO_ProgressAnimType::Press)
            UnbindAllFromAnimationFinished(AnimOut_Right);
        else if(InType == EMO_ProgressAnimType::Out)
            UnbindAllFromAnimationFinished(AnimOut_Error);
    }

    /*
    Start->AnimStart_Right
    Refresh->AnimStart_Error
    Press->AnimOut_Right
    Out->AnimOut_Error
    */
    UWidgetAnimation GetAnimationBy(const EMO_ProgressAnimType& InType)
    {
        if(InType == EMO_ProgressAnimType::Start)
            return AnimStart_Right;
        else if(InType == EMO_ProgressAnimType::Refresh)
            return AnimStart_Error;
        else if(InType == EMO_ProgressAnimType::Press)
            return AnimOut_Right;
        else if(InType == EMO_ProgressAnimType::Out)
            return AnimOut_Error;
        return nullptr;
    }
};
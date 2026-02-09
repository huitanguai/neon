struct FRC_InProgressData
{
    //FRC_TipsData RC_TipsData;

}

class UResourceCollection_InProgress : UNeonCommonUserWidgetBase
{
    UPROPERTY(BindWidget)
    UResourceCollection_Tips WBP_ResourceCollection_Tips;
    UPROPERTY(BindWidget)
    UProgressBar BarProgress;
    UPROPERTY(BindWidget)
    UOverlay FrameBar;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtTitle;

    UPROPERTY(EditAnywhere)
    FString CompleteText;
    UPROPERTY(EditAnywhere)
    FString NormalText;
    UPROPERTY(EditAnywhere)
    FString ErrorText;

    UPROPERTY(BindWidgetAnim, Transient)
	UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	UWidgetAnimation AnimAgain;
    UPROPERTY(BindWidgetAnim, Transient)
	UWidgetAnimation AnimError;

    void SetData(FRC_InProgressData InData)
    {
        FRC_TipsData RC_TipsData;
        RC_TipsData.State = 2; 
        WBP_ResourceCollection_Tips.SetData(RC_TipsData);
        PlayAnimation(AnimStart);
    }
    
    void UpdateProgress(float InPercent)
    {
        // bool b = ViewUtil::GetActive(BarProgress);
        // Print(f"InPercent={InPercent} BarProgress.visible={b}");
        BarProgress.SetPercent(InPercent);
        if(InPercent >= 0.99f)
        {
            SetTitleState(1);
        }
    }

    void SetTitleState(int32 InState)
    {
        Print(f"Set InState={InState}");
        //FText InText = FText::FromString(InState == 0 ? NormalText : (InState == 1 ? CompleteText : ErrorText));
        
        FText InText = InState == 0 ? NeonL10N::GetCodeText("CollectInProgress") : (InState == 1 ? NeonL10N::GetCodeText("CollectComplete") : NeonL10N::GetCodeText("CircuitFailure"));
        TxtTitle.SetText(InText);
        
        // if(InState == 1)
        // {
        //     FRC_TipsData RC_TipsData;
        //     RC_TipsData.State = 2; 
        //     WBP_ResourceCollection_Tips.SetData(RC_TipsData);
        // }
    }

    void PlayAnimAgain()
    {
        PlayAnimation(AnimAgain);
    }

    void PlayAnimError()
    {
        PlayAnimation(AnimError);
    }
}
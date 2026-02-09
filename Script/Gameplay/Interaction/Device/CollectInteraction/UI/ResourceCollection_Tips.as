struct FRC_TipsData
{
    int32 State;
}

class UResourceCollection_Tips : UNeonCommonUserWidgetBase
{
    UPROPERTY(BindWidget)
    UCanvasPanel FrameNormal;
    UPROPERTY(BindWidget)
    UCanvasPanel FrameComplete;

    UPROPERTY(BindWidgetAnim, Transient)
	UWidgetAnimation AnimDecoStart;
    UPROPERTY(BindWidgetAnim, Transient)
	UWidgetAnimation AnimComplete;

    void SetData(FRC_TipsData InData)
    {
        ViewUtil::SetActive(FrameNormal, InData.State == 1);
        ViewUtil::SetActive(FrameComplete, InData.State != 1);

        if(InData.State == 1)
            PlayAnimation(AnimDecoStart);
        else if(InData.State != 1)
            PlayAnimation(AnimComplete);
    }

    void PlayAnimComplete()
    {
        PlayAnimation(AnimComplete);
    }
    
}
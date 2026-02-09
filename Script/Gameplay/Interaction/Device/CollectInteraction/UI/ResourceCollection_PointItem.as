struct FRC_PointItemData
{
    FGameplayTag KeyTag;
}

class UResourceCollection_PointItem : UNeonCommonUserWidgetBase
{
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtPoint;
    UPROPERTY(BindWidget)
    private UBorder BorderColor;
    UPROPERTY(BindWidget)
    private UOverlay FramePoint;

    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimError;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimComplete;

    UPROPERTY()
    TMap<FGameplayTag, FText> KeyDic;

    UPROPERTY()
    ACollectInteractDevice_AS Deveice;

    void SetData(FRC_PointItemData InData, ACollectInteractDevice_AS InDevice)
    {
        if(KeyDic.Contains(InData.KeyTag))
            TxtPoint.SetText(KeyDic[InData.KeyTag]);
        
        StopAnimation(AnimStart);
        StopAnimation(AnimError);
        StopAnimation(AnimComplete);

        FramePoint.SetRenderOpacity(1.f);
        PlayAnimation(AnimStart);
        Deveice = InDevice;
    }

    void PlayAnimError()
    {
        UnbindAllFromAnimationFinished(AnimError);
        FWidgetAnimationDynamicEvent InDelegate;
        InDelegate.BindUFunction(this, n"OnAnimErrorFinish");
        BindToAnimationFinished(AnimError, InDelegate);
        PlayAnimation(AnimError);
    }



    void PlayAnimComplete()
    {
        UnbindAllFromAnimationFinished(AnimComplete);
        FWidgetAnimationDynamicEvent InDelegate;
        InDelegate.BindUFunction(this, n"OnAnimCompleteFinish");
        BindToAnimationFinished(AnimComplete, InDelegate);
        PlayAnimation(AnimComplete);
    }

    UFUNCTION()
    void OnAnimErrorFinish()
    {
        BorderColor.SetContentColorAndOpacity(FLinearColor::White);
    }

    UFUNCTION()
    void OnAnimCompleteFinish()
    {
        Deveice.bCanInput = true;
    }
}
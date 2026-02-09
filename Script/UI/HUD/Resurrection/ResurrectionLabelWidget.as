class UResurrectionLabelWidget : UUserWidget
{
    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimStart;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOut;

    TWeakObjectPtr<AResurrectionMap_Point> ResurrectionPointWeakPtr;


    void ResetState()
    {
        UnbindAllFromAnimationFinished(AnimOut);
        StopAnimation(AnimOut);
        StopAnimation(AnimStart);
        PlayAnimation(AnimStart, 0.f, 1, EUMGSequencePlayMode::Reverse, 1.0, false);
    }

    void PlayStartAnimation()
    {
        UnbindAllFromAnimationFinished(AnimOut);
        PlayAnimation(AnimStart, 0.f, 1, EUMGSequencePlayMode::Forward, 1.0, false);
    }

    void PlayOutAnimation(AResurrectionMap_Point ResurrectionPoint)
    {
        ResurrectionPointWeakPtr = ResurrectionPoint;
        FWidgetAnimationDynamicEvent InDelegate;
        InDelegate.BindUFunction(this, FName("OnAnimOutFinished"));
        BindToAnimationFinished(AnimOut, InDelegate);
        PlayAnimation(AnimOut, 0.f, 1, EUMGSequencePlayMode::Forward, 1.0, false);
    }

    UFUNCTION()
    void OnAnimOutFinished()
    {
        UnbindAllFromAnimationFinished(AnimOut);
        if (ResurrectionPointWeakPtr.IsValid())
        {
            ResurrectionPointWeakPtr.Get().HideResurrectionPointWidget();
        }
    }



}
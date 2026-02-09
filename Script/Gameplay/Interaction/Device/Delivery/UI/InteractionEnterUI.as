class UInteractionEnterUI : UInteractionSubPanelBase_AS
{
    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOnStart;

    UInteractionPanelBase_AS ParentObj;

    void PlayStartAnim(UInteractionPanelBase_AS InObject)
    {
        ParentObj = InObject;
        FWidgetAnimationDynamicEvent InDelegate;
        InDelegate.BindUFunction(this,n"OnStartAnimFinished");
        BindToAnimationFinished(AnimOnStart,InDelegate);

        PlayAnimation(AnimOnStart);

    }

    UFUNCTION()
    void OnStartAnimFinished()
    {
        UnbindAllFromAnimationFinished(AnimOnStart);
        ParentObj.OnOpenConsoleFinished();
    }
}
class URadarBeacon_Building : UUserWidget
{

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimStart;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOut;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimLoop;



    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        FWidgetAnimationDynamicEvent StartAnimDelegate;
        StartAnimDelegate.BindUFunction(this,n"OnAnimStartFinished");
        BindToAnimationFinished(AnimStart,StartAnimDelegate);
    }

    void PlayStartAnim()
    {
        PlayAnimation(AnimStart);
    }

    void PlayOutAnim()
    {
        PlayAnimation(AnimOut);
    }

    void PlayLoopAnim()
    {
        PlayAnimation(AnimLoop,0.f,0);
    }

    UFUNCTION()
    void OnAnimStartFinished()
    {
        PlayLoopAnim();
    }


}
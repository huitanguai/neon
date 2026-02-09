class UPlayerStatusTipItem : UUserWidget
{
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtName;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtStatus;

    UPROPERTY(Transient,BindWidgetAnim)
    UWidgetAnimation AnimStart;

    UPROPERTY(Transient,BindWidgetAnim)
    UWidgetAnimation AnimOut;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        ResetAnim();
    }

    void SetData(FText PlayerName, FText PlayerStatus)
    {
        SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        if(PlayerName.IsEmpty() || PlayerStatus.IsEmpty()) return;
        TxtName.SetText(PlayerName);
        TxtStatus.SetText(PlayerStatus);

        PlayAnimation(AnimStart);
        UnbindAllFromAnimationFinished(AnimOut);
        System::SetTimerByName(this, n"OnHide", 3.f, false);
    }

    void MoveUpTip(FText PlayerName, FText PlayerStatus)
    {
        SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        if(PlayerName.IsEmpty() || PlayerStatus.IsEmpty()) return;
        TxtName.SetText(PlayerName);
        TxtStatus.SetText(PlayerStatus);
    }

    void ResetAnim()
    {
        PlayAnimation(AnimStart, 0.01f, 1, EUMGSequencePlayMode::Reverse, 5.f);
        PlayAnimation(AnimOut, 0.01f, 1, EUMGSequencePlayMode::Reverse, 5.f);
    }

    UFUNCTION()
    void OnAnimOutFinish()
    {
        SetVisibility(ESlateVisibility::Collapsed);
        ResetAnim();
    }

    UFUNCTION()
    void OnHide()
    {
        if(IsAnimationPlaying(AnimOut))
        {
            return;
        }

        FWidgetAnimationDynamicEvent InDelegate;
        InDelegate.BindUFunction(this,n"OnAnimOutFinish");
        BindToAnimationFinished(AnimOut,InDelegate);
        PlayAnimation(AnimOut);
    }

    FText GetPlayerName()
    {
        return TxtName.GetText();
    }

    FText GetPlayerStatus()
    {
        return TxtStatus.GetText();
    }

}
class UBoundaryTipWnd : UWndBase
{
    // UPROPERTY()
    // FText TipTtext;

    UCommonTextBlock TxtCountdown;

    UWidgetAnimation AnimStart;

    UWidgetAnimation AnimOut;

    UWidgetAnimation AnimLoop;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        TxtCountdown = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtCountdown"));
        AnimStart = UMGWidget.GetAnimationByName(n"AnimStart1");
        AnimOut = UMGWidget.GetAnimationByName(n"AnimOut");
        AnimLoop = UMGWidget.GetAnimationByName(n"AnimLoop");
    }

    void SetData(int32 Sec)
    {
        //FText TxtSt =  FText::Format(TipTtext,FText::AsNumber(Sec,FNumberFormattingOptions::DefaultNoGrouping()));
        TxtCountdown.SetText(FText::AsNumber(Sec,FNumberFormattingOptions::DefaultNoGrouping()));
    }

	UFUNCTION(BlueprintOverride)
    void OnShow()
	{
        UMGWidget.StopAllAnimations();
        UMGWidget.UnbindAllFromAnimationFinished(AnimStart);
        FWidgetAnimationDynamicEvent InDelegate;
        InDelegate.BindUFunction(this,n"OnAnimStartFinished");
        UMGWidget.BindToAnimationFinished(AnimStart,InDelegate);
        UMGWidget.PlayAnimation(AnimStart);// ui框架show时会自动播放
	}
    

    UFUNCTION(BlueprintOverride)
    void OnHide()
	{
       
	}

    UFUNCTION()
    void OnAnimStartFinished()
    {
        UMGWidget.UnbindAllFromAnimationFinished(AnimStart);
        UMGWidget.PlayAnimation(AnimLoop,0,0);
    }

    void HidePanel()
    {
        // FWidgetAnimationDynamicEvent InDelegate;
        // InDelegate.BindUFunction(this,n"OnAnimOutFinished");
        // UMGWidget.BindToAnimationFinished(AnimOut,InDelegate);
        //UMGWidget.PlayAnimation(AnimOut); ui框架hide时会自动播放
    }

    UFUNCTION()
    void OnAnimOutFinished()
    {
        // UMGWidget.UnbindAllFromAnimationFinished(AnimOut);
        // Hide();
    }

}
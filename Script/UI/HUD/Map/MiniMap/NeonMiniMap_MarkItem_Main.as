

class UNeonMiniMap_MarkItem_Main : UNeonMiniMap_MarkItem
{

    UPROPERTY(BindWidget)
    UImage Icon_Task;
    
    UPROPERTY(BindWidget)
    UImage Img_Bg_shadow;

    UPROPERTY(BindWidget)
    UImage Img_Quality;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimFront;
    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimComplete;
    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOut;

    FLinearColor TempTaskColor;
    FLinearColor TempCornerolor;
    UTexture2D   TempTaskTexture;

    //设置任务图标颜色
    UFUNCTION(BlueprintOverride)
    void SetTaskIconColor(FLinearColor inColor)
    {
        // if (IsValid(Icon_Task))
        // {
        //     Icon_Task.SetColorAndOpacity(inColor);
        // }
        // else
        // {
        //     TempTaskColor = inColor;
        //     System::SetTimerByName(this, n"RetrySetTaskIconColor", 0.1f, false);
        // }
    }

    UFUNCTION(BlueprintOverride)
    void RetrySetTaskIconColor()
    {
        if (IsValid(Icon_Task))
        {
            Icon_Task.SetColorAndOpacity(TempTaskColor);
        }
    }

    UFUNCTION(BlueprintOverride)
    void SetTaskCornerColor(FLinearColor inColor)
    {
        TempCornerolor = inColor;
        System::SetTimerByName(this, n"RetrySetTaskCornerColor", 0.1f, false);
    }

    UFUNCTION(BlueprintOverride)
    void RetrySetTaskCornerColor()
    {
        if (IsValid(Img_Quality))
        {
            Img_Quality.SetColorAndOpacity(TempCornerolor);
        }
    }

    //设置任务图标材质
    UFUNCTION(BlueprintOverride)
    void SetTaskIconBrush(UTexture2D InTexture)
    {
        TempTaskTexture = InTexture;
        System::SetTimerByName(this, n"RetrySetTaskIconBrush", 0.1f, false);
    }

    UFUNCTION(BlueprintOverride)
    void RetrySetTaskIconBrush()
    {
        if (IsValid(Icon_Task) && IsValid(Img_Bg_shadow))
        {
            Icon_Task.SetBrushFromTexture(TempTaskTexture);
            Img_Bg_shadow.SetBrushFromTexture(TempTaskTexture);
        }
    }

    UFUNCTION(BlueprintOverride)
    void PlayCompleteAnim()
    {
        PlayAnimation(AnimComplete, 0.f, 1, EUMGSequencePlayMode::Forward, 1.25f, false);
    }

    UFUNCTION(BlueprintOverride)
    void PlayAnimOn()
    {
        PlayAnimation(AnimFront, 0.f, 1, EUMGSequencePlayMode::Reverse, 1.25f, false);
        PlayAnimation(AnimStart, 0.f, 1, EUMGSequencePlayMode::Forward, 1.25f, false);
    }

    UFUNCTION(BlueprintOverride)
    void PlayAnimActive()
    {
    }

    UFUNCTION(BlueprintOverride)
    void PlayAnimLock()
    {
        PlayAnimation(AnimFront, 0.f, 1, EUMGSequencePlayMode::Forward, 1.25f, false);
    }

    UFUNCTION(BlueprintOverride)
    void GetIconColorAndOpacity(FLinearColor& OutColor)
    {
        WidgetFunc::GetImageColorAndOpacity(Img_Quality, OutColor);
    }
}

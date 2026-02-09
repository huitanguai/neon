

class UNeonMiniMap_MarkItem_Branch : UNeonMiniMap_MarkItem
{
    default IconScale = 0.4f;

    UPROPERTY(BindWidget)
    UImage Icon_Task;
    
    UPROPERTY(BindWidget)
    UImage Icon_Task_shadow;

    UPROPERTY(BindWidget)
    UImage Img_Quality;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimTaskComplete;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimTaskOn;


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
        if (IsValid(Icon_Task) && IsValid(Icon_Task_shadow))
        {
            Icon_Task.SetBrushFromTexture(TempTaskTexture);
            Icon_Task_shadow.SetBrushFromTexture(TempTaskTexture);
        }
    }

    UFUNCTION(BlueprintOverride)
    void PlayCompleteAnim()
    {
        PlayAnimation(AnimTaskComplete, 0.f, 1, EUMGSequencePlayMode::Forward, 1.25f, false);
    }

    UFUNCTION(BlueprintOverride)
    void PlayAnimOn()
    {
        PlayAnimation(AnimTaskOn, 0.f, 1, EUMGSequencePlayMode::Forward, 1.25f, false);
    }

    UFUNCTION(BlueprintOverride)
    void PlayAnimActive()
    {
    }

    UFUNCTION(BlueprintOverride)
    void PlayAnimLock()
    {
    }

    UFUNCTION(BlueprintOverride)
    void GetIconColorAndOpacity(FLinearColor& OutColor)
    {
        WidgetFunc::GetImageColorAndOpacity(Icon_Task, OutColor);
    }
}

class UNeonMiniMap_OffMapMarkItemPlayer : UNeonMiniMap_OffMapMarkItem
{
    
    UPROPERTY(BindWidget)
    UImage Img_TaskTips;

    FLinearColor TempColor;

    UFUNCTION(BlueprintOverride)
    void SetIconColor(FLinearColor NewColor)
    {
        if(IsValid(Img_TaskTips))
        {
            Img_TaskTips.SetColorAndOpacity(NewColor);
        }
        else
        {
            TempColor = NewColor;
            // 如果Img_TaskTips未初始化，延时0.1秒后重试设置
            System::SetTimerByName(this, n"RetrySetIconColor", 0.1f, false);
        }
    }

    UFUNCTION(BlueprintOverride)
    void RetrySetIconColor()
    {
        if(IsValid(Img_TaskTips))
        {
            Img_TaskTips.SetColorAndOpacity(TempColor);
        }
    }
}
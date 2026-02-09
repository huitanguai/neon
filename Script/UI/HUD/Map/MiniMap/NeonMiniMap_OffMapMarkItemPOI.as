class UNeonMiniMap_OffMapMarkItemPOI : UNeonMiniMap_OffMapMarkItem
{
    
    UPROPERTY(BindWidget)
    UImage ImgIcon;

    UPROPERTY(BindWidget)
    UBorder MarkColor;

    UFUNCTION(BlueprintOverride)
    void SetIconColor(FLinearColor NewColor)
    {
        if(IsValid(MarkColor))
        {
            MarkColor.SetContentColorAndOpacity(NewColor);
        }
    }

    UFUNCTION(BlueprintOverride)
    void SetIconTexture(UTexture2D InTexture)
    {
        if (IsValid(ImgIcon))
        {
            ImgIcon.SetBrushFromTexture(InTexture);
        }
    }

    UFUNCTION(BlueprintOverride)
    void SetIconRenderTransformAngle(float Angle)
    {
        ImgIcon.SetRenderTransformAngle(180-Angle); 
    }
}
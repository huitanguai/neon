class UBeamHudItem : UItemBase
{
    UPROPERTY(BindWidget)
	UTextBlock len;

    UPROPERTY(BindWidget)
	UImage Image_23;

    // UPROPERTY()
    // FString IconPath;

    void SetItemLen(float InDis) override
    {
        Super::SetItemLen(InDis);

        if (len != nullptr)
        {
            int32 Mi = Math::FloorToInt(InDis);
            len.SetText(FText::FromString("" + Mi + "m"));
        }
    }

    UFUNCTION(BlueprintOverride)
    void SetIemIcon(UTexture2D InIcon)
    {
        if (InIcon != nullptr && Image_23 != nullptr)
        {
            Image_23.SetBrushFromTexture(InIcon, false);
        }
    }
}
class UNeonButtonBase : UCommonButtonBase
{
    UPROPERTY(EditAnywhere)
    FText ButtonText;

	// TODO add a press text style to TextStyle
    UPROPERTY(EditAnywhere)
    FSlateColor PressedTextColor;

	UPROPERTY(EditAnywhere)
    FSlateColor DefaultTextColor;

    UFUNCTION(BlueprintCallable)
	void SetButtonText(const FText& InText)
    {
        ButtonText = InText;
        UpdateButtonText(InText);
    }

    UFUNCTION(BlueprintEvent)
	void UpdateButtonText(const FText& InText) {}

	UFUNCTION(BlueprintEvent)
	void SetTextColor(FSlateColor InColor) {}

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        // Capture the current style-driven text color as default.
        if (!ButtonText.IsEmpty())
        {
            UpdateButtonText(ButtonText);
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnPressed()
    {
        SetTextColor(PressedTextColor);
    }

    UFUNCTION(BlueprintOverride)
    void OnReleased()
    {
        SetTextColor(DefaultTextColor);
    }

    // TODO yk Hover visuals is done by selected state
    void SetHoverVisuals(bool bIsHovered) 
	{
		SetIsSelected(bIsHovered);
		if (!bIsHovered) ClearSelection();
	}
}

class UNeonLargeMapUserWidget_Coordinate : UUserWidget
{
    UPROPERTY(BindWidget)
    UBorder BorderColor;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimStart;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOut;


    void SetBorderColor(FLinearColor InColor)
    {
        if(BorderColor != nullptr)
        {
            BorderColor.SetContentColorAndOpacity(InColor);
        }
    }

    void PlayStartAnimation()
    {
        PlayAnimation(AnimStart);
    }

    void PlayOutAnimation()
    {
        PlayAnimation(AnimOut);
    }

}
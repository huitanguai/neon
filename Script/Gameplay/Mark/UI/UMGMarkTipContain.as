class UUMGMarkTipContain : UUMGExtUserWidget
{
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Indicator")
    TSoftClassPtr<UUserWidget> IndicatorWidgetClass = nullptr;
}
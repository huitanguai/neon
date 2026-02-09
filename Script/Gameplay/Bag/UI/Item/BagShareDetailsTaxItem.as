class UBagShareDetailsTaxItem : UUserWidget
{
    UPROPERTY(BindWidget)
    UCommonActivatableWidgetSwitcher SwitcherStage;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtTaxation01;//未达到

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtTaxation02;//达到

    void SetData(bool bHasReach, float32 TaxRate = -1)
    {
        SwitcherStage.SetActiveWidgetIndex(bHasReach ? 1 : 0);
        FText TaxFormat = NeonL10N::GetCodeText("TaxRate");
        FText TxtStr = FText::Format(TaxFormat, TaxRate);
        TxtTaxation01.SetText(TxtStr);
        TxtTaxation02.SetText(TxtStr);
    }
}
class USettingDetails : UUserWidget
{
    private UCommonTextBlock CommonTextBlock_Title;
    private UCommonRichTextBlock CommonRichText_Description;
    private UCommonRichTextBlock CommonRichText_DisabledReason;

    UFUNCTION(BlueprintOverride)
    void OnInitialized()
    {
        ClearDetailsViewInfo();
    }

    void UpdateDetailsViewInfo(UDataObject_Base InDataObject)
    {
        if (InDataObject == nullptr)
        {
            return;
        }

        CommonTextBlock_Title.SetText(InDataObject.GetDisplayName());

        CommonRichText_Description.SetText(InDataObject.GetDescription());

        CommonRichText_DisabledReason.SetText(InDataObject.IsDataCurrentlyEditable()? FText() : InDataObject.GetDisabledRichText());
    }

    void ClearDetailsViewInfo()
    {
        CommonTextBlock_Title.SetText(FText());
        CommonRichText_Description.SetText(FText());
        CommonRichText_DisabledReason.SetText(FText());
    }


}
struct FRolePayUnlockPopupData
{
    FString Currency;
    int32 Value;

    FText TitleText;
    FText BtnEnterText;
    FText BtnCancelText;
};


class URolePayUnlockPopup : UCommonVerifyPopup
{
    private UCommonTextBlock TxtCurrency;
    private UCommonTextBlock TxtValue;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        Super::OnCreated();

        TxtCurrency = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtCurrency"));
        TxtValue = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtValue"));
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        Super::OnShow();
        
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        Super::OnHide();
        
    }

    void SetData(const FRolePayUnlockPopupData& InData)
    {
        TxtCurrency.SetText(FText::FromString(InData.Currency));
        TxtValue.SetText(FText::AsNumber(InData.Value, FNumberFormattingOptions()));
        TxtTitle.SetText(InData.TitleText.IsEmptyOrWhitespace() ? NeonL10N::GetCodeText("Common_ReadyOperator") : InData.TitleText);
        TxtConfirm.SetText(InData.BtnEnterText.IsEmptyOrWhitespace() ? NeonL10N::GetCodeText("Common_Confirm") : InData.BtnEnterText);
        TxtCancel.SetText(InData.BtnCancelText.IsEmptyOrWhitespace() ? NeonL10N::GetCodeText("Common_Back") : InData.BtnCancelText);
    }
}
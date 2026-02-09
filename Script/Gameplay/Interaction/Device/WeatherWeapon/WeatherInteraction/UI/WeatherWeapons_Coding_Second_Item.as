
struct FWW_CodingSecondItemData
{
    FString PasswordTextKey;
}

class UWeatherWeapons_Coding_Second_Item : UUserWidget
{
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtPassword;

    private FWW_CodingSecondItemData Data;

    void SetData(const FWW_CodingSecondItemData& InData)
    {
        Data = InData;

        TxtPassword.SetVisibility(InData.PasswordTextKey.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
        if(!InData.PasswordTextKey.IsEmpty())
            TxtPassword.SetText(NeonL10N::GetCodeText(InData.PasswordTextKey));
    }
}

enum EWW_MistakeItemState
{
    Correct,
    LeftIncorrect,
    RightIncorrect
}

struct FWW_CodingMistakeItemData
{
    EWW_MistakeItemState State;
}

class UWeatherWeapons_Coding_Mistake_Item : UUserWidget
{
    UPROPERTY(BindWidget)
    UCommonActivatableWidgetSwitcher SwitcherState;
    UPROPERTY(BindWidget)
    UImage ImgRight;
    UPROPERTY(BindWidget)
    UImage ImgLeft;

    private FWW_CodingMistakeItemData Data;

    void SetData(const FWW_CodingMistakeItemData& InData)
    {
        Data = InData;

        SwitcherState.SetActiveWidgetIndex(InData.State == EWW_MistakeItemState::Correct ? 0 : 1);
        ImgRight.SetVisibility(InData.State == EWW_MistakeItemState::RightIncorrect ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
        ImgLeft.SetVisibility(InData.State == EWW_MistakeItemState::LeftIncorrect ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    }
}
event void FSettingMenuTabClicked(USettingMenuTab InTab);

class USettingMenuTab : UUserWidget
{
    UPROPERTY(BindWidget)
    private UCommonBackBtn WBP_TabBtn;

    FSettingMenuTabClicked OnSettingMenuTabClicked;

    int32 ItemIndex = -1;

    UFUNCTION(BlueprintOverride)
    void OnInitialized()
    {
        ViewUtil::BindBtnClick(WBP_TabBtn, this, n"OnTabBtnClicked");
    }

    void SetData(int32 Index, FText Name)
    {
        ItemIndex = Index;
        if (WBP_TabBtn != nullptr)
        {
            WBP_TabBtn.SetName(Name);
        }
    }

    UFUNCTION()
    private void OnTabBtnClicked()
    {
        OnSettingMenuTabClicked.Broadcast(this);
    }
}
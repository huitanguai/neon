event void FPauseMenuTabClicked(UPauseMenuTab InTab);

class UPauseMenuTab : UUserWidget
{
    UPROPERTY(BindWidget)
    private UCommonBackBtn SetEntrance;

    FPauseMenuTabClicked OnPauseMenuTabClicked;

    int32 ItemIndex = -1;

    UFUNCTION(BlueprintOverride)
    void OnInitialized()
    {
        ViewUtil::BindBtnClick(SetEntrance, this, n"OnSetEntranceClicked");
    }

    void SetData(int32 Index, FText Name)
    {
        ItemIndex = Index;
        SetEntrance.SetName(Name);
    }

    UFUNCTION()
    private void OnSetEntranceClicked()
    {
        OnPauseMenuTabClicked.Broadcast(this);
    }
}
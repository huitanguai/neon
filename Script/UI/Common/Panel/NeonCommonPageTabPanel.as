class UNeonCommonPageTabPanel : UWndBase
{
    private ULoopScrollBox ListPageTab;
    private UCommonPageTabPanelWndData TabPanelWndData;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        ListPageTab = Cast<ULoopScrollBox>(UMGWidget.FindChildWidget(n"ListPageTab"));
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        ViewUtil::BindLoopScrollBox(ListPageTab, this, n"OnListPageTabRefreshItemByStep");
        RefreshTabs();
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        ViewUtil::UnbindLoopScrollBox(ListPageTab, this, n"OnListPageTabRefreshItemByStep");
    }

    UFUNCTION()
    private void OnListPageTabRefreshItemByStep(UWidget Item, int32 Index)
    {
        UCommonPageTabBtn TabItem = Cast<UCommonPageTabBtn>(Item);
        if (!IsValid(TabItem))
        {
            return;
        }
        if (!IsValid(TabPanelWndData))
        {
            return;
        }

        FCommonPageTabItemData Data = TabPanelWndData.GetTabItemDataByIndex(Index);
        TabItem.SetData(Data.TabButtonText, Data.TargetWndName);
        TabItem.SetCurrentWndName(TabPanelWndData.GetCurrentWndName());
        bool bIsCurrent = (Data.TargetWndName == TabPanelWndData.GetCurrentWndName());
        TabItem.SetInteractable(!bIsCurrent);
    }

    // 刷新Tab列表，添加更多安全检查
    void RefreshTabs()
    {
        if (!IsValid(ListPageTab))
        {
            return;
        }

        TabPanelWndData = Cast<UCommonPageTabPanelWndData>(WndData);
        if (IsValid(TabPanelWndData))
        {
            int32 TabCount = TabPanelWndData.GetTabItemCount();
            ListPageTab.SetItemCount(TabCount);
        }
        else
        {
            ListPageTab.SetItemCount(0);
        }

        ListPageTab.RefreshAllItems();
    }

    // 此接口已废弃
    void ShowWithGroup(ECommonPageTabGroup Group, FName CurrentWnd)
    {
        TabPanelWndData = Cast<UCommonPageTabPanelWndData>(WndData);
        if (!IsValid(TabPanelWndData))
        {
            return;
        }

        TabPanelWndData.SetCurrentGroup(Group);
        TabPanelWndData.SetCurrentWndName(CurrentWnd);
        RefreshTabs();
    }
}
class UCommonPageTabBtn : UUserWidget
{
    UPROPERTY(BindWidget)
    private UCommonBackBtn WBP_Button;

    private FName TargetWndName = NAME_None;
    private FName CurrentWndName = NAME_None;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        if (IsValid(WBP_Button) && IsValid(WBP_Button.Button))
        {
            WBP_Button.Button.OnClicked.AddUFunction(this, n"_OnBtnClicked");
            WBP_Button.SetIsEnabled(true);
        }
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        if (IsValid(WBP_Button) && IsValid(WBP_Button.Button))
        {
            WBP_Button.Button.OnClicked.Unbind(this, n"_OnBtnClicked");
        }
    }

    void SetButtonText(FText TabButtonText)
    {
        WBP_Button.SetName(TabButtonText);
    }

    void SetTargetWndName(FName InWndName)
    {
        TargetWndName = InWndName;
    }

    void SetCurrentWndName(FName InWndName)
    {
        CurrentWndName = InWndName;
    }

    void SetData(FText InText, FName InWndName)
    {
        SetButtonText(InText);
        SetTargetWndName(InWndName);
    }

    void SetInteractable(bool bEnabled)
    {
        if (IsValid(WBP_Button))
        {
            WBP_Button.SetIsEnabled(bEnabled);
        }
        if (IsValid(WBP_Button) && IsValid(WBP_Button.Button))
        {
            WBP_Button.Button.SetIsEnabled(bEnabled);
        }
    }

    UFUNCTION()
    private void _OnBtnClicked()
    {
        if (TargetWndName == NAME_None)
        {
            return;
        }

        // 隐藏当前窗口
        if (CurrentWndName != NAME_None && CurrentWndName != TargetWndName)
        {
            ViewUtil::HideWnd(CurrentWndName);
        }

        // 显示目标窗口
        ViewUtil::ShowWnd(TargetWndName);

        // 更新WndData中的CurrentWndName，确保状态同步
        UCommonPageTabPanelWndData PageTabWndData = Cast<UCommonPageTabPanelWndData>(ViewUtil::GetOrCreateWndData(GameMainWndName::CommonPageTabPanel));
        if (IsValid(PageTabWndData))
        {
            PageTabWndData.SetCurrentWndName(TargetWndName);
        }

        // 刷新tab面板显示状态
        UNeonCommonPageTabPanel PageTabWnd = Cast<UNeonCommonPageTabPanel>(ViewUtil::GetWnd(GameMainWndName::CommonPageTabPanel));
        if (IsValid(PageTabWnd))
        {
            PageTabWnd.RefreshTabs();
        }
    }
}

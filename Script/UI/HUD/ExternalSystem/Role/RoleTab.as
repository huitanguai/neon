event void FOnClickAtRoleTabItemEvent(URoleTab Item, int32 InRoleID);

class URoleTab : UUserWidget
{
    UPROPERTY(BindWidget)
    private UButton BtnTab;

    UPROPERTY(BindWidget)
    private UCommonActivatableWidgetSwitcher SwitcherStage;

    UPROPERTY(BindWidget)
    private UImage ImgIconNor;

    UPROPERTY(BindWidget)
    private UImage ImgIconSele;

    UPROPERTY(BindWidget)
    private UCanvasPanel FrameLock;

    UPROPERTY(BindWidget)
    private UCanvasPanel FrameDefault;

    private bool bIsSelected = false;
    private bool bIsUnlocked = false;
    private bool bIsEquipped = false;
    private int32 RoleID = -1;

    FOnClickAtRoleTabItemEvent OnClickAtRoleTabItem;

    UFUNCTION(BlueprintOverride)
    private void Construct()
    {
        if (BtnTab.IsValid_())
        {
            BtnTab.OnClicked.AddUFunction(this, n"_OnBtnTabClick");
        }
        UpdateVisual();
    }

    UFUNCTION(BlueprintOverride)
    private void Destruct()
    {
        if (BtnTab.IsValid_())
        {
            BtnTab.OnClicked.Unbind(this, n"_OnBtnTabClick");
        }
        OnClickAtRoleTabItem.Clear();
    }

    UFUNCTION()
    private void _OnBtnTabClick()
    {
        OnClickAtRoleTabItem.Broadcast(this, RoleID);
    }

    void SetData(int32 InRoleID, FName InIconResID, bool bInUnlocked, bool bInEquipped)
    {
        RoleID = InRoleID;
        bIsUnlocked = bInUnlocked;
        bIsEquipped = bInEquipped;

        if (ImgIconNor.IsValid_())
        {
            WidgetFunc::SetImageBrushByUIResID(ImgIconNor, InIconResID, true);
        }
        if (ImgIconSele.IsValid_())
        {
            WidgetFunc::SetImageBrushByUIResID(ImgIconSele, InIconResID, true);
        }

        UpdateVisual();
    }

    void SetSelectState(bool bInSelected)
    {
        if (bIsSelected != bInSelected)
        {
            bIsSelected = bInSelected;
            UpdateVisual();
        }
    }

    int32 GetRoleID() const
    {
        return RoleID;
    }

    bool IsSelected() const
    {
        return bIsSelected;
    }

    private void UpdateVisual()
    {
        if (SwitcherStage.IsValid_())
        {
            SwitcherStage.SetActiveWidgetIndex(bIsSelected ? 1 : 0);
        }

        if (FrameLock.IsValid_())
        {
            ViewUtil::SetActive(FrameLock, !bIsUnlocked);
        }
        if (FrameDefault.IsValid_())
        {
            ViewUtil::SetActive(FrameDefault, bIsEquipped);
        }
    }
}
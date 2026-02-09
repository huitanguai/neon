event void FOnClickAtWeaponTypesTabItemEvent(UWeaponTypesTabItem Item, int32 Index);

class UWeaponTypesTabItem : UUserWidget
{
    UPROPERTY(BindWidget)
    private UButton BtnTab;

    UPROPERTY(BindWidget)
    private UImage ImgIconNor;

    UPROPERTY(BindWidget)
    private UImage ImgIconSele;

    UPROPERTY(BindWidget)
    private UWidgetSwitcher SwitcherStage;

    //缓存数据声明
    private bool bIsSelected = false;
    private int32 TabIndex = -1;

    //事件声明
    FOnClickAtWeaponTypesTabItemEvent OnClickAtTabItem;

    UFUNCTION(BlueprintOverride)
    private void Construct()
    {
        if(BtnTab.IsValid_())
        {
            BtnTab.OnClicked.AddUFunction(this, n"_OnBtnTabClick");
        }

        bIsSelected = false;
        _UpdateOnSelectStateChanged();
        
    }

    UFUNCTION(BlueprintOverride)
    private void Destruct()
    {
        if(BtnTab.IsValid_())
        {
            BtnTab.OnClicked.Unbind(this, n"_OnBtnTabClick");
        }
        OnClickAtTabItem.Clear();
    }

    UFUNCTION()
    void _OnBtnTabClick()
    {
        // Log(f"WeaponTypesTabItem OnClickAtTabItem: {TabIndex}");
        OnClickAtTabItem.Broadcast(this, TabIndex);
    }

    void SetData(int32 InIndex, FWeaponPageTabData ItemData)
    {   
        TabIndex = InIndex;
        if(ImgIconNor.IsValid_())
        {
            WidgetFunc::SetImageBrushByUIResID(ImgIconNor, ItemData.TabIcon);
        }
        if(ImgIconSele.IsValid_())
        {
            WidgetFunc::SetImageBrushByUIResID(ImgIconSele, ItemData.TabIcon);
        }
    }

    void SetSelectState(bool bInSelected)
    {
        if(bIsSelected != bInSelected)
        {
            bIsSelected = bInSelected;
            _UpdateOnSelectStateChanged();

        }
    }

    int32 GetTabIndex() const
    {
        return TabIndex;
    }

    bool IsSelected() const
    {
        return bIsSelected;
    }

    private void _UpdateOnSelectStateChanged()
    {
        if(SwitcherStage.IsValid_())
        {
            SwitcherStage.SetActiveWidgetIndex(bIsSelected ? 1 : 0);
        }
    }

}
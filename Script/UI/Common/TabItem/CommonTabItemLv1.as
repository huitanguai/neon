

struct FNeonTabItemCfgData
{
    FName UIResID;
    int32 Index = -1;

    FNeonTabItemCfgData(FName InUIResID, int32 TabIndex)
    {
        UIResID = InUIResID;
        Index = TabIndex;
    }
}

event void FOnClickAtNeonTabItemEvent(UNeonTabItemLv1 Item, int32 Index);

class UNeonTabItemLv1 : UUserWidget
{
    UPROPERTY(BindWidget)
    private UButton BtnTab;

    UPROPERTY(BindWidget)
    private UCommonActivatableWidgetSwitcher SwitcherStage;

    UPROPERTY(BindWidget)
    private UImage ImgIconNor;

    UPROPERTY(BindWidget)
    private UImage ImgIconSele;

    //缓存数据声明
    private bool _bIsSelected = false;
    private int32 _TabIndex = -1;

    //事件声明
    FOnClickAtNeonTabItemEvent OnClickAtTabItem;

    UFUNCTION(BlueprintOverride)
    private void Construct()
    {
        BtnTab.OnClicked.AddUFunction(this, n"_OnBtnTabClick");

        _bIsSelected = false;
        _UpdateOnSelectStateChanged();
        
    }

    UFUNCTION(BlueprintOverride)
    private void Destruct()
    {
        BtnTab.OnClicked.Unbind(this, n"_OnBtnTabClick");
    }

    UFUNCTION()
    void _OnBtnTabClick()
    {
        Log(f"DepotTabItem OnClickAtTabItem: {_TabIndex}");
        OnClickAtTabItem.Broadcast(this, _TabIndex);
        
    }

    void SetData(FNeonTabItemCfgData ItemData)
    {   
        _TabIndex = ItemData.Index;
        WidgetFunc::SetImageBrushByUIResID(ImgIconNor, ItemData.UIResID, true);
        WidgetFunc::SetImageBrushByUIResID(ImgIconSele, ItemData.UIResID, true);
    }

    void SetSelectState(bool bIsSelected)
    {
        if(_bIsSelected != bIsSelected)
        {
            _bIsSelected = bIsSelected;
            _UpdateOnSelectStateChanged();

        }
    }

    int32 GetTabIndex() const
    {
        return _TabIndex;
    }

    bool IsSelected() const
    {
        return _bIsSelected;
    }

    private void _UpdateOnSelectStateChanged()
    {
       SwitcherStage.SetActiveWidgetIndex(_bIsSelected ? 1 : 0);
    }

}


struct FNeonStoreTabItemCfgData
{
    FName TabItemName;
    int32 Index = -1;

    FNeonStoreTabItemCfgData(FName TabName, int32 TabIndex)
    {
        TabItemName = TabName;
        Index = TabIndex;
    }
}

event void FOnClickAtNeonStoreTabItemEvent(UShopTabItemLv1 Item, int32 Index);

class UShopTabItemLv1 : UUserWidget
{
    UPROPERTY(BindWidget)
    private UButton BtnTab;

    UPROPERTY(BindWidget)
    private UImage ImgMercchantNor;

    UPROPERTY(BindWidget)
    private UImage ImgMercchantSele;

    UPROPERTY(BindWidget)
    private UCanvasPanel Selected;

    UPROPERTY(BindWidget)
    UCommonActivatableWidgetSwitcher SwitcherStage;

    //缓存数据声明
    private bool _bIsSelected = false;
    private int32 _TabIndex = -1;

    // UPROPERTY(EditAnywhere, Category = "Tab|TxtColor")
    // FLinearColor SelectedColor =FLinearColor(1.0, 1.0, 1.0, 1.0);
    // UPROPERTY(EditAnywhere, Category = "Tab|TxtColor")
    // FLinearColor UnSelectedColor =FLinearColor(0.0, 0.0, 0.0, 1.0);

    //事件声明
    FOnClickAtNeonStoreTabItemEvent OnClickAtTabItem;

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

    void SetData(FNeonStoreTabItemCfgData ItemData)
    {   
        _TabIndex = ItemData.Index;
        WidgetFunc::SetImageBrushByUIResID(ImgMercchantNor, ItemData.TabItemName, true);
        WidgetFunc::SetImageBrushByUIResID(ImgMercchantSele, ItemData.TabItemName, true);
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
        //Selected.SetVisibility(_bIsSelected == true ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
        SwitcherStage.SetActiveWidgetIndex(_bIsSelected == true ? 1 : 0);
    }

}
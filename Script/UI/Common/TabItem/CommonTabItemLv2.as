

struct FCommonTabItemLv2CfgData
{
    FText TabItemName;
    int32 Index = -1;

    FCommonTabItemLv2CfgData(FText TabName, int32 TabIndex)
    {
        TabItemName = TabName;
        Index = TabIndex;
    }
}

event void FOnClickAtTabItemLv2Event(UCommonTabItemLv2 Item, int32 Index);

class UCommonTabItemLv2 : UUserWidget
{
    UPROPERTY(BindWidget)
    private UButton BtnEnter;

    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtTab;

    UPROPERTY(BindWidget)
    private UCanvasPanel FrameSelect;

    //缓存数据声明
    private bool _bIsSelected = false;
    private int32 _TabIndex = -1;
    UPROPERTY(EditAnywhere, Category = "Tab|TxtColor")
    FLinearColor SelectedColor =FLinearColor(1.0, 1.0, 1.0, 1.0);
    UPROPERTY(EditAnywhere, Category = "Tab|TxtColor")
    FLinearColor UnSelectedColor =FLinearColor(0.0, 0.0, 0.0, 1.0);

    //事件声明
    FOnClickAtTabItemLv2Event OnClickAtTabItem;

    UFUNCTION(BlueprintOverride)
    private void Construct()
    {
        BtnEnter.OnClicked.AddUFunction(this, n"_OnBtnEnterClick");

        _bIsSelected = false;
        _UpdateOnSelectStateChanged();
        
    }

    UFUNCTION(BlueprintOverride)
    private void Destruct()
    {
        BtnEnter.OnClicked.Unbind(this, n"_OnBtnEnterClick");
    }

    UFUNCTION()
    void _OnBtnEnterClick()
    {
        Log(f"DepotTabItem OnClickAtTabItem: {_TabIndex}");
        OnClickAtTabItem.Broadcast(this, _TabIndex);
        
    }

    void SetData(FCommonTabItemLv2CfgData ItemData)
    {   
        _TabIndex = ItemData.Index;
        TxtTab.SetText(ItemData.TabItemName);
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
        TxtTab.SetColorAndOpacity(_bIsSelected == true ? SelectedColor : UnSelectedColor);
        ViewUtil::SetActive(FrameSelect, _bIsSelected);
    }

}
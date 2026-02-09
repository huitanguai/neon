event void FOnTabItemSelectEvent(UTabItem Item, int32 Index);

struct FTabItemData
{
    UPROPERTY()
    FText TabItemName;

    UPROPERTY()
    int32 Index = -1;
}

class UTabItem : UUserWidget
{
    UPROPERTY(BindWidget)
    private UButton BtnTab;
    UPROPERTY(BindWidget)
    private UCanvasPanel FrameSelected;
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtTitle;

    //缓存数据声明
    private bool _bIsSelected = false;
    private int32 _TabIndex = -1;
    private FText _TabName;
    
    UPROPERTY(EditAnywhere, Category = "Tab | TxtColor")
    FLinearColor SelectedColor =FLinearColor(1.0 ,1.0 , 1.0, 0.749);
    UPROPERTY(EditAnywhere, Category = "Tab | TxtColor")
    FLinearColor UnSelectedColor =FLinearColor(0.0, 0.0, 0.0, 1.0);
    
    //事件声明
    FOnTabItemSelectEvent OnItemSelected;

    UFUNCTION(BlueprintOverride)
    private void Construct()
    {
        BtnTab.OnClicked.AddUFunction(this, n"_OnClickedHandle");
        _bIsSelected = false;

    }

    UFUNCTION(BlueprintOverride)
    private void Destruct()
    {
        BtnTab.OnClicked.Unbind(this, n"_OnClickedHandle");
    }
    
    UFUNCTION()
    private void _OnClickedHandle()
    {
        Log(f"TabItem OnClickHandle: {_TabIndex}");
        OnItemSelected.Broadcast(this, _TabIndex);
    }

    void SetTabData(FTabItemData ItemData)
    {
        _TabIndex = ItemData.Index;
        _TabName = ItemData.TabItemName;
        TxtTitle.SetText(ItemData.TabItemName);
    }

    void SetSelectState(bool bIsSelected)
    {
        if(_bIsSelected != bIsSelected)
        {
            _bIsSelected = bIsSelected;
            _UpdateOnSelectStateChanged();

        }
    }

    private void _UpdateOnSelectStateChanged()
    {
        TxtTitle.SetColorAndOpacity(_bIsSelected == true ? SelectedColor : UnSelectedColor);
        ViewUtil::SetActive(FrameSelected, _bIsSelected);
    }

    int32 GetTabIndex() { return _TabIndex; }

    FText GetTabName() { return _TabName;}

    bool IsSelected() {return _bIsSelected; }
}
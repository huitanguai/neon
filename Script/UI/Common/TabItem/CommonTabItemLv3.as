struct FNeonTabItemLv3Data
{
    FText TabItemName;
    int32 Index = -1;
    FNeonTabItemLv3Data(FText TabName, int32 TabIndex)
    {
        TabItemName = TabName;
        Index = TabIndex;
    }
}

event void FNeonTabItemLv3SelectEvent(UNeonTabItemLv3 Item, int32 Index);

class UNeonTabItemLv3 : UUserWidget
{
    UPROPERTY(BindWidget)
    private UButton BtnEnter;

    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtTab;

    UPROPERTY(BindWidget)
    private UCanvasPanel FrameSelect;

    FNeonTabItemLv3SelectEvent OnItemSelected;

    private bool _bIsSelected = false;
    private int32 _TabIndex = -1;
    UPROPERTY(EditAnywhere, Category="Tab|TxtColor")
    FLinearColor SelectedColor =FLinearColor(1.0, 1.0, 1.0, 1.0);
    UPROPERTY(EditAnywhere, Category="Tab|TxtColor")
    FLinearColor UnSelectedColor =FLinearColor(0.0, 0.0, 0.0, 1.0);

    UFUNCTION(BlueprintOverride)
    private void Construct()
    {
        Log("UNeonTabItemLv3 Construct");
        BtnEnter.OnClicked.AddUFunction(this, n"_OnBtnEnterClick");

        _bIsSelected = false;
        _UpdateOnSelectStateChanged();
    }

    UFUNCTION(BlueprintOverride)
    private void Destruct()
    {
        Log("UNeonTabItemLv3 Destruct");
        BtnEnter.OnClicked.Unbind(this, n"_OnBtnEnterClick");
    }


    UFUNCTION()
    void _OnBtnEnterClick()
    {
        Log(f"OnBtnEnterClick: {_TabIndex}");
        OnItemSelected.Broadcast(this, _TabIndex);
    }

    void SetData(FNeonTabItemLv3Data TabData)
    {
        _TabIndex = TabData.Index;
        TxtTab.SetText(TabData.TabItemName);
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
        TxtTab.SetColorAndOpacity(_bIsSelected ? SelectedColor : UnSelectedColor);
        ViewUtil::SetActive(FrameSelect, _bIsSelected);
    }
}
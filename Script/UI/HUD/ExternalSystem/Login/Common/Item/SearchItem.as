event void FOnSearchItemSelectEvent(USearchItem Item, int32 Index);

struct FSearchItemData
{
    UPROPERTY()
    FText TabItemName = FText::FromString("");

    UPROPERTY()
    bool bIsSelected = false;

    UPROPERTY()
    int32 Index = -1;
}

class USearchItem : UNeonCommonUserWidgetBase
{
    UPROPERTY(BindWidget)
    UButton Button;

    UPROPERTY(BindWidget)
    UCommonTextBlock Text;

    //缓存数据声明
    bool bIsSelected = false;

    int32 Index = -1;

    FSearchItemData CurrentItemData;

    UPROPERTY(EditAnywhere, Category = "Config | Color")
    FLinearColor SelectedColor;
    UPROPERTY(EditAnywhere, Category = "Config | Color")
    FLinearColor UnSelectedColor;

    //事件声明
    FOnButtonClickedEvent OnItemClicked;
    FOnSearchItemSelectEvent OnItemHovered;
    FOnSearchItemSelectEvent OnItemUnHovered;
    FOnSearchItemSelectEvent OnItemSelected;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        Button.OnClicked.AddUFunction(this, n"OnClickedHandle");
        Button.OnHovered.AddUFunction(this, n"OnHoveredHandle");
        Button.OnUnhovered.AddUFunction(this, n"OnUnHoveredHandle");

    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        Button.OnClicked.Unbind(this, n"OnClickedHandle");
        Button.OnHovered.Unbind(this, n"OnHoveredHandle");
        Button.OnUnhovered.Unbind(this, n"OnUnHoveredHandle");
    }

    UFUNCTION()
    void OnClickedHandle()
    {
        if(!bIsSelected)
            Select();

        OnItemClicked.Broadcast();
        OnItemSelected.Broadcast(this, Index);
        Log(f"TabItem OnClickHandle: {Index}");
    }

    UFUNCTION()
    void OnHoveredHandle()
    {
        OnItemHovered.Broadcast(this, Index);
        Text.SetColorAndOpacity(SelectedColor);
    }

    UFUNCTION()
    void OnUnHoveredHandle()
    {
        OnItemUnHovered.Broadcast(this, Index);
        Text.SetColorAndOpacity(UnSelectedColor);
    }


    private void Select()
    {
        bIsSelected = true;
        CurrentItemData.bIsSelected = true;
        SetSelect(true);
        OnItemSelected.Broadcast(this, Index);  
    }


    private void UnSelect()
    {
        bIsSelected = false;
        CurrentItemData.bIsSelected = false;
        SetSelect(false);
    }

 
    void SetData(FSearchItemData ItemData)
    {
        CurrentItemData = ItemData;
        SetIndex(ItemData);
        SetTitle(ItemData);
        SetSelect(ItemData.bIsSelected);
    }

    void SetIndex(FSearchItemData ItemData)
    {
         Index = ItemData.Index;
    }

    void SetTitle(FSearchItemData ItemData)
    {
        Text.SetText(ItemData.TabItemName);
    }

    //设置选择
    void SetSelect(bool bIsTabSelected)
    {
        Text.SetColorAndOpacity(bIsTabSelected == true ? SelectedColor : UnSelectedColor);
    }

    int32 GetIndex() { return Index; }

    bool IsSelected() { return bIsSelected; }
}
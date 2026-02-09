event void FOnItemSelectEvent(UWidget InItem, int32 InIndex);

class USelectItemBase : UNeonCommonUserWidgetBase
{
    UPROPERTY(BindWidget)
    UButton Button;

    UPROPERTY()
    bool bIsSelected = false;

    UPROPERTY()
    int32 Index = -1;

    FOnButtonClickedEvent OnItemClicked;
    FOnItemSelectEvent OnItemHovered;
    FOnItemSelectEvent OnItemUnHovered;
    FOnItemSelectEvent OnItemSelected;
    //FOnItemSelectEvent OnItemUpdate;
    
    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        Button.OnClicked.AddUFunction(this, n"OnClickedHandle");
        Button.OnHovered.AddUFunction(this, n"OnHoveredHandle");
        Button.OnUnhovered.AddUFunction(this, n"OnUnHoveredHandle");
        //OnItemUpdate.Broadcast(this, Index);
    }

    UFUNCTION()
    void OnClickedHandle()
    {
        if(!bIsSelected)
            Select();

        OnItemClicked.Broadcast();
    }

    UFUNCTION()
    void OnHoveredHandle()
    {
        OnItemHovered.Broadcast(this, Index);
    }

    UFUNCTION()
    void OnUnHoveredHandle()
    {
        OnItemUnHovered.Broadcast(this, Index);
    }

    UFUNCTION()
    void Select()
    {
        bIsSelected = true;
        OnItemSelected.Broadcast(this, Index);
    }

    UFUNCTION()
    void UnSelect()
    {
        bIsSelected = false;
        //OnItemUpdate.Broadcast(this, Index);
    }

    UFUNCTION()
    void SetData(int32 InIndex)
    {
        Index = InIndex;
    }

    UFUNCTION()
    int32 GetIndex() { return Index; }

    UFUNCTION()
    bool IsSelected() { return bIsSelected; }
    
}
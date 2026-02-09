class USelectList : UNeonCommonUserWidgetBase
{
    // UPROPERTY(BindWidget)
    // UScrollBox ScrollBox;

    UPROPERTY(BindWidget)
    UVerticalBox VerticalBox;

    UPROPERTY(EditAnywhere)
    TSubclassOf<USelectItemBase> ItemClass; 

    UPROPERTY()
    int32 Count = -1;

    UPROPERTY()
    int32 SelectedIndex = -1;

    UPROPERTY()
    int32 HoveredIndex = -1;

    private TMap<int32, TWeakObjectPtr<USelectItemBase>> Index2ItemDic;

    FOnItemSelectEvent OnItemUpdate;
    FOnItemSelectEvent OnItemSelected;

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        
    }

    UFUNCTION()
    void SetCount(int32 InCount)
    {
        Count = InCount;

        APlayerController PC = Gameplay::GetPlayerController(0);
        VerticalBox.ClearChildren();
        Index2ItemDic.Empty();
        for(int32 i = 0; i < Count; i++)
        {
            UUserWidget UserWidget = WidgetBlueprint::CreateWidget(ItemClass, PC);
            USelectItemBase SItem = Cast<USelectItemBase>(UserWidget);
            if(IsValid(SItem))
            {
                VerticalBox.AddChild(UserWidget);
                SItem.OnItemSelected.AddUFunction(this, n"OnItemSelectedHandle");
                SItem.OnItemHovered.AddUFunction(this, n"OnItemHoveredHandle");
                SItem.OnItemUnHovered.AddUFunction(this, n"OnItemUnHoveredHandle");
                //SItem.OnItemUpdate.AddUFunction(this, n"OnItemUpdateHandle");
                SItem.SetData(i);

                Index2ItemDic.Add(i, SItem);

                OnItemUpdate.Broadcast(SItem, SItem.GetIndex());
            }
        }
    }

    UFUNCTION()
    void OnItemSelectedHandle(UWidget InItem, int32 InIndex)
    {
        SelectedIndex = InIndex;

        OnItemSelected.Broadcast(InItem, InIndex);

        TArray<UWidget> ItemArr = VerticalBox.GetAllChildren();
        for(auto& Tmp : ItemArr)
        {
            USelectItemBase Item = Cast<USelectItemBase>(Tmp);
            if(IsValid(Item))
            {
                if(InIndex != Item.GetIndex())
                    Item.UnSelect();
                OnItemUpdate.Broadcast(Item, Item.GetIndex());
            }
        }
        
    }

    UFUNCTION()
    void OnItemHoveredHandle(UWidget InItem, int32 InIndex)
    {
        HoveredIndex = InIndex;

        UpdateAllItem();
    }

    UFUNCTION()
    void OnItemUnHoveredHandle(UWidget InItem, int32 InIndex)
    {
        HoveredIndex = -1;
        
        UpdateAllItem();
    }

    UFUNCTION()
    void UpdateAllItem()
    {
        TArray<UWidget> ItemArr = VerticalBox.GetAllChildren();
        for(auto& Tmp : ItemArr)
        {
            USelectItemBase Item = Cast<USelectItemBase>(Tmp);
            if(IsValid(Item))
            {
                OnItemUpdate.Broadcast(Item, Item.GetIndex());
            }
        }
    }

    // UFUNCTION()
    // void OnItemUpdateHandle(UWidget InItem, int32 InIndex)
    // {
    //     OnItemUpdate.Broadcast(InItem, InIndex);
    // }
    
    UFUNCTION()
    int32 GetSelectedIndex() { return SelectedIndex; }

    UFUNCTION()
    int32 GetHoveredIndex() { return HoveredIndex; }
    
    UFUNCTION()
    USelectItemBase GetItemByIndex(int32 InIndex)
    {
        if(Index2ItemDic.Contains(InIndex))
        {
            return Index2ItemDic[InIndex].Get();
        }
        return nullptr;
    }
}
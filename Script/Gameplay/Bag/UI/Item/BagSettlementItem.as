class UBagSettlementItem : UUserWidget
{
    UPROPERTY(BindWidget)
    UCommonActivatableWidgetSwitcher SwtichTitleBg;
    UPROPERTY(BindWidget)
    UBorder BorderColor;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtName;
    UPROPERTY(BindWidget)
    ULoopScrollGrid LoopScrollPersonalGrid;

    int64 PlayerUID = 0;
    int32 SelectIndex = -1;
    int32 MemberIndex = -1;
    TArray<UBackpackItemEntry> SharedBagItemList;//共享背包临时数据

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        LoopScrollPersonalGrid.OnRefreshItemByStep.AddUFunction(this, FName("UpdateBagItem"));
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        LoopScrollPersonalGrid.OnRefreshItemByStep.Unbind(this, FName("UpdateBagItem"));
    }

    void SetData(int32 M_Index, int64 InPlayerUID)
    {
        MemberIndex = M_Index;
        PlayerUID = InPlayerUID;
        
        _SetItemList();
        _SetPlayerColor();
    }

    private void _SetPlayerColor()
    {
        if(PlayerUID <=0) return;

        ALyraPlayerState LPS = BagUtil::GetPlayerStateByPlayerUID(PlayerUID);
        if(!IsValid(LPS)) return;

        FString PlayerName = LPS.GetPlayerName();
        TxtName.SetText(FText::FromString(PlayerName));

        FLinearColor PlayerColor = LPS.GetPlayerNameColor();
        BorderColor.SetContentColorAndOpacity(PlayerColor);
    }

    private void _SetItemList()
    {
        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponentByPlayerUID(PlayerUID);
        if(BackpackComponent != nullptr)
        {
            BackpackComponent.Bags[EItemSourceType::Type_SharedBag].BagMap.GetValues(SharedBagItemList);
            BagItemselectSort(SharedBagItemList);
            LoopScrollPersonalGrid.SetItemCount(SharedBagItemList.Num());
        }
    }

    //选择排序
    private void BagItemselectSort(TArray<UBackpackItemEntry> & ItemEntryList)
    {
        int32 size = ItemEntryList.Num();
        for(int32 i = 0; i < size - 1; ++i)
        {
            int32 MaxIndex = i;
            for(int32 j = i + 1; j < size; ++j)
            {
                if(ItemEntryList[MaxIndex].GetEntryItemSellPrice() < ItemEntryList[j].GetEntryItemSellPrice())
                {
                    MaxIndex = j;
                }
            }

            if( MaxIndex != i)
            {
                ItemEntryList.Swap(MaxIndex, i);
            }
        }
    }

    UFUNCTION()
    void UpdateBagItem(UWidget Item, int32 Index)
    {
        UBagItem BagItem = Cast<UBagItem>(Item);
        if(BagItem != nullptr)
        {
            if(SharedBagItemList.IsValidIndex(Index))
            {
                int32 ItemID = SharedBagItemList[Index].GetItemID();
                Log(f"UBagSettlementItem UpdateBagItem PlayerUID:{PlayerUID} ItemId:{ItemID}");
                BagItem.SetData(SharedBagItemList[Index], Index, SelectIndex, EItemFromtype::TYPE_SHAREDBAG,0,0, PlayerUID);
            }else
            {
                Log(f"UBagSettlementPanel UpdateBagItem PlayerUID:{PlayerUID} Index:{Index} Is Empty!");
                BagItem.SetData(nullptr, Index, SelectIndex, EItemFromtype::TYPE_SHAREDBAG, 0,0, PlayerUID);
            }
        }
    }


}
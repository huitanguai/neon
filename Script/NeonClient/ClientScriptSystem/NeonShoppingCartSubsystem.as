event void FBatchPurchaseSuccessEvent(TArray<UShopItemPurchaseParamObject> SuccessList);
event void FBatchPurchaseFailedEvent(TArray<UShopItemPurchaseParamObject> FailedList);
event void FShoppingCartListChangeEvent();

/** 局外临时购物车 */
class UNeonShoppingCartSubsystem : UNeonContainerSubsystem
{
    private UNeonCombatPrePackSubsystem CombatPrePackMgr = nullptr;
    private UNeonEquipmentSubsystem EquipMgr = nullptr;
    private UShopDataSystem ShopDataSys = nullptr;

    TMap<int32,FInCartItem> ItemIDToCartInfoDic; // 购物车内物品ID与订单物品信息映射 {ItemID -> FInCartItem}
    TMap<int32, FText> ItemIDToNameDic;     // 购物车内物品ID与名称映射 {ItemID -> Name}

    FBatchPurchaseSuccessEvent BatchPurchaseSuccessEvent;
    FBatchPurchaseSuccessEvent BatchPurchaseFailedEvent;
    FShoppingCartListChangeEvent CartListChangeEvent;

    UFUNCTION(BlueprintOverride)
    void OnPostInit()
    {
        Log("UNeonShoppingCartSubsystem::OnPostInit");
        TArray<FName> AllNames = DTConfigUtil::GetAllRowNames(n"Item");
        for(auto KeyName : AllNames)
        {
            FTableCfg_Item ItemConfig;
            bool bFind = UDTAccessSystem::Get().FindRow(n"Item", KeyName, ItemConfig);
            if(bFind)
            {
                ItemIDToNameDic.Add(ItemConfig.ID, ItemConfig.Name);
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnAllScriptSysteFinishInit()
    {
        Log("UNeonShoppingCartSubsystem::OnAllScriptSysteFinishInit");
        EquipMgr = UNeonClientSysMgr::Get().NeonEquipmentSys;
        CombatPrePackMgr = UNeonClientSysMgr::Get().NeonCombatPrePackSys;
        ShopDataSys = UNeonClientSysMgr::Get().ShopDataSys;
    }

    UFUNCTION(BlueprintOverride)
    void OnPreDestroy()
    {
        CombatPrePackMgr = nullptr;
    }

    /** 添加某数量的某物品到购物车 InSlotID无效表示战备背包物品 */
    bool AddItemToCart(int32 InItemID, int32 InCount, int32 InSlotID = -1, EItemQuantityFrom InQuantityFrom = EItemQuantityFrom::CombatPreBag)
    {
        if (!EquipMgr.IsSlotExist(InSlotID) && InQuantityFrom == EItemQuantityFrom::CombatPreBag && !CombatPrePackMgr.CheckBagCapacityEnough(InItemID, InCount)) // 战备背包物品超过容量
        {
            Log("UNeonShoppingCartSubsystem::AddItemToCart exceed capacity");
            return false;
        }

        if(ItemIDToCartInfoDic.Contains(InItemID))
        {
            ItemIDToCartInfoDic[InItemID].Count +=InCount;
        }
        else
        {
            FInCartItem CartItemData;
            CartItemData.Count = InCount;
            CartItemData.SlotID = InSlotID;

            //背包订单
            if(InQuantityFrom == EItemQuantityFrom::CombatPreBag)
            {
                CartItemData.InCartFrom = EQuipmentInCartFrom::CombatPreBag;
            }
            //装备槽位订单
            else if(InQuantityFrom == EItemQuantityFrom::EquipmentSlot)
            {
                CartItemData.InCartFrom = EQuipmentInCartFrom::EquipmentSlot;
            }

            ItemIDToCartInfoDic.Add(InItemID, CartItemData);
        }

        CartListChangeEvent.Broadcast();
        return true;
    }

    /** 从购物车移除某数量的某物品 InCount=-1表示移除所有 */
    bool RemoveItemFromCart(int32 InItemID, int32 InCount = -1)
    {
        int32 CurrentCount = GetItemCountInCart(InItemID);
        int32 RemoveCount = InCount;
        if (InCount == -1)
        {
            RemoveCount = CurrentCount;
        }

        if (CurrentCount < RemoveCount)    // 不足数量
        {
            Log("UNeonShoppingCartSubsystem::RemoveItemFromCart 不足数量");
            return false;
        }

        if(ItemIDToCartInfoDic.Contains(InItemID))
        {
            if (CurrentCount == RemoveCount)   // 刚好移除完
            {
                ItemIDToCartInfoDic.Remove(InItemID);
            }
            else
            {
                ItemIDToCartInfoDic[InItemID].Count -= RemoveCount;
            }
        }
        
        CartListChangeEvent.Broadcast();
        return true;
    }

    /** 获取购物车中某物品的数量 */
    int32 GetItemCountInCart(int32 InItemID)
    {
        return ItemIDToCartInfoDic.Contains(InItemID) ? ItemIDToCartInfoDic[InItemID].Count : 0;
    }

    /** 获取购物车中所有物品的总价值 */
    const int32 GetTotalCartValue() const
    {
        int32 TotalValue = 0;
        for (auto& Elem : ItemIDToCartInfoDic)
        {
            int32 ItemCount = Elem.GetValue().Count;
            int32 ItemPrice = GetItemPriceByID(Elem.GetKey());
            TotalValue += ItemCount * ItemPrice;
        }
        return TotalValue;
    }
    
    //获取购物车中所有物品的总量
    int32 GetTotalCartCount()
    {
        int32 Count = 0;
        for (auto& Elem : ItemIDToCartInfoDic)
        {
            int32 ItemCount = Elem.GetValue().Count;
            Count += ItemCount;
        }
        return Count;
    }

    /**获取订单中类型物品数量 */
    int32 GetTotalCountByItemType(EItemDetailType InItemType)
    {
        int32 TotalCount = 0;
        for (auto& Elem : ItemIDToCartInfoDic)
        {
            FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(Elem.GetKey());
            if(ItemCfg.DetailType == InItemType)
            {
                TotalCount += Elem.GetValue().Count;
            }
        }
        return TotalCount;
    }

    /** 获取物品商城价格 */
    const int32 GetItemPriceByID(int32 InItemID) const
    {
        for(auto NPCData :ShopDataSys.NPCDataList)
        {
            int32 GoodsID = ShopDataSys.GetItemGoodsIDInShop(InItemID);
            if(GoodsID > 0)
            {
                Log(f"GetItemPriceByID InItemID:{InItemID} GoodsID:{GoodsID} ShopID:{NPCData.NPCID}");
                FTableCfg_ShopItem ShopCfg = DTConfigUtil::GetShopItemCfgByGoodsID(GoodsID);
                return ShopCfg.Price;
            }
        }
        
        Log(f"GetItemPriceByID InItemID:{InItemID} Can't Find Data In Shop!");
        return 0;
    }

    /**获取物品名称 */
    const FText GetItemNameByID(int32 InItemID) const
    {
        if (ItemIDToNameDic.Contains(InItemID))
        {
            return ItemIDToNameDic[InItemID];
        }
        return FText();
    }

    //获取背包订单列表
    TMap<int32,FInCartItem> GetInCartBagData()
    {
        TMap<int32,FInCartItem> BagCartList;
        for(auto Tmp : ItemIDToCartInfoDic)
        {
            if(Tmp.GetValue().InCartFrom == EQuipmentInCartFrom::CombatPreBag)
            {
                BagCartList.Add(Tmp.GetKey(), Tmp.GetValue());
            }
        }

        int32 ItemNum = BagCartList.Num();
        Log(f"GetInCartBagData ItemNum:{ItemNum}");

        return BagCartList;
    }

    /** 清空购物车 */
    void ClearCart(EQuipmentInCartFrom InCartFrom = EQuipmentInCartFrom::All)
    {
        if(InCartFrom == EQuipmentInCartFrom::All)
        {
            ItemIDToCartInfoDic.Empty();

            return;
        }

         TMap<int32,FInCartItem> TmpCartInfoDic = ItemIDToCartInfoDic;
        if(InCartFrom == EQuipmentInCartFrom::EquipmentSlot)
        {
            for(auto& Tmp : TmpCartInfoDic)
            {
                if(Tmp.GetValue().InCartFrom == EQuipmentInCartFrom::EquipmentSlot && EquipMgr.GetSlotIDByItemID(Tmp.GetKey()) != 0)
                {
                    ItemIDToCartInfoDic.Remove(Tmp.GetKey());
                }
            }
        }

        if(InCartFrom == EQuipmentInCartFrom::CombatPreBag)
        {
            for(auto& Tmp : TmpCartInfoDic)
            {
                if(Tmp.GetValue().InCartFrom == EQuipmentInCartFrom::CombatPreBag && ItemIDToCartInfoDic.Contains(Tmp.GetKey()))
                {
                    ItemIDToCartInfoDic.Remove(Tmp.GetKey());
                }
            }
        }
        CartListChangeEvent.Broadcast();
    }

    TArray<FCommonPopupItemData> GetOrderList()
    {
        TArray<FCommonPopupItemData> ItemList;
        for(auto Elem : ItemIDToCartInfoDic)
        {
            int32 ItemCount = Elem.GetValue().Count;
            int32 ItemPrice = GetItemPriceByID(Elem.GetKey());
            FCommonPopupItemData ItemData;
            ItemData.Value1 = GetItemNameByID(Elem.GetKey());//名称
            ItemData.Value2 = FText::FromString("X" + String::Conv_IntToString(ItemCount));//数量
            ItemData.Value3 = FText::FromString(String::Conv_IntToString(ItemCount * ItemPrice));
            ItemList.Add(ItemData);
        }

        return ItemList;
    }
}
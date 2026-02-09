event void FCombatPrePackChangeEvent(UItemContainer Container);//容器实际变化
event void FCombatPrePackLocalChangeEvent();//本地物品变化

struct FItemTypeConfigData
{
    TArray<FTableCfg_Item> ItemTypeConfigList;
}

struct FCombatPreBackTabItemData
{
    FText TabItemName;
    EItemDetailType ItemType;
}


struct FItemTypeListData
{
    TArray<FQuantityItemData> ItemList;
}

struct FLocalItem
{   
    UPROPERTY()
    int64 InstanceId = 0;

    UPROPERTY()
    int32 ItemId = 0;

    UPROPERTY()
    int32 ItemNum = 0;

    UPROPERTY()
    int32 Pos = 0;

    UPROPERTY()
    int32 CurDurability = 0;

    UPROPERTY()
    bool bEquipped = false;

    UPROPERTY()
    bool bHasPreBuy = false;//是否含预购

    bool bMaxStack = false;//是否达到最大堆叠
}


//战备背包
class UNeonCombatPrePackSubsystem : UNeonContainerSubsystem
{
    private TArray<FName> ItemConfigAllNames;//物品表配置
    private TArray<FName> BackpackAllowAllNames;//所有装备物品选择配置
    private TArray<FName> BackpackTypeLimitAllNames;//携带物品类型限制配置
    private TArray<FNeonTabItemLv3Data> TabItemDataArr;
    private TArray<FInventoryItemInfo> LocalInventoryList;//本地预购物品容器
    
    private TMap<int32, int32> _ItemID2CountDic;//物品ID对应的数量
    private TMap<EItemDetailType, FItemTypeConfigData> ItemTypeConfigMap;//装备背包物品选择配置
    private TMap<EItemDetailType, FItemTypeListData> ItemTypeList;
    private TMap<int32, EItemDetailType> TabIndexToItemTypeMap;

    private UNeonDepotDataSubsystem DepotSubsystem;
    private UNeonEquipmentSubsystem EquipMgr;
    private UShopDataSystem  ShopDataSys;
    private UNeonShoppingCartSubsystem NeonShoppingCartSys;

    UItemContainer CombatPreItemContainer;//战备背包容器类
    FCombatPrePackLocalChangeEvent LocalItemChangeEvent;//本地背包变更
    bool bConfirmEquipped = false;
    

//#region 初始化
    UFUNCTION(BlueprintOverride)
    void OnPostInit()
    {
        Log("UNeonCombatPrePackSubsystem, OnPostInit");
        CombatPreItemContainer = NewObject(this, UItemContainer);
        bConfirmEquipped = false;
        _PreLoadConfig();
        _CreateTabData();
        _CreateItemTypeList();
    }


    UFUNCTION(BlueprintOverride)
    void OnAllScriptSysteFinishInit()
    {
        Log("UNeonCombatPrePackSubsystem, OnAllScriptSysteFinishInit");
        DepotSubsystem = UNeonClientSysMgr::Get().NeonDepotSys;
        EquipMgr = UNeonClientSysMgr::Get().NeonEquipmentSys;
        NeonShoppingCartSys = UNeonClientSysMgr::Get().NeonShoppingCartSys;
        ShopDataSys = UNeonClientSysMgr::Get().ShopDataSys;
        ShopDataSys.BatchPurchaseSuccessEvent.AddUFunction(this, n"OnPurchaseSuccess");
    }

    UFUNCTION(BlueprintOverride)
    void OnPreDestroy()
    {
        ItemConfigAllNames.Empty();
        ItemTypeConfigMap.Empty();
        BackpackAllowAllNames.Empty();
        ItemTypeList.Empty();
        TabItemDataArr.Empty();
        TabIndexToItemTypeMap.Empty();
        LocalInventoryList.Empty();
        CombatPreItemContainer = nullptr;
    }

    private void _PreLoadConfig()
    {
        ItemConfigAllNames = DTConfigUtil::GetAllRowNames(n"Item");
        BackpackAllowAllNames = DTConfigUtil::GetAllRowNames(n"BackpackAllowItems");
        BackpackTypeLimitAllNames = DTConfigUtil::GetAllRowNames(n"BackpackTypeLimit");
    }

//#endregion 初始化

//#region  私有函数
    //战备背包物品类型及最大携带量配置
    private FTableCfg_BackpackAllow _GetBackpackAllowConfig(FName InKeyName)
    {
        FTableCfg_BackpackAllow BackpackAllowCfg;
        bool bFind =  UDTAccessSystem::Get().FindRow(n"BackpackAllowItems", InKeyName, BackpackAllowCfg);
        if(!bFind)
        {
            Warning(f"GetBackpackAllowConfig KeyName:{InKeyName} Failed!");
        }

        return BackpackAllowCfg;
    }

    //战备物品最小携带数量配置
    private FTableCfg_BackpackTypeLimit _GetBackpackTypeLimitConfig(EItemDetailType InItemDetailType)
    {
        FTableCfg_BackpackTypeLimit BackpackTypeLimitConfig;
        for(auto KeyName : BackpackTypeLimitAllNames)
        {
            UDTAccessSystem::Get().FindRow(n"BackpackTypeLimit", KeyName, BackpackTypeLimitConfig);
            if (BackpackTypeLimitConfig.AllowType == InItemDetailType)
            {
                return BackpackTypeLimitConfig;
            }    
        }

        Warning(f"GetBackpackTypeLimitConfig Failed! {InItemDetailType}");
        return BackpackTypeLimitConfig;
    }

    //通过物品ID取最大携带数量
    private FTableCfg_BackpackAllow _GetBackpackAllowConfigByID(int32 InItemID)
    {
        FName KeyName =  FName(String::Conv_IntToString(InItemID));
        FTableCfg_BackpackAllow BackpackAllowCfg = _GetBackpackAllowConfig(KeyName);
        return BackpackAllowCfg;
    }
 
    /**Server物品数据-Client物品数据 */
	private FInventoryItemInfo _GetInventoryItem(UInventoryItemInfoObject S_ItemInfo)
	{
		FInventoryItemInfo C_ItemInfo;
		if (S_ItemInfo !=nullptr)
		{
			C_ItemInfo.ItemCfgID = S_ItemInfo.GetItemCfgID();
			C_ItemInfo.ItemInstanceID = S_ItemInfo.GetItemInstanceID();
			C_ItemInfo.ItemNum = S_ItemInfo.GetItemNum();
			C_ItemInfo.Position = S_ItemInfo.GetPosition();
            C_ItemInfo.CurDurability = S_ItemInfo.GetDurability();
            C_ItemInfo.Equipped = S_ItemInfo.GetEquipped();
            C_ItemInfo.CurMaxDurability = S_ItemInfo.GetMaxDurability();
			Log(f"_GetInventoryItem ItemCfgID:{C_ItemInfo.ItemCfgID} InstID:{C_ItemInfo.ItemInstanceID} ItemNum:{C_ItemInfo.ItemNum} ItemPos:{C_ItemInfo.Position} CurDurability:{C_ItemInfo.CurDurability} CurMaxDurability:{C_ItemInfo.CurMaxDurability}");   
		}
		
		return C_ItemInfo;
	}

    /**Server物品数据-Client物品数据 */
	private TObjectPtr<UItem> _GetItem(UInventoryItemInfoObject S_Item)
	{
		TObjectPtr<UItem> C_Item = NewObject(this, UItem);
		if (S_Item !=nullptr)
		{
			C_Item.Get().InitItem(S_Item.GetItemInstanceID(), S_Item.GetItemCfgID(), S_Item.GetItemNum(), S_Item.GetPosition(), S_Item.GetDurability(), S_Item.GetEquipped(), S_Item.GetMaxDurability());
		}
		
		return C_Item;
	}

    private void _CreateItemTypeList()
    {
        //战备背包物品
        for(auto KeyName : BackpackAllowAllNames)
        {
            FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfg(KeyName);
            _InitItemListByItemType(ItemCfg);
        }
    }

    private void _InitItemListByItemType(FTableCfg_Item InItemCfg)
    {
        if(ItemTypeConfigMap.Contains(InItemCfg.DetailType))
        {
            ItemTypeConfigMap[InItemCfg.DetailType].ItemTypeConfigList.Add(InItemCfg);
        }
        else
        {
            FItemTypeConfigData ItemTypeData;
            ItemTypeData.ItemTypeConfigList.Add(InItemCfg);

            ItemTypeConfigMap.Add(InItemCfg.DetailType, ItemTypeData);
        }
    }

    private void _CreateTabData()
    {
        TArray<FCombatPreBackTabItemData> TabNameList;
        FCombatPreBackTabItemData TabItemData;
        TabItemData.TabItemName = NeonL10N::GetCodeText("Medicine");
        TabItemData.ItemType = EItemDetailType::Basic_CureHp;
        TabNameList.Add(TabItemData); //药品
        TabItemData.TabItemName = NeonL10N::GetCodeText("Tactics_Supply");
        TabItemData.ItemType = EItemDetailType::Tactics_Supply;
        TabNameList.Add(TabItemData); //战术道具
        TabItemData.TabItemName = NeonL10N::GetCodeText("Throwable_Objects");
        TabItemData.ItemType = EItemDetailType::Throwable_Weapon;
        TabNameList.Add(TabItemData); //投掷武器
       
        TabItemDataArr.Empty();
        for(int32 i = 0; i < TabNameList.Num(); ++i)
        {
            FNeonTabItemLv3Data ItemData = FNeonTabItemLv3Data();
            ItemData.TabItemName = TabNameList[i].TabItemName;
            ItemData.Index = i;
            TabItemDataArr.Add(ItemData);

            TabIndexToItemTypeMap.Add(i, TabNameList[i].ItemType);
        }
    }

//#endregion 私有函数

//#region 公共函数

    //通过类型获取物品列表
    TArray<FTableCfg_Item> GetItemConfigListByType(EItemDetailType InItemDetailType)
    {
        if(ItemTypeConfigMap.Contains(InItemDetailType))
        {
            return ItemTypeConfigMap[InItemDetailType].ItemTypeConfigList;
        }

        //兜底操作，后续删除
        FItemTypeConfigData ItemTypeData;
        for(auto KeyName : ItemConfigAllNames)
        {
            FTableCfg_Item ItemConfig = DTConfigUtil::GetItemCfg(KeyName);
            if(InItemDetailType == ItemConfig.DetailType)
            {
                ItemTypeData.ItemTypeConfigList.Add(ItemConfig);
            }   
        }
        
        ItemTypeConfigMap.Add(InItemDetailType, ItemTypeData);

        return ItemTypeData.ItemTypeConfigList;
    }

    //通过类型获取物品列表
    TArray<FQuantityItemData> GetItemTypeList(EItemDetailType InItemDetailType)
    {
        if(ItemTypeList.Contains(InItemDetailType))
        {
            return ItemTypeList[InItemDetailType].ItemList;
        }

        FItemTypeListData ItemTypeData;
        TArray<FTableCfg_Item> ItemConfigList =  GetItemConfigListByType(InItemDetailType);

        for(auto ItemConfig : ItemConfigList)
        {
            FQuantityItemData ItemData = FQuantityItemData();
            ItemData.ItemCfgId = ItemConfig.ID;
            ItemData.ItemName = ItemConfig.Name;
            ItemData.CurHoldNum = DepotSubsystem.GetDepotItemNumByCfgId(ItemConfig.ID);
            ItemData.MaxHoldNum = 100;
            ItemData.CurCarryNum = GetCombatBackItemNumByCfgId(ItemConfig.ID) + NeonShoppingCartSys.GetItemCountInCart(ItemConfig.ID);
            ItemData.MaxCarryNum = _GetBackpackAllowConfigByID(ItemConfig.ID).MaxCarryQty;
            ItemData.ItemPrice = NeonShoppingCartSys.GetItemPriceByID(ItemConfig.ID);
            ItemTypeData.ItemList.Add(ItemData);
        }
        
      
        return ItemTypeData.ItemList;
    }

    //通过下表获取物品类型
    EItemDetailType GetItemTypeByTabIndex(int32 TabIndex)
    {
        if(TabIndexToItemTypeMap.Contains(TabIndex))
        {
            return TabIndexToItemTypeMap[TabIndex];
        }

        return EItemDetailType::None;
    }

    //获取物品类型页签数据
    TArray<FNeonTabItemLv3Data> GetTabItemData()
    {
        if(TabItemDataArr.IsEmpty()) _CreateTabData();
        return TabItemDataArr;
    }

    //战备背包总容量
    int32 GetCombatPreBackCapacity()
    {
        FTableCfg_ItemContainer ItemContainerCfg = DTConfigUtil::GetItemContainerCfgByID(int(EItemContainerType::SDCBag));
        int32 Capacity = ItemContainerCfg.CapacityLimit;
        return Capacity;
    }

    //获取战备背包容器对象
    UItemContainer GetClientItemContainer()
	{
		return CombatPreItemContainer;
	}

    //生成新的格子
    private void _AddNewLocalItem(int32 CartNum, FTableCfg_Item ItemCfg, int32& NewPos, TArray<FLocalItem>& InLocalItemList)
    {
        int32 Mod = (CartNum % ItemCfg.StackLimit) > 0 ? 1 : 0;
        int32 NeedCapacity = Math::FloorToInt(float(CartNum) / float(ItemCfg.StackLimit)) + Mod;
        for(int32 i = 1; i <= NeedCapacity; i++)
        {
            FLocalItem Item;
            Item.InstanceId = 0;
            Item.ItemId = ItemCfg.ID;
            Item.CurDurability = 0;
            Item.bEquipped = false;
            Item.bHasPreBuy = true;
            Item.Pos = NewPos;
            NewPos++;

            if(Mod == 0)
            {
                Item.ItemNum = ItemCfg.StackLimit;
                Item.bMaxStack = true;
            }
            else
            {
                if(i == NeedCapacity)
                {
                    Item.ItemNum = CartNum % ItemCfg.StackLimit;
                    Item.bMaxStack = false;
                }
                else
                {
                    Item.ItemNum = ItemCfg.StackLimit;
                    Item.bMaxStack = true;
                }
            }

            InLocalItemList.Add(Item);
        }
    }

    //实际商品+预购商品
    TArray<FLocalItem> GetLocalItemList()
    {
        TArray<FLocalItem> LocalItemList;
        TMap<int32, int32> ItemID2Num;
        //1.先取实际数据
        for(auto ItemRef : CombatPreItemContainer.ItemList)
        {
            if(ItemRef.Get() !=nullptr)
            {
                if(ItemID2Num.Contains(ItemRef.Get().GetItemCfgId()))
                {
                    ItemID2Num[ItemRef.Get().GetItemCfgId()] += ItemRef.Get().GetItemNum();
                }
                else
                {
                    ItemID2Num.Add(ItemRef.Get().GetItemCfgId(), ItemRef.Get().GetItemNum());
                }

                //实例化本地数据
                FLocalItem Item;
                Item.InstanceId = ItemRef.Get().GetItemInstId();
                Item.ItemId = ItemRef.Get().GetItemCfgId();
                Item.ItemNum = ItemRef.Get().GetItemNum();
                Item.Pos = ItemRef.Get().GetItemPos();
                Item.CurDurability = ItemRef.Get().GetCurDurability();
                Item.bEquipped = ItemRef.Get().GetIsEquipped();
                Item.bHasPreBuy = false;
                FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(ItemRef.Get().GetItemCfgId());
                Item.bMaxStack = Item.ItemNum == ItemCfg.StackLimit;
                LocalItemList.Add(Item);
            }
        }
        
        //2.再计算预购数据
        int32 TmpNum = LocalItemList.Num();
        TMap<int32,FInCartItem> InCartBatData = NeonShoppingCartSys.GetInCartBagData();
        for(auto KV : InCartBatData)
        {
            int32 CartItemId = KV.GetKey();
            int32 CartNum = KV.GetValue().Count;
            FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(CartItemId);
            
           if(ItemID2Num.Contains(CartItemId))
           {    
                //2.1实际物品未堆叠满时，要堆叠预购物品      
                for(int32 i = 0; i < LocalItemList.Num(); i++)
                {
                    if(!LocalItemList[i].bMaxStack && LocalItemList[i].ItemId == CartItemId && CombatPreItemContainer.InstID2ItemMap.Contains(LocalItemList[i].InstanceId))
                    {
                        LocalItemList[i].bHasPreBuy = true;
                        int32 RemainCount = ItemCfg.StackLimit - LocalItemList[i].ItemNum;
                        if(CartNum >= RemainCount)
                        {
                            CartNum -= RemainCount;
                            LocalItemList[i].ItemNum = ItemCfg.StackLimit;
                            LocalItemList[i].bMaxStack = true;
                        }
                        else
                        {
                            LocalItemList[i].ItemNum += CartNum;
                            CartNum = 0;
                        }
                    }
                }

                if(CartNum > 0)
                {
                    _AddNewLocalItem(CartNum, ItemCfg, TmpNum, LocalItemList);
                }
           }
           else
           {
                _AddNewLocalItem(CartNum, ItemCfg, TmpNum, LocalItemList);
           }
        }

        // int32 BagCapacity = GetCombatPreBackCapacity();
        // Log(f"GetLocalItemList BagCapacity:{BagCapacity} TotalNeedCapacity:{TmpNum}");

        return LocalItemList;
    }

    //预计算背包格子是否足够
    bool CheckBagCapacityEnough(int32 ItemCfgId, int32 InCount)
    {
        TMap<int32, int32> ItemID2Num;
        //1.先计算背包
        if(CombatPreItemContainer !=nullptr)
        {
            for(auto ItemRef : CombatPreItemContainer.ItemList)
            {
                if(ItemRef.Get() !=nullptr)
                {
                    if(ItemID2Num.Contains(ItemRef.Get().GetItemCfgId()))
                    {
                        ItemID2Num[ItemRef.Get().GetItemCfgId()] += ItemRef.Get().GetItemNum();
                    }
                    else
                    {
                        ItemID2Num.Add(ItemRef.Get().GetItemCfgId(), ItemRef.Get().GetItemNum());
                    }   
                }
            }
        }
        
        //2.再计算预购物品
        TMap<int32,FInCartItem> InCartBatData = NeonShoppingCartSys.GetInCartBagData();
        for(auto KV : InCartBatData)
        {
           if(ItemID2Num.Contains(KV.GetKey()))
           {
                ItemID2Num[KV.GetKey()] += KV.GetValue().Count;
           }
           else
           {
                ItemID2Num.Add(KV.GetKey(),KV.GetValue().Count);
           }
        }

        //3.预添加物品
        if(ItemID2Num.Contains(ItemCfgId))
        {
            ItemID2Num[ItemCfgId] += InCount;
        }
        else
        {
            ItemID2Num.Add(ItemCfgId, InCount);
        }
        
        //计算格子占用
        int32 TotalNeedCapacity = 0;
        for(auto Tmp : ItemID2Num)
        {
            FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(Tmp.GetKey());
            int32 ItemNum = Tmp.GetValue();
            int32 Mod = (ItemNum % ItemCfg.StackLimit) > 0 ? 1 : 0;
            int32 NeedCapacity = Math::FloorToInt(float(ItemNum) / float(ItemCfg.StackLimit)) + Mod;
            TotalNeedCapacity += NeedCapacity;
        }

        int32 BagCapacity = GetCombatPreBackCapacity();
        Log(f"CheckBagCapacityEnough BagCapacity:{BagCapacity} TotalNeedCapacity:{TotalNeedCapacity}");
        if(BagCapacity < TotalNeedCapacity)
        {
            return false;
        }

        return true;
    }

    //获取战备背包单个物品总数量
    int32 GetCombatBackItemNumByCfgId(int32 ItemCfgId)
    {
        if(CombatPreItemContainer == nullptr || CombatPreItemContainer.ItemList.Num() == 0) return 0;

        int32 TotalNum = 0;
        for(auto ItemRef : CombatPreItemContainer.ItemList)
        {
            if(ItemRef.Get() !=nullptr && ItemRef.Get().GetItemCfgId() == ItemCfgId)
            {
                TotalNum += ItemRef.Get().GetItemNum();
            }
        }

        return TotalNum;
    }

    //获取单个物品类型总数量
    int32 GetItemTotalNumByDetailType(EItemDetailType ItemDetailType)
    {
        int32 TotalNum = 0;
        for(auto ItemRef : CombatPreItemContainer.ItemList)
        {
            if(ItemRef.Get() !=nullptr && ItemRef.Get().GetItemDetailType() == ItemDetailType)
            {
                TotalNum += ItemRef.Get().GetItemNum();
            }
        }

        return TotalNum;
    }

    //获取携带总价值
    int32 GetCombatPreBackCarryingValue()
    {
        if(CombatPreItemContainer == nullptr || CombatPreItemContainer.ItemList.Num() == 0) return 0;

        int32 TotalPirce = 0;
        for(auto ItemRef : CombatPreItemContainer.ItemList)
        {
            if(ItemRef.Get() !=nullptr)
            {
                TotalPirce += (ItemRef.Get().GetItemBaseCoinValue() * ItemRef.Get().GetItemNum());
            }
        }

        //背包预购数据
        TMap<int32,FInCartItem> InCartBatData = NeonShoppingCartSys.GetInCartBagData();
        for(auto Tmp : InCartBatData)
        {
            int32 CartItemId = Tmp.GetKey();
            int32 CartCount = Tmp.GetValue().Count;
            FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(CartItemId);
            TotalPirce += ItemCfg.BaseCoinValue * CartCount;
        }

        return TotalPirce;
    }


    /**是否满足开局 */
    bool HasEquipmentEnough()
    {
        //药品
        int32 CureHpTotalNum = GetItemTotalNumByDetailType(EItemDetailType::Basic_CureHp) + NeonShoppingCartSys.GetTotalCountByItemType(EItemDetailType::Basic_CureHp);
        FTableCfg_BackpackTypeLimit CureHpLimitConfig =  _GetBackpackTypeLimitConfig(EItemDetailType::Basic_CureHp);
        if(CureHpTotalNum < CureHpLimitConfig.MinCarryQty)
        {
            Log(f"药品携带不足，当前数量:{CureHpTotalNum}， 需求数量:{CureHpLimitConfig.MinCarryQty}");
            return false;
        }

        //道具
        int32 Tactics_SupplyTotalNum = GetItemTotalNumByDetailType(EItemDetailType::Tactics_Supply) + NeonShoppingCartSys.GetTotalCountByItemType(EItemDetailType::Tactics_Supply);
        FTableCfg_BackpackTypeLimit Tactics_SupplyLimitConfig =  _GetBackpackTypeLimitConfig(EItemDetailType::Tactics_Supply);
        if(Tactics_SupplyTotalNum < Tactics_SupplyLimitConfig.MinCarryQty)
        {
            Log(f"物资携带不足，当前数量:{Tactics_SupplyTotalNum}， 需求数量:{Tactics_SupplyLimitConfig.MinCarryQty}");
            return false;
        }

        //投掷物
        int32 Throwable_WeaponNum = GetItemTotalNumByDetailType(EItemDetailType::Throwable_Weapon) + NeonShoppingCartSys.GetTotalCountByItemType(EItemDetailType::Throwable_Weapon);
        FTableCfg_BackpackTypeLimit Throwable_WeaponLimitConfig =  _GetBackpackTypeLimitConfig(EItemDetailType::Throwable_Weapon);
        if(Throwable_WeaponNum < Throwable_WeaponLimitConfig.MinCarryQty)
        {
            Log(f"投掷物携带不足，当前数量:{Throwable_WeaponNum}， 需求数量:{Throwable_WeaponLimitConfig.MinCarryQty}");
            return false;
        }

        return true;
    }

    void TryDoAutoFillPrePack()
    {
        TMap<EItemDetailType, int32> Type2NeedCount; // 本地纪录一下某个类型缺少多少个
        Type2NeedCount.Add(EItemDetailType::Basic_CureHp, _GetBackpackTypeLimitConfig(EItemDetailType::Basic_CureHp).MinCarryQty);
        Type2NeedCount.Add(EItemDetailType::Tactics_Supply, _GetBackpackTypeLimitConfig(EItemDetailType::Tactics_Supply).MinCarryQty );
        Type2NeedCount.Add(EItemDetailType::Throwable_Weapon, _GetBackpackTypeLimitConfig(EItemDetailType::Throwable_Weapon).MinCarryQty);

        TMap<EItemDetailType, int32> Type2CurHaveCount; // 本地纪录一下当前备战背包中有多少
        Type2CurHaveCount.Add(EItemDetailType::Basic_CureHp,  GetItemTotalNumByDetailType(EItemDetailType::Basic_CureHp));
        Type2CurHaveCount.Add(EItemDetailType::Tactics_Supply,  GetItemTotalNumByDetailType(EItemDetailType::Tactics_Supply));
        Type2CurHaveCount.Add(EItemDetailType::Throwable_Weapon,  GetItemTotalNumByDetailType(EItemDetailType::Throwable_Weapon));

        // 第一波：对于备战背包中缺失的物品，因为BackpackAllow中配置的物品品类有相同的，且缺少数量限制是基于品类的，所以先尝试针对每个物品从背包中完成一次转移，尝试凑够品类限制数量。
        for(const auto& ItemIDStr: BackpackAllowAllNames)
        {
            auto ItemCfg = DTConfigUtil::GetItemCfg(ItemIDStr);
            auto DetailType = ItemCfg.DetailType;
            int32 NeedCount = 0;
            if(Type2NeedCount.Find(DetailType, NeedCount) && NeedCount > 0) 
            {
                int32 CurHaveCount = Type2CurHaveCount[DetailType];
                int32 CurLessCount = NeedCount - CurHaveCount;
                if(CurLessCount > 0) // 品类有缺失
                {
                    int32 MaxCarryCount = _GetBackpackAllowConfig(ItemIDStr).MaxCarryQty;
                    int32 LeftCapacity = MaxCarryCount - CurHaveCount;
                    if(LeftCapacity > 0) // 确保不超过持有上限
                    {
                        int32 TargetMoveItemCfgID = String::Conv_StringToInt(ItemIDStr.ToString());
                        int32 DepotHaveCount = DepotSubsystem.GetDepotItemNumByCfgId(TargetMoveItemCfgID);
                        if(DepotHaveCount > 0)
                        {
                            int32 RealMoveCount = Math::Min(CurLessCount, Math::Min(LeftCapacity, DepotHaveCount));
                            Log(f"TryDoAutoFillPrePack, Step1, Move item, Depot->SDCBag, ItemID:{ItemIDStr}, type:{DetailType}, LessCount:{CurLessCount}, DepotHave:{DepotHaveCount}, CurCarryCount:{CurHaveCount}, MaxCarryCount:{MaxCarryCount}, MoveCount:{RealMoveCount}");

                            // 发包：将仓库中的物品移动到备战背包中
                            TArray<FInventoryItemInfo> ItemList;
                            FInventoryItemInfo Item;
                            Item.ItemCfgID = TargetMoveItemCfgID;
                            Item.ItemNum = RealMoveCount;
                            ItemList.Add(Item);
                            RequestC2SInventoryItemMoveMsg(ItemList, EItemContainerType::WareHouse, EItemContainerType::SDCBag);
                            // 不等回包，直接认为移动成功了
                            Type2CurHaveCount[DetailType] += RealMoveCount;
                        }
                        else
                        {
                            Log(f"TryDoAutoFillPrePack, Step1, ItemID:{ItemIDStr}, type:{DetailType}, LessCount:{CurLessCount}, DepotHave:{DepotHaveCount}, CurCarryCount:{CurHaveCount}, MaxCarryCount:{MaxCarryCount}, 类型缺，但仓库无存货，无法继续增加持有数量");
                        }
                    }
                    else
                    {
                        Log(f"TryDoAutoFillPrePack, Step1, ItemID:{ItemIDStr}, type:{DetailType}, LessCount:{CurLessCount}, CurCarryCount:{CurHaveCount}, MaxCarryCount:{MaxCarryCount}, 类型缺，但达到备战背包中物品持有数量上限，无法继续增加持有数量");
                    }
                }
                else
                {
                    Log(f"TryDoAutoFillPrePack, Step1, 类型不缺, ItemID:{ItemIDStr}, type:{DetailType}, TotalNeedCountByType:{NeedCount}, TotalHaveCountByType:{CurHaveCount}");
                }
            }
        } 

        // 第二波：数量还是不够时，加购物车走购买流程
        for(const auto& ItemIDStr: BackpackAllowAllNames)
        {
            auto ItemCfg = DTConfigUtil::GetItemCfg(ItemIDStr);
            auto DetailType = ItemCfg.DetailType;
            int32 NeedCount = 0;
            if(Type2NeedCount.Find(DetailType, NeedCount) && NeedCount > 0) 
            {
                int32 CurHaveCount = Type2CurHaveCount[DetailType];
                int32 CurLessCount = NeedCount - CurHaveCount;
                if(CurLessCount > 0) // 品类有缺失
                {
                    int32 MaxCarryCount = _GetBackpackAllowConfig(ItemIDStr).MaxCarryQty;
                    int32 LeftCapacity = MaxCarryCount - CurHaveCount;
                    if(LeftCapacity > 0) // 确保不超过持有上限
                    {
                        int32 TargetMoveItemCfgID = String::Conv_StringToInt(ItemIDStr.ToString());
                        int32 RealMoveCount = Math::Min(CurLessCount, LeftCapacity);
                        auto bSucc = NeonShoppingCartSys.AddItemToCart(TargetMoveItemCfgID, RealMoveCount, -1, EItemQuantityFrom::CombatPreBag);
                        check(bSucc);
                        Type2CurHaveCount[DetailType] += RealMoveCount; // 不等回包确认，直接更新数据
                        Log(f"TryDoAutoFillPrePack, Step2, add item to shopcar, ItemID:{ItemIDStr}, type:{DetailType}, LessCount:{CurLessCount}, CurCarryCount:{CurHaveCount}, MaxCarryCount:{MaxCarryCount}, ShopCarItemCount:{RealMoveCount}");
                    }
                    else
                    {
                        Log(f"TryDoAutoFillPrePack, Step2, ItemID:{ItemIDStr}, type:{DetailType}, LessCount:{CurLessCount}, CurCarryCount:{CurHaveCount}, MaxCarryCount:{MaxCarryCount}, 类型缺，但已经达到持有上限，无法通过购买再继续增加数量");
                    }
                }
                else
                {
                    Log(f"TryDoAutoFillPrePack, Step2, 类型不缺, ItemID:{ItemIDStr}, type:{DetailType}, TotalNeedCountByType:{NeedCount}, TotalHaveCountByType:{CurHaveCount}");
                }
            }
        } 

        // check
        if(!NeonMisc::IsPackagedEnv())
        {
            for(const auto& Kvp: Type2NeedCount)
            {
                auto TotalNeedCount = Kvp.GetValue();
                auto DetailType = Kvp.GetKey();
                auto CurHaveCount = Type2CurHaveCount[DetailType];
                if(TotalNeedCount > CurHaveCount)
                {
                    Error(f"异常：TryDoAutoFillPrePack，执行完自动填充备战背包的逻辑后，发现类型:{DetailType}类型的物品数量:{CurHaveCount}始终无法达到配表限制最小值:{TotalNeedCount}，疑似持有数量限制配置错误！！！");
                }
            }
        }
    }

    //SPaceBar弹窗标题显示
    FText GetSpaceBarPopupTitle()
    {
        int32 CureHpTotalNum = GetItemTotalNumByDetailType(EItemDetailType::Basic_CureHp) + NeonShoppingCartSys.GetTotalCountByItemType(EItemDetailType::Basic_CureHp);
        int32 Tactics_SupplyTotalNum = GetItemTotalNumByDetailType(EItemDetailType::Tactics_Supply) + NeonShoppingCartSys.GetTotalCountByItemType(EItemDetailType::Tactics_Supply);
        int32 Throwable_WeaponNum = GetItemTotalNumByDetailType(EItemDetailType::Throwable_Weapon) + NeonShoppingCartSys.GetTotalCountByItemType(EItemDetailType::Throwable_Weapon);
        FString TitleStr = "";
        if (CureHpTotalNum < 1)
        {
            TitleStr += NeonL10N::GetCodeText("Medicine").ToString();
        }

        if (Tactics_SupplyTotalNum < 1)
        {
            if(CureHpTotalNum < 1)
            {
                TitleStr += ",";
            }
            
            TitleStr += NeonL10N::GetCodeText("Tactics_Supply").ToString();
        }

        if (Throwable_WeaponNum < 1)
        {
            if (Tactics_SupplyTotalNum < 1)
            {
                TitleStr += ",";
            }
            
            TitleStr += NeonL10N::GetCodeText("Throwable_Objects").ToString();
        }

        TitleStr += NeonL10N::GetCodeText("1101").ToString();

        return Text::Conv_StringToText(TitleStr);
    }

    //获取物品准备不足警告提示
    FEquipmentErrorData GetErrorTipsData()
    {
        //药品数量
        FEquipmentErrorData ErrorData;
        ErrorData.ErrorLevel = -1;
        //药品
        FTableCfg_BackpackTypeLimit CureHpLimitConfig =  _GetBackpackTypeLimitConfig(EItemDetailType::Basic_CureHp);
        //道具/投掷物
        FTableCfg_BackpackTypeLimit Tactics_SupplyLimitConfig =  _GetBackpackTypeLimitConfig(EItemDetailType::Tactics_Supply);
        FTableCfg_BackpackTypeLimit Throwable_WeaponLimitConfig =  _GetBackpackTypeLimitConfig(EItemDetailType::Throwable_Weapon);
        
        int32 CureHpTotalNum = GetItemTotalNumByDetailType(EItemDetailType::Basic_CureHp) + NeonShoppingCartSys.GetTotalCountByItemType(EItemDetailType::Basic_CureHp);
        int32 Tactics_SupplyTotalNum = GetItemTotalNumByDetailType(EItemDetailType::Tactics_Supply) + NeonShoppingCartSys.GetTotalCountByItemType(EItemDetailType::Tactics_Supply);
        int32 Throwable_WeaponNum = GetItemTotalNumByDetailType(EItemDetailType::Throwable_Weapon) + NeonShoppingCartSys.GetTotalCountByItemType(EItemDetailType::Throwable_Weapon);

        Log(f"CheckErrorTips CureHpTotalNum:{CureHpTotalNum} Tactics_SupplyTotalNum:{Tactics_SupplyTotalNum} Throwable_WeaponNum:{Throwable_WeaponNum}");
        
        //药品携带数量检测
        if(CureHpTotalNum < CureHpLimitConfig.MinCarryQty)
        {
            ErrorData.ErrorLevel = 0;
            ErrorData.Msg = FText::Format(NeonL10N::GetCodeText("1114"), ItemCommonUtils::GetItemDetailTypeText(EItemDetailType::Basic_CureHp), CureHpLimitConfig.MinCarryQty);;
            return ErrorData;
        }
        else if(CureHpTotalNum < CureHpLimitConfig.LessQtyWarn)
        {
            ErrorData.ErrorLevel = 1;
            ErrorData.Msg = NeonL10N::GetCodeText("1104");
            return ErrorData;
        }

        //道具/投掷物携带量检测
        if(Tactics_SupplyTotalNum < Tactics_SupplyLimitConfig.LessQtyWarn || Throwable_WeaponNum < Throwable_WeaponLimitConfig.LessQtyWarn)
        {
            ErrorData.ErrorLevel = 1;
            ErrorData.Msg = NeonL10N::GetCodeText("1105");
            return ErrorData;
        }

        return ErrorData;
    }

    //添加本地物品
    void AddLocalItem(int32 ItemCfgID, int32 ItemNum)
    {
        int RemainCount = ItemNum;
        if(RemainCount < 1)
        {
            Warning(f"AddLocalItem ItemNum:{ItemNum} is InValid!");
            return;
        }

        if(_ItemID2CountDic.Contains(ItemCfgID))
        {
            _ItemID2CountDic[ItemCfgID] += ItemNum;
        }
        else
        {
            _ItemID2CountDic.Add(ItemCfgID, ItemNum);
        }

    }

    //移除本地物品
    void RemoveLocalItem(int32 ItemCfgID, int32 ItemNum)
    {
        int RemainCount = ItemNum;
        if(RemainCount < 1)
        {
            Warning(f"RemoveLocalItem ItemNum:{ItemNum} is InValid!");
            return;
        }

        if(_ItemID2CountDic.Contains(ItemCfgID))
        {
            if(_ItemID2CountDic[ItemCfgID] >= ItemNum)
            {
                _ItemID2CountDic[ItemCfgID] -= ItemNum;
            }
            else
            {
                _ItemID2CountDic.Remove(ItemCfgID);
            }
        }
    }

    //清空本地物品
    void ClearLocalItem()
    {
        
    }
//#endregion 公共函数

//#region 协议收发

    //购买成功，从仓库转移到装备背包
    UFUNCTION()
    void OnPurchaseSuccess(TArray<FPurchaseItemData> SuccessList)
    {
        TArray<FInventoryItemInfo> ItemList;
        for(auto ShopItem : SuccessList)
        {
            int32 ItemCfgID = UNeonClientSysMgr::Get().ShopDataSys.GetItemIDByGoodsID(ShopItem.GoodID);
            
            if (NeonShoppingCartSys.ItemIDToCartInfoDic.Contains(ItemCfgID))
            {
                EQuipmentInCartFrom InCartFrom = NeonShoppingCartSys.ItemIDToCartInfoDic[ItemCfgID].InCartFrom;
                if(InCartFrom == EQuipmentInCartFrom::CombatPreBag)
                {
                    FInventoryItemInfo Item;
                    Item.ItemCfgID = ItemCfgID;
                    Item.ItemNum = ShopItem.Count;
                    ItemList.Add(Item);
                }
            }
        }

        if(ItemList.IsEmpty()) return;

         //清空背包购物车
        NeonShoppingCartSys.ClearCart(EQuipmentInCartFrom::CombatPreBag);

        RequestC2SInventoryItemMoveMsg(ItemList, EItemContainerType::WareHouse, EItemContainerType::SDCBag);
    }

    //请求搜打撤备战背包物品列表
    UFUNCTION()
    void RequestInitAllCombatPreItemList()
    {
        UC2SInventoryItemListReadMsgObject MsgObject = Cast<UC2SInventoryItemListReadMsgObject>(NewObject(this, UC2SInventoryItemListReadMsgObject));
        int Type = int(EItemContainerType::SDCBag);
        MsgObject.SetType(Type);
        Log(f"RequestInitAllCombatPreItemList CombatPre: {Type}");
        ClientGameUitls::SendPbMesgToGameServer(MsgObject);
    }

    //物品迁移
    UFUNCTION()
    void RequestC2SInventoryItemMoveMsg(TArray<FInventoryItemInfo> ItemList, EItemContainerType FromType, EItemContainerType ToTargetType)
    {
        UC2SInventoryItemMoveMsgObject MsgObject = Cast<UC2SInventoryItemMoveMsgObject>(NewObject(this, UC2SInventoryItemMoveMsgObject));
        int Type = int(FromType);
        int TargetType = int(ToTargetType);
        MsgObject.SetType(Type);
        MsgObject.SetTargetType(TargetType);
        for(auto Item : ItemList)
        {
            auto Obj = MsgObject.AddExchangeItemList();
            Obj.SetItemCfgID(Item.ItemCfgID);
            Obj.SetItemNum(Item.ItemNum);
        }
        
        Log(f"RequestInventoryList CombatPre: {Type} TargetType:{TargetType}");
        ClientGameUitls::SendPbMesgToGameServer(MsgObject);
    }

    
    //搜打撤物品列表
    UFUNCTION()
    void OnReceiveAllCombatPreItemList(US2CInventoryItemListReadMsgObject InMsgObj)
    {
        EItemContainerType Type = EItemContainerType(InMsgObj.GetType());
        if (Type != EItemContainerType::SDCBag) return;

        int Len = InMsgObj.SizeInventoryItemList();
        Log(f"OnReceiveInventoryList CombatPre: {Len}");
        if (Len == 0) 
        {
            Warning(f"OnReceiveInventoryList CombatPre Num:{Len}");
            return;
        }
        
        TArray<FInventoryItemInfo> InventoryInfoList;
        LocalInventoryList.Empty();
        for(int32 i = 0; i < Len; i++)
        {
            UInventoryItemInfoObject ItemInfo = InMsgObj.GetInventoryItemList(i);
            if (ItemInfo != nullptr)
            {   
                FInventoryItemInfo ItemData = _GetInventoryItem(ItemInfo);
                InventoryInfoList.Add(ItemData);
                LocalInventoryList.Add(ItemData);
            }
        }

        CombatPreItemContainer.InitContainerData(InMsgObj.GetType(), InventoryInfoList);

        // Log(f"InitBagItemList Container====111111111");
        LocalItemChangeEvent.Broadcast();
    }

    //物品变更
    UFUNCTION()
    void OnReceiveInventoryItemListNotify(US2CInventoryItemListNotifyObject InMsgObj)
    {
        EItemContainerType Type = EItemContainerType(InMsgObj.GetType());
        if (Type != EItemContainerType::SDCBag) return;

        int Len = InMsgObj.SizeInventoryItemList();
        Log(f"OnReceiveInventoryItemListNotify Depot Num:{Len}");
        if (Len == 0) 
        {
            Warning(f"OnReceiveInventoryItemListNotify Depot Num:{Len}");
            return;
        }

         //比对物品的数量是否变化
        for(int32 i = 0; i < Len; ++i)
        {
            UInventoryItemInfoObject ItemInfo = InMsgObj.GetInventoryItemList(i);
            if (ItemInfo != nullptr)
            {   
                TObjectPtr<UItem> Item = _GetItem(ItemInfo);          
                int64 ItemInstanceID = ItemInfo.GetItemInstanceID();
				int32 ItemNum = ItemInfo.GetItemNum();
                if(CombatPreItemContainer.InstID2ItemMap.Contains(ItemInstanceID))
                {
                    if(ItemNum > 0 )
					{
						CombatPreItemContainer.InstID2ItemMap[ItemInstanceID] = Item;
					}
					else
					{
						CombatPreItemContainer.InstID2ItemMap.Remove(ItemInstanceID);
					}
                }
                else
                {
                    if(Item !=nullptr)
                    {
                        CombatPreItemContainer.InstID2ItemMap.Add(ItemInstanceID, Item);
                    }
                } 
            }
        }

        CombatPreItemContainer.ItemList.Empty();
        CombatPreItemContainer.InstID2ItemMap.GetValues(CombatPreItemContainer.ItemList);
        // Log(f"InitBagItemList Container====22222222222");
        LocalItemChangeEvent.Broadcast();
    }
//#endregion 协议收发

}
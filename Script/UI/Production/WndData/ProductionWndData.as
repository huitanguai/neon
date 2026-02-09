// 生产系统窗口数据
// ListFristTab：第一个页签 = ItemCompose 配置所有内容，第二个页签 = ItemDeCompose 配置所有内容
// ListSubTab：分组来自 FItemTypeCategoryData（Production 分类），列表按当前 Tab 的 DetailTypeMap 显示对应 ItemDetailType 的道具
class UProductionWndData : UWndData
{
    // 一级 Tab：0=ItemCompose（合成），1=ItemDeCompose（分解）
    private int32 _FirstTabIndex = 0;
    // 二级分类 Tab 索引
    private int32 _SubTabIndex = 0;

    // 当前列表选中索引（物品列表展示的是物品条目）
    private int32 _SelectItemIndex = 0;

    // 二级 Tab 分组（来自 EItemTypeSystemCategory::Production 的 FItemTypeCategoryData 列表）
    private TArray<FItemTypeCategoryData> _ProductionSubTabDataList;
    // 当前列表数据：当前一级表 + 当前二级 Tab 的 DetailTypeMap 下对应 ItemDetailType 的物品（FProductionGridItemData.ItemCfgID = 表行 ItemID）
    private TArray<FProductionGridItemData> _CurrentItemList;

    // 初始化
    void InitData()
    {
        _InitProductionSubTabData();
        RefreshItemList();
        UNeonProductionSubSystem ProductionSys = UNeonClientSysMgr::Get().NeonProductionSys;
        if(ProductionSys.IsValid_())
        {
            ProductionSys.RequestCraftItemListReq();
        }
    }

    void ClearData()
    {
        _FirstTabIndex = 0;
        _SubTabIndex = 0;
        _SelectItemIndex = 0;
        _ProductionSubTabDataList.Empty();
        _CurrentItemList.Empty();
    }

    // 一级 Tab 数据：0=ItemCompose，1=ItemDeCompose
    int32 GetFirstTabCount() const
    {
        return 2;
    }

    FNeonTabItemCfgData GetFirstTabDataByIndex(int32 Index) const
    {
        if(Index == 0)
        {
            return FNeonTabItemCfgData(n"T_Production_Production", 0);
        }
        else
        {
            return FNeonTabItemCfgData(n"T_Production_Recover", 1);
        }
    }

    bool IsFirstTabSelected(int32 Index) const
    {
        return _FirstTabIndex == Index;
    }

    void SetFirstTabIndex(int32 Index)
    {
        _FirstTabIndex = Index;
    }

    int32 GetActiveModuleIndex() const
    {
        // 与 WBP_Production_Panel 内部 WidgetSwitcher 索引保持一致：0=生产，1=回收
        return _FirstTabIndex;
    }

    // 二级 Tab：分组来自 FItemTypeCategoryData（L10NName、DetailTypeMap）
    int32 GetSubTabCount() const
    {
        return _ProductionSubTabDataList.Num();
    }

    FCommonTabItemLv2CfgData GetSubTabDataByIndex(int32 Index) const
    {
        if(_ProductionSubTabDataList.IsValidIndex(Index))
        {
            auto TabData = _ProductionSubTabDataList[Index];
            return FCommonTabItemLv2CfgData(NeonL10N::GetCodeText(TabData.L10NName), Index);
        }
        return FCommonTabItemLv2CfgData(FText(), Index);
    }

    bool IsSubTabSelected(int32 Index) const
    {
        return _SubTabIndex == Index;
    }

    void SetSubTabIndex(int32 Index)
    {
        _SubTabIndex = Index;
    }

    // 列表数据：当前 ItemCompose/ItemDeCompose 表下，按当前二级 Tab 的 DetailTypeMap 筛选出 Item.DetailType 在其中的行，每行 ItemID 对应一条 FProductionGridItemData
    void RefreshItemList()
    {
        _CurrentItemList.Empty();

        if(!_ProductionSubTabDataList.IsValidIndex(_SubTabIndex))
        {
            return;
        }

        FItemTypeCategoryData CurTabData = _ProductionSubTabDataList[_SubTabIndex];

        TArray<int32> ItemIDList;
        if(_FirstTabIndex == 0)
        {
            TArray<FTableCfg_ItemCompose> AllCompose = DTConfigUtil::GetAllItemComposeCfg();
            for(auto Cfg : AllCompose)
            {
                int32 ItemID = Cfg.ItemID;
                if(ItemID <= 0 || ItemIDList.Contains(ItemID)) continue;
                FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(ItemID);
                if(CurTabData.DetailTypeMap.Contains(ItemCfg.DetailType))
                {
                    ItemIDList.Add(ItemID);
                }
            }
        }
        else
        {
            TArray<FTableCfg_ItemDecompose> AllDecompose = DTConfigUtil::GetAllItemDecomposeCfg();
            for(auto Cfg : AllDecompose)
            {
                int32 ItemID = Cfg.ItemID;
                if(ItemID <= 0 || ItemIDList.Contains(ItemID)) continue;
                FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(ItemID);
                if(CurTabData.DetailTypeMap.Contains(ItemCfg.DetailType))
                {
                    ItemIDList.Add(ItemID);
                }
            }
        }
        UNeonProductionSubSystem ProductionSys = UNeonClientSysMgr::Get().NeonProductionSys;
        UNeonDepotDataSubsystem DepotSys = UNeonClientSysMgr::Get().NeonDepotSys;

        for(int32 ItemID : ItemIDList)
        {
            TArray<UItem> ItemList = DepotSys.GetDepotItemListByCfgID(ItemID);
            FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(ItemID);
           
            // 生产页签：已拥有图纸 > 已解锁 > 未拥有图纸
            // 回收页签：只依赖品质，不依赖解锁状态和图纸
            if(_FirstTabIndex == 0)
            {   
                FProductionGridItemData Entry;
                Entry.ItemCfgID = ItemID;
                Entry.bHasBlueprint = ProductionSys.HasBlueprint(ItemID);
                Entry.bIsTracking = ProductionSys.IsTracked(ItemID);   
                Entry.QualityLevel = ItemCfg.ID > 0 ? int32(ItemCfg.Quality) : 0;
                Entry.HoldingCount = ItemList.Num();
                Entry.bUnlocked = ProductionSys.IsCraftUnlocked(ItemID);
                _CurrentItemList.Add(Entry);
            }
            else
            {
                for(auto Item : ItemList)
                {
                    FProductionGridItemData Entry;
                    Entry.ItemCfgID = ItemID;
                    Entry.ItemUUID = Item.GetItemInstId();
                    Entry.bIsTracking = ProductionSys.IsTracked(ItemID);
                    Entry.QualityLevel = ItemCfg.ID > 0 ? int32(ItemCfg.Quality) : 0;
                    Entry.HoldingCount = Item.GetItemNum();
                    Entry.bUnlocked = true;
                    _CurrentItemList.Add(Entry);
                }
             
            }
            
        }
        // 排序：解锁状态 > 物品品质 > 物品ID（生产、回收两个页签共用）
        _CurrentItemList.Sort();
    }

    int32 GetItemListCount() const
    {
        return _CurrentItemList.Num();
    }

    FProductionGridItemData GetItemDataByIndex(int32 Index) const
    {
        if(_CurrentItemList.IsValidIndex(Index))
        {
            return _CurrentItemList[Index];
        }
        return FProductionGridItemData();
    }

    bool IsItemSelected(int32 Index) const
    {
        return _SelectItemIndex == Index;
    }

    void SetItemIndex(int32 Index)
    {
        _SelectItemIndex = Index;
    }

    FProductionGridItemData GetSelectedItemData() const
    {
        return GetItemDataByIndex(_SelectItemIndex);
    }

    // 切换一级 Tab 后调用：二级 Tab 不变（仍来自 FItemTypeCategoryData），仅重置选中
    void RefreshSubTabByFirstTab()
    {
        _SubTabIndex = 0;
        _SelectItemIndex = 0;
    }

    // 初始化二级 Tab 配置（来自 EItemTypeSystemCategory::Production 的 FItemTypeCategoryData）
    private void _InitProductionSubTabData()
    {
        _ProductionSubTabDataList = DTConfigUtil::GetItemTypeCategoryDataListByCategory(EItemTypeSystemCategory::Production);
    }

}
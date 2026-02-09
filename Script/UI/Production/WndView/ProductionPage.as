// 生产系统主窗口，对应 WBP_Production_Panel
// ListFristTab：第一个页签 = ItemCompose 配置内容，第二个页签 = ItemDeCompose 配置内容；通过 Visibility 控制 WBP_Production_ProductionModel / WBP_Production_RecoverModel
// ListItem：仅控件名（蓝图中为 ListWeapon），实际展示当前二级分类下的物品列表（每行 ItemID 来自 ItemCompose/ItemDeCompose，按 Item 表 ItemDetailType 归到 ListSubTab）
class UProductionPage : UWndBase
{
    // 窗口数据
    private UProductionWndData ProductionWndData;

    // UI 组件
    private ULoopAutoSizeScrollBox ListFristTab;   // 一级 Tab：ItemCompose / ItemDeCompose
    private UDynamicEntryBox       ListSubTab;     // 二级分类 Tab（FItemTypeCategoryData 分组，DetailTypeMap 控制显示的 ItemDetailType）
    private ULoopScrollGrid        ListItem;       // 物品列表（绑定 n"ListWeapon"；条目为当前表+当前二级分类下的 ItemID）
    private UCommonBackBtn         BtnBack;        // 返回按钮

    // 子面板
    private UProductionModelPanel  ProductionModelPanel;
    private URecoverModelPanel     RecoverModelPanel;

    // 子系统引用
    private UNeonProductionSubSystem  ProductionSys;
    private UNeonWeaponDataSubsystem  WeaponDataSys;
    private UNeonDepotDataSubsystem   DepotSys;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        // 绑定 UI
        ListFristTab = Cast<ULoopAutoSizeScrollBox>(UMGWidget.FindChildWidget(n"ListFristTab"));
        ListSubTab   = Cast<UDynamicEntryBox>(UMGWidget.FindChildWidget(n"ListSubTab"));
        ListItem     = Cast<ULoopScrollGrid>(UMGWidget.FindChildWidget(n"ListWeapon"));
        BtnBack      = Cast<UCommonBackBtn>(UMGWidget.FindChildWidget(n"BtnBack"));

        RegisterUIInputActionByTag(GameplayTags::UI_Action_Escape);

        // 创建子面板
        UUMGExtUserWidget ProductionModelWidget = Cast<UUMGExtUserWidget>(UMGWidget.FindChildWidget(n"WBP_Production_ProductionModel"));
        UUMGExtUserWidget RecoverModelWidget    = Cast<UUMGExtUserWidget>(UMGWidget.FindChildWidget(n"WBP_Production_RecoverModel"));

        auto UIMgr = UNeonClientSysMgr::Get().UIMgr;
        if(IsValid(UIMgr))
        {
            if(ProductionModelWidget.IsValid_())
            {
                ProductionModelPanel = Cast<UProductionModelPanel>(UIMgr.CreateWndFromChildUserWidget(UProductionModelPanel.Get(), ProductionModelWidget));
            }
            if(RecoverModelWidget.IsValid_())
            {
                RecoverModelPanel = Cast<URecoverModelPanel>(UIMgr.CreateWndFromChildUserWidget(URecoverModelPanel.Get(), RecoverModelWidget));
            }
        }

    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        _InitWndData();
        _InitSubsystemRefs();
        _RegisterEvent();

        _InitData();
    }

    UFUNCTION(BlueprintOverride)
    void OnReceiveInputActionWithTag(FGameplayTag InputTag)
    {
        if(InputTag == GameplayTags::UI_Action_Escape)
        {
            _OnBtnBackClick();
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        _UnRegisterEvent();

        if(ProductionWndData.IsValid_())
        {
            ProductionWndData.ClearData();
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnPreDestroy()
    {
    }

    void _InitWndData()
    {
        if(ProductionWndData.IsValid_())
        {
            return;
        }

        auto BaseWndData = ViewUtil::GetOrCreateWndData(n"ProductionPage");
        UProductionWndData TmpWndData = Cast<UProductionWndData>(BaseWndData);
        ProductionWndData = TmpWndData;
        if(!ProductionWndData.IsValid_())
        {
            Warning("UProductionPage::_InitWndData ProductionWndData invalid");
        }
    }

    void _InitSubsystemRefs()
    {
        auto ClientSysMgr = UNeonClientSysMgr::Get();
        ProductionSys = ClientSysMgr.NeonProductionSys;
        WeaponDataSys = ClientSysMgr.NeonWeaponDataSys;
        DepotSys = ClientSysMgr.NeonDepotSys;
    }

    void _RegisterEvent()
    {
        ViewUtil::BindBtnClick(BtnBack, this, n"_OnBtnBackClick");

        ViewUtil::BindLoopScrollBox(ListFristTab, this, n"_OnUpdateFirstTabItem");
        // ListSubTab 使用 UDynamicEntryBox，不走 LoopScroll 绑定
        ViewUtil::BindLoopScrollBox(ListItem,     this, n"_OnUpdateGridItem");

        if(ProductionSys.IsValid_())
        {
            ProductionSys.CraftItemListRspReceived.AddUFunction(this, n"_OnCraftItemListRspReceived");
            ProductionSys.CraftUnlockRspReceived.AddUFunction(this, n"_OnCraftUnlockRspReceived");
            ProductionSys.RecycleItemRspSuccess.AddUFunction(this, n"_OnRecycleItemRspSuccess");
        }
        if(DepotSys.IsValid_())
        {
            DepotSys.InventoryChangeEvent.AddUFunction(this, n"_OnDepotInventoryChanged");
        }
    }

    void _UnRegisterEvent()
    {
        ViewUtil::UnbindBtnClick(BtnBack, this, n"_OnBtnBackClick");

        ViewUtil::UnbindLoopScrollBox(ListFristTab, this, n"_OnUpdateFirstTabItem");
        ViewUtil::UnbindLoopScrollBox(ListItem,     this, n"_OnUpdateGridItem");

        if(ProductionSys.IsValid_())
        {
            ProductionSys.CraftItemListRspReceived.Unbind(this, n"_OnCraftItemListRspReceived");
            ProductionSys.CraftUnlockRspReceived.Unbind(this, n"_OnCraftUnlockRspReceived");
            ProductionSys.RecycleItemRspSuccess.Unbind(this, n"_OnRecycleItemRspSuccess");
        }
        if(DepotSys.IsValid_())
        {
            DepotSys.InventoryChangeEvent.Unbind(this, n"_OnDepotInventoryChanged");
        }
    }

    UFUNCTION()
    void _OnDepotInventoryChanged(UItemContainer Container)
    {
        _RefreshItemList();
    }

    UFUNCTION()
    void _OnCraftItemListRspReceived()
    {
        _InitUI();
    }

    UFUNCTION()
    void _OnCraftUnlockRspReceived()
    {
        _RefreshItemList();
        _RefreshCurrentItem();
    }

    UFUNCTION()
    void _OnRecycleItemRspSuccess()
    {
        _OnClickItem(0);
    }

    void _InitData()
    {
        if(ProductionWndData.IsValid_())
        {
            ProductionWndData.InitData();
        }
    }

    void _InitUI()
    {
        _RefreshFirstTabs();
        _UpdateModuleVisible();
        _SelectSubTabByIndex(0);
        _OnClickItem(0);
    }

    void _RefreshFirstTabs()
    {
        if(!ListFristTab.IsValid_() || !ProductionWndData.IsValid_())
        {
            return;
        }
        ListFristTab.SetItemCount(ProductionWndData.GetFirstTabCount());
    }

    void _RefreshSubTabs()
    {
        if(!ListSubTab.IsValid_() || !ProductionWndData.IsValid_())
        {
            return;
        }

        // 先清空旧的条目
        ListSubTab.Reset(false);

        int32 TabCount = ProductionWndData.GetSubTabCount();
        for(int32 i = 0; i < TabCount; ++i)
        {
            UUserWidget NewItemWidget = ListSubTab.CreateEntry();
            _OnUpdateSubTabItem(NewItemWidget, i);
        }
    }

    void _RefreshItemList()
    {
        if(!ProductionWndData.IsValid_())
        {
            return;
        }
        ProductionWndData.RefreshItemList();
        if(ListItem.IsValid_())
        {
            ListItem.SetItemCount(ProductionWndData.GetItemListCount());
        }
    }

    void _UpdateModuleVisible()
    {
        if(!ProductionWndData.IsValid_())
        {
            return;
        }
        // 第一个按钮(0)->显示 WBP_Production_ProductionModel，第二个按钮(1)->显示 WBP_Production_RecoverModel
        int32 ModuleIndex = ProductionWndData.GetActiveModuleIndex();
        bool bShowProduction = (ModuleIndex == 0);
        bool bShowRecover = (ModuleIndex == 1);
        if(ProductionModelPanel.IsValid_())
        {
            if(bShowProduction)
            {  
                ProductionModelPanel.Show();
            }
            
            else
            {
                ProductionModelPanel.Hide();
            }
        }

        if(RecoverModelPanel.IsValid_())
        {
            if(bShowRecover)
            {
                RecoverModelPanel.Show();
            }
            else
            {
                RecoverModelPanel.Hide();
            }
        }
        
    }

    // 一级 Tab 列表刷新（生产 / 回收）
    UFUNCTION()
    void _OnUpdateFirstTabItem(UWidget InItem, int32 InIndex)
    {
        UNeonTabItemLv1 TabItem = Cast<UNeonTabItemLv1>(InItem);
        if(!TabItem.IsValid_() || !ProductionWndData.IsValid_())
        {
            return;
        }

        auto TabData = ProductionWndData.GetFirstTabDataByIndex(InIndex);
        TabItem.SetData(TabData);
        TabItem.SetSelectState(ProductionWndData.IsFirstTabSelected(InIndex));
        TabItem.OnClickAtTabItem.UnbindObject(this);
        TabItem.OnClickAtTabItem.AddUFunction(this, n"_OnClickFirstTab");
    }

    // 二级 Tab 列表刷新（物品分类）
    UFUNCTION()
    void _OnUpdateSubTabItem(UWidget InItem, int32 InIndex)
    {
        UCommonTabItemLv2 TabItem = Cast<UCommonTabItemLv2>(InItem);
        if(!TabItem.IsValid_() || !ProductionWndData.IsValid_())
        {
            return;
        }

        auto TabData = ProductionWndData.GetSubTabDataByIndex(InIndex);
        TabItem.SetData(TabData);
        TabItem.SetSelectState(ProductionWndData.IsSubTabSelected(InIndex));
        TabItem.OnClickAtTabItem.UnbindObject(this);
        TabItem.OnClickAtTabItem.AddUFunction(this, n"_OnClickSubTab");
    }

    // 物品列表条目刷新（支持 WBP_Com_WeaponGrid / UComWeaponGridItem）
    UFUNCTION()
    void _OnUpdateGridItem(UWidget InItem, int32 InIndex)
    {
        if(!ProductionWndData.IsValid_())
        {
            return;
        }

        auto ItemData = ProductionWndData.GetItemDataByIndex(InIndex);

        UComWeaponGridItem ComGridItem = Cast<UComWeaponGridItem>(InItem);
        if(ComGridItem.IsValid_())
        {
            ComGridItem.SetItemIndex(InIndex);
            ComGridItem.SetData(ItemData);
            ComGridItem.SetSelectState(ProductionWndData.IsItemSelected(InIndex));
            ComGridItem.OnItemSelectEvent.UnbindObject(this);
            ComGridItem.OnItemSelectEvent.AddUFunction(this, n"_OnClickItem");
            return;
        }
    }

    // 事件：一级 Tab 点击（ItemCompose / ItemDeCompose）
    UFUNCTION()
    void _OnClickFirstTab(UNeonTabItemLv1 Item, int32 Index)
    {
        if(!ProductionWndData.IsValid_())
        {
            return;
        }
        ProductionWndData.SetFirstTabIndex(Index);
        ProductionWndData.RefreshSubTabByFirstTab();
        _UpdateModuleVisible();
        _RefreshFirstTabs();
        // 触发一次点击第一个 SubTab Item 的操作
        _SelectSubTabByIndex(0);
        // 刷新详情面板为当前列表选中项
        _OnClickItem(0);
    }

    // 按索引选中二级 Tab 并刷新（与点击某个 SubTab Item 效果一致）
    void _SelectSubTabByIndex(int32 Index)
    {
        if(!ProductionWndData.IsValid_())
        {
            return;
        }
        ProductionWndData.SetSubTabIndex(Index);
        _RefreshSubTabs();
        _RefreshItemList();
    }

    // 事件：二级 Tab 点击
    UFUNCTION()
    void _OnClickSubTab(UCommonTabItemLv2 Item, int32 Index)
    {
        _SelectSubTabByIndex(Index);
        _OnClickItem(0);
    }

    // 事件：物品点击
    UFUNCTION()
    void _OnClickItem(int32 Index)
    {
        if(!ProductionWndData.IsValid_())
        {
            return;
        }

        ProductionWndData.SetItemIndex(Index);
        _RefreshItemList();

        _RefreshCurrentItem();
    }

    void _RefreshCurrentItem()
    {
        // 通知子面板刷新详情
        auto ItemData = ProductionWndData.GetSelectedItemData();
        if(ItemData.bUnlocked)
        {
            if(ProductionWndData.GetActiveModuleIndex() == 0)
            {
                if(ProductionModelPanel.IsValid_()) ProductionModelPanel.SetCurrentItem(ItemData);
            }
            else
            {
                if(RecoverModelPanel.IsValid_()) RecoverModelPanel.SetCurrentItem(ItemData);
            }
        }
    }

    // 返回按钮
    UFUNCTION()
    void _OnBtnBackClick()
    {
        Hide();
        ViewUtil::ShowWnd(GameMainWndName::GameStartLobby);
    }
}



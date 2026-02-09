class UNeonEquipment_ChooseWeapon : UUserWidget
{
    UPROPERTY(BindWidget)
    private UDynamicEntryBox ListTab;

    UPROPERTY(BindWidget)
    private ULoopScrollGrid ListArmory;

    UPROPERTY(BindWidget)
    private ULoopScrollGrid ListStore;

    private UNeonEquipmentSubsystem EquipMgr = nullptr;
    private UNeonDepotDataSubsystem DepotMgr = nullptr;
    private UShopDataSystem ShopMgr = nullptr;
    private UNeonShoppingCartSubsystem ShoppingCartMgr = nullptr;
    private int32 SelectTabIndex = -1;
    private TArray<FCommonTabItemLv2CfgData> TabDataArr;
    private TArray<UItem> ArmoryDataArr; //仓库数据

    private TArray<FShopItemQueryData> StoreDataArr; //商店数据

    private TArray<UNeonEquipment_WeaponsList_Item> SelectedWeaponItems; //已选择的武器物品,用来标识UI选中态

    private int32 SlotID = 0;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        auto ClientMgr = UNeonClientSysMgr::Get();

        ShopMgr = ClientMgr.ShopDataSys;
        if(!IsValid(ShopMgr))
        {
            Log("UNeonEquipment_ChooseWeapon::Construct ShopMgr is null");
        }
        ShopMgr.OnShopItemListDataChanged.AddUFunction(this, n"_OnShopItemListDataChanged");

        EquipMgr = ClientMgr.NeonEquipmentSys;
        if(!IsValid(EquipMgr))
        {
            Log("UNeonEquipment_ChooseSkill::Construct EquipMgr is null");
        }

        DepotMgr = ClientMgr.NeonDepotSys;
        if(!IsValid(DepotMgr))
        {
            Log("UNeonEquipment_ChooseSkill::Construct DepotMgr is null");
        }

        ShoppingCartMgr = ClientMgr.NeonShoppingCartSys;
        if(!IsValid(ShoppingCartMgr))
        {
            Log("UNeonEquipment_ChooseWeapon::Construct ShoppingCartMgr is null");
        }

        TabDataArr.Add(FCommonTabItemLv2CfgData(NeonL10N::GetCodeText("Depot"), 0));
        TabDataArr.Add(FCommonTabItemLv2CfgData(NeonL10N::GetCodeText("Mall"), 1));

        ListArmory.OnRefreshItemByStep.AddUFunction(this, n"UpdateListArmoryItem");
        ListArmory.bDelayLoad = false;

        ListStore.OnRefreshItemByStep.AddUFunction(this, n"UpdateListStoreItem");
        ListStore.bDelayLoad = false;
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        ListArmory.SetItemCount(0);
        ListArmory.OnRefreshItemByStep.Unbind(this,n"UpdateListArmoryItem");

        ListStore.SetItemCount(0);
        ListStore.OnRefreshItemByStep.Unbind(this, n"UpdateListStoreItem");

        EquipMgr = nullptr;
        DepotMgr = nullptr;
    }

    void SetData(int32 InSlotID)
    {
        SlotID = InSlotID;
        SelectTabIndex = 0;

        // 清理上一次打开界面时记录的选中物品
        for(auto& WeaponItem : SelectedWeaponItems)
        {
            if(IsValid(WeaponItem))
            {
                WeaponItem.SetItemSelect(false);
            }
        }
        SelectedWeaponItems.Empty();

        ClearListTab();
        CreateListTab();
        RefreshListTab();
        RefreshDetail();
    }

    UFUNCTION()
    void UpdateListArmoryItem(UWidget Item, int32 Index)
    {
        UNeonEquipment_WeaponsList_Item ItemWidget = Cast<UNeonEquipment_WeaponsList_Item>(Item);
        if(!IsValid(ItemWidget))
        {
            Log("UNeonEquipment_ChooseWeapon::UpdateListArmoryItem ItemWidget is null");
            return;
        }

        if(!ArmoryDataArr.IsValidIndex(Index))
        {
            Log(f"UNeonEquipment_ChooseWeapon::UpdateListArmoryItem ArmoryDataArr Index:{Index} is not valid");
            return;
        }

        ItemWidget.SetItemIndex(Index);
        ItemWidget.SetDataByItemCfgID(ArmoryDataArr[Index].ItemCfgId);

        // 防止循环刷新导致事件重复绑定
        ItemWidget.OnWeaponItemSelectEvent.Unbind(this, n"OnClickedArmoryItemHandle");
        ItemWidget.OnWeaponItemSelectEvent.AddUFunction(this, n"OnClickedArmoryItemHandle");

        // 打开仓库时，当前槽位已装备的武器默认选中
        if(IsValid(EquipMgr))
        {
            FSlotItemInfo CurSlotItemInfo = EquipMgr.GetAllSlotItemInfoBySlotID(SlotID);
            bool bShouldSelect = (CurSlotItemInfo.ItemID > 0 && CurSlotItemInfo.ItemID == ItemWidget.ItemCfgID);
            ItemWidget.SetItemSelect(bShouldSelect);

            if(bShouldSelect)
            {
                SelectedWeaponItems.Empty();
                SelectedWeaponItems.Add(ItemWidget);
            }
        }
    }

    UFUNCTION()
    void UpdateListStoreItem(UWidget Item, int32 Index)
    {
        UNeonEquipment_WeaponsList_Item ItemWidget = Cast<UNeonEquipment_WeaponsList_Item>(Item);
        if(!IsValid(ItemWidget))
        {
            Log("UNeonEquipment_ChooseWeapon::UpdateListStoreItem ItemWidget is null");
            return;
        }

        if(!StoreDataArr.IsValidIndex(Index))
        {
            Log(f"UNeonEquipment_ChooseWeapon::UpdateListStoreItem StoreDataArr Index:{Index} is not valid");
            return;
        }

        FShopItemQueryData QueryData = StoreDataArr[Index];
        ItemWidget.SetItemIndex(Index);
        ItemWidget.SetDataByItemGoodsID(QueryData.GoodsCfgID);

        // 防止循环刷新导致事件重复绑定
        ItemWidget.OnWeaponItemSelectEvent.Unbind(this, n"OnClickedStoreItemHandle");
        ItemWidget.OnWeaponItemSelectEvent.AddUFunction(this, n"OnClickedStoreItemHandle");

        // 商店列表同样根据当前槽位已装备武器高亮（若该武器在商店里存在）
        if(IsValid(EquipMgr))
        {
            FSlotItemInfo CurSlotItemInfo = EquipMgr.GetAllSlotItemInfoBySlotID(SlotID);
            bool bShouldSelect = (CurSlotItemInfo.ItemID > 0 && CurSlotItemInfo.ItemID == ItemWidget.ItemCfgID);
            ItemWidget.SetItemSelect(bShouldSelect);

            if(bShouldSelect)
            {
                SelectedWeaponItems.Empty();
                SelectedWeaponItems.Add(ItemWidget);
            }
        }
    }

    /** 清除标签 */
    private void ClearListTab()
    {
        TArray<UUserWidget> UserWidgetArr = ListTab.GetAllEntries();
        for(auto& Item : UserWidgetArr)
        {
            ListTab.RemoveEntry(Item);
            ListTab.Reset();
        } 
    }

    /** 创建标签 */
    private void CreateListTab()
    {
        for (auto TabData : TabDataArr)
        {
            UUserWidget TmpItem = ListTab.CreateEntry();
            UCommonTabItemLv2 Item = Cast<UCommonTabItemLv2>(TmpItem);
            Item.SetData(TabData);
            Item.OnClickAtTabItem.AddUFunction(this, n"OnClickedTabItemHandle");
        }
    }

    /** 刷新标签 */
    private void RefreshListTab()
    {
        TArray<UUserWidget> UserWidgetArr = ListTab.GetAllEntries();
        int32 Len = UserWidgetArr.Num();
        for(int32 i = 0; i < Len; i++)
        {
            UCommonTabItemLv2 TmpItem = Cast<UCommonTabItemLv2>(UserWidgetArr[i]);
            // TmpItem.SetData(TabDataArr[i]);
            TmpItem.SetSelectState(SelectTabIndex == TmpItem.GetTabIndex());
        }
    }

    /** 刷新武器栏/商店 */
    UFUNCTION()
    private void RefreshDetail()
    {
        if(SelectTabIndex == 0)
        {
            ViewUtil::SetActive(ListArmory, true);
            ViewUtil::SetActive(ListStore, false);
            RefreshListArmory();
        }
        else if(SelectTabIndex == 1)
        {
            ViewUtil::SetActive(ListArmory, false);
            ViewUtil::SetActive(ListStore, true);
            //请求下架商品列表
            ShopMgr.RequestC2SShopGoodsShelvesOffListReadMsg();
        }
    }

    /** 刷新仓库栏武器列表 */
    private void RefreshListArmory()
    {
        EItemDetailType DetailType = SlotID == EquipMgr.SmallWeaponSlotID ? EItemDetailType::Small_Weapon : EItemDetailType::Heavy_Weapon;
        ArmoryDataArr = DepotMgr.GetItemListByItemDetailType(DetailType);

        // 刷新时先清理旧选中引用，选中态在 UpdateListArmoryItem 里按当前装备重新设置
        SelectedWeaponItems.Empty();
        ListArmory.SetItemCount(ArmoryDataArr.Num());
    }

/** 刷新商店栏武器列表 */
    private void RefreshListStore()
    {
        EItemDetailType DetailType = SlotID == EquipMgr.SmallWeaponSlotID ? EItemDetailType::Small_Weapon : EItemDetailType::Heavy_Weapon;
        TSet<EItemDetailType> DetailTypeArr;
        DetailTypeArr.Add(DetailType);
        StoreDataArr = ShopMgr.QueryDataByItemDetailTypeInShops(DetailTypeArr);

        // 刷新时先清理旧选中引用，选中态在 UpdateListStoreItem 里按当前装备重新设置
        SelectedWeaponItems.Empty();
        ListStore.SetItemCount(StoreDataArr.Num());
        
    }

    UFUNCTION()
    private void  _OnShopItemListDataChanged()
    {
        RefreshListStore();
    }

    /** 标签点击 */
    UFUNCTION()
    private void OnClickedTabItemHandle(UCommonTabItemLv2 Item, int32 Index)
    {
        Log(f"UNeonEquipment_ChooseWeapon::OnClickedTabItemHandle Index:{Index}");
        SelectTabIndex = Index;
        RefreshListTab();
        RefreshDetail();
    }

    /** 仓库物品点击 */
    UFUNCTION()
    private void OnClickedArmoryItemHandle(UNeonEquipment_WeaponsList_Item Item, int32 Index)
    {
        if(!IsValid(Item))
        {
            Log("UNeonEquipment_ChooseWeapon::OnClickedArmoryItemHandle Item is null");
            return;
        }

        Log(f"UNeonEquipment_ChooseWeapon::OnClickedArmoryItemHandle Equip SlotID:{SlotID} ItemID:{Item.ItemCfgID}");

        for(auto& WeaponItem : SelectedWeaponItems)
        {
            WeaponItem.SetItemSelect(false);
        }
        SelectedWeaponItems.Empty();
        SelectedWeaponItems.Add(Item);

        FSlotItemInfo SlotItemInfo = EquipMgr.GetLocalSlotItemInfoBySlotID(SlotID);
        if(SlotItemInfo.ItemID != -1)
        {
            // 购物车已存在物品，先移除
            ShoppingCartMgr.RemoveItemFromCart(SlotItemInfo.ItemID, 1);

            // 卸下本地装备
            EquipMgr.UnEquipToLocalSlot(SlotID, 1);
        }

        //如果当前槽位已经装备了相同的武器，不再执行装备操作
        FSlotItemInfo NewSlotItemInfo = EquipMgr.GetAllSlotItemInfoBySlotID(SlotID);
        if(NewSlotItemInfo.ItemID != Item.ItemCfgID)
        {
            //镶嵌武器
            EquipMgr.EquipToSlot(SlotID, Item.ItemCfgID, 1);
        }

        ViewUtil::SetActive(this, false);
    }

    /** 商店物品点击 */
    UFUNCTION()
    private void OnClickedStoreItemHandle(UNeonEquipment_WeaponsList_Item Item, int32 Index)
    {
        if(!IsValid(Item))
        {
            Log("UNeonEquipment_ChooseWeapon::OnClickedStoreItemHandle Item is null");
            return;
        }

        Log(f"UNeonEquipment_ChooseWeapon::OnClickedStoreItemHandle Equip SlotID:{SlotID} ItemCfgID:{Item.ItemCfgID} ItemGoodsID:{Item.ItemGoodsID}");

                for(auto& WeaponItem : SelectedWeaponItems)
        {
            WeaponItem.SetItemSelect(false);
        }
        SelectedWeaponItems.Empty();

        if(!ShopMgr.CheckCanBuyInShop(Item.ItemGoodsID, 1, true, SlotID))
        {
            Log("商店剩余物品数量不足，无法购买武器!");
            Item.SetItemSelect(false);
            return;
        }

        SelectedWeaponItems.Add(Item);

        FSlotItemInfo SlotItemInfo = EquipMgr.GetLocalSlotItemInfoBySlotID(SlotID);
        if(SlotItemInfo.ItemID != -1)
        {
            // 购物车已存在物品，先移除
            ShoppingCartMgr.RemoveItemFromCart(SlotItemInfo.ItemID, 1);
        }

        FSlotItemInfo NewSlotItemInfo;
        NewSlotItemInfo.SlotID = SlotID;
        NewSlotItemInfo.ItemID = Item.ItemCfgID;
        NewSlotItemInfo.Count = 1;

        // 添加到购物车
        ShoppingCartMgr.AddItemToCart(Item.ItemCfgID, 1,SlotID,EItemQuantityFrom::EquipmentSlot);

        EquipMgr.UnEquipToLocalSlot(SlotID, 1);
        EquipMgr.EquipToLocalSlot(SlotID, Item.ItemCfgID, 1);

        ViewUtil::SetActive(this, false);

    }

}
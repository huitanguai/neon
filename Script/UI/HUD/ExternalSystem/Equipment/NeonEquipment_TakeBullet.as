class UNeonEquipment_TakeBullet : UUserWidget
{
    UPROPERTY(BindWidget)
    private UDynamicEntryBox ListBullet;

    private UNeonEquipmentSubsystem EquipMgr = nullptr;
    private UNeonDepotDataSubsystem DepotMgr = nullptr;
    private UNeonShoppingCartSubsystem ShipCartMgr = nullptr;
    private UNeonCombatPrePackSubsystem CombatPrePackMgr = nullptr;
    private int32 SlotID = -1;
    private TArray<FQuantityItemData> BulletDataArr;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        EquipMgr = UNeonClientSysMgr::Get().NeonEquipmentSys;
        if (!IsValid(EquipMgr))
        {
            Log("NeonEquipment_TakeBullet::Construct EquipMgr is null");
            return;
        }

        DepotMgr = UNeonClientSysMgr::Get().NeonDepotSys;
        if(!IsValid(DepotMgr))
        {
            Log("NeonEquipment_TakeBullet::Construct DepotMgr is null");
            return;
        }

        ShipCartMgr = UNeonClientSysMgr::Get().NeonShoppingCartSys;
        if(!IsValid(ShipCartMgr))
        {
            Log("NeonEquipment_TakeBullet::Construct ShipCartMgr is null");
            return;
        }

        CombatPrePackMgr = UNeonClientSysMgr::Get().NeonCombatPrePackSys;
        if(!IsValid(CombatPrePackMgr))
        {
            Log("NeonEquipment_TakeBullet::Construct CombatPrePackMgr is null");
            return;
        }

        DepotMgr.InventoryListEvent.AddUFunction(this, n"InitBulletDataArr");
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        DepotMgr.InventoryListEvent.Unbind(this, n"InitBulletDataArr");
        EquipMgr = nullptr;
        DepotMgr = nullptr;
        ShipCartMgr = nullptr;
        CombatPrePackMgr = nullptr;
    }

    void SetData(int32 InSlotID)
    {
        SlotID = InSlotID;
        InitBulletDataArr(nullptr);
        ClearListBullet();
        CreateListBullet();
    }

    UFUNCTION()
    void InitBulletDataArr(UItemContainer Container)
    {
        EItemDetailType DetailType = SlotID == EquipMgr.SmallWeaponSlotID ? EItemDetailType::Small_Weapon_Bullet : EItemDetailType::Heavy_Weapon_Bullet;
        TArray<FTableCfg_Item> ItemList = CombatPrePackMgr.GetItemConfigListByType(DetailType);

        BulletDataArr.Empty();
        for(FTableCfg_Item& Item : ItemList)
        {
            FQuantityItemData Data;
            Data.ItemCfgId = Item.ID;
            Data.ItemPrice = ShipCartMgr.GetItemPriceByID(Item.ID);
            Data.ItemName = Item.Name;
            Data.WeaponID = EquipMgr.GetLocalSlotItemInfoBySlotID(SlotID).ItemID;
            Data.CurCarryNum = EquipMgr.GetAllSlotItemCountByItemID(Item.ID);
            Data.MaxCarryNum = EquipMgr.GetMaxCarryQtyByItemID(Item.ID);
            BulletDataArr.Add(Data);
        }
    }

    /** 清除子弹 */
    private void ClearListBullet()
    {
        TArray<UUserWidget> UserWidgetArr = ListBullet.GetAllEntries();
        for(auto& Item : UserWidgetArr)
        {
            ListBullet.RemoveEntry(Item);
            ListBullet.Reset();
        } 
    }

    /** 创建子弹 */
    private void CreateListBullet()
    {
        for (auto TabData : BulletDataArr)
        {
            UUserWidget TmpItem = ListBullet.CreateEntry();
            UNeonQuantityItem Item = Cast<UNeonQuantityItem>(TmpItem);
            Item.SetData(TabData, EItemQuantityFrom::EquipmentSlot);
        }
    }
}
class UBackpackComponent : UNeonBackpackComponent
{
    TArray<FGameplayMessageListenerHandle> HandleList;
    // 所有背包，为了快速访问，使用了数组，需要背包类型枚举要规范
    TArray<UBagContainer> Bags;

    TWeakObjectPtr<UNeonProjectileBarComponent> ProjectileBarCompCache = nullptr;

    private TSet<EItemDetailType> _TargetBulletType;//子弹类型集合

    private TSet<EItemSourceType> CanUseBagTypse;

    const int32 FreeResurrectItemID = 50501102; //赠送的复活券(不带出)
    const int32 WeightLimit = 5; //个人背包与共享背包区分

    bool NeedRespawnDrop = false;

    UFUNCTION(BlueprintOverride)
    void BeginPlayInAs()
    {
        UBagContainer Container = NewObject(this, UBagContainer); // EItemSourceType.None == 0
        Bags.Add(Container);
        UBagContainer BagContainer = NewObject(this, UBagContainer); // EItemSourceType.Type_Bag == 1,
        BagContainer.BagCapacity = BagUtil::GetBagCapacity(EItemSourceType::Type_Bag);
        Bags.Add(BagContainer);
        UBagContainer WareHouseContainer = NewObject(this, UBagContainer); // EItemSourceType.Type_WareHouse = 2
        Bags.Add(WareHouseContainer);
        UBagContainer LightBulletBagContainer = NewObject(this, UBagContainer); // EItemSourceType.Type_LightBulletBag  = 3
        LightBulletBagContainer.BagCapacity = BagUtil::GetBagCapacity(EItemSourceType::Type_LightBulletBag);
        Bags.Add(LightBulletBagContainer);
        UBagContainer HeavyBulletBagContainer = NewObject(this, UBagContainer); // EItemSourceType.Type_HeavyBulletBag  = 4
        HeavyBulletBagContainer.BagCapacity = BagUtil::GetBagCapacity(EItemSourceType::Type_HeavyBulletBag);
        Bags.Add(HeavyBulletBagContainer);
        UBagContainer SharedBagContainer = NewObject(this, UBagContainer); // EItemSourceType.Type_SharedBag == 5,
        SharedBagContainer.BagCapacity = BagUtil::GetBagCapacity(EItemSourceType::Type_SharedBag);
        Bags.Add(SharedBagContainer);

        CanUseBagTypse.Add(EItemSourceType::Type_Bag);
        CanUseBagTypse.Add(EItemSourceType::Type_SharedBag);

        // //初始化遍历容器
        // int StartIndex = int(EItemSourceType::None);
        // int EndIndex = int(EItemSourceType::Type_SharedBag);
        // for(int i = StartIndex; i <= EndIndex; i++)
        // {
        //     UBagContainer NewContainer = NewObject(this, UBagContainer);
        //     NewContainer.BagCapacity = BagUtil::GetBagCapacity(EItemSourceType(i));
        //     Bags.Add(Container);
        // }
        
        //子弹
        _TargetBulletType.Add(EItemDetailType::Small_Weapon_Bullet);
		_TargetBulletType.Add(EItemDetailType::Heavy_Weapon_Bullet);

        if (GetWorld().GetNetMode() != ENetMode::NM_Client)
        {
            HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Player_OnDeathStarted,this,n"OnDeathStarted",FLyraVerbMessage()));
            HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Task_ServerEndTask,this,n"OnServerEndTask",FTaskOverMsg()));
            HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Respawn_Complete ,this,n"RespawnComplete", FLyraVerbMessage()));
            UNeonGlobalWeaponSubsystem WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get();
            if (IsValid(WeaponSubsystem))
            {
                WeaponSubsystem.OnAnyOneChangeMainHandEquipmentInstance.AddUFunction(this,  n"OnEquipmengInstanceChanged");
            }
        }
        
        if (GetWorld().GetNetMode() == ENetMode::NM_Client)
        {
            ALyraPlayerState Lps = Cast<ALyraPlayerState>(GetOwner());
            ALyraPlayerController Pc = Lps.GetLyraPlayerController();
            if(IsValid(Pc) && Pc.IsLocalController())
            {
                UNeonGlobalWeaponSubsystem WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get();
                if (IsValid(WeaponSubsystem))
                {
                    WeaponSubsystem.OnAnyOneChangeMainHandEquipmentInstance.AddUFunction(this,  n"OnEquipmengInstanceChanged");
                }                
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void EndPlayInAs(EEndPlayReason EndPlayReason)
    {
        for(UBagContainer i : Bags)
        {
            i.BagMap.Empty();
            i.BagSearchMap.Empty();
        }
        Bags.Empty();
        
        UGameplayMessageSubsystem MessageSubsystem = UGameplayMessageSubsystem::Get();
        for(auto KeyValue : HandleList)
        {
            if(IsValid(MessageSubsystem)) MessageSubsystem.UnregisterListener(KeyValue);
        }
        HandleList.Empty();

        UNeonGlobalWeaponSubsystem WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get();
        if (IsValid(WeaponSubsystem))
        {
            if(WeaponSubsystem.OnAnyOneChangeMainHandEquipmentInstance.IsBound())
            {
                WeaponSubsystem.OnAnyOneChangeMainHandEquipmentInstance.Unbind(this,  n"OnEquipmengInstanceChanged");
            }
        }
    }

    // 添加道具回调函数
    UFUNCTION(BlueprintOverride)
	void OnAddItemEntry(UBackpackItemEntry BackpackItemEntry)
    {
        if(BackpackItemEntry.GetItemID() <= 0)
        {
            return;
        }
        EItemSourceType SourceType = BackpackItemEntry.GetEntryItemSourceType();
        int32 FreeIndex = BackpackItemEntry.GetEntryItemSlotIndex();
        if(FreeIndex < 0)
        {
            FreeIndex = FindBagFreeIndex(SourceType);
            if (FreeIndex < 0)
            {
                Log(f"UBackpackComponentas.OnAddItemEntry BagType= {SourceType}  has not free SlotIndex");
                return;
            }
            BackpackItemEntry.SetEntryItemSlotIndex(FreeIndex);
        }
        
        Bags[SourceType].BagMap.Add(FreeIndex, BackpackItemEntry);
        Bags[SourceType].BagSearchMap.Add(BackpackItemEntry.GetUID(), FreeIndex);

        if(CanUseBagTypse.Contains(SourceType))
        {
            DoOnAddItemEntryToBag(BackpackItemEntry);
        }

        //if (GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
        //{
            BroadcastStackChangeMessage(BackpackItemEntry, 0, BackpackItemEntry.GetEntryStackCount());
        //}
    }

    // 物品添加到背包, 与OnRemoveItemEntryToBag()物品移除背包所对应
    void DoOnAddItemEntryToBag(UBackpackItemEntry BackpackItemEntry)
    {
        if (GetWorld().GetNetMode() < ENetMode::NM_Client)
        {
           
            DoServerOnAddItemEntryToBag(BackpackItemEntry);
        }
        else if (GetWorld().GetNetMode() == ENetMode::NM_Client)
        {
            DoClientOnAddItemEntryToBag(BackpackItemEntry);
        }

        EItemType ItemType = BackpackItemEntry.GetItemType();
        EItemDetailType ItemDetailType = BackpackItemEntry.GetItemDetailType();
        
        if (ItemDetailType == EItemDetailType::Basic_CureHp)
        {
            // 药品添加到快捷栏的处理函数
            OnAddCureHpItem(BackpackItemEntry);
        }

        if (ItemDetailType==EItemDetailType::Tactics_Supply && ItemIDMatchPrefix(BackpackItemEntry.GetItemID(), 50502))
        {
            // 战术道具添加到快捷栏逻辑, 仅针对大招充能器, 复用药品的逻辑
            OnAddCureHpItem(BackpackItemEntry);
        }

        if (ItemDetailType == EItemDetailType::Throwable_Weapon)
        {
            // 添加投掷物到物品快捷栏
            AddGrenadeToProjectileBar(BackpackItemEntry);
        }
    }

    // 物品从背包移除
    void OnRemoveItemEntryToBag(UBackpackItemEntry BackpackItemEntry)
    {
        if (GetWorld().GetNetMode() < ENetMode::NM_Client)
        {
            DoServerOnRemoveItemEntryToBag(BackpackItemEntry);
        }

        EItemType ItemType = BackpackItemEntry.GetItemType();
        EItemDetailType ItemDetailType = BackpackItemEntry.GetItemDetailType();

        if (ItemDetailType == EItemDetailType::Basic_CureHp)
        {
            // 药品移除逻辑
            OnRemoveCureHpItem(BackpackItemEntry);
        }

        if (ItemDetailType==EItemDetailType::Tactics_Supply && ItemIDMatchPrefix(BackpackItemEntry.GetItemID(), 50502))
        {
            // 战术道具移除逻辑, 仅针对大招充能器
            OnRemoveCureHpItem(BackpackItemEntry);
        }

        if (ItemDetailType == EItemDetailType::Throwable_Weapon)
        {
            // 投掷物移除逻辑
            RemoveGrenadeToProjectileBar(BackpackItemEntry);
        }
    }

    void DoServerOnAddItemEntryToBag(UBackpackItemEntry BackpackItemEntry)
    {
        // EItemDetailType ItemDetailType = BackpackItemEntry.GetItemDetailType();
    }

    void DoClientOnAddItemEntryToBag(UBackpackItemEntry BackpackItemEntry)
    {
        // EItemDetailType ItemDetailType = BackpackItemEntry.GetItemDetailType();    
    }
    
    // 移除道具回调
    UFUNCTION(BlueprintOverride)
	void OnRemoveItemEntry(EItemSourceType SourceType, int32 ItemUID)
    {
        OnRemoveItemEntryFromBag(Bags[SourceType].BagMap, Bags[SourceType].BagSearchMap,SourceType, ItemUID);
    }

    // 道具堆叠数量改变回调
    UFUNCTION(BlueprintOverride)
	void OnChangeStackCount(EItemSourceType SourceType, int32 ItemUID, int32 Detal)
    {
        OnChangeStackCountFromBag(SourceType, ItemUID, Detal);
    }

    // 道具位置改变回调
    UFUNCTION(BlueprintOverride)
	void OnChangeSlotIndex(int32 ItemUID, int32 OldSlotIndex, int32 NewSlotIndex, EItemSourceType OldItemSourceType, EItemSourceType NewItemSourceType)
    {   
        // Print(f"xuyongqi UBackpackComponent OnChangeSlotIndex ItemUID:{ItemUID} OldSlotIndex:{OldSlotIndex} NewSlotIndex:{NewSlotIndex} OldItemSourceType : {OldItemSourceType} NewItemSourceType: {NewItemSourceType}");
        if(OldItemSourceType == NewItemSourceType && OldSlotIndex == NewSlotIndex)
        {
            return;
        }
        if(!Bags[OldItemSourceType].BagSearchMap.Contains(ItemUID))
        {
            Log(f"UBackpackComponentas.OnChangeSlotIndex BagType= {OldItemSourceType}  CurBagSearchMap Invalid ItemUID = {ItemUID}");
            return;
        }
        int32 oldIndex = Bags[OldItemSourceType].BagSearchMap[ItemUID];
        if(!Bags[OldItemSourceType].BagMap.Contains(oldIndex))
        {
            Log(f"UBackpackComponentas.OnChangeSlotIndex BagType= {OldItemSourceType}  BagMap Invalid ItemUID = {ItemUID}");
            return;
        }
        UBackpackItemEntry ItemEntry  = Bags[OldItemSourceType].BagMap[oldIndex];
        if(!Bags[NewItemSourceType].BagMap.Contains(NewSlotIndex))
        {
            Bags[OldItemSourceType].BagSearchMap.Remove(ItemUID);
            Bags[OldItemSourceType].BagMap.Remove(oldIndex);
            if (GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
            {
                 BroadcastPosChangeMessage(ItemEntry, ItemEntry.GetEntryStackCount(), 0, oldIndex, OldItemSourceType);
            }
        }
        else
        {
            UBackpackItemEntry PreItemEntry  = Bags[NewItemSourceType].BagMap[NewSlotIndex];
            if(PreItemEntry.GetUID() == ItemUID) return;
            Bags[OldItemSourceType].BagMap.Add(oldIndex, PreItemEntry);
            Bags[OldItemSourceType].BagSearchMap.Add(PreItemEntry.GetUID(), oldIndex);
            if (GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
            {
                BroadcastPosChangeMessage(PreItemEntry, 0, PreItemEntry.GetEntryStackCount(), oldIndex, OldItemSourceType);
            }
        }
        Bags[NewItemSourceType].BagMap.Add(NewSlotIndex, ItemEntry);
        Bags[NewItemSourceType].BagSearchMap.Add(ItemUID, NewSlotIndex);
        if (GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
        {
            BroadcastPosChangeMessage(ItemEntry, 0, ItemEntry.GetEntryStackCount(), NewSlotIndex, NewItemSourceType);
        }
    }   


    // 获得背包所有道具列表
    UFUNCTION()
    TArray<UBackpackItemEntry> GetBagItemEntryList(EItemSourceType SourceType = EItemSourceType::Type_Bag)
    {
        TArray<UBackpackItemEntry> BagItemEntryList;
        Bags[SourceType].BagMap.GetValues(BagItemEntryList);
        return BagItemEntryList;
    }

    //通过背包类型获取道具列表
    void GetBagItemListBySourceType(EItemSourceType SourceType, TArray<UBackpackItemEntry>& OutList)
    {
        if (!Bags.IsValidIndex(SourceType))
        {
            return;            
        }

        for (TMapIterator<int32,UBackpackItemEntry> KV : Bags[SourceType].BagMap)
        {
            UBackpackItemEntry& ItemEntry = KV.GetValue();
            OutList.Add(ItemEntry);
        }
    }

    bool GetBackpackItemEntryByUID(int32 ItemUID, UBackpackItemEntry &OutItemEntry)
    {
        int32 SlotIndex = -1;
        EItemSourceType SourceType = EItemSourceType::None;
        if(!GetItemSourceTypeAndSlotIndexByItemUID(ItemUID, SourceType, SlotIndex))
        {
            Log(f"UBackpackComponentas.GetBackpackItemEntryByUID cant find!!! ItemUID = {ItemUID}");
            return false;
        }
        if(!Bags[SourceType].BagMap.Contains(SlotIndex))
        {
            Log(f"UBackpackComponentas.GetBackpackItemEntryByUID BagType= {SourceType}  BagMap Invalid SearchIndex = {SlotIndex}");
            return false;
        }
        OutItemEntry = Bags[SourceType].BagMap[SlotIndex];
        return true;
    }

    // 通过类型获得道具列表
    void GetBagItemEntryListByType(EItemSourceType SourceType, EItemDetailType DetailType, TArray<UBackpackItemEntry>& OutList)
    {
        if (!Bags.IsValidIndex(SourceType))
        {
            return;            
        }

        for (TMapIterator<int32,UBackpackItemEntry> i : Bags[SourceType].BagMap)
        {
            UBackpackItemEntry& ItemEntry = i.GetValue();
            EItemDetailType ItemDetailType = ItemEntry.GetItemDetailType();
            if (ItemDetailType == DetailType)
            {
                OutList.Add(ItemEntry);
            }
        }
    }

    // 通过类型获得道具列表, 仅过滤指定号段的物品
    void GetBagItemEntryListByTypeWithFilter(EItemSourceType SourceType, EItemDetailType DetailType, int32 PrefixID, TArray<UBackpackItemEntry>& OutList)
    {
        if (!Bags.IsValidIndex(SourceType))
        {
            return;
        } 

        for (TMapIterator<int32,UBackpackItemEntry> i : Bags[SourceType].BagMap)
        {
            UBackpackItemEntry& ItemEntry = i.GetValue();
            EItemDetailType ItemDetailType = ItemEntry.GetItemDetailType();
            
            // 需满足特定前缀的物品才能被添加到输出列表
            if ((ItemDetailType==DetailType) && ItemIDMatchPrefix(ItemEntry.GetItemID(), PrefixID))
            {
                OutList.Add(ItemEntry);
            }
        }
    }

    // 物品ID前缀匹配
    bool ItemIDMatchPrefix(int32 InItemID, int32 PrefixID)
    {
        // ItemID
        FString ItemIDStr = f"{InItemID}";
        // 前缀ID
        FString PrefixStr = f"{PrefixID}";

        return ItemIDStr.StartsWith(PrefixStr);
    }

     void BroadcastStackChangeMessage(UBackpackItemEntry BackpackItemEntry, int32 OldCount, int32 NewCount)
     {
        FBackpackItemChangeMessage ItemChangeMessage;
        ItemChangeMessage.BackpackComponent = this;
        ItemChangeMessage.UID = BackpackItemEntry.GetUID();
        ItemChangeMessage.ItemID = BackpackItemEntry.GetItemID();
        ItemChangeMessage.Delta = NewCount - OldCount;
        ItemChangeMessage.NewCount = NewCount;
        ItemChangeMessage.SlotIndex = BackpackItemEntry.GetEntryItemSlotIndex();
        ItemChangeMessage.ItemSourceType  = BackpackItemEntry.GetEntryItemSourceType();
        ItemChangeMessage.CurChangeReason = BackpackItemEntry.GetEntryInventoryChangeReason();
        // Print("xuyongqi StackChange ItemID "+ItemChangeMessage.ItemID+" UID "+ItemChangeMessage.UID+" SlotIndex "+ItemChangeMessage.SlotIndex+" OldCount "+OldCount+" NewCount "+NewCount+" ItemSourceType "+ ItemChangeMessage.ItemSourceType);
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::MessageTag_Backpack_ItemChanged, ItemChangeMessage);
     }

     void BroadcastPosChangeMessage(UBackpackItemEntry BackpackItemEntry, int32 OldCount, int32 NewCount,  int32 SlotIndex, EItemSourceType ItemSourceType)
     {
        FBackpackItemChangeMessage ItemChangeMessage;
        ItemChangeMessage.BackpackComponent = this;
        ItemChangeMessage.UID = BackpackItemEntry.GetUID();
        ItemChangeMessage.ItemID = BackpackItemEntry.GetItemID();
        ItemChangeMessage.Delta = NewCount - OldCount;
        ItemChangeMessage.NewCount = NewCount;
        ItemChangeMessage.SlotIndex = SlotIndex;
        ItemChangeMessage.ItemSourceType  = ItemSourceType;
        ItemChangeMessage.CurChangeReason = EInventoryChangeReason::None;
        // Print("xuyongqi PosChange ItemID "+ItemChangeMessage.ItemID+" UID "+ItemChangeMessage.UID+" SlotIndex "+ItemChangeMessage.SlotIndex+" OldCount "+OldCount+" NewCount "+NewCount+" ItemSourceType "+ItemSourceType);
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::MessageTag_Backpack_ItemChanged, ItemChangeMessage);
     }

    // 第一版简单遍历，等后面优化效率
    int32 FindBagFreeIndex( EItemSourceType SourceType )
    {
        int32 FreeIndex = -1;
        FreeIndex = FindBagFreeIndexBySourceType(Bags[SourceType].BagMap, Bags[SourceType].BagCapacity);

        return FreeIndex;
    }

     int32 FindBagFreeIndexBySourceType( TMap<int32, UBackpackItemEntry> &CurBagMap, int32 Capacity)
     {
        int32 FreeIndex = -1;
        for(int32 i = 0; i < Capacity; i++)
        {
            if(CurBagMap.Contains(i)) continue;
            FreeIndex = i;
            break;
        }
        return FreeIndex;
     }

    //背包移除道具
    void OnRemoveItemEntryFromBag(TMap<int32, UBackpackItemEntry> &CurBagMap , TMap<int32, int32> &CurBagSearchMap, EItemSourceType ItemSourceType, int32 ItemUID)
    {
        if(!CurBagSearchMap.Contains(ItemUID))
        {
            Log(f"UBackpackComponentas.OnRemoveItemEntryFromBag BagType= {ItemSourceType}  CurBagSearchMap Invalid ItemUID = {ItemUID}");
            return;
        }
        
        if(!CurBagMap.Contains(CurBagSearchMap[ItemUID]))
        {
            Log(f"UBackpackComponentas.OnRemoveItemEntryFromBag BagType= {ItemSourceType}  Invalid ItemUID = {ItemUID}");
            return;
        }
        UBackpackItemEntry ItemEntry  = CurBagMap[CurBagSearchMap[ItemUID]];
        if (EInventoryChangeReason::ThrowAway == ItemEntry.GetEntryInventoryChangeReason() && ENetMode::NM_DedicatedServer == GetWorld().GetNetMode())
        {
           Client_OnThrowAwayRemoveItem(ItemEntry.GetItemID(), ItemEntry.GetEntryStackCount());
        }

    
        EItemSourceType SourceType = ItemEntry.GetEntryItemSourceType();
        if(CanUseBagTypse.Contains(SourceType)) 
        {
            OnRemoveItemEntryToBag(ItemEntry);
        }

        int32 Removeindex = CurBagSearchMap[ItemUID];
        CurBagMap.Remove(CurBagSearchMap[ItemUID]);
        CurBagSearchMap.Remove(ItemUID);
        if (GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
        {
            ItemEntry.SetEntryItemSlotIndex(Removeindex);
            BroadcastStackChangeMessage(ItemEntry, ItemEntry.GetEntryStackCount(), 0);
        }
    }

    void DoServerOnRemoveItemEntryToBag(UBackpackItemEntry BackpackItemEntry)
    {
        EItemDetailType ItemDetailType = BackpackItemEntry.GetItemDetailType();

    }


    void OnChangeStackCountFromBag(EItemSourceType SourceType, int32 ItemUID, int32 Detal)
    {
        if(!Bags[SourceType].BagSearchMap.Contains(ItemUID))
        {
            Log(f"UBackpackComponentas.OnChangeStackCountFromBag ItemSourceType = {SourceType} BagSearchMap Invalid ItemUID = {ItemUID}");
            return;
        }
        
        if(!Bags[SourceType].BagMap.Contains(Bags[SourceType].BagSearchMap[ItemUID]))
        {
            Log(f"UBackpackComponentas.OnChangeStackCountFromBag ItemSourceType = {SourceType}  BagMap Invalid ItemUID = {ItemUID}");
            return;
        }

        //if (GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
        //{
            UBackpackItemEntry &ItemEntry  = Bags[SourceType].BagMap[Bags[SourceType].BagSearchMap[ItemUID]];
            BroadcastStackChangeMessage(ItemEntry, ItemEntry.GetEntryStackCount() - Detal, ItemEntry.GetEntryStackCount());
        //}
    }


    UFUNCTION(Client)
	void Client_OnThrowAwayRemoveItem(int32 ItemID, int32 Amount)
	{
        FBackpackItemChangeMessage ItemChangeMessage;
        ItemChangeMessage.BackpackComponent = this;
        ItemChangeMessage.ItemID = ItemID;
        ItemChangeMessage.Delta = Amount;
        ItemChangeMessage.NewCount = 0;
        ItemChangeMessage.CurChangeReason = EInventoryChangeReason::ThrowAway;
        
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::MessageTag_Backpack_ItemChanged, ItemChangeMessage);
	}


//-----------------------整理---------------------------

    // 一键自动整理指定背包所有道具（处理完后通过fastArray属性同步去更新背包客户端表现）
    void AutoOrganizeBag(EItemSourceType ItemSourceType)
    {
        Server_DoAutoOrganizeBag(ItemSourceType);
    }

    // 服务器键自动整理指定背包所有道具
    UFUNCTION(Server)
    void Server_DoAutoOrganizeBag(EItemSourceType ItemSourceType)
    {   
        DobagItemsStack(ItemSourceType, Bags[ItemSourceType].BagMap, Bags[ItemSourceType].BagSearchMap);
        SortBag(ItemSourceType);
        
    }

    //处理背包道具堆叠
    void DobagItemsStack(EItemSourceType ItemSourceType, TMap<int32, UBackpackItemEntry> &CurBagMap , TMap<int32, int32> &CurBagSearchMap)
    {
        TArray<int32> RemoveList;
        TMap<int32, int32> StackRecord;
        TMap<int32, int32> UIDRecord;
        for(TMapIterator<int32,UBackpackItemEntry> i: CurBagMap)
        {
            if(!i.GetValue().GetEntryItemInstance().GetItemIsStackAble())
            {
                continue;
            }
            int32 StackLimit = i.GetValue().GetEntryItemInstance().GetItemStackLimit();
            int32 StackCount = i.GetValue().GetEntryStackCount();
            int32 freeStack = StackLimit - StackCount;
            if(freeStack <= 0)
            {
                continue;
            }
            int32 ItemID = i.GetValue().GetItemID();
            int32 UID = i.GetValue().GetUID();
            if(!StackRecord.Contains(ItemID))
            {
                StackRecord.Add(ItemID, freeStack);
                UIDRecord.Add(ItemID, UID);
                continue;
            }

            int32 RemainStack = StackRecord[ItemID] - StackCount;
            if(RemainStack >= 0)
            {
                RemoveList.Add(UID);
                AddItemEntryStackCount(UIDRecord[ItemID], StackCount);
                StackRecord[ItemID] = RemainStack;
            }
            else
            {
                AddItemEntryStackCount(UIDRecord[ItemID], StackRecord[ItemID]);
                StackRecord[ItemID] = -RemainStack;
                UIDRecord[ItemID] = UID;
            }

        }

        for(int i : RemoveList)
        {
            RemoveItemEntry(i);
        }
    }


    // 背包排序
   void SortBag(EItemSourceType ItemSourceType)
    {
        
        SortBagByType(ItemSourceType, Bags[ItemSourceType].BagMap, Bags[ItemSourceType].BagSearchMap);
    }

   // 通过类型排序背包
   void SortBagByType(EItemSourceType ItemSourceType, TMap<int32, UBackpackItemEntry> &CurBagMap , TMap<int32, int32> &CurBagSearchMap)
    {
        TArray<UBackpackItemEntry> BagItemEntryList;
        CurBagMap.GetValues(BagItemEntryList);
        SortBagItemEntryList(BagItemEntryList);
        for(int32 i = 0; i < BagItemEntryList.Num(); ++i)
        {
            SetItemEntrySlotIndex(BagItemEntryList[i].GetUID(), i, ItemSourceType);
        }
    }

    // 背包排序
   void SortBagItemEntryList( TArray<UBackpackItemEntry> & ItemEntryList)
    {
        //数量较小时，使用选择排序
        if(ItemEntryList.Num() < 26)
        {
            BagItemselectSort(ItemEntryList);
            return;
        }
        
        BagItemHeapSort(ItemEntryList);
    }

    //堆排序
    void BagItemHeapSort(TArray<UBackpackItemEntry> & ItemEntryList)
    {   
        int32 size = ItemEntryList.Num();
        //建最小堆,从后往前效率会更高，先从最后一个节点的父节点开始
        for(int32 i = Math::IntegerDivisionTrunc((size - 1),2); i >= 0; --i)
        {
            BagItemHeapify(ItemEntryList, size, i);
        }

        // 把最小价值的放最后
        for(int32 i = size - 1; i > 0; --i)
        {
            ItemEntryList.Swap( i, 0);
            BagItemHeapify(ItemEntryList, i, 0);
        }
    }

    // 堆调整
    void BagItemHeapify(TArray<UBackpackItemEntry> & ItemEntryList, int32 Size, int32 Index)
    {
        int32 CIndex = Index;
        int32 LIndex = 2 * Index + 1;
        int32 RIndex = 2 * Index + 2;
        
        // 从Index节点（包含）的左右子堆上找出最大的节点
        if(LIndex <  Size && ItemEntryList[LIndex].GetEntryItemSellPrice() < ItemEntryList[CIndex].GetEntryItemSellPrice())
        {
            CIndex = LIndex;
        }

        if(RIndex <  Size && ItemEntryList[RIndex].GetEntryItemSellPrice() < ItemEntryList[CIndex].GetEntryItemSellPrice())
        {
            CIndex = RIndex;
        }

        if( CIndex != Index)
        {
            ItemEntryList.Swap(CIndex, Index);
            BagItemHeapify(ItemEntryList, Size, CIndex);
        }

    }

    //选择排序
    void BagItemselectSort(TArray<UBackpackItemEntry> & ItemEntryList)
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


//-----------------------管理---------------------------

    UFUNCTION(BlueprintOverride)
    void AddItemEntryByIDInAs(int32 ItemID, int32 Amount, EInventoryChangeReason Reason, EItemSourceType ItemSourceType, int64 funcIndex)
    {
        EItemSourceType CurItemSourceType = GetCorrectionItemSourceType(ItemID, ItemSourceType);

        /* //自动替换掉价值的做法，暂时不用
        if(Bags[CurItemSourceType].BagCapacity == Bags[CurItemSourceType].BagMap.Num())
        {   
            
            ReplaceItemToBag(ItemID, Amount, Reason, CurItemSourceType);
            return;
        }
        */

        if(!IsCanPutInBackpack(ItemID, CurItemSourceType))
        {
            return;
        }

        int32 RemainAmount = DoCheckhasCanStackItemInBag(ItemID, Amount, Reason, CurItemSourceType);
        if( RemainAmount <= 0)
        {
            RemoveAddItemEntryFunc(funcIndex);
            return;
        }
        int32 FreeIndex = FindBagFreeIndex(CurItemSourceType);
        AddItemToInventoryByID(ItemID, RemainAmount, FreeIndex, Reason, CurItemSourceType, funcIndex);
    }
    
    //替换一个道具出来
    void ReplaceItemToBag(int32 ItemID, int32 Amount, EInventoryChangeReason Reason,  EItemSourceType ItemSourceType)
    {
        int32 ReplaceIndex = -1;
        int32 ReplaceUID = -1;
        FTableCfg_Item ItemCfg = FTableCfg_Item();
        Neon::GetFItemConfigByItemID( ItemID, ItemCfg);
        int32 CurPrice = ItemCfg.sells * Amount;
        for(TMapIterator<int32,UBackpackItemEntry> i : Bags[ItemSourceType].BagMap)
        {

            int32 SellPrice =  i.GetValue().GetEntryItemSellPrice();
            if(CurPrice > SellPrice)
            {
                ReplaceIndex = i.GetKey();
                CurPrice = SellPrice;
                ReplaceUID = i.GetValue().GetUID();
            }
        }
        ThrowAwayItem(ReplaceUID, ItemSourceType);
        AddItemToInventoryByID(ItemID, Amount, ReplaceIndex, Reason, ItemSourceType);
    }
    
    //是否有可堆叠的处理
    int32 DoCheckhasCanStackItemInBag(int32 ItemID, int32 Amount, EInventoryChangeReason Reason, EItemSourceType ItemSourceType)
    {
        int32 HaveIndex = -1;
        int32 RemainAmount = Amount;
        for(TMapIterator<int32,UBackpackItemEntry> i :Bags[ItemSourceType].BagMap)
        {   
            UBackpackItemEntry ItemEntry = i.GetValue();
            if(ItemEntry.GetItemID() != ItemID )
            {
                continue;
            }
            int32 CurStack = ItemEntry.GetEntryStackCount();
            int32 StackLimit = ItemEntry.GetEntryItemInstance().GetItemStackLimit();
            int32 freeStack = StackLimit - CurStack;
            if(StackLimit <= 0)
            {
                AddItemEntryStackCount(ItemEntry.GetUID(), Amount, Reason);
                return 0;
            }
            if( freeStack <= 0 )
            {
                continue;
            }
            if(freeStack >= RemainAmount)
            {
                AddItemEntryStackCount(ItemEntry.GetUID(), RemainAmount, Reason);
                return 0;
            }
            AddItemEntryStackCount(ItemEntry.GetUID(), freeStack, Reason);
            RemainAmount -= freeStack;
        }

        return RemainAmount;
    }


    // 通知服务器键给背包添加物品
    UFUNCTION(Server)
    void Server_AddItemEntryByID(int32 ItemID, int32 Amount, EInventoryChangeReason Reason, EItemSourceType ItemSourceType)
    {   
        AddItemEntryByID(ItemID, Amount, Reason, ItemSourceType);
        
    }


    bool HasItemInSlotIndex(int32 ItemID, int32 PosIndex, EItemSourceType ItemSourceType)
    {
        if(!Bags.IsValidIndex(int32(ItemSourceType)))
        {
            return false;
        }

        if(Bags[ItemSourceType].BagMap.Contains(PosIndex))
        {
            return true;
        }
        
        return false;
    }

    UFUNCTION(BlueprintOverride)
    EItemSourceType GetCorrItemSourceTypeAs(int32 ItemID, EItemSourceType InItemSourceType)
    {
        return GetCorrectionItemSourceType(ItemID, InItemSourceType);
    }

    EItemSourceType GetCorrectionItemSourceType(int32 ItemID, EItemSourceType InItemSourceType)
    {
        FTableCfg_Item ItemCfg = FTableCfg_Item();
        Neon::GetFItemConfigByItemID( ItemID, ItemCfg);
        if(ItemCfg.DetailType == EItemDetailType::Small_Weapon_Bullet)
        {
            return EItemSourceType::Type_LightBulletBag;
        }
        else if(ItemCfg.DetailType == EItemDetailType::Heavy_Weapon_Bullet)
        {
            return EItemSourceType::Type_HeavyBulletBag;
        }
        else if(EItemSourceType::Type_Bag == InItemSourceType)
        {
            TSet<EItemDetailType> PersonItemTypeLimit = BagUtil::GetPersonBagItemTypeLimit();
            if(!PersonItemTypeLimit.Contains(ItemCfg.DetailType))
            {
                return EItemSourceType::Type_SharedBag;
            }
            else if(!IsCanPutInBackpack(ItemID, EItemSourceType::Type_Bag))
            {
                return EItemSourceType::Type_SharedBag;
            }
        }
        return InItemSourceType;
    }


    UFUNCTION(BlueprintOverride)
	bool CheckCanPutinAS(int32 ItemID, int32 Amount, EItemSourceType SourceType)
    {
        return IsCanPutInBackpack(ItemID, SourceType);
    }

    bool IsCanPutInBackpack(int32 Itemid, EItemSourceType ItemSourceType)
    {

        if(Bags[ItemSourceType].BagMap.Num() < Bags[ItemSourceType].BagCapacity)
        {
            return true;
        }

        for(TMapIterator<int32,UBackpackItemEntry> i :Bags[ItemSourceType].BagMap)
        {   
            UBackpackItemEntry ItemEntry = i.GetValue();
            if(ItemEntry.GetItemID() != Itemid )
            {
                continue;
            }
            int32 CurStack = ItemEntry.GetEntryStackCount();
            int32 StackLimit = ItemEntry.GetItemStackLimit();
            if(CurStack < StackLimit)
            {
                return true;
            }
        }
        return false;
    }


//-----------------------拖拽---------------------------

    // 移动道具位置(单次非批量的操作)
    void RequestMoveItemPos(int32 ItemUID,  EItemSourceType OldItemSourceType, int32 OldSlotIndex, EItemSourceType NewItemSourceType, int32 NewSlotIndex)
    {
        if(GetWorld().GetNetMode() == ENetMode::NM_Client)
        {
            Server_RequestMoveItemPos(ItemUID, OldItemSourceType, OldSlotIndex, NewItemSourceType, NewSlotIndex);
        }
         DoRequestMoveItemPos(ItemUID, OldItemSourceType, OldSlotIndex, NewItemSourceType, NewSlotIndex);
    }


    // 服务器移动位置
    UFUNCTION(Server)
	void Server_RequestMoveItemPos(int32 ItemUID,  EItemSourceType OldItemSourceType, int32 OldSlotIndex, EItemSourceType NewItemSourceType, int32 NewSlotIndex)
	{   
        if(Bags.IsValidIndex(OldItemSourceType) && Bags[OldItemSourceType].BagMap.Contains(OldSlotIndex))
        {
            int32 CurSlotItemUID = Bags[OldItemSourceType].BagMap[OldSlotIndex].GetUID();
            // Print("xuyongqi  Server_RequestMoveItemPos  CurSlotItemUID "+CurSlotItemUID);
            if(ItemUID!= CurSlotItemUID) return;
        }
        else
        {
            return;
        }

        if(!CheckCanMoveItemPos(ItemUID, OldItemSourceType, OldSlotIndex, NewItemSourceType, NewSlotIndex))
        {
            return;
        }

        // Print("xuyongqi Server_RequestMoveItemPos ItemUID "+ItemUID+" OldItemSourceType "+OldItemSourceType+" OldSlotIndex "+OldSlotIndex+" NewItemSourceType "+NewItemSourceType+" NewSlotIndex "+NewSlotIndex);
        UBackpackItemEntry ReplaceItemEntry = nullptr;
        if(Bags.IsValidIndex(NewItemSourceType) && Bags[NewItemSourceType].BagMap.Contains(NewSlotIndex))
        {
             ReplaceItemEntry = Bags[NewItemSourceType].BagMap[NewSlotIndex];
            //  int32 ReplaceItemItemUID = ReplaceItemEntry.GetUID();
            //  Print("xuyongqi Server_RequestMoveItemPos ReplaceItemItemUID "+ReplaceItemItemUID);
        }
        SetItemEntrySlotIndex(ItemUID, NewSlotIndex, NewItemSourceType);
        if(nullptr != ReplaceItemEntry)
        {
            SetItemEntrySlotIndex(ReplaceItemEntry.GetUID(), OldSlotIndex, OldItemSourceType);
        }
        
        
        /*
        DoRequestMoveItemPos(ItemUID, OldItemSourceType, OldSlotIndex, NewItemSourceType, NewSlotIndex);

        if(GetWorld().GetNetMode() == ENetMode::NM_DedicatedServer)
        {
            Client_RequestMoveItemPos(ItemUID, OldItemSourceType, OldSlotIndex, NewItemSourceType, NewSlotIndex);
        }
        */
	}

    bool CheckCanMoveItemPos(int32 ItemUID,  EItemSourceType OldItemSourceType, int32 OldSlotIndex, EItemSourceType NewItemSourceType, int32 NewSlotIndex)
    {
        EItemSourceType ReplaceCorItemSourceType = OldItemSourceType;
        if(Bags.IsValidIndex(NewItemSourceType) && Bags[NewItemSourceType].BagMap.Contains(NewSlotIndex))
        {
            int32 ReplaceItemID = Bags[NewItemSourceType].BagMap[NewSlotIndex].GetItemID();
            ReplaceCorItemSourceType = GetCorrectionItemSourceType(ReplaceItemID, OldItemSourceType);
        }

        if(ReplaceCorItemSourceType != OldItemSourceType)
        {
            return false;
        }

        EItemSourceType MoveCorItemSourceType = NewItemSourceType;
        if(Bags.IsValidIndex(OldItemSourceType) && Bags[OldItemSourceType].BagMap.Contains(OldSlotIndex))
        {
            int32 ReplaceItemID = Bags[OldItemSourceType].BagMap[OldSlotIndex].GetItemID();
            ReplaceCorItemSourceType = GetCorrectionItemSourceType(ReplaceItemID, NewItemSourceType);
        }

        if(MoveCorItemSourceType != NewItemSourceType)
        {
            return false;
        }
        return true;
    }

    UFUNCTION(Client)
	void Client_RequestMoveItemPos(int32 ItemUID,  EItemSourceType OldItemSourceType, int32 OldSlotIndex, EItemSourceType NewItemSourceType, int32 NewSlotIndex)
	{   
       DoRequestMoveItemPos(ItemUID, OldItemSourceType, OldSlotIndex, NewItemSourceType, NewSlotIndex);
	}

    void DoRequestMoveItemPos(int32 ItemUID,  EItemSourceType OldItemSourceType, int32 OldSlotIndex, EItemSourceType NewItemSourceType, int32 NewSlotIndex)
    {
        bool IsSwap = false;
        UBackpackItemEntry HasItemEntry;
        IsSwap = CheckMoveItemPos(Bags[NewItemSourceType].BagMap, Bags[NewItemSourceType].BagSearchMap, ItemUID, NewItemSourceType, NewSlotIndex, HasItemEntry);
        
        UBackpackItemEntry ItemEntry;

        MoveItemOutPos(Bags[OldItemSourceType].BagMap, Bags[OldItemSourceType].BagSearchMap, ItemUID, OldItemSourceType, OldSlotIndex, ItemEntry, IsSwap, HasItemEntry);

        MoveItemInPos(Bags[NewItemSourceType].BagMap, Bags[NewItemSourceType].BagSearchMap, ItemUID, NewItemSourceType, NewSlotIndex, ItemEntry);
    }


    void MoveItemOutPos(TMap<int32, UBackpackItemEntry> &CurBagMap , TMap<int32, int32> &CurBagSearchMap, int32 ItemUID,  EItemSourceType ItemSourceType, int32 SlotIndex, UBackpackItemEntry & OutItemEntry, bool IsSwap, UBackpackItemEntry SwapItemEntry)
    {
        if(!CurBagSearchMap.Contains(ItemUID))
        {
            Log(f"UBackpackComponentas.MoveItemOutPos ItemSourceType = {ItemSourceType} BagSearchMap Invalid ItemUID = {ItemUID}");
            return;
        }
        
        if(!CurBagMap.Contains(CurBagSearchMap[ItemUID]))
        {
            Log(f"UBackpackComponentas.MoveItemOutPos ItemSourceType = {ItemSourceType} BagMap Invalid ItemUID = {ItemUID}");
            return;
        }
        OutItemEntry  = CurBagMap[CurBagSearchMap[ItemUID]];
        CurBagMap.Remove(SlotIndex);
        CurBagSearchMap.Remove(ItemUID);
        if(IsSwap)
        {
            
            SwapItemEntry.SetEntryItemSourceType(ItemSourceType);
            SwapItemEntry.SetEntryItemSlotIndex(SlotIndex);
            CurBagMap.Add(SlotIndex, SwapItemEntry);
            CurBagSearchMap.Add(SwapItemEntry.GetUID(), SlotIndex);
        }

        if (GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
        {
            if(!IsSwap)
            {
                BroadcastStackChangeMessage(OutItemEntry, OutItemEntry.GetEntryStackCount(), 0);
            }
            else
            {
                BroadcastStackChangeMessage(SwapItemEntry, 0, SwapItemEntry.GetEntryStackCount());
            }
        }
    }
    
    bool CheckMoveItemPos(TMap<int32, UBackpackItemEntry> &CurBagMap , TMap<int32, int32> &CurBagSearchMap,int32 ItemUID,  EItemSourceType ItemSourceType, int32 SlotIndex, UBackpackItemEntry & OutItemEntry)
    {
        if(!CurBagMap.Contains(SlotIndex))
        {
            return false;
        }
        OutItemEntry = CurBagMap[SlotIndex];
        return true;
    }

    void MoveItemInPos(TMap<int32, UBackpackItemEntry> &CurBagMap , TMap<int32, int32> &CurBagSearchMap,int32 ItemUID,  EItemSourceType ItemSourceType, int32 SlotIndex, UBackpackItemEntry &InItemEntry)
    {
        InItemEntry.SetEntryItemSourceType(ItemSourceType);
        InItemEntry.SetEntryItemSlotIndex(SlotIndex);
        CurBagMap.Add(SlotIndex, InItemEntry);
        CurBagSearchMap.Add(InItemEntry.GetUID(), SlotIndex);

        if (GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
        {
            BroadcastStackChangeMessage(InItemEntry, 0, InItemEntry.GetEntryStackCount());
        } 
    }
//----------------------移除----------------------------
  
//-----------------------丢弃---------------------------

    // 丢弃道具
    void ThrowAwayItem(int32 ItemUID,  EItemSourceType ItemSourceType)
    {
        Server_DoThrowAwayItem(ItemUID, ItemSourceType);
        PlayThrowAwayAudio(ItemUID, ItemSourceType);
    }


    // 服务器丢弃道具
    UFUNCTION(Server)
    void Server_DoThrowAwayItem(int32 ItemUID, EItemSourceType ItemSourceType)
    {   
        if(!Bags.IsValidIndex(ItemSourceType))
        {
            Log(f"UBackpackComponentas.Server_DoThrowAwayItem Bags Invalid ItemSourceType = {ItemSourceType}");
            return;
        }

        if(!Bags[ItemSourceType].BagSearchMap.Contains(ItemUID))
        {
            Log(f"UBackpackComponentas.Server_DoThrowAwayItem ItemSourceType = {ItemSourceType} BagSearchMap Invalid ItemUID = {ItemUID}");
            return;
        }

        UBackpackItemEntry ItemEntry =Bags[ItemSourceType].BagMap[Bags[ItemSourceType].BagSearchMap[ItemUID]];
        int32 ItemID = ItemEntry.GetItemID();
        int32 StackCount = ItemEntry.GetEntryStackCount();
        CreateItemInteract(ItemID, StackCount, ItemEntry);
        RemoveItemEntry(ItemUID, EInventoryChangeReason::ThrowAway);   
    }

    // 创建道具
    void CreateItemInteract(int32 ItemID, int32 StackCount, UBackpackItemEntry ItemEntry)
    {   
        ALyraPlayerState Lps  = Cast<ALyraPlayerState>(GetOwner());
        ALyraCharacter Lc =  Cast<ALyraCharacter>(Lps.GetPawn());
        FTransform Transform = Lc.GetActorTransform();
        FVector pos = Transform.GetLocation();
		UCapsuleComponent CapsuleComp = Lc.CapsuleComponent;
        pos.Z =  pos.Z - CapsuleComp.CapsuleHalfHeight;
        Transform.SetLocation(pos);
        ANeonItemInteract ItemInteract = Neon::CreateItemInteractByID(GetOwner(), ItemID, Transform);
        if(nullptr == ItemInteract)
        {
            return;
        }
        ItemInteract.SetRemainingTimes(1);
        ItemInteract.SaveItemData(GameplayTags::ItemTag_PickUp_CoverAmount, StackCount);
        ULyraInventoryItemInstance ThrowItemInstance = ItemEntry.GetEntryItemInstance();
        if(nullptr == ThrowItemInstance)
        {
            return;
        }
        ItemInteract.DoThrowAwayData(ThrowItemInstance);
    }

     //丢弃音效
    void PlayThrowAwayAudio(int32 ItemUID,  EItemSourceType ItemSourceType)
    {
        if(!Bags.IsValidIndex(ItemSourceType))
        {
             Log(f"UBackpackComponentas.PlayThrowAwayAudio Bags Invalid ItemSourceType = {ItemSourceType}");
            return;
        }
       
        if(!Bags[ItemSourceType].BagSearchMap.Contains(ItemUID))
        {
            Log(f"UBackpackComponentas.Server_DoThrowAwayItem ItemSourceType = {ItemSourceType} BagSearchMap Invalid ItemUID = {ItemUID}");
            return;
        }

        UBackpackItemEntry ItemEntry =Bags[ItemSourceType].BagMap[Bags[ItemSourceType].BagSearchMap[ItemUID]];
        int32 ItemID = ItemEntry.GetItemID();
        FItemData ItemData = FItemData();
        bool HasGet = Neon::GetFItemDataByItemID( ItemID, ItemData);
        if(!HasGet) return; 
        UAkAudioEvent Sound = Cast<UAkAudioEvent>(ItemData.ThrowAwaySound.ToSoftObjectPath().TryLoad());
        if (IsValid(Sound))
        {
            AkGameplay::PostEvent(Sound, nullptr, 0, FOnAkPostEventCallback());
        }
    }

//---------------------------轮盘手雷--------------------------------

    UFUNCTION()
    void OnEquipmengInstanceChanged(ALyraCharacter Character, ULyraEquipmentInstance OldEquipmentInstance, ULyraEquipmentInstance NewEquipmentInstance)
    {
        if(!IsValid(Character)) return;
        APlayerController CharacterController = Character.GetLyraPlayerController();
        if (!IsValid(CharacterController)) return;
        ALyraPlayerState Lps = Cast<ALyraPlayerState>(GetOwner());
        if (!IsValid(Lps)) return;
        APlayerController PC = Lps.GetLyraPlayerController();
        if (!IsValid(PC)) return;
        if(CharacterController != PC) return;
        UNeonProjectileWeaponInstance ProjectileWeaponInstance = Cast<UNeonProjectileWeaponInstance>(NewEquipmentInstance);
        if(!IsValid(ProjectileWeaponInstance)) return;
        ENetMode NetMode = GetWorld().GetNetMode();
        if (NetMode != ENetMode::NM_DedicatedServer)
        {
            BroadcastProjectileBarChange(-1);
        }
    }

    UNeonProjectileBarComponent GetProjectileBarComponent()
    {
        if(ProjectileBarCompCache.IsValid())
        {
            return ProjectileBarCompCache.Get();
        }
        ALyraPlayerState Lps = Cast<ALyraPlayerState>(GetOwner());
        if (!IsValid(Lps)) return nullptr;
        APlayerController PC = Lps.GetLyraPlayerController();
        if (!IsValid(PC)) return nullptr;
        ProjectileBarCompCache = PC.GetComponentByClass(UNeonProjectileBarComponent);
        return ProjectileBarCompCache.Get();
    }

    
    void Client_AddGrenadeToProjectileBar(UBackpackItemEntry BackpackItemEntry)
    {
        BroadcastProjectileBarChange(BackpackItemEntry.GetItemID());
    }

    void AddGrenadeToProjectileBar(UBackpackItemEntry BackpackItemEntry)
    {

        int32 CurItemID = GetWheelSelectGrenadeItemID();
        int32 CurItemUID = GetWheelSelectGrenadeItemUID();
        DoAddItemToProjectileBar(BackpackItemEntry);
        if(CurItemID > 0 && CurItemUID > 0)  return;
        
        int32 DefaultSelectItemID = BackpackItemEntry.GetItemID();
        int32 DefaultSelectItemUID = BackpackItemEntry.GetUID(); 
        SetWheelSelectGrenadeItemUID(DefaultSelectItemUID);
        SetWheelSelectGrenadeItemID(DefaultSelectItemID);

        ENetMode NetMode = GetWorld().GetNetMode();
        if (NetMode != ENetMode::NM_DedicatedServer)
        {
            BroadcastProjectileBarChange(BackpackItemEntry.GetItemID());
        }
    }

    void DoAddItemToProjectileBar(UBackpackItemEntry BackpackItemEntry)
    {
        if(GetWorld().GetNetMode() >= ENetMode::NM_Client)
        {
            return;
        }
        UNeonProjectileBarComponent ProjectileBarComp =  GetProjectileBarComponent();
        if (!IsValid(ProjectileBarComp)) return;
        int32 CurItemID = BackpackItemEntry.GetItemID();
        int32 freeSoltIndex = ProjectileBarComp.GetNextFreeItemSlot();
        if(freeSoltIndex < 0) return;

        TArray<ULyraInventoryItemInstance> Slots = ProjectileBarComp.GetSlots();
        int32 MaxIndex = Slots.Num();
        for(int32 i = 0; i < MaxIndex; ++i)
        {
            if(IsValid(Slots[i]) && Slots[i].GetItemID() == CurItemID)
            {
                return;
            }
        }        

        ProjectileBarComp.AddItemToSlot(freeSoltIndex, BackpackItemEntry.GetEntryItemInstance());
    }
        
    void RemoveGrenadeToProjectileBar(UBackpackItemEntry BackpackItemEntry)
    {

        int32 SelectItemID = -1;
        int32 SelectItemUID = -1;
        int32 CurItemUID = GetWheelSelectGrenadeItemUID();
        if(BackpackItemEntry.GetUID() != CurItemUID)  return;
        int32 CurItemID = GetWheelSelectGrenadeItemID();

        int32 tNum = GetTotalQuantityByItemID(CurItemID, EItemSourceType::None);
    

        int32 FindSoltIndex = GetItemProjectileBarSoltIndex(BackpackItemEntry);
        
        //找到同ItemID的另一个雷
        if(tNum > 0)
        {
            for(auto k : CanUseBagTypse)
            {
                for(TMapIterator<int32,UBackpackItemEntry> & i : Bags[k].BagMap)
                {
                    UBackpackItemEntry& ItemEntry = i.GetValue();
                    if(ItemEntry.GetUID() == CurItemUID) continue;
                    if(CurItemID == ItemEntry.GetItemID())
                    {
                        SetWheelSelectGrenadeItemUID(ItemEntry.GetUID());
                        if(FindSoltIndex >= 0)
                        {
                            DochangeSameItemProjectileBar(FindSoltIndex, ItemEntry);
                        }
                    }
                }
            }
            return;            
        }

        //装备栈处理退回到上一个装备的
        if(GetWorld().GetNetMode() < ENetMode::NM_Client)
        {
            UNeonProjectileBarComponent ProjectileBarComp = GetProjectileBarComponent();
            if(IsValid(ProjectileBarComp))
            {
                ProjectileBarComp.RemoveItemFromSlot(FindSoltIndex);
                Client_PopActivateProjectileBar();
            }
        }

    
        for(auto k : CanUseBagTypse)
        {       
            for(TMapIterator<int32,UBackpackItemEntry> & i : Bags[k].BagMap)
            {
                UBackpackItemEntry& ItemEntry = i.GetValue();
                if(ItemEntry.GetUID() == CurItemUID) continue;
                EItemDetailType ItemDetailType = ItemEntry.GetItemDetailType();
                if(ItemDetailType == EItemDetailType::Throwable_Weapon)
                {
                    SelectItemID = ItemEntry.GetItemID();
                    SelectItemUID = ItemEntry.GetUID();
                    break;
                }
            }
        }

        if(SelectItemUID < 0) 
        {
            SetWheelSelectGrenadeItemID(SelectItemID);
            SetWheelSelectGrenadeItemUID(SelectItemUID);
            if (GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
            {
                BroadcastProjectileBarChange(-1);
            } 
            return;
        }
      
        SetWheelSelectGrenadeItemID(SelectItemID);
        SetWheelSelectGrenadeItemUID(SelectItemUID);
        if (GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
        {
            BroadcastProjectileBarChange(-1);
        } 
    }

    void DochangeSameItemProjectileBar(int32 FindSoltIndex, UBackpackItemEntry ItemEntry)
    {        
        if(GetWorld().GetNetMode() >= ENetMode::NM_Client)
        {
            return;
        }
        UNeonProjectileBarComponent ProjectileBarComp = GetProjectileBarComponent();
        if (!IsValid(ProjectileBarComp)) return;
        ProjectileBarComp.AddItemToSlot(FindSoltIndex, ItemEntry.GetEntryItemInstance());
    }
    
    int32 GetItemProjectileBarSoltIndex(UBackpackItemEntry ItemEntry)
    {
        int32 FindSoltIndex = -1;
        UNeonProjectileBarComponent ProjectileBarComp = GetProjectileBarComponent();
        if (!IsValid(ProjectileBarComp)) return FindSoltIndex;
        TArray<ULyraInventoryItemInstance> Slots = ProjectileBarComp.GetSlots();
        for(int32 i = 0; i < Slots.Num(); ++i)
        {
            if(!IsValid(Slots[i])) continue;
            if(Slots[i] == ItemEntry.GetEntryItemInstance())
            {
                FindSoltIndex = i;
                break;
            }
        }
        return FindSoltIndex;
    }

    int32 GetCurProjectileBarSoltIndex()
    {
         int32 FindSoltIndex = -1;
        int32 CurItemID = GetWheelSelectGrenadeItemID();
        UNeonProjectileBarComponent ProjectileBarComp =  GetProjectileBarComponent();
        if (!IsValid(ProjectileBarComp)) return FindSoltIndex;
        TArray<ULyraInventoryItemInstance> Slots = ProjectileBarComp.GetSlots();
        for(int32 i = 0; i < Slots.Num(); ++i)
        {
            if(!IsValid(Slots[i])) continue;
            if(Slots[i].GetItemID() == CurItemID)
            {
                FindSoltIndex = i;
                break;
            }
        }
        return FindSoltIndex;
    }

    UFUNCTION(Client)
    void Client_PopActivateProjectileBar()
    {
        UNeonProjectileBarComponent ProjectileBarComp =  GetProjectileBarComponent();
        if (!IsValid(ProjectileBarComp)) return;
        ProjectileBarComp.Client_PopProjectileBar();
    }
    
     void BroadcastProjectileBarChange(int32 CurGrenadeItemID)
     {

        FGrenadeToBagMessage ChangeMessage; 
        ChangeMessage.Instigator = GetOwner();
        ChangeMessage.ItemID = CurGrenadeItemID;
        ChangeMessage.BackpackComponent = this;
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::ItemTag_ProjectileBar_ChangeSlot, ChangeMessage);
     }

    //激活手雷
    void ActivateEquipGrenade(int32 ItemSlotIndex,int32 ItemUID)
    {
        UBackpackItemEntry BackpackItemEntry = nullptr;
        if(!GetBackpackItemEntryByUID(ItemUID, BackpackItemEntry))
        {
            Log(f"UBackpackComponentas.ActivateEquipGrenade  cant find ItemEntry!!! ItemUID = {ItemUID}");
            return;
        }
        int32 SelectItemID = BackpackItemEntry.GetItemID();
        int32 CurItemID = GetWheelSelectGrenadeItemID();

        if(CurItemID != SelectItemID)
        {
            SetWheelSelectGrenadeItemUID(ItemUID);
            SetWheelSelectGrenadeItemID(SelectItemID);
        }


        int32 FindSoltIndex = GetItemProjectileBarSoltIndex(BackpackItemEntry);
        if(CurItemID != SelectItemID)
        {
            Server_SetCurSelectSlotIndex(SelectItemID, ItemUID);
        }
        
        if(FindSoltIndex >= 0) 
        {
            ActivateNextIndexProjectileBar(FindSoltIndex);
        }
    }

    void EquipmentGrenade()
    {
        int32 FindSoltIndex = GetCurProjectileBarSoltIndex();
        if(FindSoltIndex >= 0)
        {
            ActivateNextIndexProjectileBar(FindSoltIndex);
        }
        
    }
    


    void ActivateNextIndexProjectileBar(int32 NewSlotIndex)
    {
        UNeonProjectileBarComponent ProjectileBarComp =  GetProjectileBarComponent();
        if (!IsValid(ProjectileBarComp)) return;
        ProjectileBarComp.TryActivateEquipAbility(NewSlotIndex);
        BroadcastProjectileBarChange(-1);
    }


    UFUNCTION(Server)
    void Server_SetCurSelectSlotIndex(int32 SelectItemID, int32 SelectItemUID)
    {
        SetWheelSelectGrenadeItemID(SelectItemID);
        SetWheelSelectGrenadeItemUID(SelectItemUID);
    }


    void DoWheelGrenadeOnRespawnComplete()
    {
        for(auto k : CanUseBagTypse)
        {
            for(TMapIterator<int32,UBackpackItemEntry> & i : Bags[k].BagMap)
            {
                UBackpackItemEntry& ItemEntry = i.GetValue();
                EItemDetailType ItemDetailType = ItemEntry.GetItemDetailType();
                if(ItemDetailType == EItemDetailType::Throwable_Weapon)
                {
                    AddGrenadeToProjectileBar(ItemEntry);
                }
            }
        }
    }

//---------------------------轮盘药品--------------------------------
    // 药品进入背包, 授予GA
    void OnAddCureHpItem(UBackpackItemEntry BackpackItemEntry)
    {
        int32 CurItemID = GetWheelSelectCureItemID();
        int32 CurItemUID = GetWheelSelectCureItemUID();

        //Print("xuyongqi OnAddCureHpItem CurItemID " +CurItemID+" CurItemUID "+CurItemUID);
        if (CurItemID > 0 && CurItemUID > 0)  
        {
            return;
        }

        int32 DefaultSelectItemID = BackpackItemEntry.GetItemID();
        int32 DefaultSelectItemUID = BackpackItemEntry.GetUID(); 
        //Print("xuyongqi OnAddCureHpItem DefaultSelectItemID " +DefaultSelectItemID+" DefaultSelectItemUID "+DefaultSelectItemUID);
        SetWheelSelectCureItemUID(DefaultSelectItemUID);
        SetWheelSelectCureItemID(DefaultSelectItemID);
        
        // 读取DA_AbilitySet, 动态挂载GA
        GrantedItemAbilities(DefaultSelectItemID);
        BroadcastWheelCureItemChange();
    }

    // 药品移除背包
    void OnRemoveCureHpItem(UBackpackItemEntry BackpackItemEntry)
    {
        int32 SelectItemID = -1;
        int32 SelectItemUID = -1;
        int32 CurItemUID = GetWheelSelectCureItemUID();
        int32 CurItemID = GetWheelSelectCureItemID();

        if (BackpackItemEntry.GetUID() != CurItemUID)
        {
            return;
        }

        // 获取当前ItemID的物品数量
        int32 tNum = GetTotalQuantityByItemID(CurItemID, EItemSourceType::None);
        if (tNum > 0)
        {
            for(auto k : CanUseBagTypse)
            {
                for (TMapIterator<int32,UBackpackItemEntry> & i : Bags[k].BagMap)
                {
                    UBackpackItemEntry& ItemEntry = i.GetValue();
                    if (ItemEntry.GetUID() == CurItemUID)
                    {
                        continue;
                    } 
                    if (CurItemID == ItemEntry.GetItemID())
                    {
                        SetWheelSelectCureItemUID(ItemEntry.GetUID());
                    }
                }
            }
            // 同类型物品未消耗完
            return;            
        }

        // 遍历背包
        for(auto k : CanUseBagTypse)
        {
            for (TMapIterator<int32,UBackpackItemEntry> & i : Bags[k].BagMap)
            {
                UBackpackItemEntry& ItemEntry = i.GetValue();
                if (ItemEntry.GetUID() == CurItemUID)
                {
                    continue;
                } 
                
                EItemDetailType ItemDetailType = ItemEntry.GetItemDetailType();
                // 回血道具
                if (ItemDetailType==EItemDetailType::Basic_CureHp)
                {
                    SelectItemID = ItemEntry.GetItemID();
                    SelectItemUID = ItemEntry.GetUID();
                    break;
                }

                // 战术道具, 仅针对大招充能器
                if (ItemDetailType==EItemDetailType::Tactics_Supply && ItemIDMatchPrefix(ItemEntry.GetItemID(), 50502))
                {
                    SelectItemID = ItemEntry.GetItemID();
                    SelectItemUID = ItemEntry.GetUID();
                    break;
                }
            }
        }
        if (SelectItemUID < 0) 
        {
            SetWheelSelectCureItemID(SelectItemID);
            SetWheelSelectCureItemUID(SelectItemUID);
            RemoveItemAbilities();
            if (GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
            {
                BroadcastWheelCureItemChange();
            } 
            return;
        }

        if (CurItemID == SelectItemID)
        {
            return;
        }   

        RemoveItemAbilities();
        SetWheelSelectCureItemID(SelectItemID);
        SetWheelSelectCureItemUID(SelectItemUID);
        GrantedItemAbilities(SelectItemID);
        if (GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
        {
            BroadcastWheelCureItemChange();
        } 
    }


    void EquipWheelCureItem(int32 ItemSlotIndex,int32 ItemUID)
    {
        if (GetWorld().GetNetMode() == ENetMode::NM_Client)
        {
            Server_EquipWheelCureItem(ItemSlotIndex, ItemUID);
        } 
        Client_EquipWheelCureItem(ItemSlotIndex, ItemUID);
    }

    //激活药品
    UFUNCTION(Server)
    void Server_EquipWheelCureItem(int32 ItemSlotIndex,int32 ItemUID)
    {
        DoEquipWheelCureItem(ItemSlotIndex, ItemUID);
        //Client_EquipWheelCureItem(ItemSlotIndex, ItemUID);
    }

    UFUNCTION(Client)
	void Client_EquipWheelCureItem(int32 ItemSlotIndex,int32 ItemUID)
	{  
        DoEquipWheelCureItem(ItemSlotIndex, ItemUID);
        BroadcastWheelCureItemChange();
	}

    void DoEquipWheelCureItem(int32 ItemSlotIndex,int32 ItemUID)
    {
        UBackpackItemEntry BackpackItemEntry = nullptr;
        if(!GetBackpackItemEntryByUID(ItemUID, BackpackItemEntry))
        {
            Log(f"UBackpackComponentas.EquipWheelCureItem  cant find ItemEntry!!! ItemUID = {ItemUID}");
            return;
        }
        int32 SelectItemID = BackpackItemEntry.GetItemID();
        int32 CurItemID = GetWheelSelectCureItemID();
        SetWheelSelectCureItemUID(ItemUID);

        if(CurItemID == SelectItemID)
        {
            return;
        }
        RemoveItemAbilities();
        SetWheelSelectCureItemID(SelectItemID);
        GrantedItemAbilities(SelectItemID);
    }

    void BroadcastWheelCureItemChange()
     {
        FLyraVerbMessage ChangeMessage;
        ChangeMessage.Instigator = GetOwner();
        //Print("xuyongqi BroadcastWheelCureItemChange DefaultSelectItemID ");
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::ItemTag_WheelCureItem_ChangeSlot, ChangeMessage);
     }


    void DoWheelCureOnRespawnComplete()
    {
      int32 CurItemID = GetWheelSelectCureItemID();
        if(CurItemID <= 0)
        {
            return;
        }   
        RemoveItemAbilities();
        GrantedItemAbilities(CurItemID);
    }

//---------------------------轮盘子弹--------------------------------
    
    // 设置子弹
    UFUNCTION(Server)
    void SetWeaponBullet_Server(int ItemID)
    {
        AActor Playstate = GetOwner();
		ALyraPlayerState LyraPlayerState = Cast<ALyraPlayerState>(Playstate);
        if(nullptr == LyraPlayerState) return;
        APawn Pawn = LyraPlayerState.GetPawn();
        if(nullptr == Pawn ) return;
        ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(Pawn);
        if(nullptr == LyraCharacter) return;
        UNeonWeaponStateComponent  WeaponStateComponent = UNeonWeaponStateComponent::FindWeaponStateComponent(LyraCharacter);
        if(nullptr == WeaponStateComponent) return;
        ULyraWeaponInstance WeaponInstance = WeaponStateComponent.GetActiveEquipItemInstance();
        if(nullptr == WeaponInstance) return;
    
        UNeonShootWeaponInstance ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(WeaponInstance);
        ShootWeaponInstance.ChangeCurrentMagazineItemID(ItemID);
    }


//---------------------------结算--------------------------------
    //【结算】获得当前道具统计列表
    void GetCurBackpackList(TArray<FDsItemExportData>& BringOutItemList, EGameOverReson Reason, EEvacuationResult Result=EEvacuationResult::Success)
    {
        TArray<FDsItemExportData> TmpItemList = GetAllCarryOutItemsExportData(EBattleSettlementMode::eSouDaChe);
        for(auto ItemData : TmpItemList)
        {
            Log(f"GetCurBackpackList Reason:{Reason} Result:{Result} ItemCfgID:{ItemData.ItemCfgID} ItemNum:{ItemData.ItemNum} CurDuraitity:{ItemData.CurDuraitity}");
            //免费复活券不带出
            if(FreeResurrectItemID == ItemData.ItemCfgID)
                continue;
            
            FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(ItemData.ItemCfgID);
            if(Reason == EGameOverReson::WIN && Result == EEvacuationResult::Success)
            {
                if(ItemData.ItemCfgID > 0 && ItemCfg.DetailType != EItemDetailType::None && !_TargetBulletType.Contains(ItemCfg.DetailType))
                {
                    BringOutItemList.Add(ItemData);
                }
            }
        }
    }
    
    //【结算】获取最终的背包数据(共享数据换算成金币)
    void GetFinalBackpackList(int64 InPlayerUID, TArray<FDsItemExportData>& BringOutItemList, EGameOverReson Reason)
    {
        //1.共享背包价值带出(必能带出分赃收益)
        int32 AverageValue = BagUtil::GetAverageValue();
        float TaxRateReduce = BagUtil::GetTaxRateReduceByTotalValue();
        float BaseTaxRate = 0;
        // //1.贡献王 2.集体价值 3.团队评分 4.IsMVP
        // bool bIsContributionKing = BagUtil::IsContibutionKing(InPlayerUID);
        // bool bIsMVP = BagUtil::IsMVP(InPlayerUID);
        // ETaskEnGradeType GradeType = UTaskDataProvider::Get().GetEnGradeType();

        // //TODO 税率问题
        
        // if(bIsContributionKing)
        // {
        //     BaseTaxRate -=0.01;
        // }
        // if(bIsMVP)
        // {
        //     BaseTaxRate -= 0.01;
        // }
        // if(GradeType <=ETaskEnGradeType::S)
        // {
        //     BaseTaxRate -= 0.01;
        // }
        // BaseTaxRate -= TaxRateReduce;
        int32 FinalAverageValue = Math::FloorToInt(AverageValue*(1 - BaseTaxRate));
        FDsItemExportData MoneyExportData;
        MoneyExportData.ItemCfgID = DTConfigUtil::CommonMoneyItemCfgID;
        MoneyExportData.ItemNum = FinalAverageValue;
        BringOutItemList.Add(MoneyExportData);
        
        //2.非共享背包带出
        TArray<UBackpackItemEntry> OutList;
        GetBagItemListBySourceType(EItemSourceType::None, OutList);
        GetBagItemListBySourceType(EItemSourceType::Type_Bag, OutList);
        GetBagItemListBySourceType(EItemSourceType::Type_WareHouse, OutList);
        // GetBagItemListBySourceType(EItemSourceType::Type_BulletBag, OutList);

        EEvacuationResult Result = BagUtil::GetEvacuationResult(InPlayerUID);
        for(auto ItemData : OutList)
        {
            //免费复活券不带出
            if(FreeResurrectItemID == ItemData.GetItemID())
                continue;
            FDsItemExportData TmpItemExportData;
            TmpItemExportData.ItemCfgID = ItemData.GetItemID();
            TmpItemExportData.CurDuraitity = ItemData.GetDuraitity();
            TmpItemExportData.ItemNum = ItemData.GetEntryStackCount();

            Log(f"GetFinalBackpackList Reason:{Reason} ItemCfgID:{TmpItemExportData.ItemCfgID} ItemNum:{TmpItemExportData.ItemNum} CurDuraitity:{TmpItemExportData.CurDuraitity}");
            FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(TmpItemExportData.ItemCfgID);
            if(Reason == EGameOverReson::WIN && Result == EEvacuationResult::Success)
            {
                if(TmpItemExportData.ItemCfgID > 0 && ItemCfg.DetailType != EItemDetailType::None)
                {
                    BringOutItemList.Add(TmpItemExportData);
                }
            }
        }
    }
//---------------------------死亡--------------------------------
    //死亡开始事件
    UFUNCTION()
    void OnDeathStarted(FGameplayTag GameTag,FLyraVerbMessage Message)
    {
        ALyraPlayerState SLPS = Cast<ALyraPlayerState>(GetOwner());
        if(!IsValid(SLPS)) return;
        int64 SelfPlayerUID = SLPS.GetPlayerUID();
        ALyraCharacter LC = Cast<ALyraCharacter>(Message.Instigator);
        if(!IsValid(LC)) return;
        ALyraPlayerState LPS = Cast<ALyraPlayerState>(LC.GetLyraPlayerState());
        if(!IsValid(LPS)) return;
        int64 PlayerUID = LPS.GetPlayerUID();
        if(SelfPlayerUID != PlayerUID) return;
        //ThrowAwayBagItems();
    }

    UFUNCTION(BlueprintOverride)
    void DoDeathDropAs()
    {
        DeathThrowAwayBagItems();
    }

    void DeathThrowAwayBagItems()
    {
        UItemDropMgr ItemDropMgr = UItemDropMgr::Get();
        if (!IsValid(ItemDropMgr))
        {
            Log("UBackpackComponentas::DeathThrowAwayBagItems: ItemDropMgr is Invalid !!");
            return;
        }

        TArray<int32> RemoveList;
        ItemDropMgr.PlayerDeathDropBox(this, RemoveList);
        for(int32 i : RemoveList)
        {
            RemoveItemEntry(i, EInventoryChangeReason::DeathDrop);
        }
    }


//---------------------------复活--------------------------------
    //复活事件-流程完成
    UFUNCTION()
    void RespawnComplete(FGameplayTag Channel, const FLyraVerbMessage& Payload)
    {
        ALyraPlayerState SLPS = Cast<ALyraPlayerState>( GetOwner());
        if(!IsValid(SLPS)) return;
        int64 SelfPlayerUID = SLPS.GetPlayerUID();
        ALyraCharacter LC = Cast<ALyraCharacter>(Payload.Instigator);
        if(!IsValid(LC)) return;
        ALyraPlayerState LPS = Cast<ALyraPlayerState>(LC.GetLyraPlayerState());
        if(!IsValid(LPS)) return;
        int64 PlayerUID = LPS.GetPlayerUID();
        if(SelfPlayerUID != PlayerUID) return;
        DoWheelCureOnRespawnComplete();
        DoWheelGrenadeOnRespawnComplete();
        if(NeedRespawnDrop)
        {
            DoRespawnDropThrowAwayBagItems();
        }
    }

    void SetNeedRespawnDrop(bool value)
    {
        NeedRespawnDrop = value;
    }

    void DoRespawnDropThrowAwayBagItems()
    {
        UItemDropMgr ItemDropMgr = UItemDropMgr::Get();
        if (!IsValid(ItemDropMgr))
        {
            Log("UBackpackComponentas.DoRespawnDropThrowAwayBagItems::DeathThrowAwayBagItems: ItemDropMgr is Invalid !!");
            return;
        }

        TArray<int32> RemoveList;
        ItemDropMgr.PlayerDeathRespawnDropBox(this, RemoveList);
        for(int32 i : RemoveList)
        {
            RemoveItemEntry(i, EInventoryChangeReason::DeathDrop);
        }
    }

//---------------------------撤离失败--------------------------------
    UFUNCTION()
    void OnServerEndTask(FGameplayTag GameTag, FTaskOverMsg  Message)
    {
        if(Message.Reson != EGameOverReson::WIN)
        {
            EvacuationFailThrowAwayBagItems();
        }
    }

    void EvacuationFailThrowAwayBagItems()
    {
        TArray<int32> RemoveList;
        for(auto i:Bags[EItemSourceType::Type_Bag].BagMap)
        {
            if(!i.GetValue().GetIsEvacuationFailDrop())
            {
                continue;
            }
            int32 itemID = i.GetValue().GetItemID();
            int32 StackCount = i.GetValue().GetEntryStackCount();
            RemoveList.Add(i.GetValue().GetUID());
            CreateItemInteract(itemID, StackCount, i.GetValue());
        }
        for(int32 i : RemoveList)
        {
            RemoveItemEntry(i, EInventoryChangeReason::EvacuationFailDrop);
        }
    }

//-----------------------宝箱与背包交换数据-----------------------------------------
    bool CheckItemUIDValid(int32 ItemUID, EItemSourceType ItemSourceType)
    {
        if(!Bags.IsValidIndex(ItemSourceType))
        {
            Log(f"UBackpackComponentas.Server_RemoveItem Bags Invalid ItemSourceType = {ItemSourceType}");
            return false;
        }

        if(!Bags[ItemSourceType].BagSearchMap.Contains(ItemUID))
        {
            Log(f"UBackpackComponentas.Server_RemoveItem ItemSourceType = {ItemSourceType} BagSearchMap Invalid ItemUID = {ItemUID}");
            return false;
        }

        return true;
    }

    // 服务器移除格子数据
    void RemoveBagItem(int32 ItemUID, EItemSourceType ItemSourceType)
    {   
        if(!CheckItemUIDValid(ItemUID, ItemSourceType)) return;
    
        Log(f"UBackpackComponentas.Server_RemoveItem=====Valid======{ItemUID}");
        RemoveItemEntry(ItemUID, EInventoryChangeReason::RemoveToBox);
    }

    void SwitchItemBagToBox(ANeonBoxContain BoxContain, int BoxIndex,int32 ItemUID, int ItemID, int Amount, int PosIndex, EItemSourceType ItemSourceType)
    {
        Server_SwitchItemBagToBox(BoxContain, BoxIndex, ItemUID, ItemID, Amount, PosIndex, ItemSourceType);
    }

    UFUNCTION(Server)
    void Server_SwitchItemBagToBox(ANeonBoxContain BoxContain, int BoxIndex, int32 ItemUID, int ItemID, int Amount, int PosIndex, EItemSourceType ItemSourceType)
    {
        ANeonBoxContain_as CurBoxContain = Cast<ANeonBoxContain_as>(BoxContain);
        ALyraPlayerState Lps = Cast<ALyraPlayerState>(GetOwner());
        if (!IsValid(Lps)) return;
        ALyraPlayerController PC = Lps.GetLyraPlayerController();
        if (!IsValid(PC)) return;

        if(!CheckItemUIDValid(ItemUID, ItemSourceType)) return;

        RemoveBagItem(ItemUID, ItemSourceType);
        CurBoxContain.SwitchItem_BagToBox(Cast<ALyraCharacter>(PC.GetControlledPawn()),BoxIndex, ItemID, Amount, PosIndex, ItemSourceType);
    }
};
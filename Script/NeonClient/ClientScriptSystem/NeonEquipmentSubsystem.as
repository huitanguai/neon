struct FSlotItemInfo
{
    int32 SlotID = -1;
    int32 ItemID = -1;
    int32 Count = 0;
}

event void FLocalSlotChangeEvent();

event void FSlotEquipEvent();
event void FSlotUnequipEvent();
event void FSlotListEvent();

class UNeonEquipmentSubsystem : UScriptSystemBase
{

//#region REGION PROPERTIES
    // 服务器真实装备列表
    // Key: SlotType, Value: SlotItemInfoObject
    private TMap<int32, FSlotItemInfo> SlotItemList; 
    // 本地模拟装备列表，只记录和服务器不同部分，也就是购物车中的装备列表
    // Key: SlotType, Value: SlotItemInfoObject
    private TMap<int32, FSlotItemInfo> LocalSlotItemList; 

    private TMap<int32,FTableCfg_EquipmentSelection> EquipmentSelectionDic; // Key: SlotID, Value: FTableCfg_EquipmentSelection
    private TMap<EItemDetailType,FTableCfg_BackpackTypeLimit> BackpackTypeLimitDic; // Key: ItemDetailType, Value: FTableCfg_BackpackTypeLimit

    private UNeonCharDataSubSystem CharDataSubSystem;

    const int32 SmallWeaponSlotID = 1;
    const int32 HeavyWeaponSlotID = 2;
    const int32 SmallWeaponBulletL1SlotID = 3;
    const int32 SmallWeaponBulletL2SlotID = 4;
    const int32 SmallWeaponBulletL3SlotID = 5;
    const int32 HeavyWeaponBulletL1SlotID = 6;
    const int32 HeavyWeaponBulletL2SlotID = 7;
    const int32 HeavyWeaponBulletL3SlotID = 8;
    const int32 UltimateSkillSlotID = 9;
    const int32 CharacterSkillQSlotID = 10;
    bool bConfirmEquipped = false;

    FLocalSlotChangeEvent LocalSlotChangedEvent;
    FSlotEquipEvent SlotEquipEvent;
    FSlotUnequipEvent SlotUnequipEvent;
    FSlotListEvent SlotListEvent;

    UShopDataSystem  ShopDataSys;
    UNeonShoppingCartSubsystem NeonShoppingCartSys;
    UNeonDepotDataSubsystem NeonDepotDataSys;
//#endregion REGION PROPERTIES


    UFUNCTION(BlueprintOverride)
    void OnPostInit()
    {
        Log("UNeonEquipmentSubsystem::OnPostInit");

        //读取装备选择表
        InitEquipmentSelectionDic();
        InitBackpackTypeLimitDic();

        CharDataSubSystem = UNeonClientSysMgr::Get().NeonCharDataSys;
        if(!IsValid(CharDataSubSystem))
        {
            Log("UNeonEquipmentSubsystem::OnPostInit CharDataSubSystem Is NotValid");
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnAllScriptSysteFinishInit()
    {
        Log("UNeonEquipmentSubsystem::OnAllScriptSysteFinishInit");
        NeonShoppingCartSys = UNeonClientSysMgr::Get().NeonShoppingCartSys;
        ShopDataSys = UNeonClientSysMgr::Get().ShopDataSys;
        ShopDataSys.BatchPurchaseSuccessEvent.AddUFunction(this, n"OnPurchaseSuccess");
        NeonDepotDataSys = UNeonClientSysMgr::Get().NeonDepotSys;
         
    }

    UFUNCTION(BlueprintOverride)
    void OnPreDestroy()
    {
        Log("UNeonEquipmentSubsystem::OnPreDestroy");
    }


    void InitRequestSlotList()
    {
        UC2SSlotListReadMsgObject MsgObj = Cast<UC2SSlotListReadMsgObject>(NewObject(this, UC2SSlotListReadMsgObject));
        ClientGameUitls::SendPbMesgToGameServer(MsgObj);
    }

    
    private void InitEquipmentSelectionDic()
    {
        UDataTable EquipmentSelectionCfg;
        EquipmentSelectionCfg = Cast<UDataTable>(LoadObject(nullptr, "/Game/Gameplay/CfgTableExportData/DT_EquipmentSelection.DT_EquipmentSelection"));

        if(!IsValid(EquipmentSelectionCfg))
		{
			Log("UNeonEquipmentSubsystem::InitEquipMentSelectionCfg Load DT_EquipmentSelection Fail");
			return;
		}

        EquipmentSelectionDic.Empty();
        TArray<FTableCfg_EquipmentSelection> RowDatas;
        EquipmentSelectionCfg.GetAllRows(RowDatas);

        for(const FTableCfg_EquipmentSelection& RowData : RowDatas)
        {
            int32 SlotId = RowData.SlotID;
            if(SlotId != 0)
            {
                EquipmentSelectionDic.Add(SlotId, RowData);
            }
            else
            {
                Log("UNeonEquipmentSubsystem::InitCfgData Load DT_EquipmentSelection SlotID is 0");
            }
        }
    }

    private void InitBackpackTypeLimitDic()
    {
        UDTAccessSystem DTMgr = UDTAccessSystem::Get();
        if(DTMgr == nullptr)
        {
            Log("UNeonEquipmentSubsystem::InitBackpackTypeLimitDic DTMgr is null");
            return;
        }

        BackpackTypeLimitDic.Empty();
        TArray<FName> RowNames = DTMgr.GetAllRowNames(n"BackpackTypeLimit");
        for(const FName& RowName : RowNames)
        {
            FTableCfg_BackpackTypeLimit RowData;
            DTMgr.FindRow(n"BackpackTypeLimit", RowName, RowData);
            if(RowData.AllowType != EItemDetailType::None)
            {
                check(!BackpackTypeLimitDic.Contains(RowData.AllowType)); // allowType必须唯一!!!
                BackpackTypeLimitDic.Add(RowData.AllowType, RowData);
            }
        }
    }

//#region REGION DataGetters

    //根据SlotID判断装备栏是否存在
    bool IsSlotExist(int32 InSlotID)
    {
        if(EquipmentSelectionDic.Contains(InSlotID))
        {
            return true;
        }
        else
        {
            Log("UNeonEquipmentSubsystem::IsSlotExist SlotID not exist: " + InSlotID);
        }
        return false;
    }

    //根据SlotID获取装备栏配置
    FTableCfg_EquipmentSelection GetEquipmentSelectionCfgBySlotID(int32 InSlotID)
    {
        if (IsSlotExist(InSlotID))
        {
            return EquipmentSelectionDic[InSlotID];
        }
        return FTableCfg_EquipmentSelection();
    }


    //根据SlotID获取唯一装备ID
    int32 GetUniqueIDBySlotID(int32 InSlotID)
    {
        FTableCfg_EquipmentSelection Cfg = GetEquipmentSelectionCfgBySlotID(InSlotID);
        return Cfg.UniqueEquipID;
    }
    
    //根据SlotID和UniqueEquipID判断物品是否允许装备
    bool IsItemUniqueIDAllowed(int32 InSlotID, int32 InUniqueEquipID)
    {
        int32 UniqueEquipID = GetUniqueIDBySlotID(InSlotID);
        if(UniqueEquipID == 0)
        {
            return true;
        }
        return InUniqueEquipID == UniqueEquipID;
    }

    //根据ItemID获取物品配置
    FTableCfg_Item GetItemCfgByItemID(int32 InItemID)
    {
        FTableCfg_Item Res;
        UDTAccessSystem::Get().FindRow(n"Item", FName(String::Conv_IntToString(InItemID)), Res);
        return Res;
    }

    //根据ItemID获取最大携带数量
    int32 GetMaxCarryQtyByItemID(int32 InItemID)
    {
        int32 SlotID = GetSlotIDByItemID(InItemID);
        FTableCfg_EquipmentSelection Cfg = GetEquipmentSelectionCfgBySlotID(SlotID);
        return Cfg.MaxCarryQty;
    }
        
    //根据ItemID获取SlotID
    int32 GetSlotIDByItemID(int32 InItemID)
    {
        FTableCfg_Item ItemCfg = GetItemCfgByItemID(InItemID);

        int32 SlotID = 0;
        for(const auto& Tmp : EquipmentSelectionDic)
        {
            if(Tmp.GetValue().UniqueEquipID != 0 && Tmp.GetValue().UniqueEquipID == InItemID)
            {
                SlotID = Tmp.GetKey();
                break;
            }
        }

        if(SlotID != 0)
            return SlotID;

        for(const auto& Tmp : EquipmentSelectionDic)
        {
            if(ItemCfg.DetailType == Tmp.GetValue().AllowType)
            {
                SlotID = Tmp.GetKey();
                break;
            }
        }
        return SlotID;
    }

    /**是否装备足够 */
    bool HasEquipmentEnough()
    {
        bool bEquipEngough = true;
        auto LessCountData = GetEquipmentLessCountWitMinCarryLimitByType();
        for(const auto& Kvp: LessCountData)
        {
            auto LessCount = Kvp.GetValue();
            // Log(f"EquipSys.HasEquipmentEnough() ItemDetailType:{Kvp.GetKey()} LessCount:{LessCount}");
            if(LessCount > 0)
            {
                bEquipEngough = false;
            }
        }

        return bEquipEngough;
    }

    // 获取各武器类型相比最低限制数量的缺少数量差值，大于0代表此类型的装备数量低于最低需求值。
    TMap<EItemDetailType, int32> GetEquipmentLessCountWitMinCarryLimitByType()
    {
        TMap<EItemDetailType, int32> EquipItemType2LessCount;

        // 总需求量
        // for(const auto& Kvp : BackpackTypeLimitDic) 
        // {
        //     auto MinCarrayQty = Kvp.GetValue().MinCarryQty;
        //     ItemType2LessCount.Add(Kvp.GetKey(), MinCarrayQty);
        // }

        // 只考虑装备类型的需求量
        for(const auto& Kvp: EquipmentSelectionDic)
        {
            auto DetailType = Kvp.GetValue().AllowType;
            FTableCfg_BackpackTypeLimit LimitCfg;
            if(BackpackTypeLimitDic.Find(DetailType, LimitCfg))
            {
                auto MinCarrayQty = LimitCfg.MinCarryQty;
                EquipItemType2LessCount.Add(DetailType, MinCarrayQty);
            }
        }

        // 现有量
        for(const auto& Kvp : SlotItemList)
        {
            int32 SlotID = Kvp.GetKey();
            FTableCfg_EquipmentSelection EquipSelectCfg;
            if(EquipmentSelectionDic.Find(SlotID, EquipSelectCfg))
            {
                EItemDetailType ItemDetailType =  EquipSelectCfg.AllowType;
                int32 LessCount = 0;
                if(EquipItemType2LessCount.Find(ItemDetailType, LessCount))
                {
                    EquipItemType2LessCount.Add(ItemDetailType, LessCount - Kvp.GetValue().Count); // 更新剩余的需求量。剩余需求量>0代表数量不足。 
                }
            }
        }


        return EquipItemType2LessCount;
    }

    void TryDoAutoEquip()
    {
        auto TotalLessCountData = GetEquipmentLessCountWitMinCarryLimitByType();

        TMap<int32, int32> SlotID2CurEquipCount; // 来不及等回包，因此本地纪录一下当前装备系统中每个插槽中现有的装备的数量
        for(const auto& Kvp: EquipmentSelectionDic)
        {
            auto SlotID = Kvp.GetKey();
            int32 CurHaveCount = 0;
            FSlotItemInfo CurHaveData;
            if(SlotItemList.Find(SlotID, CurHaveData))
            {
                CurHaveCount = CurHaveData.Count;
            }
            SlotID2CurEquipCount.Add(SlotID, CurHaveCount);
        }

        // 第一波：对于装备中缺失的物品，因为插槽中物品品类有相同的，且缺少数量限制是基于品类的，所以先尝试针对每个插槽从背包中完成一次转移。
        for(const auto& Kvp: EquipmentSelectionDic)
        {
            auto SlotID = Kvp.GetKey();
            auto EquipSelectCfg = Kvp.GetValue();
            auto CurLessCount = 0;
            if(TotalLessCountData.Find(EquipSelectCfg.AllowType, CurLessCount) && CurLessCount > 0) // 品类有缺失
            {
                int32 CurHaveCount = SlotID2CurEquipCount[SlotID];
                int32 MaxCanMoveCount = Math::Min(EquipSelectCfg.MaxCarryQty - CurHaveCount, CurLessCount); // 针对某个slot进行数量补充时，确保不超过插槽上自带的数量上限。
                if(MaxCanMoveCount > 0) 
                {
                    int32 TargetMoveItemCfgID = EquipSelectCfg.UniqueEquipID > 0 ? EquipSelectCfg.UniqueEquipID : BackpackTypeLimitDic[EquipSelectCfg.AllowType].DefaultItemID;
                    int32 DepotHaveCount = NeonDepotDataSys.GetDepotItemNumByCfgId(TargetMoveItemCfgID); // 如果不是放在仓库中的物品，则需要特殊处理：从别的容器中拿。
                    if(DepotHaveCount > 0)
                    {
                        int32 RealMoveCount = Math::Min(DepotHaveCount, MaxCanMoveCount);
                        Log(f"TryDoAutoEquip, Step1, Move item, Depot->Equip, SlotID:{SlotID}, type:{EquipSelectCfg.AllowType}, LessCount:{CurLessCount}, DepotHave:{DepotHaveCount}, CurEquipCount:{CurHaveCount}, MaxEquipCount:{EquipSelectCfg.MaxCarryQty}, MoveCount:{RealMoveCount}");
                        EquipToSlot(SlotID, TargetMoveItemCfgID, RealMoveCount);

                        // 不等回包，假定装备一定成功
                        SlotID2CurEquipCount[SlotID] += RealMoveCount;
                        TotalLessCountData[EquipSelectCfg.AllowType] -= RealMoveCount; 
                    }
                    else
                    {
                        Log(f"TryDoAutoEquip, Step1, SlotID:{SlotID}, type:{EquipSelectCfg.AllowType}， LessCount:{CurLessCount}，CurEquipCount:{CurHaveCount}, MaxEquipCount:{EquipSelectCfg.MaxCarryQty}，DepotHave:{DepotHaveCount}， 类型缺，但仓库无存货，无法继续增加持有数量");
                    }
                }
                else
                {
                    Log(f"TryDoAutoEquip, Step1, SlotID:{SlotID}, type:{EquipSelectCfg.AllowType}， LessCount:{CurLessCount}，CurEquipCount:{CurHaveCount}, MaxEquipCount:{EquipSelectCfg.MaxCarryQty}， 类型缺，但达到槽位持有上限，无法继续增加持有数量");
                }
            }
            else
            {
                Log(f"TryDoAutoEquip, Step1, 类型不缺, SlotID:{SlotID}, type:{EquipSelectCfg.AllowType}");
            }
        }

        // 第二波：生成购物清单，对于依然缺失的物品，则走采购清单。
        for(const auto& Kvp: EquipmentSelectionDic)
        {
            auto SlotID = Kvp.GetKey();
            auto EquipSelectCfg = Kvp.GetValue();
            auto CurLessCount = 0;
            if(TotalLessCountData.Find(EquipSelectCfg.AllowType, CurLessCount) && CurLessCount > 0) // 品类有缺失
            {
                int32 CurHaveCount = SlotID2CurEquipCount[SlotID];
                int32 MaxCanMoveCount = Math::Min(EquipSelectCfg.MaxCarryQty - CurHaveCount, CurLessCount); // 针对某个slot进行数量补充时，确保不超过插槽上自带的数量上限。
                if(MaxCanMoveCount > 0) 
                {
                    int32 TargetMoveItemCfgID = EquipSelectCfg.UniqueEquipID > 0 ? EquipSelectCfg.UniqueEquipID : BackpackTypeLimitDic[EquipSelectCfg.AllowType].DefaultItemID;

                    auto bSucc = NeonShoppingCartSys.AddItemToCart(TargetMoveItemCfgID, MaxCanMoveCount, SlotID, EItemQuantityFrom::EquipmentSlot);
                    check(bSucc);
                    TotalLessCountData[EquipSelectCfg.AllowType] -= MaxCanMoveCount; // 不等回包确认，直接更新数据
                    Log(f"TryDoAutoEquip, Step2, add item to shopping car, SlotID:{SlotID}, type:{EquipSelectCfg.AllowType}, LessCount:{CurLessCount}, CurEquipCount:{CurHaveCount}, MaxEquipCount:{EquipSelectCfg.MaxCarryQty}, ShopCarItemCount:{MaxCanMoveCount}");
                }
                else
                {
                    Log(f"TryDoAutoEquip, Step2, SlotID:{SlotID}, type:{EquipSelectCfg.AllowType}， LessCount:{CurLessCount}，CurEquipCount:{CurHaveCount}, MaxEquipCount:{EquipSelectCfg.MaxCarryQty}， 类型缺，但达到槽位持有上限，无法通过购买继续增加持有数量");
                }

            }
            else
            {
                Log(f"TryDoAutoEquip, Step2, 类型不缺, SlotID:{SlotID}, type:{EquipSelectCfg.AllowType}");
            }
        }

        // check
        if(!NeonMisc::IsPackagedEnv())
        {
            for(const auto& Kvp: TotalLessCountData)
            {
                auto CurLessCount = Kvp.GetValue();
                auto DetailType = Kvp.GetKey();

                if(CurLessCount > 0)
                {
                    Error(f"异常：TryDoAutoEquip，执行完自动填充装备插槽的逻辑后，发现类型:{DetailType}类型的物品数量还缺少{CurLessCount}个，疑似持有数量限制配置错误！！！");
                }
            }
        }
    }

//#endregion REGION DataGetters


//#region REGION ServerDataGetters
    //根据SlotID判断装备栏是否存在物品信息
    bool IsSlotInItemList(int32 InSlotID)
    {
        return SlotItemList.Contains(InSlotID);
    }

    bool IsSlotInLocalItemList(int32 InSlotID)
    {
        return LocalSlotItemList.Contains(InSlotID);
    }

    //根据SlotID获取装备栏中的物品信息
    FSlotItemInfo GetAllSlotItemInfoBySlotID(int32 InSlotID)
    {
        //同时获取本地和服务器中的物品信息
        FSlotItemInfo ItemInfo = FSlotItemInfo();

        if(IsSlotInLocalItemList(InSlotID))
        {

            if(LocalSlotItemList[InSlotID].ItemID != 0 && LocalSlotItemList[InSlotID].SlotID != 0)
            {
                ItemInfo.ItemID = LocalSlotItemList[InSlotID].ItemID;
                ItemInfo.SlotID = LocalSlotItemList[InSlotID].SlotID;
                ItemInfo.Count += LocalSlotItemList[InSlotID].Count;
                Log(f"GetAllSlotItemInfoBySlotID: SlotID:{InSlotID} LocalCount:{LocalSlotItemList[InSlotID].Count}");
            }
        }

        Log(f"GetAllSlotItemInfoBySlotID LocalSlotItemList InSlotID:{InSlotID} ItemID:{ItemInfo.ItemID} Count:{ItemInfo.Count}");

        
        if (IsSlotInItemList(InSlotID))
        {
            if(SlotItemList[InSlotID].ItemID != 0 && SlotItemList[InSlotID].SlotID != 0)
            {
                ItemInfo.ItemID = SlotItemList[InSlotID].ItemID;
                ItemInfo.SlotID = SlotItemList[InSlotID].SlotID;
                ItemInfo.Count += SlotItemList[InSlotID].Count;
                Log(f"GetAllSlotItemInfoBySlotID: SlotID:{InSlotID} RealCount:{SlotItemList[InSlotID].Count}");
            }
        }

        Log(f"GetAllSlotItemInfoBySlotID AllSlotList InSlotID:{InSlotID} ItemID:{ItemInfo.ItemID} Count:{ItemInfo.Count}"); 

        return ItemInfo;
    }   

    //根据SlotID获取本地装备栏中的物品信息
    FSlotItemInfo GetLocalSlotItemInfoBySlotID(int32 InSlotID)
    {
        if(IsSlotInLocalItemList(InSlotID))
        {
            Log(f"GetLocalSlotItemInfoBySlotID LocalSlotItemList InSlotID:{InSlotID} ItemID:{LocalSlotItemList[InSlotID].ItemID} Count:{LocalSlotItemList[InSlotID].Count}");
            return LocalSlotItemList[InSlotID];
        }
        else if(IsSlotInItemList(InSlotID))
        {
            Log(f"GetLocalSlotItemInfoBySlotID SlotItemList InSlotID:{InSlotID} ItemID:{SlotItemList[InSlotID].ItemID} Count:{SlotItemList[InSlotID].Count}");
            return SlotItemList[InSlotID];
        }

        return FSlotItemInfo();
    }

    ///获取已经装备到槽位的物品总价值  TODO : 当前只计算服务上实际装备的物品价值，不包括本地模拟的还在购物车中的装备
    int32 GetSlotItemCarryingValue()
    {
        int32 Total = 0;
        for(auto SlotItem : SlotItemList)
        {
            FTableCfg_Item ItemCfg = GetItemCfgByItemID(SlotItem.GetValue().ItemID);
            int32 ItemPrice = ItemCfg.BaseCoinValue;
            int32 ItemCount = SlotItem.GetValue().Count;
            Total += ItemPrice * ItemCount;
        }

        return Total;
    }

    //根据ItemID获取装备栏中的物品数量
    int32 GetSlotItemCountByItemID(int32 InItemID)
    {
        for(auto& SlotItem : SlotItemList)
        {
            if(SlotItem.GetValue().ItemID == InItemID)
            {   
                return SlotItem.GetValue().Count;
            }
        }

        return 0;
    }

    //根据ItemCfgID（WeaponCfgID）判断是否已装备
    bool IsItemEquippedByCfgID(int32 InItemCfgID)
    {
        if(InItemCfgID <= 0)
        {
            return false;
        }

        // 获取该物品对应的SlotID
        int32 SlotID = GetSlotIDByItemID(InItemCfgID);
        if(SlotID <= 0)
        {
            // 该物品不能装备到任何槽位
            return false;
        }

        // 获取该槽位的装备信息（包括本地和服务器数据）
        FSlotItemInfo SlotItemInfo = GetAllSlotItemInfoBySlotID(SlotID);
        
        // 判断该槽位装备的物品ID是否匹配
        return SlotItemInfo.ItemID == InItemCfgID;
    }


//#endregion REGION ServerDataGetters

//#region REGION LocalOperator
    void ClearLocalSlotItemList()
    {
        LocalSlotItemList.Empty();
    }

    //镶嵌到Slot，此镶嵌操作只是客户端本地模拟，InItemID为对应 技能/物品 ID (增量装备)
    bool EquipToLocalSlot(int32 InSlotID, int32 InItemID, int32 InCount = 1)
    {
        if(!LocalSlotItemList.Contains(InSlotID))
        {
            FSlotItemInfo SlotItemInfo = FSlotItemInfo();
            SlotItemInfo.SlotID = InSlotID;
            SlotItemInfo.ItemID = InItemID;
            SlotItemInfo.Count = InCount;
            LocalSlotItemList.Add(InSlotID, SlotItemInfo);

        }
        else
        {
            LocalSlotItemList[InSlotID].ItemID = InItemID;
            LocalSlotItemList[InSlotID].Count += InCount;
        }
        
        LocalSlotChangedEvent.Broadcast();
        return true;
    }

    //增量卸下
    bool UnEquipToLocalSlot(int32 InSlotID, int32 InCount = 1)
    {
        if(!LocalSlotItemList.Contains(InSlotID))
        {
            return false;
        }

        //判断是否有足够数量
        if(LocalSlotItemList[InSlotID].Count > InCount)
        {
            LocalSlotItemList[InSlotID].Count -= InCount;
        }
        else
        {
            LocalSlotItemList.Remove(InSlotID);
        }

        LocalSlotChangedEvent.Broadcast();
        return true;
    }

    //装备到Slot，此装备操作会直接发送给服务器
    void EquipToSlot(int32 InSlotID, int32 InItemCfgID, int32 InCount = 1)
    {
        if(!IsItemUniqueIDAllowed(InSlotID, InItemCfgID))
        {
            Log("UNeonEquipmentSubsystem::EquipToSlot ItemID not allowed");
            return;
        }

        //服务器已装备
        FSlotItemInfo SlotItemInfo = SlotItemList[InSlotID];
        if(SlotItemInfo.ItemID == InItemCfgID && SlotItemInfo.SlotID == InSlotID && InCount == SlotItemInfo.Count)
        {
            Warning("UNeonEquipmentSubsystem::EquipToSlot Already Equip");
            return;
        }

        UC2SSlotEquipMsgObject Msg =NewObject(nullptr,UC2SSlotEquipMsgObject);
        Msg.SetSlotType(InSlotID);
        Msg.SetCfgID(InItemCfgID);
        Msg.SetCount(InCount);
        RequestC2SSlotEquipMsg(Msg);
    }

    //从Slot卸下，仅限于子弹能够卸下，其他通过装备协议会自动替换，此装备操作会直接发送给服务器
    void UnEquipToSlot(int32 InSlotID,int32 InCount = 1)
    {
        UC2SSlotUnequipMsgObject Msg =NewObject(nullptr,UC2SSlotUnequipMsgObject);
        Msg.SetSlotType(InSlotID);
        Msg.SetCount(InCount);
        RequestC2SSlotUnequipMsg(Msg);
    }

     //根据ItemID获取所有装备栏中的物品数量（包括本地模拟装备栏和服务器真实数据）
    int32 GetAllSlotItemCountByItemID(int32 InItemID)
    {
        int32 Count = 0;
        for(auto& SlotItem : LocalSlotItemList)
        {
            if(SlotItem.GetValue().ItemID == InItemID)
            {
                Count += SlotItem.GetValue().Count;
            }
        }

        for(auto& SlotItem : SlotItemList)
        {
            if(SlotItem.GetValue().ItemID == InItemID)
            {   
                Count += SlotItem.GetValue().Count;
            }
        }

        return Count;
    }


    //根据物品类型获取装备栏中的物品ID
    TArray<int32> GetItemIDArrByDetailType(EItemDetailType InType)
    {
        TArray<int32> Res;

        UDTAccessSystem DTMgr = UDTAccessSystem::Get();
        if(DTMgr == nullptr)
        {
            Log("UNeonEquipmentSubsystem::GetItemIDByDetailType DTMgr is null");
            return Res;
        }

        for(auto& SlotItem : LocalSlotItemList) 
        {
            FTableCfg_Item RowData;
            DTMgr.FindRow(n"Item", FName(String::Conv_IntToString(SlotItem.GetValue().ItemID)), RowData);
            if(RowData.DetailType == InType)
            {
                if(!Res.Contains(SlotItem.GetValue().ItemID))
                {
                    Res.Add(SlotItem.GetValue().ItemID);
                }
            }
        }

        for(auto& SlotItem : SlotItemList)
        {
            FTableCfg_Item RowData;
            DTMgr.FindRow(n"Item", FName(String::Conv_IntToString(SlotItem.GetValue().ItemID)), RowData);
            if(RowData.DetailType == InType)
            {
                if(!Res.Contains(SlotItem.GetValue().ItemID))
                {
                    Res.Add(SlotItem.GetValue().ItemID);
                }
            }
        }

        return Res;
    }

    //根据物品类型获取装备栏中的物品数量
    int32 GetAllSlotItemCountByDetailType(EItemDetailType InType)
    {
        TArray<int32> IDArr = GetItemIDArrByDetailType(InType);
        int32 TotalCount = 0;
        for(int32 ID : IDArr)
        {
            TotalCount += GetAllSlotItemCountByItemID(ID);
        }
        return TotalCount;
    }

    //批量请求装备物品
    void RequestBatchSlotItemInfo(TArray<FPurchaseItemData> SuccessList)
    {
        UC2SSlotBatchEquipMsgObject MsgObj = NewObject(nullptr, UC2SSlotBatchEquipMsgObject);
        bool bHasBuy = false;
        for(auto& ShopItem : SuccessList)
        {
            int32 ItemCfgID = UNeonClientSysMgr::Get().ShopDataSys.GetItemIDByGoodsID(ShopItem.GoodID);
            EQuipmentInCartFrom InCartFrom = NeonShoppingCartSys.ItemIDToCartInfoDic[ItemCfgID].InCartFrom;
            if(InCartFrom == EQuipmentInCartFrom::EquipmentSlot)
            {
                USlotItemInfoObject SlotItemInfo = MsgObj.AddSlotItemList();
                SlotItemInfo.SetSlotType(GetSlotIDByItemID(ItemCfgID));
                SlotItemInfo.SetCfgID(ItemCfgID);
                SlotItemInfo.SetCount(ShopItem.Count);
                bHasBuy = true;
            }
        }

        if(!bHasBuy) return;
        RequestC2SSlotBatchEquipMsg(MsgObj);
    }

    //根据SlotID获取武器红点信息
    FEquipmentErrorData GetErrorTipsDataBySlotID(int32 InSlotID)
    {
        FEquipmentErrorData Res = FEquipmentErrorData();

        UDTAccessSystem DTMgr = UDTAccessSystem::Get();
        if(DTMgr == nullptr)
        {
            Log("UNeonEquipmentSubsystem::GetErrorTipsDataBySlotID DTMgr is null");
            return Res;
        }

        TArray<int32> CheckSlotIDs;
        bool bIsSmallWeapon = InSlotID == SmallWeaponSlotID;
        CheckSlotIDs.Add(bIsSmallWeapon ? SmallWeaponSlotID : HeavyWeaponSlotID);
        CheckSlotIDs.Add(bIsSmallWeapon ? SmallWeaponBulletL1SlotID : HeavyWeaponBulletL1SlotID);
        // CheckSlotIDs.Add(bIsSmallWeapon ? SmallWeaponBulletL2SlotID : HeavyWeaponBulletL2SlotID);
        // CheckSlotIDs.Add(bIsSmallWeapon ? SmallWeaponBulletL3SlotID : HeavyWeaponBulletL3SlotID);

        bool bError = false;
        Log(f"UNeonEquipmentSubsystem::GetErrorTipsDataBySlotID -------------------------------------------------");
        for(int32 CheckSlotID : CheckSlotIDs)
        {
            FTableCfg_EquipmentSelection EqRowData;
            DTMgr.FindRow(n"EquipmentSelection", FName(String::Conv_IntToString(CheckSlotID)), EqRowData);
            if(EqRowData.SlotID != CheckSlotID)
            {
                continue;
            }
            
            FTableCfg_BackpackTypeLimit LimitRowData;
            if(!BackpackTypeLimitDic.Find(EqRowData.AllowType, LimitRowData))
            {
                continue;
            }

            int32 ItemCount = GetAllSlotItemCountByDetailType(LimitRowData.AllowType);
            FText WeaponTypeText = bIsSmallWeapon ? NeonL10N::GetCodeText("1107") : NeonL10N::GetCodeText("1108");
            if(ItemCount < LimitRowData.MinCarryQty)   //小于最小携带
            {
                Res.ErrorLevel = 0;
                Res.Msg = FText::Format(NeonL10N::GetCodeText("1114"), ItemCommonUtils::GetItemDetailTypeText(LimitRowData.AllowType), LimitRowData.MinCarryQty);
                bError = true;
                Log(f"UNeonEquipmentSubsystem::GetErrorTipsDataBySlotID CheckSlotID:{CheckSlotID} ErrorLevel 0");
                break;
            }
            else if(ItemCount < LimitRowData.LessQtyWarn)  //小于最小警告 & 大于等于最小携带
            {
                Res.ErrorLevel = 1;
                Res.Msg = bIsSmallWeapon ? NeonL10N::GetCodeText("1116") : NeonL10N::GetCodeText("1117");
                Log(f"UNeonEquipmentSubsystem::GetErrorTipsDataBySlotID CheckSlotID:{CheckSlotID} ErrorLevel 1");
                bError = true;
            }
            else
            {
                Res.ErrorLevel = bError ? Res.ErrorLevel : -1;
                Log(f"UNeonEquipmentSubsystem::GetErrorTipsDataBySlotID CheckSlotID:{CheckSlotID} ErrorLevel {Res.ErrorLevel}");
            }
        }
        Log(f"UNeonEquipmentSubsystem::GetErrorTipsDataBySlotID Result ErrorLevel:{Res.ErrorLevel}");
        Log(f"UNeonEquipmentSubsystem::GetErrorTipsDataBySlotID -------------------------------------------------");
        return Res;
    }


    //根据子弹CfgID获取仓库中的子弹数量，只取耐久为满的子弹
    int32 GetDepotBulletCountByCfgID(int32 InBulletCfgID)
    {
        TArray<UItem> BulletList = NeonDepotDataSys.GetDepotItemListByCfgID(InBulletCfgID);
        int32 TotalCount = 0;
        for(UItem Item : BulletList)
        {
            int32 TotalDurability = Item.GetCurDurability();
            int32 MaxDurability = Item.GetMaxDurability();
            if(TotalDurability == MaxDurability)
            {
                TotalCount++;
            }
        }

        return TotalCount;
    }

//#endregion REGION LocalOperator

//#region REGION MessageHandlers
    //批量购买成功后装备
    UFUNCTION()
    void OnPurchaseSuccess(TArray<FPurchaseItemData> SuccessList)
    {
        RequestBatchSlotItemInfo(SuccessList);

        //清空背包购物车
        NeonShoppingCartSys.ClearCart(EQuipmentInCartFrom::EquipmentSlot);

        ClearLocalSlotItemList();
    }


    //S2CSlotListReadMsg
    void OnReceiveS2CSlotListReadMsg(US2CSlotListReadMsgObject InMsgObj)
    {
        US2CSlotListReadMsgObject MsgObj = InMsgObj;
        if(MsgObj.IsNull_())
        {
            Log("UNeonEquipmentSubsystem::OnReceiveS2CSlotListReadMsg MsgObj is null");
            return;
        }

        if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
            return;
        }

        Log("UNeonEquipmentSubsystem::OnReceiveS2CSlotListReadMsg Receive Msg");
        int32 ErrorCode = MsgObj.GetErrorCode();
        if (ErrorCode != UProtoErrorCode::Success())
        {
            Log("UNeonEquipmentSubsystem::OnReceiveS2CSlotListReadMsg ErrorCode: " + ErrorCode);
            return;
        }
        int32 SlotCount = MsgObj.SizeSlotItemList();
        for (int32 i = 0; i < SlotCount; ++i)
        {
            USlotItemInfoObject SlotInfoObj = MsgObj.GetSlotItemList(i);
            if (SlotInfoObj.IsNull_())
            {
                Log("UNeonEquipmentSubsystem::OnReceiveS2CSlotListReadMsg SlotInfoObj is null at index: " + i);
                continue;
            }
            FSlotItemInfo SlotInfo = FSlotItemInfo();
            SlotInfo.SlotID = SlotInfoObj.GetSlotType(); 
            SlotInfo.ItemID = SlotInfoObj.GetCfgID();
            SlotInfo.Count = SlotInfoObj.GetCount();
            SlotItemList.Add(SlotInfo.SlotID, SlotInfo);
        }

        SlotListEvent.Broadcast();
    }

    //S2CSlotListNotifyMsg
    void OnReceiveS2CSlotListNotifyMsg(US2CSlotListNotifyMsgObject InMsgObj)
    {
        US2CSlotListNotifyMsgObject MsgObj = InMsgObj;
        if(MsgObj.IsNull_())
        {
            Log("UNeonEquipmentSubsystem::OnReceiveS2CSlotListNotifyMsg MsgObj is null");
            return;
        }
        
        Log("UNeonEquipmentSubsystem::OnReceiveS2CSlotListNotifyMsg Receive Msg");
        int32 SlotCount = MsgObj.SizeSlotItemList();
        for (int32 i = 0; i < SlotCount; ++i)
        {
            USlotItemInfoObject SlotInfoObj = MsgObj.GetSlotItemList(i);
            if (SlotInfoObj.IsNull_())
            {
                Log("UNeonEquipmentSubsystem::OnReceiveS2CSlotListNotifyMsg SlotInfo is null at index: " + i);
                continue;
            }
            FSlotItemInfo SlotInfo = FSlotItemInfo();
            SlotInfo.SlotID = SlotInfoObj.GetSlotType(); 
            SlotInfo.ItemID = SlotInfoObj.GetCfgID();
            SlotInfo.Count = SlotInfoObj.GetCount();
            SlotItemList.Add(SlotInfo.SlotID, SlotInfo);
        }

        SlotListEvent.Broadcast();
    }

    //C2SSlotEquipMsg
    void RequestC2SSlotEquipMsg(UC2SSlotEquipMsgObject& InMsgObj)
    {
        if(InMsgObj.IsNull_())
        {
            Log("UNeonEquipmentSubsystem::RequestC2SSlotEquipMsg InMsgObj is null");
            return;
        }
        ClientGameUitls::SendPbMesgToGameServer(InMsgObj);
    }

    //S2CSlotEquipMsg
    void OnReceiveS2CSlotEquipMsg(US2CSlotEquipMsgObject InMsgObj)
    {
        US2CSlotEquipMsgObject MsgObj = InMsgObj;
        if(MsgObj.IsNull_())
        {
            Log("UNeonEquipmentSubsystem::OnReceiveS2CSlotEquipMsg MsgObj is null");
            return;
        }

        if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
            return;
        }
        
        Log("UNeonEquipmentSubsystem::OnReceiveS2CSlotEquipMsg Receive Msg");
        int32 ErrorCode = MsgObj.GetErrorCode();
        if (ErrorCode != UProtoErrorCode::Success())
        {
            Log("UNeonEquipmentSubsystem::OnReceiveS2CSlotEquipMsg ErrorCode: " + ErrorCode);
            return;
        }
        SlotEquipEvent.Broadcast();
    }

    //C2SSlotUnequipMsg
    void RequestC2SSlotUnequipMsg(UC2SSlotUnequipMsgObject& InMsgObj)
    {
        if(InMsgObj.IsNull_())
        {
            Log("UNeonEquipmentSubsystem::RequestC2SSlotUnequipMsg InMsgObj is null");
            return;
        }
        ClientGameUitls::SendPbMesgToGameServer(InMsgObj);
    }

    //S2CSlotUnequipMsg
    void OnReceiveS2CSlotUnequipMsg(US2CSlotUnequipMsgObject InMsgObj)
    {
        US2CSlotUnequipMsgObject MsgObj = InMsgObj;
        if(MsgObj.IsNull_())
        {
            Log("UNeonEquipmentSubsystem::OnReceiveS2CSlotUnequipMsg MsgObj is null");
            return;
        }

        if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
            return;
        }
        
        Log("UNeonEquipmentSubsystem::OnReceiveS2CSlotUnequipMsg Receive Msg");
        int32 ErrorCode = MsgObj.GetErrorCode();
        if (ErrorCode != UProtoErrorCode::Success())
        {
            Log("UNeonEquipmentSubsystem::OnReceiveS2CSlotUnequipMsg ErrorCode: " + ErrorCode);
            return;
        }
        SlotUnequipEvent.Broadcast();
    }

    //C2SSlotBatchEquipMsg
    void RequestC2SSlotBatchEquipMsg(UC2SSlotBatchEquipMsgObject& InMsgObj)
    {
        if(InMsgObj.IsNull_())
        {
            Log("UNeonEquipmentSubsystem::RequestC2SSlotBatchEquipMsg InMsgObj is null");
            return;
        }
        ClientGameUitls::SendPbMesgToGameServer(InMsgObj);
    }

    //S2CSlotBatchEquipMsg
    void OnReceiveS2CSlotBatchEquipMsg(US2CSlotBatchEquipMsgObject InMsgObj)
    {
        US2CSlotBatchEquipMsgObject MsgObj = InMsgObj;
        if(MsgObj.IsNull_())
        {
            Log("UNeonEquipmentSubsystem::OnReceiveS2CSlotBatchEquipMsg MsgObj is null");
            return;
        }

        if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
            return;
        }

        Log("UNeonEquipmentSubsystem::OnReceiveS2CSlotBatchEquipMsg Receive Msg");

        auto ErrCode = InMsgObj.GetErrorCode();
        if(ErrCode != 0)
        {
            ClientGameUitls::ShowErrorCodeTip(ErrCode);
            return;
        }

        int32 SuccessCount = MsgObj.SizeSuccessList();
        for (int32 i = 0; i < SuccessCount; ++i)
        {
            USlotItemInfoObject SlotInfoObj = MsgObj.GetSuccessList(i);
            if (SlotInfoObj.IsNull_())
            {
                Log("UNeonEquipmentSubsystem::OnReceiveS2CSlotBatchEquipMsg Success Equip SlotInfo is null at index: " + i);
                continue;
            }
        }

        int32 FailedCount = MsgObj.SizeFailureList();
        for (int32 i = 0; i < FailedCount; ++i)
        {
            USlotItemInfoObject SlotInfo = MsgObj.GetFailureList(i);
            if (SlotInfo.IsNull_())
            {
                Log("UNeonEquipmentSubsystem::OnReceiveS2CSlotBatchEquipMsg Failed Equip SlotInfo is null at index: " + i);
                continue;
            }
        }
    }
//#endregion REGION MessageHandlers

}
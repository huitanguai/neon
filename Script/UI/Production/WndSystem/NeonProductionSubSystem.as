// 收到已解锁生产功能列表回包时的广播（供 WndData 等监听并刷新列表）
event void FCraftItemListRspReceived();
// 收到解锁生产物品回包时的广播（供 WndData 刷新列表、ProductionModelPanel 刷新解锁按钮状态）
event void FCraftUnlockRspReceived();
// 收到生产物品回包且成功时的广播（供 ProductionModelPanel 刷新按钮状态等）
event void FCraftItemRspSuccess();
// 收到回收物品回包且成功时的广播（供 RecoverModelPanel 刷新界面等）
event void FRecycleItemRspSuccess();

// 生产/回收系统子系统
class UNeonProductionSubSystem : UScriptSystemBase
{
    // 依赖的其他子系统引用
    private UNeonWeaponDataSubsystem ItemDataSys = nullptr;
    private UNeonDepotDataSubsystem DepotSys = nullptr;
    private UShopDataSystem ShopDataSys = nullptr;
    private UNeonItemTrackingSystem ItemTrackSys = nullptr;

    // 已解锁生产功能列表回包收到时广播
    FCraftItemListRspReceived CraftItemListRspReceived;
    // 解锁生产物品回包收到时广播
    FCraftUnlockRspReceived CraftUnlockRspReceived;
    // 生产物品回包成功时广播
    FCraftItemRspSuccess CraftItemRspSuccess;
    // 回收物品回包成功时广播
    FRecycleItemRspSuccess RecycleItemRspSuccess;

    // 已解锁生产功能的物品配置ID列表（来自 CSCraftItemListRsp）
    private TArray<int32> UnlockedCraftItemCfgIDList;
    // 当前请求解锁的物品配置ID（用于收到 CSCraftUnlockRsp 时写入本地列表）
    private int32 PendingUnlockItemCfgID = 0;

    UFUNCTION(BlueprintOverride)
    protected void OnPostInit()
    {
        Log("UNeonProductionSubSystem::OnPostInit");
    }

    UFUNCTION(BlueprintOverride)
    protected void OnAllScriptSysteFinishInit()
    {
        Log("UNeonProductionSubSystem::OnAllScriptSysteFinishInit");

        auto ClientSysMgr = UNeonClientSysMgr::Get();
        ItemDataSys = ClientSysMgr.NeonWeaponDataSys;
        DepotSys = ClientSysMgr.NeonDepotSys;
        ShopDataSys = ClientSysMgr.ShopDataSys;
        ItemTrackSys = ClientSysMgr.NeonItemTrackSys;
    }

    UFUNCTION(BlueprintOverride)
    protected void OnPreDestroy()
    {
        Log("UNeonProductionSubSystem::OnPreDestroy");

        ItemDataSys = nullptr;
        DepotSys = nullptr;
        ShopDataSys = nullptr;
        ItemTrackSys = nullptr;
        UnlockedCraftItemCfgIDList.Empty();
        PendingUnlockItemCfgID = 0;
    }

    // 请求已解锁生产功能的物品配置ID列表
    void RequestCraftItemListReq()
    {
        auto MsgObject = Cast<UCSCraftItemListReqObject>(NewObject(this, UCSCraftItemListReqObject));
        if(!MsgObject.IsValid_())
        {
            return;
        }
        ClientGameUitls::SendPbMesgToGameServer(MsgObject);
    }

    // 收到已解锁生产功能列表回包
    void OnReceiveCraftItemListRsp(UCSCraftItemListRspObject InMsgObj)
    {
        if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
            return;
        }
        UnlockedCraftItemCfgIDList.Empty();
        int32 Len = InMsgObj.SizeItemCfgIDList();
        for(int32 i = 0; i < Len; i++)
        {
            int32 CfgID = InMsgObj.GetItemCfgIDList(i);
            UnlockedCraftItemCfgIDList.Add(CfgID);
        }

        CraftItemListRspReceived.Broadcast();
    }

    // 是否已解锁该物品的生产功能
    bool IsCraftUnlocked(int32 ItemCfgID) const
    {
        return UnlockedCraftItemCfgIDList.Contains(ItemCfgID);
    }

    // 请求解锁生产物品功能
    bool RequestCraftUnlockReq(int32 ItemCfgID)
    {
        if(ItemCfgID <= 0)
        {
            return false;
        }
        auto MsgObject = Cast<UCSCraftUnlockReqObject>(NewObject(this, UCSCraftUnlockReqObject));
        if(!MsgObject.IsValid_())
        {
            return false;
        }
        MsgObject.SetItemCfgID(ItemCfgID);
        PendingUnlockItemCfgID = ItemCfgID;
        ClientGameUitls::SendPbMesgToGameServer(MsgObject);
        return true;
    }

    // 收到解锁生产物品回包（回包带 ItemCfgID）
    void OnReceiveCraftUnlockRsp(UCSCraftUnlockRspObject InMsgObj)
    {
        if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
            PendingUnlockItemCfgID = 0;
            return;
        }
        int32 UnlockedCfgID = InMsgObj.GetItemCfgID();
        if(UnlockedCfgID > 0 && !UnlockedCraftItemCfgIDList.Contains(UnlockedCfgID))
        {
            UnlockedCraftItemCfgIDList.Add(UnlockedCfgID);
        }
        PendingUnlockItemCfgID = 0;
        CraftUnlockRspReceived.Broadcast();
        ClientGameUitls::ShowCommonTips(FText::FromString("解锁成功"));
    }

    // 对外暴露的追踪接口封装（生产系统类型）
    bool IsTracked(int32 ItemCfgID) const
    {
        if(!ItemTrackSys.IsValid_())
        {
            return false;
        }
        return ItemTrackSys.IsTrackedByType(ItemCfgID, ENeonItemTrackSystemType::Craft_Lobby);
    }

    void SetTracked(int32 ItemCfgID, bool bTracked)
    {
        if(!ItemTrackSys.IsValid_())
        {
            return;
        }

        if(bTracked)
        {
            ItemTrackSys.RequestCSTraceSettingReq(ItemCfgID, ENeonItemTrackSystemType::Craft_Lobby);
        }
        else
        {
            ItemTrackSys.RequestCSTraceCancelReq(ItemCfgID, ENeonItemTrackSystemType::Craft_Lobby);
        }
    }

    // 生产条件检查：需已解锁生产功能且材料充足（按 ItemCompose 材料表）
    bool CanProduceItem(int32 ItemCfgID, int32 Count)
    {
        if(ItemCfgID <= 0 || Count <= 0)
        {
            return false;
        }
        if(!IsCraftUnlocked(ItemCfgID))
        {
            return false;
        }
        if(!DepotSys.IsValid_())
        {
            return false;
        }
        TArray<FItemPartsInfo> PartsList = DTConfigUtil::GetItemComposePartsList(ItemCfgID);
        for(auto Part : PartsList)
        {
            int32 NeedNum = Part.ItemNum * Count;
            int32 HaveNum = DepotSys.GetDepotItemNumByCfgId(Part.ItemCfgID);
            if(HaveNum < NeedNum)
            {
                return false;
            }
        }
        return true;
    }

    // 根据ItemCfgID获取已拥有的数量
    int32 GetOwnedItemNum(int32 ItemCfgID) const
    {
        if(!DepotSys.IsValid_())
        {
            return 0;
        }
        return DepotSys.GetDepotItemNumByCfgId(ItemCfgID);
    }

    // 发起生产请求（发送 CSCraftItemReq）
    bool RequestCraftItemReq(int32 ItemCfgID, int32 ItemNum)
    {
        if(ItemCfgID <= 0 || ItemNum <= 0)
        {
            return false;
        }
        if(!CanProduceItem(ItemCfgID, ItemNum))
        {
            return false;
        }
        auto MsgObject = Cast<UCSCraftItemReqObject>(NewObject(this, UCSCraftItemReqObject));
        if(!MsgObject.IsValid_())
        {
            return false;
        }
        MsgObject.SetItemCfgID(ItemCfgID);
        MsgObject.SetItemNum(ItemNum);
        ClientGameUitls::SendPbMesgToGameServer(MsgObject);
        return true;
    }

    // 收到生产物品回包
    void OnReceiveCraftItemRsp(UCSCraftItemRspObject InMsgObj)
    {
        if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
            return;
        }

        // 直接使用回包中的 ItemList 数据弹出生产奖励弹窗
        int32 Len = InMsgObj.SizeItemList();
        for(int32 i = 0; i < Len; ++i)
        {
            UInventoryItemInfoObject ItemObj = InMsgObj.GetItemList(i);
            if(!ItemObj.IsValid_())
            {
                continue;
            }
            int32 RewardItemCfgID = ItemObj.GetItemCfgID();
            int32 RewardItemNum = ItemObj.GetItemNum();
            if(RewardItemCfgID <= 0 || RewardItemNum <= 0)
            {
                continue;
            }

            auto BaseWndData = ViewUtil::GetOrCreateWndData(GameMainWndName::ProductionPopupProduction);
            UProductionRewardsPopupWndData PopupData = Cast<UProductionRewardsPopupWndData>(BaseWndData);
            if(PopupData.IsValid_())
            {
                PopupData.SetReward(RewardItemCfgID, RewardItemNum);
            }
            ViewUtil::ShowWnd(GameMainWndName::ProductionPopupProduction);
            break;
        }

        // 通知生产面板刷新按钮等状态
        CraftItemRspSuccess.Broadcast();
    }

    // 对外封装：制作物品（与面板调用保持一致）
    bool RequestProduceItem(int32 ItemCfgID, int32 Count)
    {
        return RequestCraftItemReq(ItemCfgID, Count);
    }

    // 回收：发送 CSRecycleItemReq，ItemList 只发 ItemCfgID 和 ItemNum
    bool RequestRecycleItemReq(TArray<FInventoryItemInfo> ItemList)
    {
        if(ItemList.Num() == 0)
        {
            return false;
        }
        auto MsgObject = Cast<UCSRecycleItemReqObject>(NewObject(this, UCSRecycleItemReqObject));
        if(!MsgObject.IsValid_())
        {
            return false;
        }
        for(auto Item : ItemList)
        {
            UInventoryItemInfoObject ItemObj = MsgObject.AddItemList();
            if(ItemObj.IsValid_())
            {
                ItemObj.SetItemInstanceID(Item.ItemInstanceID);
                ItemObj.SetItemNum(Item.ItemNum);
            }
        }
        ClientGameUitls::SendPbMesgToGameServer(MsgObject);
        return true;
    }

    // 收到回收物品回包
    void OnReceiveRecycleItemRsp(UCSRecycleItemRspObject InMsgObj)
    {
        if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
            return;
        }

        // 组装回收获得奖励列表，弹出 ProductionPopupRecover
        TArray<FProductionRewardEntry> RewardList;
        int32 Len = InMsgObj.SizeItemList();
        for(int32 i = 0; i < Len; ++i)
        {
            UInventoryItemInfoObject ItemObj = InMsgObj.GetItemList(i);
            if(!ItemObj.IsValid_())
            {
                continue;
            }
            int32 RewardItemCfgID = ItemObj.GetItemCfgID();
            int32 RewardItemNum = ItemObj.GetItemNum();
            if(RewardItemCfgID <= 0 || RewardItemNum <= 0)
            {
                continue;
            }

            FProductionRewardEntry Entry;
            Entry.ItemCfgID = RewardItemCfgID;
            Entry.Count = RewardItemNum;
            RewardList.Add(Entry);
        }

        if(RewardList.Num() > 0)
        {
            auto BaseWndData = ViewUtil::GetOrCreateWndData(GameMainWndName::ProductionPopupRecover);
            URecoverRewardsPopupWndData PopupData = Cast<URecoverRewardsPopupWndData>(BaseWndData);
            if(PopupData.IsValid_())
            {
                PopupData.SetRewards(RewardList);
            }
            ViewUtil::ShowWnd(GameMainWndName::ProductionPopupRecover);
        }

        // 通知界面（如 RecoverModelPanel）刷新展示
        RecycleItemRspSuccess.Broadcast();
    }

    // 回收相关接口
    bool CanRecoverItem(int64 ItemUUID, int32 Count)
    {
        return ItemUUID > 0 && Count > 0;
    }

    bool RequestRecoverItem(int64 ItemUUID, int32 Count)
    {
        if(!CanRecoverItem(ItemUUID, Count))
        {
            return false;
        }
        TArray<FInventoryItemInfo> ItemList;
        FInventoryItemInfo Info;
        Info.ItemInstanceID = ItemUUID;
        Info.ItemNum = Count;
        ItemList.Add(Info);
        return RequestRecycleItemReq(ItemList);
    }

    bool HasBlueprint(int32 ItemCfgID) const
    {
        FTableCfg_ItemCompose ComposeCfg = DTConfigUtil::GetItemComposeCfgByResultItemID(ItemCfgID);
        if(ComposeCfg.UnlockItem > 0)
        {
            return DepotSys.GetDepotItemNumByCfgId(ComposeCfg.UnlockItem) > 0;
        }
        return false;
    }
}


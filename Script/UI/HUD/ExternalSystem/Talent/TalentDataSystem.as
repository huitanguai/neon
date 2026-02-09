// event void BatchItemPurchaseSuccessEvent(TArray<FPurchaseItemData> SuccessList);
event void FUpgradeTalentDataEvent();
// event void FOnTalentItemListDataChangedEvent();

USTRUCT()
struct FConditionGroupTalents
{
	TArray<FTableCfg_Talent> Talents;
}

struct FTalentInfo
{
    int32 TalentId = -1;  // 天赋ID
    int32 TalentLevel;    // 天赋等级
    int32 TalentState;    // 天赋状态
	int32 EnoughItemUpgrade;    // 是否能升级
}


/** 天赋数据管理器 */
class UTalentDataSystem : UScriptSystemBase
{
	// 天赋配置索引：TalentId → FTableCfg_Talent
	TMap<int32, FTableCfg_Talent> TalentId2TalentData;
	TMap<int32, FConditionGroupTalents> GroupedByCondition;
	private const FName _TalentItemTableName = n"Talent";

	private const FName _ConditionDetailTableName = n"ConditionDetail";
	TMap<int32, FTableCfg_ConditionDetail> ConditionId2ConditionDetailData;

	TMap<int32, FTalentInfo> TalentId2TalentInfo;

	FUpgradeTalentDataEvent UpgradeTalentDataEvent;
	UFUNCTION(BlueprintOverride)
	protected void OnPostInit()
	{
		InitCachData();
	}

	UFUNCTION(BlueprintOverride)
	protected void OnPreDestroy()
	{
	}

	private void InitCachData()
	{
		TalentId2TalentData.Empty();
 		ConditionId2ConditionDetailData.Empty();

		// 读表，建立索引。
		auto DTReadSys = UDTAccessSystem::Get();
		auto AllItemStrID = DTReadSys.GetAllRowNames(_TalentItemTableName);
		for (const auto& ItemStrID : AllItemStrID)
		{
			FTableCfg_Talent ItemData;
			DTReadSys.FindRow(_TalentItemTableName, ItemStrID, ItemData);

			TalentId2TalentData.Add(ItemData.TalentId, ItemData);
			// 找到对应组，不存在则创建
			FConditionGroupTalents& Group = GroupedByCondition.FindOrAdd(ItemData.ConditionGroup);
			Group.Talents.Add(ItemData);
		}

		// 天赋任务表测试用
		auto ConditionDetailStrID = DTReadSys.GetAllRowNames(_ConditionDetailTableName);
		for (const auto& ItemStrID : ConditionDetailStrID)
		{
			FTableCfg_ConditionDetail ItemData;
			DTReadSys.FindRow(_ConditionDetailTableName, ItemStrID, ItemData);
			ConditionId2ConditionDetailData.Add(ItemData.ConditionId, ItemData);
		}
	}

	// 取 ConditionGroup 分组的天赋
	FConditionGroupTalents GetTalentGroupedByTalentTableCfg(int32 TalentGrouped) const
	{
		if (GroupedByCondition.Num() > TalentGrouped)
		{
			return GroupedByCondition[TalentGrouped];
		}
		else 
		{
			return FConditionGroupTalents();
		}
	}

	// 根据TalentId 获取天赋数据.
	FTableCfg_Talent GetTalentIdByTalentTableCfg(int32 TalentId) const
	{
		FTableCfg_Talent TalentData;
		TalentId2TalentData.Find(TalentId, TalentData);
		return TalentData;
	}

	// 根据ConditionId 获取天赋任务.
	FTableCfg_ConditionDetail GetConditionIdByConditionDetailTableCfg(int32 ConditionId) const
	{
		FTableCfg_ConditionDetail ConditionDetailData;
		ConditionId2ConditionDetailData.Find(ConditionId, ConditionDetailData);
		return ConditionDetailData;
	}

	// 向服务器请求初始的天赋数据。
	void RequestTalentInitDataFromServer()
	{
		auto MsgObject = Cast<UCSQueryTalentListReqObject>(NewObject(this, UCSQueryTalentListReqObject));
		ClientGameUitls::SendPbMesgToGameServer(MsgObject);
	}

	// 收到服务器返回的天赋数据
    void OnReceiveTalentMsg(UCSQueryTalentListRspObject InMsgObj)
    {
        if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
            return;
        }

        // 处理接收到的天赋数据
        ProcessReceivedTalentData(InMsgObj);
    }

 	private void ProcessReceivedTalentData(UCSQueryTalentListRspObject InMsgObj)
    {
        TArray<FTableCfg_Talent> NewTalentInfoList;
        TMap<int32, int32> TalentIDToIndex;

        int32 Size = InMsgObj.SizeTalentInfoList();
        NewTalentInfoList.Reserve(Size);

		TalentId2TalentInfo.Empty();
        for(int32 i = 0; i < Size; i++)
        {
            auto TalentInfoObj = InMsgObj.GetTalentInfoList(i);
            if (!IsValid(TalentInfoObj))
            {
                continue;
            }

            // 解析单个角色信息
            FTalentInfo TalentData = ParseTalentInfoFromMessage(TalentInfoObj);
            if (TalentData.TalentId <= 0)
            {
                continue;
            }
			TalentId2TalentInfo.Add(TalentData.TalentId, TalentData);
        }
    }
    
	// 从消息对象解析角色信息
    private FTalentInfo ParseTalentInfoFromMessage(UTalentInfoObject TalentInfoObj)
    {
        FTalentInfo TalentData;
       	TalentData.TalentId= TalentInfoObj.GetTalentId();
      	TalentData.TalentLevel = TalentInfoObj.GetTalentLevel();
		TalentData.TalentState = TalentInfoObj.GetTalentStatus();
		TalentData.EnoughItemUpgrade = TalentInfoObj.GetEnoughItemUpgrade();
        return TalentData;
    }

	// 向服务器请求升级天赋
	void RequestUpgradeTalentFromServer(int32 TalentId)
	{
		auto MsgObject = Cast<UCSUpgradeTalentReqObject>(NewObject(this, UCSUpgradeTalentReqObject));
		MsgObject.SetTalentId(TalentId);
		ClientGameUitls::SendPbMesgToGameServer(MsgObject);
	}

	// 收到服务器返回的升级数据
    void OnReceiveUpgradeTalentMsg(UCSUpgradeTalentRspObject InMsgObj)
    {
        if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
            return;
        }

        // 处理接收到的天赋数据
        ProcessReceivedUpgradeTalentData(InMsgObj);
		UpgradeTalentDataEvent.Broadcast();
    }

	private void ProcessReceivedUpgradeTalentData(UCSUpgradeTalentRspObject InMsgObj)
    {
        TArray<FTableCfg_Talent> NewTalentInfoList;
        TMap<int32, int32> TalentIDToIndex;

			//InMsgObj.SizeTalentInfo GetTalentInfo
        int32 Size = InMsgObj.SizeTalentInfoList();
        NewTalentInfoList.Reserve(Size);

		TalentId2TalentInfo.Empty();
        for(int32 i = 0; i < Size; i++)
        {
            auto TalentInfoObj = InMsgObj.GetTalentInfoList(i);
            if (!IsValid(TalentInfoObj))
            {
                continue;
            }

            // 解析单个角色信息
            FTalentInfo TalentData = ParseTalentInfoFromMessage(TalentInfoObj);
            if (TalentData.TalentId <= 0)
            {
                continue;
            }
			TalentId2TalentInfo.Add(TalentData.TalentId, TalentData);
        }
    }

	// 	UC2STalentBatchItemPurchaseMsgObject MsgObject = Cast<UC2STalentBatchItemPurchaseMsgObject>(NewObject(this, UC2STalentBatchItemPurchaseMsgObject));
	// 	for (auto& Elem : NeonTalentpingCartSys.ItemIDToCartInfoDic)
	// 	{
	// 		//只关心要买的商品
	// 		auto ItemGoodsID = GetItemGoodsIDInTalent(Elem.GetKey());//GetItemGoodsIDInTalent(Elem.GetKey(), DefaultTalentCfgID);
	// 		if (ItemGoodsID != 0)
	// 		{
	// 			FTableCfg_TalentItem TalentCfg = DTConfigUtil::GetTalentItemCfgByGoodsID(ItemGoodsID);
	// 			int32 ItemCount = Elem.GetValue().Count;
	// 			auto Obj = MsgObject.AddParams();
	// 			Obj.SetCount(ItemCount);
	// 			Obj.SetTalentID(TalentCfg.TalentID);
	// 			Obj.SetGoodsID(TalentCfg.ID);
	// 		}
	// 	}

	// 	if (MsgObject.IsNull_())
	// 	{
	// 		Warning(f"RequestC2STalentBatchItemPurchaseMsg MsgObject is NUll");
	// 		return;
	// 	}

	// 	ClientGameUitls::SendPbMesgToGameServer(MsgObject);
	// }

	// /**批量购买协议-回包 */
	// void OnReceiveS2CTalentBatchItemPurchaseMsg(US2CTalentBatchItemPurchaseMsgObject InMsgObj)
	// {
	// 	int32 ErrorCode = InMsgObj.GetErrorCode();
	// 	if (ErrorCode != UProtoErrorCode::Success())
	// 	{
	// 		Warning(f"OnReceiveS2CTalentBatchItemPurchaseMsg ErrorCode:{ErrorCode}");
	// 		ClientGameUitls::ShowErrorCodeTip(ErrorCode);
	// 		return;
	// 	}

	// 	int32 PurchaseSuccessLen = InMsgObj.SizeSuccessList();
	// 	int32 PurchaseFailedLen = InMsgObj.SizeFailureList();
	// 	Log(f"OnReceiveS2CTalentBatchItemPurchaseMsg SuccessLen:{PurchaseSuccessLen} FailedLen:{PurchaseFailedLen}");

	// 	// 更新购买记录
	// 	int32 TalentItemBuyRecordLen = InMsgObj.SizePurchaseRecordList();
	// 	for(int32 i = 0; i < TalentItemBuyRecordLen; ++i)
	// 	{
	// 		auto BuyRecordObj = InMsgObj.GetPurchaseRecordList(i);
	// 		auto ItemGoodsID = BuyRecordObj.GetGoodsID();
	// 		auto TotalBuyCount = BuyRecordObj.GetPurchaseCount();
	// 		_GoodsID2CurBuyNum.Add(ItemGoodsID, TotalBuyCount);
	// 		Log(f"成功从商城批量购买物品, ItemGoodsID:{ItemGoodsID}, TotalBuyCount:{TotalBuyCount}");
	// 	}

	// 	// 成功列表
	// 	BatchPurchseSuccessList.Empty();
	// 	for (int32 i = 0; i < PurchaseSuccessLen; ++i)
	// 	{
	// 		UTalentItemPurchaseParamObject ItemInfo = InMsgObj.GetSuccessList(i);
	// 		if (ItemInfo != nullptr)
	// 		{
	// 			int32 GoodID = ItemInfo.GetGoodsID();
	// 			int32 TalentID = ItemInfo.GetTalentID();
	// 			int32 Count = ItemInfo.GetCount();
	// 			Log(f"OnReceiveS2CTalentBatchItemPurchaseMsg Success! GoodID:{GoodID} TalentID:{TalentID} Count:{Count}");
	// 			FPurchaseItemData ItemData = FPurchaseItemData(GoodID, TalentID, Count);
	// 			BatchPurchseSuccessList.Add(ItemData);
	// 		}
	// 	}
	// 	BatchPurchaseSuccessEvent.Broadcast(BatchPurchseSuccessList);

	// 	// 失败列表
	// 	BatchPurchseFailedList.Empty();
	// 	for (int32 i = 0; i < PurchaseFailedLen; ++i)
	// 	{
	// 		UTalentItemPurchaseParamObject ItemInfo = InMsgObj.GetFailureList(i);
	// 		if (ItemInfo != nullptr)
	// 		{
	// 			int32 GoodID = ItemInfo.GetGoodsID();
	// 			int32 TalentID = ItemInfo.GetTalentID();
	// 			int32 Count = ItemInfo.GetCount();
	// 			auto ItemName = DTConfigUtil::GetItemCfgByID(_GoodsID2ItemID[GoodID]).Name;
	// 			auto RawText = NeonL10N::GetCodeText("BuyFailed");
	// 			ClientGameUitls::ShowCommonTips(FText::Format(RawText, ItemName));
	// 			Error(f"OnReceiveS2CTalentBatchItemPurchaseMsg Failed! GoodID:{GoodID} TalentID:{TalentID} Count:{Count}");
	// 			FPurchaseItemData ItemData = FPurchaseItemData(GoodID, TalentID, Count);
	// 			BatchPurchseFailedList.Add(ItemData);
	// 		}
	// 	}
	// 	BatchPurchaseFailedEvent.Broadcast(BatchPurchseFailedList);

	// 	if(PurchaseSuccessLen > 0)
	// 	{
	// 		OnTalentItemListDataChanged.Broadcast();
	// 	}
	// }

	// /**下架商品列表-请求*/
	// void RequestC2STalentGoodsShelvesOffListReadMsg()
	// {
	// 	UC2STalentGoodsShelvesOffListReadMsgObject MsgObject = Cast<UC2STalentGoodsShelvesOffListReadMsgObject>
	// 	(NewObject(this, UC2STalentGoodsShelvesOffListReadMsgObject));
	// 	MsgObject.SetTalentID(0);
	// 	ClientGameUitls::SendPbMesgToGameServer(MsgObject);
	// }

	// /**下架商品列表-回包 */
	// void OnReceiveS2CTalentGoodsShelvesOffListReadMsg(US2CTalentGoodsShelvesOffListReadMsgObject InMsgObj)
	// {
	// 	int32 ErrorCode = InMsgObj.GetErrorCode();
	// 	if (ErrorCode != UProtoErrorCode::Success())
	// 	{
	// 		Warning(f"OnReceiveS2CTalentGoodsShelvesOffListReadMsg ErrorCode:{ErrorCode}");
	// 		ClientGameUitls::ShowErrorCodeTip(ErrorCode);
	// 		return;
	// 	}
		
	// 	InitCachData();

	// 	TArray<int32> TempArr;
	// 	for(int i = 0; i < InMsgObj.SizeGoodsIDList(); i++)
	// 	{
	// 		int32 OffGoodID = InMsgObj.GetGoodsIDList(i);
	// 		TempArr.Add(OffGoodID);
	// 		_GoodsID2TalentID.Remove(OffGoodID);
	// 		_GoodsID2ItemID.Remove(OffGoodID);
	// 	}

	// 	OnTalentItemListDataChanged.Broadcast();
	// }

}
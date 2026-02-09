// // event void BatchItemPurchaseSuccessEvent(TArray<FPurchaseItemData> SuccessList);
// event void FUpgradeRecordDataEvent();
// // event void FOnRecordItemListDataChangedEvent();

// USTRUCT()
// struct FConditionGroupRecords
// {
// 	TArray<FTableCfg_Record> Records;
// }

struct FRecordInfo
{
	int64 start_time 	= 1;     //对局开始时间
    int64 end_time 		= 2;     //对局结束时间
    int32 result 		= 3;     //对局结果，
    int32 character_id 	= 4;     //英雄id
    int32 map_id 		= 5;     //地图编号
    int32 difficulty 	= 6;     //难度
	int32 obtain		= 7;	 //收获
	int32 benefit		= 8;	 //盈亏
	int32 level			= 9;	 //评级

	// 需要比较运算符用于排序 (Angelscript通常支持这种方式排序数组)
	// 如果不支持，可能需要传入一个比较用的Lambda/委托
	int opCmp(const FRecordInfo& Other) const
	{
		//战绩顺序排个序
		if (start_time != Other.start_time)
		{
			return start_time > Other.start_time ? -1 : 1;
		}

		// // 所有字段都相同，返回 0（表示两个对象排序优先级一致）
		return 0;
	}
}


/** 天赋数据管理器 */
class URecordDataSystem : UScriptSystemBase
{
	TArray<FRecordInfo> NewRecordInfoList;
	FRecordInfo RecordData;

	// FUpgradeRecordDataEvent UpgradeRecordDataEvent;
	// UFUNCTION(BlueprintOverride)
	// protected void OnPostInit()
	// {
	// 	InitCachData();
	// }

	// UFUNCTION(BlueprintOverride)
	// protected void OnPreDestroy()
	// {
	// }

	// private void InitCachData()
	// {
	// 	RecordId2RecordData.Empty();
 	// 	ConditionId2ConditionDetailData.Empty();

	// 	// 读表，建立索引。
	// 	auto DTReadSys = UDTAccessSystem::Get();
	// 	auto AllItemStrID = DTReadSys.GetAllRowNames(_RecordItemTableName);
	// 	for (const auto& ItemStrID : AllItemStrID)
	// 	{
	// 		FTableCfg_Record ItemData;
	// 		DTReadSys.FindRow(_RecordItemTableName, ItemStrID, ItemData);

	// 		RecordId2RecordData.Add(ItemData.RecordId, ItemData);
	// 		// 找到对应组，不存在则创建
	// 		FConditionGroupRecords& Group = GroupedByCondition.FindOrAdd(ItemData.ConditionGroup);
	// 		Group.Records.Add(ItemData);
	// 	}

	// 	// 天赋任务表测试用
	// 	auto ConditionDetailStrID = DTReadSys.GetAllRowNames(_ConditionDetailTableName);
	// 	for (const auto& ItemStrID : ConditionDetailStrID)
	// 	{
	// 		FTableCfg_ConditionDetail ItemData;
	// 		DTReadSys.FindRow(_ConditionDetailTableName, ItemStrID, ItemData);
	// 		ConditionId2ConditionDetailData.Add(ItemData.ConditionId, ItemData);
	// 	}
	// }

	// // 取 ConditionGroup 分组的天赋
	// FConditionGroupRecords GetRecordGroupedByRecordTableCfg(int32 RecordGrouped) const
	// {
	// 	if (GroupedByCondition.Num() > RecordGrouped)
	// 	{
	// 		return GroupedByCondition[RecordGrouped];
	// 	}
	// 	else 
	// 	{
	// 		return FConditionGroupRecords();
	// 	}
	// }

 

	// 向服务器请求初始的战绩数据。
	void RequestRecordInitDataFromServer()
	{
		auto MsgObject = Cast<UCSRoleBattleRecordListReqObject>(NewObject(this, UCSRoleBattleRecordListReqObject));
		ClientGameUitls::SendPbMesgToGameServer(MsgObject);
	}

	// 收到服务器返回的战绩数据
    void OnReceiveRecordMsg(UCSRoleBattleRecordListRspObject InMsgObj)
    {
        if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
            return;
        }

        // 处理接收到的战绩数据
        ProcessReceivedRecordData(InMsgObj);
    }

 	private void ProcessReceivedRecordData(UCSRoleBattleRecordListRspObject InMsgObj)
    {
        TMap<int32, int32> RecordIDToIndex;
		NewRecordInfoList.Empty();
        int32 Size = InMsgObj.SizeRecordList();
        for(int32 i = 0; i < Size; i++)
        {
            auto RecordInfoObj = InMsgObj.GetRecordList(i);
            if (!IsValid(RecordInfoObj))
            {
                continue;
            }

            // 解析单个角色信息
            RecordData = ParseRecordInfoFromMessage(RecordInfoObj);
			NewRecordInfoList.Add(RecordData);
			NewRecordInfoList.Sort();
        }
    }
    
	// 从消息对象解析角色信息
    private FRecordInfo ParseRecordInfoFromMessage(UBattleRecordInfoObject RecordInfoObj)
    {
        FRecordInfo RecordDataInfo;
      	RecordDataInfo.start_time = RecordInfoObj.Getstart_time();     //对局开始时间
		RecordDataInfo.end_time = RecordInfoObj.Getend_time();      //对局结束时间
		RecordDataInfo.result = RecordInfoObj.Getresult();     //对局结果，
		RecordDataInfo.character_id = RecordInfoObj.Getcharacter_id();     //英雄id
		RecordDataInfo.map_id = RecordInfoObj.Getmap_id();    //地图编号
		RecordDataInfo.difficulty = RecordInfoObj.Getdifficulty();    //难度
		RecordDataInfo.obtain = RecordInfoObj.Getobtain();	 //收获
		RecordDataInfo.benefit = RecordInfoObj.Getbenefit(); //盈亏
		RecordDataInfo.level = RecordInfoObj.Getlevel(); 	 //评级
        return RecordDataInfo;
    }

	// // 向服务器请求升级天赋
	// void RequestUpgradeRecordFromServer(int32 RecordId)
	// {
	// 	auto MsgObject = Cast<UCSUpgradeRecordReqObject>(NewObject(this, UCSUpgradeRecordReqObject));
	// 	MsgObject.SetRecordId(RecordId);
	// 	ClientGameUitls::SendPbMesgToGameServer(MsgObject);
	// }

	// // 收到服务器返回的升级数据
    // void OnReceiveUpgradeRecordMsg(UCSUpgradeRecordRspObject InMsgObj)
    // {
    //     if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
    //     {
    //         ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
    //         return;
    //     }

    //     // 处理接收到的天赋数据
    //     ProcessReceivedUpgradeRecordData(InMsgObj);
	// 	UpgradeRecordDataEvent.Broadcast();
    // }

	// private void ProcessReceivedUpgradeRecordData(UCSUpgradeRecordRspObject InMsgObj)
    // {
    //     TArray<FTableCfg_Record> NewRecordInfoList;
    //     TMap<int32, int32> RecordIDToIndex;

	// 		//InMsgObj.SizeRecordInfo GetRecordInfo
    //     int32 Size = InMsgObj.SizeRecordInfoList();
    //     NewRecordInfoList.Reserve(Size);

	// 	RecordId2RecordInfo.Empty();
    //     for(int32 i = 0; i < Size; i++)
    //     {
    //         auto RecordInfoObj = InMsgObj.GetRecordInfoList(i);
    //         if (!IsValid(RecordInfoObj))
    //         {
    //             continue;
    //         }

    //         // 解析单个角色信息
    //         FRecordInfo RecordData = ParseRecordInfoFromMessage(RecordInfoObj);
    //         if (RecordData.RecordId <= 0)
    //         {
    //             continue;
    //         }
	// 		RecordId2RecordInfo.Add(RecordData.RecordId, RecordData);
    //     }
    // }

 

}
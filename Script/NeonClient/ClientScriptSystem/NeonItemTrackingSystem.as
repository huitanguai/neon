//追踪的系统
enum ENeonItemTrackSystemType
{
    Craft           UMETA(DisplayName = "生产系统"),
    Task            UMETA(DisplayName = "任务系统"),
    Craft_Lobby     UMETA(DisplayName = "生产大厅列表"),
}

//追踪的物品类型
enum ENeonItemTrackConfigType
{
    NormalItem      UMETA(DisplayName = "常规物品表"), //DT_Item
    BoxContain      UMETA(DisplayName = "箱子表"),//DT_BoxContainData
}

struct FNeonItemTrackData
{
    ENeonItemTrackConfigType ConfigType;//配置表类型
    TSet<int32> SysTypeList; //追踪系统类型
}

event void FTrackItemChange();

class UNeonItemTrackingSystem : UScriptSystemBase
{
    private TMap<int64, FNeonItemTrackData> ItemTrackList;//追踪物品ItemID - 物品列表
    private const int32 TrackItem_MaxNum = 20;//可追踪物品上限
    private const int32 TrackItem_CraftLobby_MaxNum = 5;//生产大厅(Craft_Lobby)分类最多追踪数量

    // TypeID占用的二进制位数：5位 → 支持 TypeID 0~31（满足最大值16的需求）
    private const int32 TYPE_ID_BIT_NUM = 5;
    // TypeID的位掩码：二进制是 000...000 11111 → 十进制31，用于精准提取TypeID
    private const int64 TYPE_ID_MASK = (1 << TYPE_ID_BIT_NUM) - 1;
    // 位移步长 = TypeID的位数，用于ItemID的左移/右移
    private int32 SHIFT_STEP = TYPE_ID_BIT_NUM;

    FTrackItemChange TrackItemChanged;

    UFUNCTION(BlueprintOverride)
    void OnPostInit()
    {
        Log(f"UNeonItemTrackingSystem OnPostInit");
        ItemTrackList.Empty();
    }

    UFUNCTION(BlueprintOverride)
    void OnAllScriptSysteFinishInit()
    {
        Log(f"UNeonItemTrackingSystem OnAllScriptSysteFinishInit");
    }

    UFUNCTION(BlueprintOverride)
    void OnPreDestroy()
    {
        Log(f"UNeonItemTrackingSystem OnPreDestroy");
        ItemTrackList.Empty();
    }

//#region 合成与拆分ID
    //ItemID + TypeID合成唯一Int64,发给服务器
    private int64 CombineItemAndTypeId(int32 ItemID, int32 TypeID) 
    {
        check(TypeID <= TYPE_ID_MASK);
        return (ItemID << SHIFT_STEP) | TypeID;
    }

    //拆分值
    void SplitItemAndTypeId(int64 CombineNum, int32& OutItemID, int32& OutTypeID)
    {
        OutTypeID = int32(CombineNum & TYPE_ID_MASK);
        OutItemID = int32(CombineNum >> SHIFT_STEP);
    }

//#endregion 合成与拆分ID

//region 测试数据
    void TestData()
    {
        // 测试场景1：普通数值
        int32 ItemID1 = 20004;
        int32 TypeID1 = 0;
        int64 Combine1 = CombineItemAndTypeId(ItemID1, TypeID1);
        int32 OutItem1=0;
        int32 OutType1=0;
        SplitItemAndTypeId(Combine1, OutItem1, OutType1);
        Log(f"测试1：合成值={Combine1} 拆分后ItemID={OutItem1} TypeID={OutType1}");

        // 测试场景2：你的临界值 TypeID=16
        int32 ItemID2 = 50300102; // 超大ItemID测试
        int32 TypeID2 = 1;
        int64 Combine2 = CombineItemAndTypeId(ItemID2, TypeID2);
        int32 OutItem2 = 0;
        int32 OutType2=0;
        SplitItemAndTypeId(Combine2, OutItem2, OutType2);
        Log(f"测试2：合成值={Combine2} 拆分后ItemID={OutItem2} TypeID={OutType2}");

        // 测试场景3：极限值 TypeID=31（我们的方案支持扩容）
        int32 ItemID3 = 50300101; // uint64接近最大值
        int32 TypeID3 = 31;
        int64 Combine3 = CombineItemAndTypeId(ItemID3, TypeID3);
        int32 OutItem3 = 0;
        int32 OutType3 = 0;
        SplitItemAndTypeId(Combine3, OutItem3, OutType3);
        Log(f"测试3：合成值={Combine3} 拆分后ItemID={OutItem3} TypeID={OutType3}");
    }
//#endregion 测试数据

    //获取追踪列表
    TMap<int64, FNeonItemTrackData> GetTrackItemList()
    {
        return ItemTrackList;
    }

    //通过Id获取追踪数据
    FNeonItemTrackData GetTrackDataById(int32 ItemId)
    {
        FNeonItemTrackData TrackData;
        if(ItemTrackList.Contains(ItemId))
        {
            TrackData = ItemTrackList[ItemId];
        }
       
        return TrackData;
    }

    //某材料是否被追踪
    bool IsTrackedById(int32 ItemId)
    {
        return ItemTrackList.Contains(ItemId);
    }

    //某材料是否被某个系统追踪
    bool IsTrackedByType(int32 ItemId, ENeonItemTrackSystemType InTrackType)
    {
        if(!IsTrackedById(ItemId)) return false;
        
        FNeonItemTrackData TrackData = ItemTrackList[ItemId];
        int32 SysTypeID = int32(InTrackType);
        if(TrackData.SysTypeList.Contains(SysTypeID))
        {
            return true;
        }
        
        return false;
    }

    //某系统追踪物品数量
    int32 GetTrackingNumByType(ENeonItemTrackSystemType InTrackType)
    {
        int32 TotalCount = 0;
        if(ItemTrackList.Num() > 0)
        {
            for(auto KV : ItemTrackList)
            {
                FNeonItemTrackData TrackData = KV.GetValue();
                if(TrackData.SysTypeList.Contains(int32(InTrackType)))
                {
                    TotalCount++;
                }
            }
        }
        
        return TotalCount;
    }

    //新增单条追踪数据
    private void _AddLocalTrackItem(int32 InKey, ENeonItemTrackSystemType ValueType, ENeonItemTrackConfigType InConfigType=ENeonItemTrackConfigType::NormalItem)
    {
        //无记录
        if(!IsTrackedById(InKey))
        {   
            FNeonItemTrackData TrackData;
            TrackData.ConfigType = InConfigType;
            TrackData.SysTypeList.Add(int32(ValueType));
            ItemTrackList.Add(InKey, TrackData);
        }
        else
        {
            //无某个系统的记录
            if(!IsTrackedByType(InKey, ValueType) && ItemTrackList.Contains(InKey))
            {
                ItemTrackList[InKey].SysTypeList.Add(int32(ValueType));
            }
        }
    }

    //移除单条追踪数据
    private void _RemoveLocalTrackItem(int32 InKey, ENeonItemTrackSystemType ValueType)
    {
        if(!IsTrackedById(InKey))
        {
            return;
        }

        if(IsTrackedByType(InKey, ValueType))
        {
            ItemTrackList[InKey].SysTypeList.Remove(int32(ValueType));
        }
    }

//#region 协议收发

    //请求追踪列表
    void RequestCSTraceSysReq()
    {
        UCSTraceSysReqObject MsgObject = Cast<UCSTraceSysReqObject>(NewObject(this, UCSTraceSysReqObject));
        ClientGameUitls::SendPbMesgToGameServer(MsgObject);
    }

    void OnReceiveCSTraceSysRsp(UCSTraceSysRspObject InMsgObj)
    {
        int Len = InMsgObj.Sizetraces();
        Log(f"OnReceiveCSTraceSysRsp Len:{Len}");

        ItemTrackList.Empty();
        for(int32 i = 0; i < Len; i++)
        {
            auto TraceSetting =  InMsgObj.Gettraces(i);
            int64 Key = TraceSetting.Getkey();//联合Key

            int32 OutItemId = 0; //物品Id
            int32 OutTypeID = 0; //配置表Id
            SplitItemAndTypeId(Key, OutItemId, OutTypeID);

            FNeonItemTrackData TrackData;
            TrackData.ConfigType = ENeonItemTrackConfigType(OutTypeID);
            int32 ValueLen = TraceSetting.Sizevalues();
            for(int32 j = 0; j < ValueLen; j++)
            {
                int32 Value = TraceSetting.Getvalues(j);
                TrackData.SysTypeList.Add(Value);
            }

            ItemTrackList.Add(OutItemId, TrackData);
        }

        TrackItemChanged.Broadcast();
    }

    //设置单条追踪
    void RequestCSTraceSettingReq(int32 InKey, ENeonItemTrackSystemType ValueType, ENeonItemTrackConfigType ConfigType = ENeonItemTrackConfigType::NormalItem)
    {   
        int32 MaxNum = (ValueType == ENeonItemTrackSystemType::Craft_Lobby) ? TrackItem_CraftLobby_MaxNum : TrackItem_MaxNum;
        //是否已达追踪上限
        if(GetTrackingNumByType(ValueType) >= MaxNum)
        {
            ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("TrackingNumReachedLimit"));
            return;
        }

        int64 CombineKey = CombineItemAndTypeId(InKey, int32(ConfigType));
        int32 Value = int32(ValueType);

        UCSTraceSettingReqObject MsgObject = Cast<UCSTraceSettingReqObject>(NewObject(this, UCSTraceSettingReqObject));
        MsgObject.Setkey(CombineKey);
        MsgObject.Setvalue(Value);
        ClientGameUitls::SendPbMesgToGameServer(MsgObject);

        //本地添加缓存
        _AddLocalTrackItem(InKey, ValueType, ConfigType);
        Log(f"RequestCSTraceSettingReq InKey:{InKey} InValue:{Value} ConfigType:{ConfigType}");
    }

    void OnReceiveCSTraceSettingRsp()
    {
        TrackItemChanged.Broadcast();
    }

    //取消单条追踪
    void RequestCSTraceCancelReq(int32 InKey, ENeonItemTrackSystemType ValueType, ENeonItemTrackConfigType ConfigType = ENeonItemTrackConfigType::NormalItem)
    {
        int64 CombineKey = CombineItemAndTypeId(InKey, int32(ConfigType));
        int32 Value = int32(ValueType);

        UCSTraceCancelReqObject MsgObject = Cast<UCSTraceCancelReqObject>(NewObject(this, UCSTraceCancelReqObject));
        MsgObject.Setkey(CombineKey);
        MsgObject.Setvalue(Value);
        ClientGameUitls::SendPbMesgToGameServer(MsgObject);

        //本地移除缓存
        _RemoveLocalTrackItem(InKey, ValueType);
        Log(f"RequestCSTraceCancelReq InKey:{InKey} InValue:{Value} ConfigType:{ConfigType}");
    }

    void OnReceiveCSTraceCancelRsp()
    {
        TrackItemChanged.Broadcast();
    }
//#endregion 协议收发

}
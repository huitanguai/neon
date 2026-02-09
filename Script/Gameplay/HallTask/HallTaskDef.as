namespace HallTaskDef
{
    namespace TaskTargetMode
    {   
        //完成%s评级%s次
        const int32 Score_1001 = 1001;
        //杀怪
        const int32 Monster_1002 = 1002;
        //搜索%s品质%s件
        const int32 Item_2001 = 2001;
	
    }
}

struct FTaskServerData
{
    int32 TaskId = 0;
    int32 TaskStatus = UProtoETaskStatus::Default();
    int32 TargetParam = 0;


    void ResetData()
    {
        TargetParam = 0;
        TaskStatus = UProtoETaskStatus::Default();
    }

    bool Valid()
    {
        return TaskId > 0;
    }
};

struct FHallTaskRewardItem
{
    int32 CfgID = 1;	// 物品ID
	int32 Count = 2;	// 数量
	int32 Durability = 3;  // 耐久度
}

struct FHallTaskMsg
{
    int64 PlayerUID = 0;
    FTaskServerData TaskServerData;
}

struct FHallTaskActivateNotifyMsg
{
    TArray<FTaskServerData> TaskList;
}

struct FRoomTaskListData
{
    TMap<int32,FTaskServerData> TaskList;
}

enum EGameOverReson
{
    //正常结束
    WIN,
    //玩家死亡
    PLAYERDEATH,
    //任务时间结束
    TIMEOVER,

}

enum EEvacuationResult
{
    Success, //撤离成功
    Failed, //撤离失败
}

enum ETaskStage
{
    Other,
    PreStart,
    Video,
    Task,
    EndUI,
}

struct FTaskOverMsg
{
    EGameOverReson Reson;
    int32 Score;
}

struct FTaskActivePlayerData
{
    int32 TotalNum = 0;
    int32 CurNum = 0;
    int32 TaskId = 0;
}

struct FTaskTargetUpdateParam
{
    int32 TaskTargetType;
    FTaskNodeParam Param;
}

struct FTaskNodeParam
{
	UPROPERTY()
	int32 IntParam1 = 0;
	
    UPROPERTY()
	int32 IntParam2;

    UPROPERTY()
	int32 IntParam3;

    UPROPERTY()
	int32 IntParam4;

    UPROPERTY()
    FString StrParam1;

    UPROPERTY()
    FString StrParam2;

    UPROPERTY()
    int64 PlayerUID = 0;
};

struct FDSNtyPullUpData
{
    int32 DSID;//DS服务器的ID
    FString IP;//DS服务器的IP
    int32 Port;//DS服务器的端口
    FString UniqueId;//DS服务器唯一标识
    FString Pid;//DS服务器pid
    FRoomInfoData RoomInfo;//房间信息
}

struct FRoomInfoData
{
    int64	RoomId;	//房间号
	FString	RoomName ;	//房间名字
	int32	Difficulty ;	//难度等级
	int32   Status ;	//房间状态，1:等待中,未满员; 2:已开始，可加入; 3:等待中，已满员; 4:已开始，已满员; 5:已结束
	int32   CurMembers ;	//当前加入房间人数
	int32   MaxMembers ;	//最大加入房间人数
	int32   MapId ;		//地图标识
	FString	Password ;	//房间密码，可以为空
	int64   OwnerPlayerId ;	//房主的玩家ID
	FString	DSIP 	;	//分配的DS的Ip
	int32   DSPort 	;	//分配的DS的端口
}

struct FBILogItemData
{
    TArray<FBILogItem> ItemList;
}



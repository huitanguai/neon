
struct FBoxSpawnItemDatas
{
    UPROPERTY()
	TArray<FBoxSpawnItemData> SpawnItemIDList;
}


struct FBoxSpawnWithIDItemDatas
{
    UPROPERTY()
    int64 PlayerUID = 0;

    UPROPERTY()
	TArray<FBoxSpawnItemData> SpawnItemIDList;
}


struct FBoxContainSpawnItemConfig
{
    //道具ID
    UPROPERTY()
	int32 ItemID = 0;

    // 道具数量
    UPROPERTY()
    int32 ItemNum = 0;

    //权重值
    UPROPERTY()
    int32 Weight = 0;
}


struct FBoxContainProbSpawnItemConfig
{
    //道具ID
    UPROPERTY()
	int32 ItemID = 0;

    // 道具数量
    UPROPERTY()
    int32 ItemNum = 0;

    //概率百分数
    UPROPERTY()
    int32 Prob = 0;
}


// 生成道具表
struct FBoxContainSpawnItemsConfig
{
	//组名
	UPROPERTY(Category = "base")
	FName GroupName = FName("");

	// 生成道具组规则ID
	UPROPERTY(Category = "Base", meta = (Tooltip = "参考表:/Game/Gameplay/CfgTableExportData/DT_BoxDropRuleConfig"))
	int32 SpawnGroupRuleID = -1;

    //随机数量下限
    UPROPERTY(Category = "base")
	int32 RandomNumMin = 1;

    //随机数量上限
    UPROPERTY(Category = "base")
	int32 RandomNumMax = 1;

    //权重生成表
    UPROPERTY(Category = "base")
    TArray<FBoxContainSpawnItemConfig> ItemIDToWeightList;

    //概率生成表
    UPROPERTY(Category = "base")
    TArray<FBoxContainProbSpawnItemConfig> ItemIDToProbList;
};


// 宝箱容器改变消息
USTRUCT()
struct FBoxContainChangeMessage
{
    UPROPERTY()
    bool IsFirst = false;
    //宝箱实列
    UPROPERTY()
    ANeonBoxContain BoxContain;
};



// 宝箱容器物质刷新点配置
struct FSpawnBoxContainConfig
{
	//组名
	UPROPERTY(Category = "base")
	FName GroupName = FName("");

    //道具ID对应权重值
	//道具ID：权重值
	UPROPERTY(Category = "base")
    TMap<int32, int32> ItemIDToWeightMap;
};



USTRUCT()
struct FBagItemShowTimeData
{
    int64 ShowTime = 1;
    int64 delayTime = 0;

    FBagItemShowTimeData(int64 value1, int64 value2)
    {
        ShowTime = value1;
        delayTime = value2;
    }
};

struct FOpenBoxMessage
{
    UPROPERTY()
    bool IsBoxOpened;

    FOpenBoxMessage(bool InIsBoxOpened)
    {
        IsBoxOpened = InIsBoxOpened;
    }
};
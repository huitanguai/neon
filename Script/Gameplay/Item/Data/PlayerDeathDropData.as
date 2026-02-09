
struct FDifficultyLevelDeathDropConfig
{
	//掉落背包容量百分比
	UPROPERTY()
	int32 DropBagCapacityPercent = 20;

    //死亡箱子的最大数量
	UPROPERTY()
    int32 DeathDropBoxMaxNum = 1;
};


// 玩家死亡掉落配置
struct FPlayerDeathDropConfig
{
	//死亡掉落的箱子ID
	UPROPERTY()
	int32 DeathDropBoxID = 1000;

    //难度配置
	UPROPERTY()
    TMap<EGameDifficultyLevel, FDifficultyLevelDeathDropConfig> DifficultyLevelDeathDropConfig;
};


struct FPlayerDeathDropBox
{
    TArray<TWeakObjectPtr<ANeonBoxContain>> Boxs;
};

struct FPlayerDeathDropMessage
{
	int64 PlayerUID = 0;
	FVector DeathDropPosition;
};
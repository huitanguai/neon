//任务关卡表
struct FTaskLevelDesc
{
    //ID
    UPROPERTY()
    int32 ID = 0;

    //蓝图名称
    UPROPERTY()
    FString LevelName;

    //蓝图名称
    UPROPERTY()
    FText CNLevelName;

    //是否显示
    UPROPERTY()
    bool bIsShowLevel = true;

    // 蓝图数据
    UPROPERTY()
    ULyraUserFacingExperienceDefinition LevelBPData;

    //初始任务
    UPROPERTY()
    TArray<int32> FirstTaskList;

    //结束任务
    UPROPERTY()
    int32 EndTask;

    //任务位置激活距离
    UPROPERTY()
    int32 TaskActiveDistance;

    //光柱显示距离
    UPROPERTY()
    int32 BeamShowDistance;

    //靠近目标完成距离
    UPROPERTY()
    int32 NearTargetDistance;

    //任务总时间
    UPROPERTY()
    int32 TotalTime;

};
namespace TaskStateTreeType
{
    enum ETaskTargetState
    {
        Init,
        Active,
        Done
    }

    enum ETaskState
    {
        Init,
        Accept,
        Active,
        Done
    }

    enum ETaskType
    {
        MainLine,
        Branch,
        Daily,
    };

    enum ETaskLevel
    {
        None = 0                    UMETA(DisplayName = "未定义"),
        Level1                      UMETA(DisplayName = "等级1"),
        Level2                      UMETA(DisplayName = "等级2"),
        Level3                      UMETA(DisplayName = "等级3"),
        Level4                      UMETA(DisplayName = "等级4"),
        Level5                      UMETA(DisplayName = "等级5"),
    };

    enum ETaskDifficulty
    {
        None = 0                    UMETA(DisplayName = "未定义"),
        Difficulty1                 UMETA(DisplayName = "难度1"),
        Difficulty2                 UMETA(DisplayName = "难度2"),
        Difficulty3                 UMETA(DisplayName = "难度3"),
        Difficulty4                 UMETA(DisplayName = "难度4"),
        Difficulty5                 UMETA(DisplayName = "难度5"),
    };

    enum ETaskProgressBarType
    {
        Normal                      UMETA(DisplayName = "仅文字"),
        Ratio                       UMETA(DisplayName = "比例"),
        Time                        UMETA(DisplayName = "进度条"),
        Formatting                  UMETA(DisplayName = "格式化")
    }

    enum ETaskTargetTypeEnum_ST
    {
        // 监听Tag，记录次数
        Count                       UMETA(DisplayName = "计数"),
        // 到达LocationActor位置
        LocationActor               UMETA(DisplayName = "到达目标点"),
        // 计时器，支持倒计时
        Timer                       UMETA(DisplayName = "计时器"),
        // 自定义蓝图
        Customblue                  UMETA(DisplayName = "自定义")
    };

    struct FTaskTargetDesc_ST
    {
        UPROPERTY(DisplayName = "任务目标ID")
        int32 TaskTargetId;

        UPROPERTY(DisplayName = "任务目标类型")
        ETaskTargetTypeEnum_ST Type;

        UPROPERTY(DisplayName = "任务目标描述")
        FText Desc;

        /*参数
            [计数]              0 物件ID                     1 总计数
            [到达目标位置]      0 LocationActorID            1 次数                 2 目标距离
            [计时器]            0 开启倒计时                  1 总时间
            [Custom]           Custom */
        UPROPERTY(DisplayName = "任务目标参数")
        TArray<int32> IntParams;

        bool IsValid()
        {
            return TaskTargetId > 0;
        }
    }

    struct FTaskDesc_ST
    {
        UPROPERTY(DisplayName = "测试任务")
        bool bIsTestTask = false;

        UPROPERTY(DisplayName = "任务ID")
        int32 TaskId = 0;

        UPROPERTY(DisplayName = "任务等级")
        ETaskLevel TaskLevel = ETaskLevel::None;

        UPROPERTY(DisplayName = "任务名称")
        FText Name;

        UPROPERTY(DisplayName = "任务图标")
        TObjectPtr<UTexture2D> Icon;

        UPROPERTY(DisplayName = "奖励描述颜色")
        FLinearColor AwardColor = FLinearColor(1,1,1,1);

        UPROPERTY(DisplayName = "任务完成Banner内容覆盖")
        FText TaskEndBannerContentDesc;

        UPROPERTY(DisplayName = "任务激活距离")
        int32 TaskActiveDis = 60;

        UPROPERTY(DisplayName = "任务放弃距离")
        int32 TaskDeactiveDis = 100;

        UPROPERTY(DisplayName = "任务放弃时间")
        int32 TaskDeactiveTime = 20;


        bool IsValid()
        {
            return TaskId > 0;
        }
    }

    // 任务目标UI数据
    struct FTaskTargetWidgetData_ST
    {
        bool bIsShow = true;

        ETaskProgressBarType BarType;

        bool bRevertTime = false;

        bool bFormatFromDT = true;
    }

    // 任务UI数据
    struct FTaskWidgetData_ST
    {
        TArray<FTaskTargetWidgetData_ST> TargetWidgetDatas;
    }

    class UTaskTarget_ST : UObject
    {
        int32 TargetIndex = -1;

        int32 RepKey = -1;

        FText Desc;

        ETaskTargetState TargetState = ETaskTargetState::Init;

        // 0 当前进度        1 总进度
        TArray<int32> TargetStateParams;
    }

    class UTaskData_ST : UObject
    {
        FTaskDesc_ST TaskConfig;
    
        int32 TaskId;

        FGuid OwnerTaskContextActor;

        FVector TaskActorServerLocation;

        ETaskType RuntimeTaskType = ETaskType::MainLine;

        ETaskState TaskState = ETaskState::Init;

        TArray<UTaskTarget_ST> TargetDatas;

        //
        // 其他模块数据
        //
        FTaskWidgetData_ST TaskWidgetData;

        UFUNCTION()
        UTaskTarget_ST GetActiveTaskTarget()
        {
            UTaskTarget_ST BackData;
            for(auto KeyValue : TargetDatas)
            {
                if(KeyValue.TargetState == TaskStateTreeType::ETaskTargetState::Active)
                {
                    BackData = KeyValue;
                    break;
                }
            }
            return BackData;
        }

        UFUNCTION()
        UTaskTarget_ST GetLastActiveTaskTarget()
        {
            UTaskTarget_ST BackData;
            for(auto KeyValue : TargetDatas)
            {
                if(KeyValue.TargetState == TaskStateTreeType::ETaskTargetState::Active)
                {
                    BackData = KeyValue;
                }
            }
            return BackData;
        }
    }

//
//
//  ServerData
//
//
    // 任务目标UI数据
    struct FTaskTargetWidgetServerData_ST
    {
        bool bIsShow = true;
    
        ETaskProgressBarType BarType;

        //FText TargetStr;
    }

    // 任务UI数据
    struct FTaskWidgetServerData_ST
    {
        TArray<FTaskTargetWidgetServerData_ST> TargetWidgetDatas;
    }

    // 任务目标数据
    struct FTaskTargetServerData_ST
    {
        // 用于读取表格，还原静态数据
        int32 TaskTargetId;

        // 用于还原动态数据
        int32 TargetIndex;

        // 用于还原任务目标状态
        ETaskTargetState TargetState = ETaskTargetState::Init;

        // 用于还原任务目标状态数据
        TArray<int32> TargetParams;
    }

    // 任务数据
    struct FTaskServerData_ST
    {
        // 用于读取表格，还原静态数据
        int32 TaskId;

        // 用于找到对应的上下文任务Actor
        FGuid OwnerTaskContextActor;

        // 用于还原任务状态
        ETaskState TaskState = ETaskState::Init;

        // 用于还原任务目标数据
        TArray<FTaskTargetServerData_ST> TargetDatas;

        //
        // 其他模块数据
        //

        FTaskWidgetServerData_ST TaskWidgetServerData;
    }

//
//  其他
//

    enum EMsgSendScore
    {
        // 发送到服务端，所有物件都在服务端
        ServerOnly                  UMETA(DisplayName = "仅服务端"),
        // 发送到客户端，谨慎选择
        ClientOnly                  UMETA(DisplayName = "仅客户端"),
        // 发送到玩家端（判断Player0是主端或者standalone或者ListenServer）
        PlayerOnly                  UMETA(DisplayName = "仅玩家端"),
        // 发送到所有端，谨慎选择
        All                         UMETA(DisplayName = "全部")
    };

    struct FSTTaskCountData
    {
        //刷怪总次数
        UPROPERTY()
        int32 TotalKillMonster = 0;

        UPROPERTY()
        TMap<int64,int32> PlayerKillList;

        // 被杀总次数
        UPROPERTY()
        int32 TotalDeathNum = 0;

        UPROPERTY()
        TMap<int64,int32> PlayerDeathList;

        //评分
        UPROPERTY()
        int32 TaskScore = 0;

        // 局内任务开始时间戳
        UPROPERTY()
        int64 GameStartTime = 0;

        // 局内任务结束时间戳
        UPROPERTY()
        int64 GameOverTime = 0;

        // 局内拉起的时间戳
        UPROPERTY()
        int64 GamePullUpTimeStamp = 0;

        // 局内实际结算时间戳
        UPROPERTY()
        int64 GameSettlementTimeStamp = 0;

        //结束原因
        UPROPERTY()
        EGameOverReson Reason;

        // 任务是否启动
        UPROPERTY()
        bool bDoingTask = false;

        //剩余时间提示
        TArray<FTaskLeftTimeMsgData> TaskLeftTimeMsgData;


        void ResetData()
        {
            TotalKillMonster = 0;
            TotalDeathNum = 0;
            GameOverTime = 0;
            TaskScore = 0;
            GameStartTime = 0;
            bDoingTask = false;
            PlayerKillList.Empty();
            PlayerDeathList.Empty();
            TaskLeftTimeMsgData.Empty();
        }

    }

    struct FTaskLeftTimeMsgData
    {
        float LeftTime;
        int32 ShowTime;
        FText MsgText;
        ELeftTimeMsgType MsgType = ELeftTimeMsgType::TIP1;
        bool bHasDone = false;
    }

    enum ELeftTimeMsgType
    {
        TIP1,
        TIP2,
    }


//收集物品
    USTRUCT()
    struct FTaskCollectItemStruct
    {
        UPROPERTY()
        int64 PlayerUID;

        //提交物品ID
        UPROPERTY()
        int32 ItemActorId;
    }

    struct FTaskFinishBannerData
    {
        FGuid Guid;
        ETaskFinishBannerTypeEnum_ST TipsType;
        TSoftObjectPtr<UAkAudioEvent> AudioEvent;
    }
}
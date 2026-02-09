// ==========================================
// 1. 数据结构定义
// ==========================================

//#region 1.数据结构定义
enum EActivateTaskMode
{
    MainMission,
    SideMission,
    SuddenEvent,
    Constract
}

struct FDifficultyRule
{
    UPROPERTY(DisplayName = "最小难度")
    int32 MinLevel = 1;

    UPROPERTY(DisplayName = "最大难度")
    int32 MaxLevel = 15;

    UPROPERTY(DisplayName = "目标数量")
    int32 TargetCount = 1;
}

struct FMonsterReq
{
    UPROPERTY(DisplayName = "怪物类型",Meta = (GetOptions = "GetMonsterNameOptions"))
    FName Monster; 

    UPROPERTY(DisplayName = "击杀目标规则制定")
    TArray<FDifficultyRule> CountRules;
}

struct FSpawnerGroup
{
    UPROPERTY(DisplayName = "刷怪器ID")
    int32 SpawnerID;

    UPROPERTY(DisplayName = "刷怪器生成怪物种类配置")
    TArray<FMonsterReq> MonsterReqs;
}

struct FTaskConfig
{
    UPROPERTY(DisplayName = "击杀任务怪物配置")
    TArray<FSpawnerGroup> SpawnerGroups;
}

struct FMonsterProgress
{
    int32 CurrentNum = 0;
    int32 CachedTargetNum = 0;
    bool bIsComplete = false;
}

struct FMonsterProgressMapWrapper
{
    TMap<FName, FMonsterProgress> MonsterStates;
}
//#endregion

// ==========================================
// 2. 状态树任务逻辑 (Task Implementation)
// ==========================================

UCLASS(Meta = (DisplayName = "击杀特定怪物", Category = "任务系统|通用任务|怪物"))
class USTT_ToKillSpecificMonsters : UStateTreeTaskBlueprintBase
{
    // --- 输入参数 (Inputs) ---
    UPROPERTY(Category = "Config",DisplayName = "任务怪物数据配置")
    FTaskConfig TaskConfig;
    
    UPROPERTY(Category = "Config",DisplayName = "地图显示半径")
    float32 MapRadiu;

    UPROPERTY(Category = "Config",DisplayName = "刷怪器内圈半径")
    float32 GenerateRadiu;

    UPROPERTY(Category = "Config",DisplayName = "任务激活方式",Meta = (GetOptions = EActivateTaskMode))
    EActivateTaskMode ActiveMode;
    
    UPROPERTY(Category = "Config",DisplayName = "监听的死亡事件Tag")
    FGameplayTag KillEventTag;

    UPROPERTY(Category = "Output", DisplayName = "状态转换触发器", Tooltip = "当任务完成时触发，用于 StateTree 跳转状态")
    FStateTreeDelegateDispatcher Dispatcher;

    UPROPERTY(Category = "Output", DisplayName = "怪物击杀数量变化触发器", Tooltip = "当怪物数量发生变化时触发(例如从3变2),用于刷新 UI")
    FStateTreeDelegateDispatcher  MonsterNumChange;

    // --- 运行时数据 (Runtime Data) ---
    // Key1: SpawnerID, Key2: Monster
    private TMap<int32, FMonsterProgressMapWrapper> RuntimeData;
    
    private TMap<FName, FNeonAICharacterConfigTableRow> CachedMonsterConfigs;

    UPROPERTY()
    private FGameplayMessageListenerHandle DeathListenerHandle;

    private bool bMissionFinished = false;

    private bool bShouldChangeNumber = false;

    // --- 逻辑开始 ---

    // 1. 初始化阶段 (EnterState)
    // ------------------------------------------------------
    UFUNCTION()
    EStateTreeRunStatus EnterState()
    {
        // TODO
        // 1.读取需要监听的怪物列表数据
        GetMonsterConfig();
        // 2.数据初始化 bool值....
        bMissionFinished = false;
        // 3.注册监听怪物死亡的频道权柄
        if(KillEventTag.IsValid())
        {
            auto Subsystem = UGameplayMessageSubsystem::Get();
            if(IsValid(Subsystem))
            {
                DeathListenerHandle = Subsystem.RegisterListener(
                    KillEventTag,
                    this,
                    n"OnMonsterDiesMessageReceived",
                    FLyraLocationActorBaseParam()
                );
            }
        }
        else
        {
            Print("[USTT_ToKillSpecificMonsters] Error: KillEventTag is Invalid!", 5.0f, FLinearColor::Red);
        }
        return EStateTreeRunStatus::Running;
    }

    // 2. 事件响应阶段 (OnStateTreeEvent)
    // ------------------------------------------------------
    UFUNCTION()
    void OnMonsterDiesMessageReceived(FGameplayTag Channel,FLyraLocationActorBaseParam InMessage)
    {
        // TODO
        if(!Channel.MatchesTag(KillEventTag)) return;
        // 2.若监听到怪物死亡看是否为需求的怪 
        ANeonAICharacter Victim = Cast<ANeonAICharacter>(InMessage.ActorTarget);

        // ---------------------------------------------------------
        // 等怪物组把 SpawnerID 和 MonsterID 加上后，在这里获取
        // 目前先用临时变量占位，或者写死用于测试
        // ---------------------------------------------------------

        FName VictimSpawnerID = n"None"; 
        FName VictimMonsterName = n"None";

        // VictimSpawnerID = Victim.GetSpawnerID(); 
        // VictimMonsterID = Victim.GetMonsterConfigID();

        CheckReflashIsNeed(VictimSpawnerID,VictimMonsterName);
        // IF true -> 刷新任务状态
        // ELSE return
        // 3.刷新任务状态后 -> 检查是否完成任务
        // IF 完成任务 -> Return StateTreeRunStatus::Succeeded;
        // ELSE -> Return EStateTreeRunStatus::Running
    }


    UFUNCTION(BlueprintOverride)
    void LatentTick(float DeltaTime)
    {
        //压帧处理
        if(bMissionFinished)
        {

            if(DeathListenerHandle.IsValid())
            {
                DeathListenerHandle.Unregister();
            }
            BroadcastDelegate(Dispatcher);
            FinishTask(true);
            return;
        }
        if(bShouldChangeNumber)
        {
            BroadcastDelegate(MonsterNumChange);
            bShouldChangeNumber = false;
            return;
        }
        return;
    }

    // --- 内部逻辑辅助函数 ---

    // 查询判断是否完成任务需求
    bool CheckAllComplete()
    {
        // 遍历所有数据检查是否都 bIsComplete
        TArray<int32> SpawnerKeys;
        RuntimeData.GetKeys(SpawnerKeys);

        for (int i = 0; i < SpawnerKeys.Num(); i++)
        {
            FMonsterProgressMapWrapper Wrapper = RuntimeData[SpawnerKeys[i]];
            
            TArray<FName> MonsterKeys;
            Wrapper.MonsterStates.GetKeys(MonsterKeys);

            for (int j = 0; j < MonsterKeys.Num(); j++)
            {
                if (!Wrapper.MonsterStates[MonsterKeys[j]].bIsComplete)
                {
                    return false; 
                }
            }
        }
        return true;
    }

    //
    bool CheckReflashIsNeed(FName VictimSpawnerID,FName VictimMonsterName)
    {   
        // TODO: 
        // 1.获取怪物死亡具体信息
        // 2.从死亡信息内获取生成该怪物的刷怪器的ActorID 和 该怪物的怪物种类
        // 3.先查询刷怪器ID是否包含在Map内
        // IF -> true 进入下一层检查，查询怪物是否为该刷怪器要要求的目标类型
        // ELSE -> return false
        // 4.进入第二层检查，看是否属于该刷怪器所要求的Target目标怪物
        // IF -> true return true
        // ELSE -> return false
        return false;
    }

    // 刷新任务状态
    void RefreshTaskState(bool bCanFrash)
    {
        // TODO:
        // 1.如果bCanFrash = True -> 继续执行 
        // 2.拿到怪物死亡具体信息，找到相对应的FMonsterProgress，先查看结构体内的Bool值，如果是True 直接 Return，
        // 3.Else 如果不是，CurrentNum +=1
        // 4.刷新完任务状态，看是否满足于TargetNum，如果满足，修改bool值表示该目标已完成,调用注销信息函数，防止内存泄漏
        // 5.如果bCanFrash = False -> return 
    }

    void GetMonsterConfig()
    {
        // 1. 清空旧数据
        CachedMonsterConfigs.Empty();

        // 2. 获取数据访问单例 & 加载表 (和你原来的一样)
        auto DTloadSys = UDTAccessSystem::Get();
        // 性能提示：InitLoadAllData 如果是同步加载且资源很大，在游戏过程中调用可能会卡顿
        // 最好在游戏启动或关卡加载时预先加载好
        DTloadSys.InitLoadAllData(FSoftObjectPath("/Game/Gameplay/DataTable/DT_AllData.DT_AllData"));

        // 3. 【第一层循环】遍历所有的刷怪器组
        for (int i = 0; i < TaskConfig.SpawnerGroups.Num(); i++)
        {
            // 拿到当前的组 
            FSpawnerGroup Group = TaskConfig.SpawnerGroups[i];

            // 4. 【第二层循环】遍历该组下面的所有怪物需求
            for (int j = 0; j < Group.MonsterReqs.Num(); j++)
            {
                FMonsterReq Req = Group.MonsterReqs[j];
                FName SelectedName = Req.Monster; // 拿到怪物类型

                // 5. 数据校验与查找 
                if (SelectedName.IsNone()) continue;

                // 优化：如果缓存里已经有了这个怪（比如刷怪器A和B都有哥布林），就不用再查表了
                if (CachedMonsterConfigs.Contains(SelectedName)) continue;

                FNeonAICharacterConfigTableRow TempConfig;
                // 查表
                if (DTloadSys.FindRow(n"MonsterConfig", SelectedName, TempConfig))
                {
                    // 存入 Map
                    CachedMonsterConfigs.Add(SelectedName, TempConfig);
                    
                    Print("哈基米成功加载怪物配置: " + SelectedName);
                }
                else
                {
                    Print("哈基米警告: 策划配了怪物 " + SelectedName + " 但数据表里没这行数据!", 5.0f, FLinearColor::Red);
                }
            }
        }
    } 

    // 获取怪物列表
    UFUNCTION()
    TArray<FName> GetMonsterNameOptions()
    {   
       auto _MonsterCfgTable = Cast<UDataTable>(LoadObject(nullptr,"/Game/Gameplay/AI/Data/DataTable/DT_Monster.DT_Monster"));
       return (_MonsterCfgTable != nullptr) ? _MonsterCfgTable.GetRowNames() : TArray<FName>();
    }

}

// 技术文档 ：https://bytedance.larkoffice.com/wiki/DuyhwxaOri2pGwk5I23c4tHTnee

/** 扫描区域形状枚举 */
enum EScanningShape
{
    Box,        // 立方体扫描
    Sphere,     // 球体扫描
    capsule     // 胶囊体扫描
}

/**
 * 任务名称：等待区域怪物清空(通用)
 * 逻辑描述：在指定区域内轮询检测怪物。
 * 1. 压帧处理：根据 CheckInterval 频率执行扫描，避免每帧检测消耗性能。
 * 2. 数量统计：统计区域内存活且符合条件的怪物总数，存入 CurrentMonsterNumber。
 * 3. 状态转换：当统计数量为 0 时，通过 Dispatcher 触发任务完成。
 */
UCLASS(Meta = (DisplayName = "等待区域怪物清空(通用)", Category = "任务系统|通用任务|怪物"))
class USTT_WaitForMonstersClear : USTT_TaskBase
{
    // ======================================================
    // 参数配置 (对外暴露的可编辑属性)
    // ======================================================

    UPROPERTY(EditAnywhere, DisplayName = "扫描方式")
    EScanningShape Shape;

    UPROPERTY(EditAnywhere, DisplayName = "检测半径/范围", Tooltip = "球体/胶囊体的半径，或立方体的半长")
    float32 SearchRadius = 1500.0f;

    UPROPERTY(EditAnywhere, DisplayName = "胶囊体高度 (半高)", Meta = (EditCondition = "Shape == EScanningShape::capsule"))
    float CapsuleHalfHeight = 1500.0f;

    UPROPERTY(EditAnywhere, DisplayName = "扫描目标类型", Tooltip = "当不开启'特有怪物检测'时，根据此通用身份类型进行过滤")
    ERoleType TargetRole = ERoleType::Monster;

    UPROPERTY(EditAnywhere, DisplayName = "扫描间隔时间", Tooltip = "性能优化参数：控制检测频率，单位秒。例如 1.0 代表每秒只检测一次")
    float CheckInterval = 1.0f; 

    UPROPERTY(EditAnywhere, DisplayName = "怪物检测圈ID", Tooltip = "用于查找场景中特定的边界 Actor (AMonsterBoundaryLine)")
    int32 ActorId = 0;

    UPROPERTY(EditAnywhere, DisplayName = "是否开启特有怪物检测", Tooltip = "开启后，将忽略 TargetRole，仅检测下方列表中的特定怪物配置ID")
    bool bUniqueMonsterDetection;

    UPROPERTY(EditAnywhere, DisplayName = "怪物列表", Meta = (EditCondition = "bUniqueMonsterDetection", GetOptions = "GetMonsterNameOptions"))
    TArray<FName> MonsterNames;

    UPROPERTY(EditAnywhere, DisplayName = "开启多边形边界过滤", Tooltip = "开启后，怪物必须在指定的 AMonsterBoundaryLine 多边形范围内才会被计入")
    bool bUseBoundaryCheck = false;

    // ------------------------------------------------------
    // 输出 / 事件委托
    // ------------------------------------------------------

    UPROPERTY(Category = "Output", DisplayName = "状态转换触发器", Tooltip = "当怪物数量归零时触发，用于 StateTree 跳转状态")
    FStateTreeDelegateDispatcher Dispatcher;

    UPROPERTY(Category = "Output", DisplayName = "怪物数量变化触发器", Tooltip = "当探测到的怪物数量发生变化时触发(例如从3变2),用于刷新 UI")
    FStateTreeDelegateDispatcher  MonsterNumChange;

    /** 实时统计的怪物数量，供外部压帧读取或调试查看 */
    UPROPERTY(EditDefaultsOnly, DisplayName = "怪物剩余数量")
    float CurrentMonsterNumber = 0.0f;

    // ======================================================
    // 内部运行时变量 (无需配置)
    // ======================================================
    
    /** 当前计时器，用于计算 CheckInterval */
    float CurrentTimer = 0.0f;

    /** 缓存的边界线 Actor，避免每帧去查找 */
    AMonsterBoundaryLine CachedBoundaryActor;

    /** 缓存的目标怪物配置数据（从 DataTable 读取的结构体） */
    TArray<FNeonAICharacterConfigTableRow> TargetMonsterConfigs;

    /** 用于单次扫描去重的哈希表，防止同一个 Actor 被多次 Trace 命中导致计数错误 */
    TSet<AActor> ScannedActors;

    /** 标记任务是否即将完成（用于在下一帧安全地结束任务） */
    bool bPendingComplete = false;

    bool bShouldChangeNumber = false;

    /** 记录上一次扫描的数量，用于对比是否发生变化，初始值设为-1以确保首次必然触发更新 */
    float LastMonsterNumber = -1.0f;

    // ======================================================
    // 任务生命周期 (StateTree 接口)
    // ======================================================

    /** * 任务激活进入状态时调用 
     * 初始化数据、加载配置、执行首次检查
     */
    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {   
        Super::LatentEnterState(Transition); 

        // 1. 初始化配置数据
        GetMonsterConfig();
        CurrentTimer = 0.0f;
        LastMonsterNumber = -1.0f;
        bPendingComplete = false;
        
        // 2. 获取并缓存边界 Actor
        CachedBoundaryActor = Cast<AMonsterBoundaryLine>(GetMonsterBoundary());

        // 3. 进入状态时立即执行一次检查，如果一开始就没有怪物，直接标记完成
        CheckStatus();
        if (CurrentMonsterNumber <= 0)
        {
            bPendingComplete = true;
        }
    }

    /** * 任务每帧更新 (Tick)
     * 处理计时器和完成逻辑
     */
    UFUNCTION(BlueprintOverride)
    void LatentTick(float DeltaTime)
    {
        // 1. 延后触发逻辑: 
        // 如果上一帧检测结果为清空，则在本帧开头触发委托并结束任务。
        // 这样做是为了保证逻辑执行顺序的安全性。
        if(bPendingComplete)
        {
            BroadcastDelegate(Dispatcher);
            FinishTask(true); // 报告任务成功结束
            return;
        }
        
        // 同样的延后操作，当前帧数据修改不广播，下一帧再进行广播操作
        if(bShouldChangeNumber)
        {
            BroadcastDelegate(MonsterNumChange);
            bShouldChangeNumber = false;
        }

        // 2. 压帧逻辑：累计时间未达到间隔则不执行扫描
        CurrentTimer += DeltaTime;

        if (CurrentTimer >= CheckInterval)
        {
            CurrentTimer = 0.0f; // 重置计时器
            
            CheckStatus(); // 执行核心检测

            // 如果本次检测结果为 0，标记为“待完成”，在下一帧 Tick 中结束
            if (CurrentMonsterNumber <= 0)
            {
                bPendingComplete = true;
            }
        }
    }

    // ======================================================
    // 核心功能函数
    // ======================================================

    /** * 状态检查入口
     * 执行扫描并对比数量变化
     */
    void CheckStatus()
    {
        // 执行物理扫描填充 CurrentMonsterNumber
        ExecuteInternalScanning();

        // 当数量发生变化时（例如怪物死亡或新怪物生成），触发 MonsterNumChange 委托
        if (CurrentMonsterNumber != LastMonsterNumber)
        {
            bShouldChangeNumber = true;
            // 更新历史记录值
            LastMonsterNumber = CurrentMonsterNumber;
        }
    }

    /** * 核心检测逻辑封装 - 物理检测与筛选
     * 使用 Trace 接口检测范围内的对象，并进行多重条件过滤
     */
    private void ExecuteInternalScanning()
    {
        // 1. 每次扫描前重置计数器和去重池
        CurrentMonsterNumber = 0;
        ScannedActors.Empty();

        AActor Owner = GetTaskContextActor();
        if (Owner == nullptr) return;

        // 配置物理检测参数：只检测 Pawn 类型 (Query3 通常对应 Pawn)
        TArray<EObjectTypeQuery> ObjectTypes;
        ObjectTypes.Add(EObjectTypeQuery::ObjectTypeQuery3); 

        // 忽略自己
        TArray<AActor> IgnoreList;
        IgnoreList.Add(Owner);

        TArray<FHitResult> OutHits;
        FVector Origin = Owner.GetActorLocation(); 

        // --- 2. 物理碰撞扫描 (根据 Shape 参数选择不同的 Trace 方式) ---
        bool bHit = false;
        if (Shape == EScanningShape::Sphere)
        {
            bHit = System::SphereTraceMultiForObjects(Origin, Origin, SearchRadius, ObjectTypes, false, IgnoreList, EDrawDebugTrace::ForOneFrame, OutHits, true); 
        }
        else if (Shape == EScanningShape::Box)
        {
            FVector BoxExtent = FVector(SearchRadius, SearchRadius, SearchRadius);
            bHit = System::BoxTraceMultiForObjects(Origin, Origin, BoxExtent, FRotator::ZeroRotator, ObjectTypes, false, IgnoreList, EDrawDebugTrace::ForOneFrame, OutHits, true); 
        }
        else if (Shape == EScanningShape::capsule)
        {
            bHit = System::CapsuleTraceMultiForObjects(Origin, Origin, SearchRadius, CapsuleHalfHeight, ObjectTypes, false, IgnoreList, EDrawDebugTrace::ForOneFrame, OutHits, true); 
        }

        // --- 3. 结果遍历与逻辑过滤 ---
        if (bHit)
        {
            for(int i = 0; i < OutHits.Num(); i++)
            {
                AActor HitActor = OutHits[i].GetActor();
                if (HitActor == nullptr) continue; 

                // [去重]：防止同一个 Actor 因为有多个组件被 Trace 击中而重复计算
                if (ScannedActors.Contains(HitActor)) continue; 

                ANeonAICharacter AIchar = Cast<ANeonAICharacter>(HitActor);
                
                // [存活检查]：过滤掉已经死亡但尸体还在的角色
                if (AIchar == nullptr || !AIchar.IsAlive()) continue;

                // [空间过滤]：如果开启了边界检查，判断角色是否在多边形内部
                if (bUseBoundaryCheck && CachedBoundaryActor != nullptr)
                {
                    if (!CachedBoundaryActor.IsPointInPolygon(AIchar.GetActorLocation()))
                        continue; 
                }

                bool bMatched = false;
                
                // [身份匹配]：根据配置决定是匹配具体 ID 还是通用类型
                if (bUniqueMonsterDetection)
                {
                    // 遍历配置列表，匹配具体的 TypeID
                    for(int j = 0; j < TargetMonsterConfigs.Num(); j++)
                    {
                        if (AIchar.GetTypeID() == TargetMonsterConfigs[j].ID)
                        {
                            bMatched = true; 
                            break;
                        }
                    }
                }
                else
                {
                    // 简单匹配通用 RoleType (如 Monster)
                    if (AIchar.RoleType == TargetRole)
                    {
                        bMatched = true; 
                    }
                }

                // 只有完全符合所有条件才计入总数
                if (bMatched)
                {
                    ScannedActors.Add(HitActor); // 加入去重池
                    CurrentMonsterNumber += 1;   // 计数 +1
                }
            }
        }
    }

    /** * 从数据表中加载特定怪物的配置数据
     * 仅当 bUniqueMonsterDetection 为 true 时执行
     */
    void GetMonsterConfig()
    {
        TargetMonsterConfigs.Empty();
        if (bUniqueMonsterDetection && MonsterNames.Num() > 0)
        {
            // 获取数据访问单例
            auto DTloadSys = UDTAccessSystem::Get();
            // 加载全部数据表 (注意：此处可能涉及同步加载，需注意性能)
            DTloadSys.InitLoadAllData(FSoftObjectPath("/Game/Gameplay/DataTable/DT_AllData.DT_AllData"));

            for (int i = 0; i < MonsterNames.Num(); i++)
            {
                FName SelectedName = MonsterNames[i];
                if (SelectedName.IsNone()) continue;
                
                // 从表中查找行数据并缓存
                FNeonAICharacterConfigTableRow TempConfig;
                if (DTloadSys.FindRow(n"MonsterConfig", SelectedName, TempConfig))
                {
                    TargetMonsterConfigs.Add(TempConfig);
                }
            }
        }
    }

    /** * 编辑器辅助函数
     * 为 MonsterNames 属性提供下拉列表选项
     */
    UFUNCTION()
    TArray<FName> GetMonsterNameOptions()
    {   
       auto _MonsterCfgTable = Cast<UDataTable>(LoadObject(nullptr,"/Game/Gameplay/AI/Data/DataTable/DT_Monster.DT_Monster"));
       return (_MonsterCfgTable != nullptr) ? _MonsterCfgTable.GetRowNames() : TArray<FName>();
    }

    /** * 获取空间边界 Actor
     * 利用 TaskUtil 工具库查找最近的符合 ActorId 的对象
     */
    AActor GetMonsterBoundary()
    {
        return TaskUtil_ST::GetNearestLocationActor(GetTaskContextActor().GetActorLocation(), ActorId, SearchRadius);
    }
}
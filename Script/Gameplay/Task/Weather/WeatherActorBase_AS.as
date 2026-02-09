//天气状态变化代理[参数1：变化设备  参数2：目前状态  参数3：设备ID]
event void FWeatherActorStateChange();
class AWeatherActorBase_AS : ANeonTaskItemActorBase
{
    UPROPERTY(DefaultComponent)
    USceneComponent SceneRoot;
    UPROPERTY(DefaultComponent)
    UStateTreeComponent WeatherStateTree;
    /*
        为了便于策划观察，将粒子组件放在其下，使用名字进行绑定BindNiagareComponent()
        UNiagaraComponent NiagaraFX01;
        GetComponent(UNiagaraComponent, n"ComponentName")
    */
    UPROPERTY(DefaultComponent,Attach = SceneRoot)
    USceneComponent WeatherFXRoot;
    UPROPERTY(DefaultComponent,Attach = SceneRoot)
    USplineComponent BoundLine;

//#region REGION Config
    UPROPERTY(Category = "WeatherConfig|Base", DisplayName = "天气是否自动激活")
    bool bWeatherAutoActive = true;
    UPROPERTY(Category = "WeatherConfig|Base", DisplayName = "天气配置表")
    UDataTable WeatherTable;
    UPROPERTY(BlueprintReadWrite, Category = "WeatherConfig|Base", DisplayName = "天气区域类型")
    WeatherActorType::EWeatherActorAreaType WeatherAreaType = WeatherActorType::EWeatherActorAreaType::PCG_Circle;
    private float AreaRadiu = 50000;

    FThunderstormWeatherActorConfig WeatherCongif;
    //任务修改人天其状态的代理
    FWeatherActorStateChange WeatherActorStateChangeDelegate;
//#endregion REGION Config

//#region REGION Var
    //天气自身的状态
    UPROPERTY(BlueprintReadOnly, Replicated, ReplicatedUsing = OnRep_WeatherStateData)
    WeatherActorType::FWeatherActorStateData WeatherStateData;
    UPROPERTY(BlueprintReadWrite)
    UDataAsset WeatherInitConfig;
    //范围判断
    float MinRadiu;
    float MaxRadiu;
    FVector2D LogicCenter;
    TArray<FVector2D> Vertices;
    bool bSpawnEffect = true;
//#endregion REGION Var

    UPROPERTY(Meta = (Categories = "AI.Environment.Weather"))
    FGameplayTag AIEnvironmentTag;

    UFUNCTION()
    void OnRep_WeatherStateData()
    {
        UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} ::OnRep_WeatherStateData() State:{WeatherStateData.WeatherState} Net:{GetWorld().GetNetMode()}");
        if(WeatherStateData.WeatherState == WeatherActorType::EWeatherActorState::Start)
        {

        }
    }

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} ::BeginPlay() Net:{GetWorld().GetNetMode()}");
    }

    UFUNCTION(BlueprintOverride)
    void ConstructionScript()
    {
        if(WeatherAreaType == WeatherActorType::EWeatherActorAreaType::PCG_Circle)
        {
            GetPCGMapData();
        }
    }

    void GetPCGMapData()
    {
        UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} ::GetPCGMapData() Type PCG_Circle Net:{GetWorld().GetNetMode()}");
        ALyraWorldSettings LyraWorldSettings = Cast<ALyraWorldSettings>(this.GetWorld().GetWorldSettings());
        if(LyraWorldSettings != nullptr)
        {
            int32 MapDifficultID = LyraWorldSettings.GetModeMapDifficultID();//102001;
            if(MapDifficultID > 0)
            {
                SetPCGCircleRadiu(MapDifficultID);
            }
            else
            {
                UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} ::GetPCGMapData() Type PCG_Circle Wait Res Net:{GetWorld().GetNetMode()}");
                LyraWorldSettings.OnModeMapDifficultChangeDelegate.AddUFunction(this, n"SetPCGCircleRadiu");
            }
        }
    }

    UFUNCTION()
    void SetPCGCircleRadiu(int32 MapDifficultIDRes)
    {
        UPCGLevelGlobalConfig Config;
        bool  bHas = UPointScatterMgr::Get().GetPCGLevelGlobalConfig(MapDifficultIDRes,Config);
        if(bHas && Config.PCGMapConfig.BoundaryRadius > 0)
        {
            AreaRadiu = Config.PCGMapConfig.BoundaryRadius;
            this.Modify();
            UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} ::GetPCGMapData() Success  AreaRadiu= {AreaRadiu}  Net:{GetWorld().GetNetMode()}");
        }
    }

    //初始化边界数据
    void InitAreaData()
    {
        if(WeatherAreaType == WeatherActorType::EWeatherActorAreaType::Polygon)
        {
            MinRadiu = MAX_flt;
            MaxRadiu = -1;
            FVector2D loc = FVector2D(GetActorLocation().X, GetActorLocation().Y);
            int32 PointCount = BoundLine.GetNumberOfSplinePoints();
            if(!BoundLine.IsClosedLoop() || PointCount < 3)
            {
                UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Warning, f"{this.GetName()} ::InitAreaData() Error SplineComponent Net:{GetWorld().GetNetMode()}");
                return;
            }
            LogicCenter = FVector2D::ZeroVector;
            for(int32 i = 0; i < PointCount;i++)
            {//获取顶点和最大、最小半径
                FVector Point3 = BoundLine.GetLocationAtSplinePoint(i, ESplineCoordinateSpace::World);
                LogicCenter = LogicCenter + FVector2D(Point3.X, Point3.Y);
            }
            LogicCenter = (LogicCenter / PointCount);
            //打射线
            //System::DrawDebugSphere(FVector(LogicCenter.X, LogicCenter.Y, 0),1000,80,FLinearColor::Red, 100);

            for(int32 i = 0; i < PointCount;i++)
            {//获取顶点和最大、最小半径
                FVector Point3 = BoundLine.GetLocationAtSplinePoint(i, ESplineCoordinateSpace::World);
                Vertices.Add(FVector2D(Point3.X, Point3.Y));
                if(MinRadiu > LogicCenter.Distance(FVector2D(Point3.X, Point3.Y)))
                {
                    MinRadiu = LogicCenter.Distance(FVector2D(Point3.X, Point3.Y));
                }
                if(MaxRadiu < LogicCenter.Distance(FVector2D(Point3.X, Point3.Y)))
                {
                    MaxRadiu = LogicCenter.Distance(FVector2D(Point3.X, Point3.Y));
                }
            }
        }
    }

    void InitWeatherActor(float InMinRadiu, float InMaxRadiu, TArray<FVector2D> InVertices, FVector2D InLogicCenter)
    {
        MinRadiu = InMinRadiu;
        MaxRadiu = InMaxRadiu;
        Vertices = InVertices;
        LogicCenter = InLogicCenter;
    }

    //初始化天气数据
    void InitWeatherData()
    {
        UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} ::InitWeatherData() Diff:{Neon::GetGameDifficultyLevel()}  Net:{GetWorld().GetNetMode()}");
    }

    //天气的Tick逻辑【如果有】
    void WeatherStateTick(float DeltaSeconds)
    {

    }

    //切换天气
    UFUNCTION(BlueprintEvent)
    void ChangeWeather(UDataAsset WeatherConfig, float ChangeTime)
    {

    }

    //天气触发
    void WeatherEffect()
    {
        UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} ::WeatherEffect() Net:{GetWorld().GetNetMode()}");
    }

    
    //[Server] 天气重新启动 依据配置随机时间
    void SetWeatherTimeDataRandom()
    {
        UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} ::SetWeatherTimeDataRandom() Net:{GetWorld().GetNetMode()}");
    }

    //[Server] 修改天气状态
    void SetWeatherState(WeatherActorType::EWeatherActorState NewState, bool bRandom)
    {
        UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} ::SetWeatherState() Net:{GetWorld().GetNetMode()}");

        if (NewState == WeatherActorType::EWeatherActorState::Effect || NewState == WeatherActorType::EWeatherActorState::Close)
        {
            FNeonAIEnvironmentStateMessage EventData;
            EventData.EnvironmentTag = AIEnvironmentTag;
            EventData.bEnabled = NewState == WeatherActorType::EWeatherActorState::Effect;
            UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_AI_Environment_StateChanged, EventData);
        }
    }

    //绑定所需的粒子组件
    void BindNiagareComponent()
    {
        UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} ::BeginPlay-BindNiagareComponent() Net:{GetWorld().GetNetMode()}");
    }

/************************************任务树Statetree**************************************/
    //任务StateTree相关逻辑[状态改变]
    UFUNCTION(BlueprintOverride)
    void OnStateChanged()
    {
        if(GetTaskItemState() == ETaskItemState::State2)
        {//State2 代表启动
            ForceOpenWeather();
        }
        else if(GetTaskItemState() == ETaskItemState::State3)
        {//State3 代表关闭
            ForceCloseWeather();
        }
    }

    UFUNCTION()
    void ForceOpenWeather()
    {//强制开启天气

    }

    //bCloseOnce 是否只强制关闭一轮循环， false：永久关闭天�?
    UFUNCTION()
    void ForceCloseWeather(bool bCloseOnce = true)
    {//强制关闭天气
        
    }
/************************************GM指令**************************************/
    UFUNCTION()
    void SpawnSingleEffect(FVector EffectLoc)
    {

    }

/************************************工具函数**************************************/
    //获取随机时长
    float GetRandomFromVector2D(FVector2D TimeRange)
    {
        return Math::RandRange(TimeRange.X, TimeRange.Y);
    }
    //获取一系列随机点
    TArray<FVector2D> GetRandomPoints(FVector2D StartPoint, int32 Count, int32 MinDistance)
    {
        //最大尝试次数
        int32 MaxAttempts = 5;
        //候选数目
        int32 Candidates = 3;
        //存入第一个初始点
        TArray<FVector2D> PointsList;
        PointsList.Add(StartPoint);
        int CurAttempt = 0;
        while (PointsList.Num() < Count && CurAttempt < MaxAttempts)
        {
            FVector2D BestCandidate = FVector2D::ZeroVector;
            float MaxDisSqr = 0;
            //为每个确认过的点都选取K个候选点
            //为了找到最佳候选点，且避免提前退出
            for (FVector2D point : PointsList)
            {
                for (int i = 0; i < Candidates; i++)
                {
                    FVector2D CandidatePoint = GenerateCandidatePoint(point, MinDistance);
                    float MinDisSqr = CalcMinDisSqr(CandidatePoint, PointsList);
                    //距离更远的候选点才是更好的候选点
                    if (MinDisSqr > MaxDisSqr)
                    {
                        MaxDisSqr = MinDisSqr;
                        BestCandidate = CandidatePoint;
                    }   
                }
            }

            if (BestCandidate != FVector2D::ZeroVector && MaxDisSqr >= MinDistance * MinDistance)
            {
                //找到了最佳候选点,记录，重置尝试次数
                PointsList.Add(BestCandidate);
                CurAttempt = 0;
            }
            else
            {
                //没有找到最佳候选点，更新尝试次数
                CurAttempt++;
            }
        }
        UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} ::GetRandomPoints() Count:{PointsList.Num()}-{Count} Net:{GetWorld().GetNetMode()}");
        return PointsList;
    }
    //获取圆周上的一点
    FVector2D GenerateCandidatePoint(FVector2D OriginalPoint, int32 MinDistance)
    {
        //在 MinDistance ~ 1.5 MinDistance 的范围内生成
        float Radius = MinDistance + MinDistance * Math::RandRange(0,1.5f);
        float AngleInRad = 2.0f * 3.141592f * Math::RandRange(0,1.0f);
        float x = OriginalPoint.X + Radius * Math::Cos(AngleInRad);
        float y = OriginalPoint.Y + Radius * Math::Sin(AngleInRad);
        //x = Mathf.Clamp(x, 0, MapWidth);
        //y = Mathf.Clamp(y, 0, MapHeight);
        return FVector2D(x, y);
    }
    //获取dis*dis
    private float CalcMinDisSqr(FVector2D CandidatePoint, TArray<FVector2D> Points)
    {
        float MinDis = MAX_flt;
        for (auto point : Points)
        {
            
            float DisSqr = CandidatePoint.DistSquared(point);
            if(DisSqr > 1.0f && DisSqr < MinDis)
            {
                MinDis = DisSqr;
            }
        }
        return MinDis;
    }

    //判断点是否在一个区域内【无视高度】
    bool IsPointInArea(FVector2D TPoint, TArray<FVector2D> Bounds)
    {
        if(WeatherAreaType == WeatherActorType::EWeatherActorAreaType::PCG_Circle)
        {
            return TPoint.Distance(FVector2D(0,0)) <= AreaRadiu;
        }
        else if(WeatherAreaType == WeatherActorType::EWeatherActorAreaType::Polygon)
        {
            int32 NumVertices = Bounds.Num();
            if (NumVertices < 3)
            {
                return false;
            }

            bool bIsInside = false;
            //for (int32 i = 0, j = NumVertices - 1; i < NumVertices; j = i++)
            for (int32 i = 0; i < NumVertices; i = i + 1)
            {
                // 计算前一个顶点的索引 j，并处理环绕情况
                int32 j = (i + NumVertices - 1) % NumVertices;
                // 检查边的Y坐标范围是否跨越了测试点的Y坐标
                if (((Bounds[i].Y > TPoint.Y) != (Bounds[j].Y > TPoint.Y)) &&
                    // 计算射线与边的交点的X坐标，并判断是否在测试点的右侧
                    (TPoint.X < (Bounds[j].X - Bounds[i].X) * (TPoint.Y - Bounds[i].Y) / (Bounds[j].Y - Bounds[i].Y) + Bounds[i].X))
                {
                    // 每有一个交点，内外状态翻转一次
                    bIsInside = !bIsInside;
                }
            }
            return bIsInside;
        }
        return false;
        
    }

    //获取一个随机二维点
    FVector2D GetRandomPointInArea(float MinR, float MaxR, TArray<FVector2D> Bounds)
    {
        if(WeatherAreaType == WeatherActorType::EWeatherActorAreaType::PCG_Circle)
        {
            return Math::RandPointInCircle(AreaRadiu);
        }
        else if(WeatherAreaType == WeatherActorType::EWeatherActorAreaType::Polygon)
        {
            //尝试3次
            int32 TryTime = 3;

            for(int32 i = 0; i < 3; i++)
            {
                FVector2D point = Math::RandPointInCircle(MaxR);
                if(IsPointInArea(point, Bounds))
                {
                    return point + LogicCenter;
                }
            }

            FVector2D point = Math::RandPointInCircle(MinR);
            return point + LogicCenter;
        }
        return FVector2D::ZeroVector;
        
    }

    //获取范围内的玩家
    TArray<FVector> GetPlayerLocationInArea()
    {
        TArray<FVector> PlayerFVectorList;
        AGameStateBase GS =  Gameplay::GetGameState();
        if(!IsValid(GS)) return PlayerFVectorList;
        TArray<TObjectPtr<APlayerState>> PlayerStates =  GS.PlayerArray;
        for(auto ps : PlayerStates)
        {
            if(IsValid(ps.Get()))
            {
                APawn Player = ps.Get().GetPawn();
                if(IsValid(Player))
                {
                    FVector loc = Player.GetActorLocation();
                    if(IsPointInArea(FVector2D(loc.X, loc.Y), Vertices))
                    {
                        PlayerFVectorList.Add(Player.GetActorLocation());
                    }
                }
            }
        }
        return PlayerFVectorList;
    }

    // 判断一个点是否在天气区域内
    bool IsLocationInWeatherArea(FVector InLocation)
    {
        return IsPointInArea(FVector2D(InLocation.X, InLocation.Y), Vertices);
    }

    //获取平面距离
    float GetFVector3DDistanceIn2D(FVector v1, FVector v2)
    {
        return FVector2D(v1.X, v1.Y).Distance(FVector2D(v2.X, v2.Y));
    }

    //获取质心
    FVector GetVectorListCenter(TArray<FVector> VectorList)
    {
        FVector Center = FVector::ZeroVector;
        for(auto v : VectorList)
        {
            Center  = Center + v;
        }

        return Center/VectorList.Num();
    }

    //获取玩家分组
    TArray<WeatherActorType::FWeatherEffectPlayerGroupData> GetPlayerGroups(TArray<FVector> PlayerLocs)
    {
        TArray<WeatherActorType::FWeatherEffectPlayerGroupData> Groups;
        for(int i = 0; i < PlayerLocs.Num(); i++)
        {
            if(Groups.Num() == 0)
            {
                WeatherActorType::FWeatherEffectPlayerGroupData WEPGD;
                WEPGD.PlayerList.Add(PlayerLocs[i]);
                WEPGD.Center = GetVectorListCenter(WEPGD.PlayerList);
                Groups.Add(WEPGD);
            }
            else
            {
                bool bFindGroup = false;
                for(int j = 0; j < Groups.Num(); j++)
                {
                    float Dis = GetFVector3DDistanceIn2D(Groups[j].Center, PlayerLocs[i]);
                    if(Dis <= WeatherCongif.WeatherEffectBase.PlayerDistance)
                    {
                        Groups[j].PlayerList.Add(PlayerLocs[i]);
                        Groups[j].Center = GetVectorListCenter(Groups[j].PlayerList);
                        bFindGroup = true;
                        break;
                    }
                }
                if(!bFindGroup)
                {
                    WeatherActorType::FWeatherEffectPlayerGroupData WEPGD;
                    WEPGD.PlayerList.Add(PlayerLocs[i]);
                    WEPGD.Center = GetVectorListCenter(WEPGD.PlayerList);
                    Groups.Add(WEPGD);
                }
            }
        }
        return Groups;
    }

};



namespace WeatherActorType
{
    USTRUCT()
    struct FWeatherActorBaseConfig
    {
        //天气启动时间区间(秒)
        UPROPERTY(Category = "Base")
        FVector2D WeatherTs;
        //天气持续时间区间(秒)
        UPROPERTY(Category = "Base")
        FVector2D WeatherTp;
        //天气暂停时间区间(秒)
        UPROPERTY(Category = "Base")
        FVector2D WeatherTcd;
        //天气过渡：过渡到准备生效
        UPROPERTY(Category = "Base")
        float WeatherToStartTransitionTime = 5;
        //天气过渡：过渡到开始生效
        UPROPERTY(Category = "Base")
        float WeatherToEffectTransitionTime = 3;
        //天气过渡：过渡到结束
        UPROPERTY(Category = "Base")
        float WeatherToEndTransitionTime = 5;
    }

    USTRUCT()
    struct FWeatherActorEffectConfig
    {
        //天气效果间隔区间(秒)
        UPROPERTY(Category = "Base")
        FVector2D WeatherEffectCd = FVector2D(1,3);
        //闪电生成在玩家头顶的概率[0-100]
        UPROPERTY(Category = "Base")
        int32 SpawnAtPlayerRate = 1;
        //闪电生成在玩家身边的范围
        UPROPERTY(Category = "Base")
        int32 SpawnAtPlayerDistance = 100;
        //闪电生成在玩家附近的概率[0-100]
        UPROPERTY(Category = "Base")
        int32 SpawnAroundPlayerRate = 70;
        //闪电生成在玩家附近的范围
        UPROPERTY(Category = "Base")
        int32 SpawnAroundPlayerDistance = 2000;
        //每次闪电生成数量
        UPROPERTY(Category = "Base")
        int32 LightingCount = 3;
        //闪电间的基础距离
        UPROPERTY(Category = "Base")
        int32 LightingDistance = 3000;
        //玩家分组——边界间距
        UPROPERTY(Category = "Base")
        int32 PlayerDistance = 1900;
    }

    USTRUCT()
    struct FWeatherLightingConfig
    {
        //落雷伤害参数
        UPROPERTY(Category = "Base", Instanced)
        FNeonExplosionParams ExplosionParams;
        //落雷对怪物增伤系数
        UPROPERTY(Category = "Base")
        float MonsterDamageRatio = 2;
        //落雷的场景破坏等级
        UPROPERTY(Category = "Base")
        int32 SceneDestroyableLevel = 2;
        //落雷附着交互台概率
        UPROPERTY(Category = "Base")
        int32 SpawnAtPlayerRate = 1;
        //落雷附着玩家概率
        UPROPERTY(Category = "Base")
        int32 SpawnAtDeviceRate = 1;
        //落雷附加的Buff
        UPROPERTY(Category = "Base")
        TSubclassOf<UNeonBuffBase> MonsterBuff;
        //落雷附加的Buff
        UPROPERTY(Category = "Base")
        TSubclassOf<UNeonBuffBase> PlayerBuff;
        //Buff持续时间
        UPROPERTY(Category = "Base")
        float BuffTime = 5;
        //镜头抖动强度
	    UPROPERTY(Category = "CameraShake", meta=(ClampMin="0.0"))
	    float CameraShakeIntensity = 1;
	    //镜头抖动外圈半径, 必须大于衰减距离
	    UPROPERTY(Category = "CameraShake", meta=(ClampMin="0.0"))
	    float CameraShakeRadius = 650.0f;
        //相机抖动衰减距离
	    UPROPERTY(Category = "CameraShake", meta=(ClampMin="0.0"))
	    float CameraShakeStartReduceRadius = 450.0f;
    }

    //天气自身的状态[初始化、开启中、关闭中...]
    enum EWeatherActorState
    {
        None,
        Init,
        Start,
        Open,
        Effect,
        Close,
        End,
        Change,
    }

    //天气状态数据
    USTRUCT(Blueprintable)
    struct FWeatherActorStateData
    {
        //天气状态
        UPROPERTY()
        WeatherActorType::EWeatherActorState WeatherState;
        //天气首次启动时间
        UPROPERTY()
        float StartTime;
        //天气暂停时间
        UPROPERTY()
        float CloseTime;
        //天气运行时间
        UPROPERTY()
        float EffectTime;
        //天气触发每次间隔时间
        UPROPERTY()
        float PerEffectTime;
    };

    USTRUCT()
    struct FWeatherEffectPlayerGroupData
    {
        TArray<FVector> PlayerList;
        FVector Center;
    }

    //天气区域的判断模式
    enum EWeatherActorAreaType
    {
        //多边形
	    Polygon,
	    //圆
	    PCG_Circle,
    }
}



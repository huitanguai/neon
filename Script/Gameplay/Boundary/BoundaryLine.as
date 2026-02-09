class ABoundaryLine : ANeonTaskBoundaryBase
{
//#region REGION BaseConfig
    // 后处理配置表
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	TObjectPtr<UDataTable> PostProcessSetTable;
    
    // 后处理效果ID
    UPROPERTY(EditAnywhere, Category="Config", DisplayName="当前效果ID")
    int32 PostProcessIndex = 2;

    // 死亡倒计时
    UPROPERTY(EditAnywhere, Category="Config", DisplayName="死亡倒计时")
    int32 DieCDTime = 10;

    // 绘制调试信息
    UPROPERTY(EditAnywhere, Category="Config", DisplayName="死亡倒计时")
    bool bDebug = false;

    UPROPERTY(EditAnywhere, Category="Config", DisplayName="边界形状")
    EBoundaryLineType BoundaryLineType = EBoundaryLineType::Circle;

    UPROPERTY(Meta = (EditCondition = "BoundaryLineType = EBoundaryLineType::Circle"), Category = "Config", DisplayName="圆半径")
    int32 Radius = 500; // 圆的半径

    UPROPERTY(Meta = (EditCondition = "BoundaryLineType = EBoundaryLineType::Circle"), Category = "Config", DisplayName="圆上点")
    int32 CirclePointCount = 16;

    bool bReadPCGData = false;

//#endregion REGION BaseConfig

    float CurCDTime = 0;

    // 战斗区域边界点集
    TArray<FVector2D> PointList;

    APostProcessVolume PVolumeActor;
    int32 CurIndex = 0;
    bool bIsInClient = false;
    int32 TaskTickIndex = 0;

    FGameplayMessageListenerHandle ListenHandle;

    // 状态翻转
    bool bPrevState = false;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        // 通过样条线获得战斗区域边界点集合
        int32 Num = SplineComponent.GetNumberOfSplinePoints();
        PointList.Empty();
        for (int i=0 ; i<Num; i++)
        {
            FSplinePoint Point = SplineComponent.GetSplinePointAt(i,ESplineCoordinateSpace::World);
            PointList.Add(FVector2D(Point.Position.X, Point.Position.Y));
        }

        // 客户端表现逻辑
        bIsInClient = Neon::IsClientOrStandalone(this);
        if (bIsInClient)
        {
            // 在客户端监听玩家死亡事件
            ListenHandle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Player_OnDeathStarted,this,n"OnDeathStarted",FLyraVerbMessage());
        }
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        SetPostProcess(1);
        RemovePVolumeActor();
        UGameplayMessageSubsystem::Get().UnregisterListener(ListenHandle);
    }

    UFUNCTION(BlueprintOverride)
    void ConstructionScript()
    {
        ReadPCGDataFuc();
        RefreshLine();
    }

    void ReadPCGDataFuc()
    {
        if(!bReadPCGData)
        {
            if(Radius == 500)// temp use 默认值才修改
            {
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
        }
        
    }

    UFUNCTION()
    void SetPCGCircleRadiu(int32 MapDifficultIDRes)
    {
        UPCGLevelGlobalConfig Config;
        bool  bHas = UPointScatterMgr::Get().GetPCGLevelGlobalConfig(MapDifficultIDRes,Config);
        if(bHas && Config.PCGMapConfig.BoundaryRadius > 0)
        {
            Radius = Math::CeilToInt(Config.PCGMapConfig.BoundaryRadius);
            this.Modify();
            UE_LOG(n"ABoundaryLine", ELogVerbosity::Log, f"{this.GetName()} ::GetPCGMapData() Success  AreaRadiu= {Radius}  Net:{GetWorld().GetNetMode()}");
            bReadPCGData = true;
        }
    }

    void RefreshLine()
    {
        int32 Num = SplineComponent.GetNumberOfSplinePoints();
        if(BoundaryLineType == EBoundaryLineType::Circle)
        {
            SplineComponent.SetClosedLoop(true);

            if(Num > CirclePointCount)
            {
                for (int32 i = Num -1 ; i >= CirclePointCount; i--)
                {
                    SplineComponent.RemoveSplinePoint(i,false);
                }
            }

            for (int32 i = 0; i < CirclePointCount; ++i)
            {
                const float Angle = (2.0f * PI * i) / CirclePointCount;
                const FVector Position = FVector(Math::Cos(Angle) * Radius, Math::Sin(Angle) * Radius, 0.0f);
                if(i < Num)
                {
                    SplineComponent.SetLocationAtSplinePoint(i,Position,ESplineCoordinateSpace::Local,false);
                }else
                {
                    SplineComponent.AddSplinePoint(Position, ESplineCoordinateSpace::Local, false);
                }
            }

            for (int32 i = 0; i < CirclePointCount; ++i)
            {
                const float Angle = (2.0f * PI * i) / CirclePointCount;
                
                const FVector TangentDirection = FVector(-Math::Sin(Angle), Math::Cos(Angle), 0.0f);
                
                float PointCount = CirclePointCount;
                const float TangentLength = Radius * 0.5555f;
                
                const FVector InArriveTangent = TangentDirection * TangentLength;
                const FVector InLeaveTangent = TangentDirection * TangentLength;
                
                SplineComponent.SetTangentsAtSplinePoint(i, InArriveTangent, InLeaveTangent, ESplineCoordinateSpace::Local,false);
                //SplineComponent.SetSplinePointType(i,ESplinePointType::CurveCustomTangent,false);
                SplineComponent.SetSplinePointType(i,ESplinePointType::Linear,false);
            }

            SplineComponent.UpdateSpline();

        }else
        {

            for (int32 i = 0; i < Num; ++i)
            {
                SplineComponent.SetSplinePointType(i,ESplinePointType::Linear,false);
            }

            SplineComponent.UpdateSpline();
        }
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        // 客户端逻辑
        if (bIsInClient)
        {
            // tick降帧
            if (TaskTickIndex%20 == 0)
            {
                // 判定玩家是否在区域内
                bool bIsInBoundary = CheckPlayerInBoundary();
                // 状态翻转逻辑
                if (bIsInBoundary != bPrevState)
                {
                    bPrevState = bIsInBoundary;
                    if (bIsInBoundary)
                    {
                        // 默认后处理效果
                        SetPostProcess(1);
                        HideView();
                    }
                    else
                    {
                        // 玩家在非战斗区域外的后处理效果
                        SetPostProcess(PostProcessIndex);
                        ShowView();
                    }
                }
            }
            
            if (CurCDTime > 0)
            {
                CurCDTime = CurCDTime-DeltaSeconds;
                UBoundaryTipWnd BoundaryTipWnd = Cast<UBoundaryTipWnd>(ViewUtil::GetWndBaseByWndName(GameMainWndName::BoundaryTip));
                if (BoundaryTipWnd != nullptr)
                {
                    // 对TextBlock设置倒计时
                    BoundaryTipWnd.SetData(Math::CeilToInt(CurCDTime));
                }

                if (CurCDTime <= 0)
                {
                    // 倒计时结束, 隐藏tips, 发送"离开战斗区域死亡事件"
                    CurCDTime = 0;
                    HideView();
                    SendBoundaryDeath(true);
                }
            }

            TaskTickIndex = TaskTickIndex +1;
        }
    }

    // 后处理相关
    void AddPVolumeActor()
    {
        if (PVolumeActor == nullptr)
        {
            APostProcessVolume WorldPostProcessVolume = Gameplay::GetActorOfClass(APostProcessVolume);
            if (WorldPostProcessVolume != nullptr)
            {
                PVolumeActor = WorldPostProcessVolume;
            }
            else
            {
                PVolumeActor = SpawnActor(APostProcessVolume);
            }
        }
    }

    // 后处理相关
    void RemovePVolumeActor()
    {
        CurIndex = 0;
    }

    // 显示Tips
    void ShowView()
    {
        if (!bIsInClient)
        {
            return;
        }
        
        if (!ViewUtil::IsShowWnd(GameMainWndName::BoundaryTip))
        {
            ViewUtil::ShowWnd(GameMainWndName::BoundaryTip);
            
            // 设置倒计时时长, 取自配置
            CurCDTime = DieCDTime;
        }
    }

    // 隐藏Tips
    void HideView()
    {
        if (!bIsInClient)
        {
            return;
        }

        if (ViewUtil::IsShowWnd(GameMainWndName::BoundaryTip))
        {
            ViewUtil::HideWnd(GameMainWndName::BoundaryTip);
        }

        CurCDTime = 0;
    }

    // 设置后处理
    void SetPostProcess(int32 Value)
    {
        if (Value != CurIndex)
        {
            if (Value == PostProcessIndex)
            {
                AddPVolumeActor();
            }

            if (PVolumeActor != nullptr)
            {
                FRenderStylePostProcessData SData;
                FString TempString = String::Conv_IntToString(Value);
                bool bHas = PostProcessSetTable.Get().FindRow(FName(TempString),SData);
                if (bHas)
                {
                    PVolumeActor.Settings = SData.Settings;
                    PVolumeActor.bEnabled = true;
                    PVolumeActor.BlendWeight = 1.0f;
                    PVolumeActor.bUnbound = true;
                }
            }
            
            CurIndex = Value;
            if (Value != PostProcessIndex)
            {
                RemovePVolumeActor();
            }
        }
    }

    // 判断玩家是否在作战区域内
    bool CheckPlayerInBoundary()
    {
        // 返回值默认为true
        bool bBackData = false;

        ACharacter Character = Gameplay::GetPlayerCharacter(0);
        if (Character != nullptr)
        {   
            // 角色所在位置
            FVector ActorLocation = Character.GetActorLocation();

            // 玩家是否在区域内
            bBackData = CheckPointInBoundary(ActorLocation);
        }
        else
        {
            // 判断玩家死亡状态
            bool bIsDeath = BagUtil::PlayerIsDeath();
            if (bIsDeath)
            {
                // 可能有问题, 玩家处于死亡状态就一定是在区域内吗?
                bBackData = true;
            }
        }
        
        return bBackData;
    }

    // 获取距离指定点最近的、在样条曲线上的点
    UFUNCTION()
    FVector FindLocationClosestToWorldLocation(FVector WorldLocation)
    {
        FVector BackData = SplineComponent.FindLocationClosestToWorldLocation(WorldLocation, ESplineCoordinateSpace::World);
        return BackData;
    }

    // 向任务系统发送事件
    void SendBoundaryDeath(bool bToDeath)
    {
        // 获取组件
        UGameTaskComponent_ST TaskComponent = TaskUtil_ST::GetTaskComponent();
        ALyraPlayerController PlayerController = TaskUtil::GetPlayerController();
        if (TaskComponent==nullptr || PlayerController==nullptr)
        {
            return;
        }

        // 获取主控端角色
        ACharacter Character = Gameplay::GetPlayerCharacter(0);
        if (Character == nullptr)
        {
            return;
        }

        // 角色当前位置
        FVector ActorLocation = Character.GetActorLocation();
        // 获取距离指定位置最近的、在样条线上的点
        FVector NewSafePosition = FindLocationInsideSplineBoundary(ActorLocation, 1000.0f, 1500.0f);
        if (bDebug)
        {
            System::DrawDebugSphere(NewSafePosition, 60.f, 12, FLinearColor::Yellow, 120.f, 1.f);
        }

        // 最终推荐位置
        FVector OutPosition;
        // 是否有导航数据
        bool bHasNavigation = false;
        // 是否射线命中
        bool bHasHitBlock = false;

        // 判断点是否在导航区域内
        bHasNavigation = UNavigationSystemV1::ProjectPointToNavigation(NewSafePosition, OutPosition,nullptr,nullptr);
        if (!bHasNavigation)
        {
            // 不在导航面内, 向下打射线
            FHitResult HitResult = FHitResult();
            bool bHitFirst = Neon::TraceLine(GetWorld(),HitResult,
                NewSafePosition+FVector(0.0f, 0.0f, 5000.0f),
                NewSafePosition-FVector(0.0f, 0.0f, 5000.0f),
                ECollisionChannel::ECC_Visibility, Character);
            if (bHitFirst)
            {
                // 第一次打中
                OutPosition =  HitResult.ImpactPoint;
                bHasHitBlock = true;
            }
            else
            {
                // 第一次射线没打中, 修改射线起始点与终点
                FHitResult HitResult2 = FHitResult();
                bool bHitSecond = Neon::TraceLine(GetWorld(),HitResult2,
                NewSafePosition+FVector(0.0f, 0.0f, 15000.0f),
                NewSafePosition-FVector(0.0f, 0.0f, 15000.0f),
                ECollisionChannel::Ground,Character);
                if (bHitSecond)
                {
                    OutPosition =  HitResult2.ImpactPoint;
                    bHasHitBlock = true;
                }
            }
        }
        
        // 根据查找结果发送事件
        if (bHasNavigation || bHasHitBlock)
        {
            if(bToDeath)
            {
                // ServerRPC, 令玩家死亡, 并记录原因
                TaskComponent.SendBoundaryDeath_Server(PlayerController, OutPosition);
            }
            else
            {
                // ServerRPC, 仅记录原因
                TaskComponent.SendToBoundaryPosition_Server(PlayerController, OutPosition);
            }

            FName FindType = bHasNavigation ? n"bHasNavigation" : n"bHasHitBlock";
            Log(f"SendBoundaryDeath_Server, FindPointType:{FindType},  Death:{bToDeath}");
        }
    }

    // 玩家死亡事件回调
    UFUNCTION()
    void OnDeathStarted(FGameplayTag GameTag,FLyraVerbMessage Message)
    {
        ALyraCharacter Character = Cast<ALyraCharacter>(Message.Instigator);
        if (Character==nullptr)
        {
            return;
        }

        ALyraPlayerState PlayerState = Character.GetLyraPlayerState();
        if (PlayerState==nullptr)
        {
            return;
        }

        int64 PlayerUID = PlayerState.GetPlayerUID();
        if (PlayerUID == TaskUtil::GetMyPlayerUID())
        {
            // 判断玩家是否在区域内
            bool bIsIn = CheckPlayerInBoundary();
            if (!bIsIn)
            {
                // 玩家死亡在区域外, 但由于已死亡, 所以仅记录位置
                SendBoundaryDeath(false);
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    bool CheckPointInBoundary(const FVector& InPoint)
    {
        bool bInBoundary = Neon::IsPointInPolygon(FVector2D(InPoint.X, InPoint.Y), PointList);
        // 过渡区域: 当玩家不在多边形区域内部, 但距离误差仅有1m时, 还是视为在战斗区域内部
        if (!bInBoundary)
        {
            // 边界线上的点
            FVector PointInBoundary = FindLocationClosestToWorldLocation(InPoint);
            float Dist = InPoint.Dist2D(PointInBoundary);
            if (Dist <= 100.0f)
            {
                bInBoundary = true;
            }
        }

        return bInBoundary;
    }
}

// 后处理渲染风格结构体
struct FRenderStylePostProcessData
{
	// ID
	UPROPERTY()
	int32 ID = 0;

    // PostProcess名称
	UPROPERTY()
	FText PostProcessName;

    // 配置
	UPROPERTY(EditAnywhere, meta=(DisplayName="PostProcess Settings"))
	FPostProcessSettings Settings;
}

enum EBoundaryLineType
{
	//多边形
	Polygon,
	//圆
	Circle,
};
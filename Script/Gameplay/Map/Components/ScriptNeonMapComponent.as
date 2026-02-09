
class UScriptNeonMapComponent : UNeonMapComponent
{
    private UNeonMapSubsystem MapSubsystem; //地图子系统

    private UNeonMapCommonDataAsset CommonDataAsset; //地图全局通用配置数据

    private UNeonMapSubjectComponent_Character MapSubjectComp; //角色身上的地图组件

    default FogLayerResolution = 128;

    //地图上的玩家数据
    UPROPERTY(Replicated,NotVisible)
    TArray<FNeonMapPlayerData> PlayerDatas;

    //地图上玩家的移动数据
    UPROPERTY(Replicated,NotVisible)
    TArray<FNeonMapPlayerMovementData> PlayerMovementDatas;

    //地图上需要表现的杀怪任务的怪物数据
    UPROPERTY(Replicated,NotVisible)
    TArray<FNeonMapMonsterData> MonsterTaskDatas;

    //玩家的地图标记相关数据
    UPROPERTY(NotVisible,Replicated,ReplicatedUsing = OnRep_PlayerMarkerDatas)
    TArray<FNeonPlayerMapMarkerData> PlayerMarkerDatas;

    UPROPERTY(NotVisible)
    UNeonMapMarkerManager MapMarkerMgr = nullptr; //地图标记管理器，负责管理地图上的各种标记点，独立于地图组件

    UPROPERTY(NotVisible)
    FNeonMapPlayerMarkerDataChanged OnMarkerDataChanged; //玩家标记点数据变化委托，仅在客户端触发

    UPROPERTY(NotVisible)
    FNeonMapPlayerDeathDropEvent OnPlayerDeathDropped; //玩家死亡掉落事件委托，仅在客户端触发
    
    UPROPERTY(NotVisible)
    UMaterialParameterCollection TeammateLocationParamCollection; //队友位置参数集合

    //Server
    TMap<int64,FNeonPlayerMapMarkerData> PlayerMarkerDataMap; //玩家UID 和 最新标记点GUID的映射

    UPROPERTY()
    double MapSize = 201600.0;

    double CellSize = MapSize / FogLayerResolution;

    FVector2D MapOffset = FVector2D(-100800.0,100800.0); //Landscape中心点偏移,将Y反转，使其UV坐标系与世界坐标系一致

    TArray<FGameplayMessageListenerHandle> ServerHandleList; //服务端监听句柄列表

    TArray<FGameplayMessageListenerHandle> ClientHandleList; //客户端监听句柄列表

    // 任务FGUID 和 下标的映射  Server
    TMap<FGuid, int32> TaskItemMap;

    TArray<FGuid> FinishedTaskGuidCache; //Client 已完成任务缓存列表

    TMap<FGuid,FVector> TaskActorServerLocation; //任务Actor在服务器上的位置

    TMap<FGuid,double> TaskActorRadarRange; //任务Actor的被雷达扫描范围

    TArray<FNeonMapScanInfo> ScanedInfoCache;
    //Client 本地玩家死亡掉落点数据
    TArray<FNeonMapDroppedData> PlayerDeathDroppedDatas;

    FNeonMapHighlightPOI OnHighlightPOI; //雷达点亮poi委托，仅在客户端触发

    TArray<UNeonMapFogAgent> FogAgents;


    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        CellSize = MapSize / FogLayerResolution;

        GetCommonDataAsset();
        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();

        if(Neon::IsDedicatedServerOrStandalone(this))
        {
            UTaskDataProvider TaskProvider = UTaskDataProvider::Get();
            if(TaskProvider != nullptr)
            {
                if(TaskProvider.bServerTaskBuildDependenceComplete)
                {
                    InitTaskSubjectDatas();
                }
                else
                {
                    if(IsValid(GPMSubSystem))
                    {
                        FGameplayMessageListenerHandle PostBuildDependenceHandle = GPMSubSystem.RegisterListener(GameplayTags::Event_StateTree_Task_PostBuildDependence,this,n"OnTaskBuildDependenceComplete",FTaskMessageStruct());
                        ServerHandleList.Add(PostBuildDependenceHandle);
                    }
                }
            }

            if(IsValid(GPMSubSystem))
            {
                FGameplayMessageListenerHandle Handle1 = GPMSubSystem.RegisterListener(GameplayTags::Event_StateTree_Task_AcceptTask,this,n"OnTaskAccepted",FTaskMessageStruct());
                FGameplayMessageListenerHandle Handle2 = GPMSubSystem.RegisterListener(GameplayTags::Event_StateTree_Task_TaskSubmit,this,n"OnTaskSubmitted",FTaskMessageStruct());
                ServerHandleList.Add(Handle1);
                ServerHandleList.Add(Handle2);
            }

        }
        else if(Neon::IsClientOrStandalone(this))
        {
            //客户端逻辑
            FGameplayMessageListenerHandle Handle = GPMSubSystem.RegisterListener(GameplayTags::Event_StateTree_Task_TaskReconnect,this,n"OnTaskReconnect",FTaskMessageStruct());
            ClientHandleList.Add(Handle);
            FGameplayMessageListenerHandle POIFinishedHandle = GPMSubSystem.RegisterListener(GameplayTags::Event_Map_TaskFinished,this,n"OnTaskFinished",FTaskMessageStruct());
            ClientHandleList.Add(POIFinishedHandle);

            FGameplayMessageListenerHandle DrawRedZoneHandle = GPMSubSystem.RegisterListener(GameplayTags::Event_Map_RedZone_Draw,this,n"DrawLargeMapRedZone",FNeonMapRedZoneData());
            FGameplayMessageListenerHandle EraseRedZoneHandle = GPMSubSystem.RegisterListener(GameplayTags::Event_Map_RedZone_Erase,this,n"EraseLargeMapRedZone",FNeonMapRedZoneData());
            ClientHandleList.Add(DrawRedZoneHandle);
            ClientHandleList.Add(EraseRedZoneHandle);


            MapMarkerMgr = NewObject(this,UNeonMapMarkerManager);
            if(MapMarkerMgr.IsValid_())
            {
                MapMarkerMgr.Initialize(this);
            }

            if (IsValid(GetCommonDataAsset().MiniMapRedZoneRenderTarget))
            {
                Rendering::ClearRenderTarget2D(GetCommonDataAsset().MiniMapRedZoneRenderTarget);
            }
            if (IsValid(GetCommonDataAsset().LargeMapRedZoneRenderTarget))
            {
                Rendering::ClearRenderTarget2D(GetCommonDataAsset().LargeMapRedZoneRenderTarget);
            }
        }
        
        //双端都接收玩家死亡掉落箱消息
        FGameplayMessageListenerHandle PlayerDeathDropHandle = GPMSubSystem.RegisterListener(GameplayTags::MessageTag_PlayerDeathDrop_Box,this,n"OnPlayerDeathDropBox",FPlayerDeathDropMessage());
        ClientHandleList.Add(PlayerDeathDropHandle);
        ServerHandleList.Add(PlayerDeathDropHandle);
    }


    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        if(Neon::IsDedicatedServerOrStandalone(this))
        {
            UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
            if(IsValid(GPMSubSystem))
            {
                for(auto KeyValue : ServerHandleList)
                {
                    GPMSubSystem.UnregisterListener(KeyValue);
                }
            } 
            ServerHandleList.Empty();
        }
        else if(Neon::IsClientOrStandalone(this))
        {
            if(MapMarkerMgr.IsValid_())
            {
                MapMarkerMgr.Deinitialize();
            }
            MapMarkerMgr = nullptr;

            UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
            if(IsValid(GPMSubSystem))
            {
                for(auto KeyValue : ClientHandleList)
                {
                    GPMSubSystem.UnregisterListener(KeyValue);
                }
            } 
            ClientHandleList.Empty();
        }
    }




    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if(IsNetMode(ENetMode::NM_DedicatedServer))
        {
            //更新角色位置信息
            UpdatePlayerMovementData();
        }
        //更新迷雾数据
        UpdateLayer(DeltaSeconds);

        if(Neon::IsClientOrStandalone(this))
        {
            if (IsValid(TeammateLocationParamCollection))
            {
                int TeammateIndex = 1;
                //更新队友位置参数
                for(auto& Data : PlayerDatas)
                {
                    ALyraCharacter Character = Data.Player.Get();

                    if (IsValid(Character))
                    {
                        double Radius = GetCharacterExploreRadius() * 100; //策划配置的单位为米，需要换算成厘米
                        FVector Location = Character.GetActorLocation();
                        ALyraPlayerController LPC = Cast<ALyraPlayerController>(Character.GetController());
                        if(IsValid(LPC))
                        {
                            Material::SetVectorParameterValue(TeammateLocationParamCollection, FName("PlayerPosition"), FLinearColor(Location, Radius));
                        }
                        else{
                            Material::SetVectorParameterValue(TeammateLocationParamCollection, FName("GuestPosition" + TeammateIndex), FLinearColor(Location, Radius));
                            TeammateIndex++;
                        }
                    }
                }
            }
            else
            {
                UE_LOG(n"LogNeonMap",ELogVerbosity::Warning,"UScriptNeonMapComponent Tick , Can not Find TeammateLocationParamCollection");
            }
        }
    }

//region REGION 玩家注册
    
    //注册玩家到地图组件
    void RegisterPlayer(ALyraCharacter Player)
    {
        if(Player == nullptr) return;

        ALyraPlayerState PlayerState = Cast<ALyraPlayerState>(Player.PlayerState);
        if(PlayerState == nullptr) return;

        FNeonMapPlayerData NewData;
        NewData.Player = Player;
        if(GetCommonDataAsset() != nullptr)
        {
            NewData.Icon = GetCommonDataAsset().DefaultPlayerIcon;
        }
        NewData.PlayerColor = PlayerState.GetPlayerNameColor();
        PlayerDatas.Add(NewData);
    }

    //从地图组件注销玩家
    void UnregisterPlayer(ALyraCharacter Player)
    {
        if(Player == nullptr) return;

        for(int32 i = 0; i < PlayerDatas.Num(); ++i)
        {
            if(PlayerDatas[i].Player.Get() == Player)
            {
                PlayerDatas.RemoveAt(i);
                break;
            }
        }
    }
//endregion REGION 玩家注册

//region REGION 通用
    //获取本地玩家角色组件，用于RPC调用
    UNeonMapSubjectComponent_Character GetMapSubjectComponent_Character()
    {

        if(IsValid(MapSubjectComp)) return MapSubjectComp;


        APlayerController PC = Gameplay::GetPlayerController(0);
        if(!IsValid(PC)) return nullptr;
        ALyraPlayerController LPC = Cast<ALyraPlayerController>(PC);
        if(!IsValid(LPC)) return nullptr;
        ALyraCharacter LC = Cast<ALyraCharacter>(LPC.GetControlledPawn());
        if(!IsValid(LC)) return nullptr;

        auto Components = LyraSystem::FindComponentsByClass(LC, UNeonMapSubjectComponent_Character);
        if(Components.Num() > 0)
        {
            UNeonMapSubjectComponent_Character SubjectComp = Cast<UNeonMapSubjectComponent_Character>(Components[0]);
            if(IsValid(SubjectComp))
            {
                return SubjectComp;
            }
        }
        return nullptr;
    }

    //获取地图子系统
    UNeonMapSubsystem GetMapSubsystem()
    {
        if(MapSubsystem != nullptr) return MapSubsystem;

        UNeonMapSubsystem Subsystem = UNeonMapSubsystem::Get();
        if(Subsystem != nullptr)
        {
            MapSubsystem = Subsystem;
            return MapSubsystem;
        }
        return nullptr;
    }

    //获取地图通用配置表
    UNeonMapCommonDataAsset GetCommonDataAsset()
    {
        if(CommonDataAsset != nullptr) return CommonDataAsset;

        if(GetMapSubsystem() != nullptr && GetMapSubsystem().MapCommonDataAsset != nullptr)
        {
            CommonDataAsset = GetMapSubsystem().MapCommonDataAsset;
        }
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"UScriptNeonMapComponent GetCommonDataAsset " + CommonDataAsset.ToString());
        return CommonDataAsset;
    }
//endregion REGION 通用



    //根据任务GUID更新任务在地图上的状态
    UFUNCTION()
    void UpdateTaskSubjectData(FGuid TaskGuid,ENeonMapSubjectState NewState)
    {
        if(TaskItemMap.Contains(TaskGuid))
        {
            int32 Index = TaskItemMap[TaskGuid];
            TaskSubjectDatas.Items[Index].State = NewState;
            MarkTaskSubjectDataDirty(Index);
        }
    }

    //更新玩家移动数据,服务器调用
    UFUNCTION()
    void UpdatePlayerMovementData()
    {
        for(auto& Data : PlayerDatas)
        {
            //更新数据
            ALyraCharacter Character = Data.Player.Get();
            if (IsValid(Character))
            {
                FVector Location = Character.GetActorLocation();
                ALyraPlayerController PC = Cast<ALyraPlayerController>(Character.GetController());
                if (PC != nullptr)
                {
                    bool isFind = false;
                    auto CameraManager = Neon::GetNeonPlayerCameraManagerFromController(PC);
                    FRotator CameraRotation = CameraManager.GetCameraRotation();

                    for (auto& PlayerData : PlayerMovementDatas)
                    {
                        if (PlayerData.Player.Get() == Character)
                        {
                            PlayerData.Position = Location;
                            PlayerData.FacingDirection = CameraRotation.Yaw;
                            isFind = true;
                        }
                    }
                    if (!isFind)
                    {
                        FNeonMapPlayerMovementData NewData;
                        NewData.Player = Character;
                        NewData.FacingDirection = CameraRotation.Yaw;
                        NewData.Position = Location;
                        PlayerMovementDatas.Add(NewData);
                    }
                }
            }
        }
    }


    //获取玩家移动数据,客户端调用
    FNeonMapPlayerMovementData GetMapPlayerMovementData(ALyraCharacter Player)
    {
        for (auto& Data : PlayerMovementDatas)
        {
            if (Data.Player.Get() == Player)
            {
                return Data;
            }
        }
        return FNeonMapPlayerMovementData();
    }


    //获取玩家数据,客户端调用
    TArray<FNeonMapPlayerData> GetMapPlayerDatas()
    {
        return PlayerDatas;
    }

//region REGION 任务系统相关
    //任务系统构建依赖完成事件
    UFUNCTION()
    void OnTaskBuildDependenceComplete(FGameplayTag GameTag, FTaskMessageStruct InTaskMessageStruct)
    {
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"UScriptNeonMapComponent OnTaskBuildDependenceComplete");
        InitTaskSubjectDatas();
    }

    //初始化从任务系统获取的任务相关数据
    UFUNCTION()
    void InitTaskSubjectDatas()
    {
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"UScriptNeonMapComponent InitTaskSubjectDatas");
        UTaskDataProvider TaskProvider = UTaskDataProvider::Get();
        if(TaskProvider != nullptr && GetMapSubsystem() != nullptr)
        {
            for(auto Task : TaskProvider.TaskList)
            {
                FGuid TaskGuid = Task.GetKey();
                TaskStateTreeType::UTaskData_ST TaskData = Task.GetValue();

                int32 Index = TaskSubjectDatas.Items.Num();
                FNeonMapTaskSubjectData NewData;
                NewData.TaskGuid = Task.GetKey();
                NewData.State = ENeonMapSubjectState::Hidden;

                if(GetMapSubsystem().IsTaskCanShowOnStart(TaskGuid))
                {
                    NewData.State = ENeonMapSubjectState::Normal;
                }
                TaskSubjectDatas.Items.Add(NewData);
                TaskItemMap.Add(TaskGuid,Index);
                MarkTaskSubjectDataDirty(Index);
                UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"UScriptNeonMapComponent InitTaskSubjectDatas , Add TaskGuid: " + TaskGuid.ToString());
            }
        }
    }

    //标记任务数据为脏
    void MarkTaskSubjectDataDirty(int32 Index)
    {
        MarkTaskSubjectDataDirtyInternal(Index);
    }

    //标记任务数组为脏
    void MarkTaskSubjectArrayDirty()
    {
        MarkTaskSubjectArrayDirtyInternal();
    }

    //根据任务GUID获取任务在地图上的状态
    ENeonMapSubjectState GetTaskSubjectStateByGuid(FGuid TaskGuid)
    {
        ENeonMapSubjectState State = ENeonMapSubjectState::Hidden;
        auto Data = GetMapTaskSubjectDatas();

        if(Data.Contains(TaskGuid))
        {
            auto TaskSubjectData = Data[TaskGuid];
            State = TaskSubjectData.State;
            return State;
        }
        return State;
    }

    //任务被接受事件
    UFUNCTION()
    void OnTaskAccepted(FGameplayTag GameTag, FTaskMessageStruct InTaskMessageStruct)
    {
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"UScriptNeonMapComponent OnTaskAccepted");

        FGuid TaskGuid = InTaskMessageStruct.TaskActorId;
        if(!UTaskDataProvider::Get().TaskList.Contains(TaskGuid))
        {
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"UScriptNeonMapComponent OnTaskAccepted , TaskGuid not found In UTaskDataProvider TaskList");
            return;
        }

        if(TaskItemMap.Contains(TaskGuid))
        {
            FTaskMessageStruct Msg;
            Msg.TaskActorId = TaskGuid;
            BroadcastTaskEventMulticast(GameplayTags::Event_Map_TaskAccepted,Msg);
        }

    }

    //任务被提交事件
    UFUNCTION()
    void OnTaskSubmitted(FGameplayTag GameTag, FTaskMessageStruct InTaskMessageStruct)
    {
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"UScriptNeonMapComponent OnTaskSubmitted");

        FGuid TaskGuid = InTaskMessageStruct.TaskActorId;
        if(!UTaskDataProvider::Get().TaskList.Contains(TaskGuid))
        {
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"UScriptNeonMapComponent OnTaskAccepted , TaskGuid not found In UTaskDataProvider TaskList");
            return;
        }

        if(TaskItemMap.Contains(TaskGuid))
        {
            FTaskMessageStruct Msg;
            Msg.TaskActorId = TaskGuid;
            UpdateTaskFinishedStateMulticast(TaskGuid);
            BroadcastTaskEventMulticast(GameplayTags::Event_Map_TaskFinished,Msg);
        }
    }

    //任务系统第一次FastArray同步到客户端，代表当前客户端任务系统可用
    UFUNCTION()
    void OnTaskReconnect(FGameplayTag GameTag, FTaskMessageStruct InTaskMessageStruct)
    {
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"UScriptNeonMapComponent OnTaskReconnect");

        InitDrawRedZone();
    }

    UFUNCTION()
    void OnTaskFinished(FGameplayTag GameTag, FTaskMessageStruct Msg)
    {
        FGuid TaskGuid = Msg.TaskActorId;

        UTaskDataProvider TaskProvider = UTaskDataProvider::Get();
        if(TaskProvider != nullptr && TaskProvider.TaskList.Contains(TaskGuid))
        {
            TaskStateTreeType::UTaskData_ST TaskData = TaskProvider.TaskList[TaskGuid];
            auto TaskLocation = TaskData.TaskActorServerLocation;
            EraseRedZone(TaskLocation, GetRedZoneSizeByTaskGuid(TaskGuid));
        }
    }

    //更新任务完成状态到所有客户端
    UFUNCTION(NetMulticast)
    void UpdateTaskFinishedStateMulticast(FGuid TaskGuid)
    {
        FinishedTaskGuidCache.Add(TaskGuid);
    }

//endregion REGION 任务系统相关

    //广播任务事件给所有客户端
    UFUNCTION(NetMulticast)
    void BroadcastTaskEventMulticast(FGameplayTag Chanel,FTaskMessageStruct Msg)
    {
        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GPMSubSystem))
        {
            GPMSubSystem.BroadcastMessage(Chanel,Msg);
        }
    }

    //雷达扫描功能 目前仅玩家本身在扫描
    UFUNCTION(BlueprintOverride)
    void PerformScanFromScanner(const AActor Scanner)
    {
        if(!IsValid(Scanner)) return;

        FVector ScannerLocation = Scanner.GetActorLocation();

        for (const auto& Pair : GetMapTaskSubjectDatas())
        {
            FGuid TaskGuid = Pair.GetKey();
            ENeonMapSubjectState SubjectState = Pair.GetValue().State;

            //如果当前已经点亮状态，那么就跳过
            if(SubjectState != ENeonMapSubjectState::Hidden) continue;

            FVector TaskLocation;
            if(TaskActorServerLocation.Contains(TaskGuid))
            {
                TaskLocation = TaskActorServerLocation[TaskGuid];
            }
            else
            {
                UTaskDataProvider TaskProvider = UTaskDataProvider::Get();
                if(TaskProvider != nullptr && TaskProvider.TaskList.Contains(TaskGuid))
                {
                    TaskStateTreeType::UTaskData_ST TaskData = TaskProvider.TaskList[TaskGuid];
                    TaskLocation = TaskData.TaskActorServerLocation;
                    TaskActorServerLocation.Add(TaskGuid,TaskLocation);
                }
            }
        
            float RadarRange = 0.f;
            if(TaskActorRadarRange.Contains(TaskGuid))
            {
                RadarRange = TaskActorRadarRange[TaskGuid];
            }
            else
            {
                if(GetMapSubsystem() != nullptr)
                {
                    RadarRange = GetMapSubsystem().GetRadarScanRange(TaskGuid);
                    TaskActorRadarRange.Add(TaskGuid,RadarRange);
                }
            }

            float RadarRangeCm = RadarRange * 100.0f;
            float RangeSquared = RadarRangeCm * RadarRangeCm;
            float DistanceSquared = (TaskLocation - ScannerLocation).SizeSquared2D();

            if (RangeSquared > DistanceSquared)
            {
                if (SubjectState == ENeonMapSubjectState::Hidden)
                {
                    SubjectState = ENeonMapSubjectState::Normal;
                    //本地客户端表现，当前仅小地图使用本委托，小地图接收到当前事件时，该任务的ENeonMapSubjectState还会是Hidden，相当于是预表现
                    OnActorBeScannedDelegete.Broadcast(TaskGuid);

                    //根据配置显示红区 Client
                    if(GetMapSubsystem().IsRedZoneCanShow(TaskGuid))
                    {
                        DrawRedZone(TaskLocation, GetRedZoneSizeByTaskGuid(TaskGuid));
                    }
                    
                    //通知服务器更新状态
                    UpdateMapSubjectStateToServer(TaskGuid, SubjectState);
                }
            }
        }
    }

//region REGION 敌人红区
    UFUNCTION()
    void DrawLargeMapRedZone(FGameplayTag Tag,FNeonMapRedZoneData Data)
    {
        FGuid Guid = Data.TaskGuid;

        UTaskDataProvider TaskProvider = UTaskDataProvider::Get();
        if(TaskProvider == nullptr || GetMapSubsystem() == nullptr) return;

        if(TaskProvider.TaskList.Contains(Guid))
        {
            FVector TaskLocation;
            TaskStateTreeType::UTaskData_ST TaskData = TaskProvider.TaskList[Guid];
            TaskLocation = TaskData.TaskActorServerLocation;

            auto TaskState = TaskData.TaskState;

            bool bTaskFinished = TaskState == TaskStateTreeType::ETaskState::Done;
            bool bRedZoneShow = MapSubsystem.IsRedZoneCanShow(Guid);

            //绘制敌人红区
            if(bRedZoneShow && !bTaskFinished)
            {
                DrawRedZone(TaskLocation, GetRedZoneSizeByTaskGuid(Guid),false);
            }
        }
    }

    UFUNCTION()
    void EraseLargeMapRedZone(FGameplayTag Tag,FNeonMapRedZoneData Data)
    {
        FGuid Guid = Data.TaskGuid;

        UTaskDataProvider TaskProvider = UTaskDataProvider::Get();
        if(TaskProvider == nullptr || GetMapSubsystem() == nullptr) return;

        if(TaskProvider.TaskList.Contains(Guid))
        {
            FVector TaskLocation;
            TaskStateTreeType::UTaskData_ST TaskData = TaskProvider.TaskList[Guid];
            TaskLocation = TaskData.TaskActorServerLocation;

            auto TaskState = TaskData.TaskState;

            bool bTaskFinished = TaskState == TaskStateTreeType::ETaskState::Done;
            bool bRedZoneShow = MapSubsystem.IsRedZoneCanShow(Guid);

            //任务完成时消除敌人红区
            if(bRedZoneShow && bTaskFinished)
            {
                EraseRedZone(TaskLocation, GetRedZoneSizeByTaskGuid(Guid),false);
            }
        }
    }

    //绘制敌人红区
    void DrawRedZone(FVector POILoc, float RedZoneSize,bool bMiniMap = true)
    {
        DrawRedZoneImpl(POILoc, RedZoneSize, n"AddEnermyZone",bMiniMap);
    }

    //擦除敌人红区
    void EraseRedZone(FVector POILoc, float RedZoneSize,bool bMiniMap = true)
    {
        DrawRedZoneImpl(POILoc, RedZoneSize, n"SubtractZone",bMiniMap);
    }

    void DrawRedZoneImpl(FVector POILoc, float RedZoneSize, FName ParameterName,bool bMiniMap)
    {
        if(GetCommonDataAsset() != nullptr || GetCommonDataAsset().RedZoneMaterial != nullptr)
        {
            UMaterialInstanceDynamic MID_RedZone = Material::CreateDynamicMaterialInstance(GetCommonDataAsset().RedZoneMaterial);
            MID_RedZone.SetVectorParameterValue(ParameterName, FLinearColor(POILoc.X, POILoc.Y, RedZoneSize, 0.f));

            if(bMiniMap)
            {
                Rendering::DrawMaterialToRenderTarget(GetCommonDataAsset().MiniMapRedZoneRenderTarget, MID_RedZone);
            }
            else
            {
                Rendering::DrawMaterialToRenderTarget(GetCommonDataAsset().LargeMapRedZoneRenderTarget, MID_RedZone);
            }

        }
    }

    //开局绘制敌人红区
    void InitDrawRedZone()
    {
        InitDrawMiniMapRedZone();
        InitDrawLargeMapRedZone();
    }

    //初始绘制小地图红区
    void InitDrawMiniMapRedZone()
    {
        UTaskDataProvider TaskProvider = UTaskDataProvider::Get();
        if(TaskProvider == nullptr || GetMapSubsystem() ==  nullptr) return;

        for (const auto& Pair : GetMapTaskSubjectDatas())
        {
            FGuid TaskGuid = Pair.GetKey();
            auto TaskSubjectState = Pair.GetValue().State;
            FVector TaskLocation;
            if(TaskProvider.TaskList.Contains(TaskGuid))
            {
                TaskStateTreeType::UTaskData_ST TaskData = TaskProvider.TaskList[TaskGuid];
                TaskLocation = TaskData.TaskActorServerLocation;

                auto TaskState = TaskData.TaskState;

                bool bTaskFinished = TaskState == TaskStateTreeType::ETaskState::Done;
                bool bRedZoneShowOnStart = MapSubsystem.IsRedZoneCanShowOnStart(TaskGuid);
                bool bTaskIconShowOnStart = MapSubsystem.IsTaskCanShowOnStart(TaskGuid);
                bool bRedZoneShow = MapSubsystem.IsRedZoneCanShow(TaskGuid);

                if(bRedZoneShowOnStart && !bTaskFinished)
                {
                    DrawRedZone(TaskLocation, GetRedZoneSizeByTaskGuid(TaskGuid));
                }

                //开局显示POI图标 + 显示敌人红区  = 开局显示敌人红区
                if(bTaskIconShowOnStart && bRedZoneShow && !bTaskFinished)
                {
                    DrawRedZone(TaskLocation, GetRedZoneSizeByTaskGuid(TaskGuid));
                }
                //如果当前任务图标已被点亮，并且配置为可显示红区，则初始也显示(断线重连处理)
                
                if(bRedZoneShow && TaskSubjectState != ENeonMapSubjectState::Hidden)
                {
                    DrawRedZone(TaskLocation, GetRedZoneSizeByTaskGuid(TaskGuid));
                }

            }
        }
    }

    //初始绘制大地图红区
    void InitDrawLargeMapRedZone()
    {
        UTaskDataProvider TaskProvider = UTaskDataProvider::Get();
        if(TaskProvider == nullptr || GetMapSubsystem() ==  nullptr) return;

        for (const auto& Pair : GetMapTaskSubjectDatas())
        {
            FGuid TaskGuid = Pair.GetKey();
            auto TaskSubjectState = Pair.GetValue().State;
            FVector TaskLocation;
            if(TaskProvider.TaskList.Contains(TaskGuid))
            {
                TaskStateTreeType::UTaskData_ST TaskData = TaskProvider.TaskList[TaskGuid];
                TaskLocation = TaskData.TaskActorServerLocation;

                auto TaskState = TaskData.TaskState;

                bool bTaskFinished = TaskState == TaskStateTreeType::ETaskState::Done;
                bool bRedZoneShowOnStart = MapSubsystem.IsRedZoneCanShowOnStart(TaskGuid);
                bool bTaskIconShowOnStart = MapSubsystem.IsTaskCanShowOnStart(TaskGuid);

                //红区开局显示，图标不开局显示，则直接绘制
                if(bRedZoneShowOnStart && !bTaskIconShowOnStart && !bTaskFinished)
                {
                    DrawRedZone(TaskLocation, GetRedZoneSizeByTaskGuid(TaskGuid),false);
                }

            }
        }
    }

    float GetRedZoneSizeByTaskGuid(FGuid TaskGuid)
    {
        float Result = 0.0f;
        if (GetMapSubsystem() == nullptr) return Result;

        Result = GetMapSubsystem().GetPOINetRadiusByTaskGuid(TaskGuid);

        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"NeonMapComponent GetRedZoneSizeByTaskGuid TaskGuid : " + TaskGuid.ToString() + "RedZoneSize : " + Result);

        if (Result <= 0.0f) Result = 8000.0f;//调试用

        return Result;
    }

//endregion REGION 敌人红区



    //通知服务器更新任务在地图上的状态
    UFUNCTION()
    void UpdateMapSubjectStateToServer(FGuid TaskGuid,ENeonMapSubjectState NewState)
    {
        UNeonMapSubjectComponent_Character SubjectComp = GetMapSubjectComponent_Character();
        if(IsValid(SubjectComp))
        {
            SubjectComp.UpdateTaskSubjectDataToServer(TaskGuid,NewState);
        }
    }



    //点亮一定范围内的POI
    UFUNCTION()
    void HighlightPOIWithinTheRange(const FVector ActorLocation, const float& Range)
    {
        FNeonMapScanInfo Info;
        Info.Location = ActorLocation;
        for (const auto& Pair : GetMapTaskSubjectDatas())
        {
            FGuid TaskGuid = Pair.GetKey();
            ENeonMapSubjectState SubjectState = Pair.GetValue().State;
            FVector TaskLocation;
            if(TaskActorServerLocation.Contains(TaskGuid))
            {
                TaskLocation = TaskActorServerLocation[TaskGuid];
            }
            else
            {
                UTaskDataProvider TaskProvider = UTaskDataProvider::Get();
                if(TaskProvider != nullptr && TaskProvider.TaskList.Contains(TaskGuid))
                {
                    TaskStateTreeType::UTaskData_ST TaskData = TaskProvider.TaskList[TaskGuid];
                    TaskLocation = TaskData.TaskActorServerLocation;
                    TaskActorServerLocation.Add(TaskGuid,TaskLocation);
                }
            }

            float RadarRangeCm = Range * 100.0f;
            float RangeSquared = RadarRangeCm * RadarRangeCm;
            float DistanceSquared = (TaskLocation - ActorLocation).SizeSquared2D();

            if (RangeSquared > DistanceSquared)
            {
                if (SubjectState == ENeonMapSubjectState::Hidden)
                {
                    SubjectState = ENeonMapSubjectState::Normal;
                    //本地客户端表现
                    OnActorBeScannedDelegete.Broadcast(TaskGuid);
                    Info.POIStatusMap.Add(TaskGuid, FPOIStatus());

                    //根据配置显示小地图红区
                    if(GetMapSubsystem().IsRedZoneCanShow(TaskGuid))
                    {
                        DrawRedZone(TaskLocation, GetRedZoneSizeByTaskGuid(TaskGuid));
                    }

                    //通知服务器更新状态
                    UpdateMapSubjectStateToServer(TaskGuid, SubjectState);
                }
            }
        }

        UpdateHightlightFogOfWar(ActorLocation, Range, 2.0f);
        ScanedInfoCache.Add(Info);
        OnHighlightPOI.Broadcast();
    }

//region REGION 玩家地图标记

    //添加或更新玩家标记点  Server
    UFUNCTION()
    void AddOrUpdatePlayerMarker(const FNeonPlayerMapMarkerData MarkerData)
    {
        int64 PlayerUID = MarkerData.PlayerUID;

        if(PlayerMarkerDataMap.Contains(PlayerUID))
        {
            //删除旧的标记点
            FNeonPlayerMapMarkerData OldMarkerData = PlayerMarkerDataMap[PlayerUID];
            PlayerMarkerDatas.Remove(OldMarkerData);
            PlayerMarkerDataMap.Remove(PlayerUID);

            PlayerMarkerDataMap.Add(PlayerUID,MarkerData);
            PlayerMarkerDatas.Add(MarkerData);
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"UScriptNeonMapComponent AddOrUpdatePlayerMarker, New Marker Added, PlayerUID: " + MarkerData.PlayerUID + ", MarkerGuid: " + MarkerData.MarkerGuid.ToString() + ", MarkWorldLocation: " + MarkerData.WorldLocation.ToString());
        }
        else
        {
            PlayerMarkerDataMap.Add(PlayerUID,MarkerData);
            PlayerMarkerDatas.Add(MarkerData);
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"UScriptNeonMapComponent AddOrUpdatePlayerMarker, New Marker Added, PlayerUID: " + MarkerData.PlayerUID + ", MarkerGuid: " + MarkerData.MarkerGuid.ToString() + ", MarkWorldLocation: " + MarkerData.WorldLocation.ToString());
        }

    }


    UFUNCTION() //Client
    void OnRep_PlayerMarkerDatas()
    {
        OnMarkerDataChanged.Broadcast(PlayerMarkerDatas);
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"UScriptNeonMapComponent OnRep_PlayerMarkerDatas, Current Marker Count: " + PlayerMarkerDatas.Num());
    }


    //移除玩家标记点 Server
    UFUNCTION()
    void RemovePlayerMarker(int64 PlayerUID)
    {
        if(PlayerMarkerDataMap.Contains(PlayerUID))
        {
            FNeonPlayerMapMarkerData OldMarkerData = PlayerMarkerDataMap[PlayerUID];
            PlayerMarkerDatas.Remove(OldMarkerData);
            PlayerMarkerDataMap.Remove(PlayerUID);
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"UScriptNeonMapComponent RemovePlayerMarker, PlayerUID: " + PlayerUID);
        }
    }
//endregion ENDREGION 玩家地图标记

//region REGION 死亡掉落箱
    //双端都接收此消息  玩家死亡后的掉落箱,要在地图上显示
    UFUNCTION()
    void OnPlayerDeathDropBox(FGameplayTag GameTag, FPlayerDeathDropMessage InMessage)
    {
        int64 PlayerUID = InMessage.PlayerUID;
        FVector DropLocation = InMessage.DeathDropPosition;
        if(IsNetMode(ENetMode::NM_DedicatedServer))
        {
            //服务器暂时只输出PlayerUID和位置
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"UScriptNeonMapComponent OnPlayerDeathDropBox, PlayerUID: " + PlayerUID + ", DropLocation: " + DropLocation.ToString());
            return;
        }
        else if(IsNetMode(ENetMode::NM_Client))
        {
            //客户端触发掉落箱显示
            bool bLocalPlayer = Neon::IsLocalPlayerByUID(this,PlayerUID);
            if(bLocalPlayer)
            {

                int32 MaxDroppedBoxIconNum = 0;
                if(GetCommonDataAsset() != nullptr)
                {
                    MaxDroppedBoxIconNum = GetCommonDataAsset().MaxDroppedBoxIconNum;
                }
                
                if(MaxDroppedBoxIconNum <= 0)
                {
                    UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"UScriptNeonMapComponent OnPlayerDeathDropBox, MaxDroppedBoxIconNum <= 0 , No Drop Box Icon Showed");
                    return;
                }

                UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"UScriptNeonMapComponent OnPlayerDeathDropBox, LocalPlayerUID: " + PlayerUID + ", NewDropLocation: " + DropLocation.ToString());


                //最大图标数量限制
                if(PlayerDeathDroppedDatas.Num() >= MaxDroppedBoxIconNum)
                {
                    //移除最早的掉落点
                    UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"UScriptNeonMapComponent OnPlayerDeathDropBox,  Remove Oldest Drop Data, DropLocation: " + PlayerDeathDroppedDatas[0].DropLocation.ToString());
                    PlayerDeathDroppedDatas.RemoveAt(0);
                }

                //更新之前的掉落点为非最后一次掉落点
                for (auto& Data : PlayerDeathDroppedDatas)
                {
                    if (Data.PlayerUID == PlayerUID)
                    {
                        Data.bIsLastDrop = false;
                    }
                }

                FNeonMapDroppedData Data;
                Data.DropMarkerId = FGuid::NewGuid();
                Data.PlayerUID = PlayerUID;
                Data.DropLocation = DropLocation;
                Data.bIsLastDrop = true; //本地玩家死亡掉落点默认都是最后一次掉落点
                PlayerDeathDroppedDatas.Add(Data);

                //广播所有数据，后续UI处理时应该遍历数据，当前数组中不存在的掉落点则移除UI显示
                OnPlayerDeathDropped.Broadcast(PlayerDeathDroppedDatas);
                return;
            }
        }
    }
//endregion ENDREGION 死亡掉落箱

//region REGION 战争迷雾

    UFUNCTION(BlueprintCallable)
    bool IsWorldPositionExplored(FVector WorldPosition)
    {
        int32 CellIndex = WorldPositionToMapCellIndex(WorldPosition);
        return IsGridExplored(CellIndex);
    }

    //世界坐标转迷雾区域索引
    int32 WorldPositionToMapCellIndex(FVector WorldPosition)
    {
        int32 X = Math::FloorToInt((MapOffset.Y - WorldPosition.Y) / CellSize);
        int32 Y = Math::FloorToInt((WorldPosition.X - MapOffset.X) / CellSize);
        return X + Y * FogLayerResolution;
    }

    //世界坐标转网格坐标
    FVector2D  WorldPositionToGridPosition(FVector WorldPosition)
    {
        int32 U = Math::FloorToInt((MapOffset.Y - WorldPosition.Y) / CellSize); //将世界坐标与UV坐标系对应，XY对换  MapOffset.Y为最大值，MapOffset.X为最小值
        int32 V = Math::FloorToInt((WorldPosition.X - MapOffset.X) / CellSize); 
        return FVector2D(U, V);
    }

    //地图索引转世界坐标
    FVector2D MapCellIndexToWorldPosition(int32 CellIndex) const
    {
        const int32 X = CellIndex % FogLayerResolution;
        const int32 Y = Math::IntegerDivisionTrunc(CellIndex, FogLayerResolution);

        const float WorldX = Y * CellSize + MapOffset.X;
        const float WorldY = -(X * CellSize + MapOffset.Y);

        return FVector2D(WorldX, WorldY);
    }

    //获取角色迷雾探测范围
    double GetCharacterExploreRadius()
    {
        double ExploreRadius = 100.0;
        if(GetMapSubsystem() != nullptr)
        {
            return MapSubsystem.GetCharacterFogExploreRadius();
        }
        return ExploreRadius;
    }

    //更新探测迷雾数据
    UFUNCTION(BlueprintOverride)
    void UpdateAgents(float DeltaSeconds)
    {
        for(auto& Data : PlayerDatas)
        {
            //更新数据
            ALyraCharacter Character = Data.Player.Get();
            if (IsValid(Character))
            {
                double ExploreRadius = GetCharacterExploreRadius() * 100; //米换算成厘米
                int32 ExploreRadiusCellCount = Math::FloorToInt(ExploreRadius / CellSize);

                FVector Location = Character.GetActorLocation();
                FVector2D GridPosition = WorldPositionToGridPosition(Location);

                DrawVisionCircle(GridPosition, ExploreRadiusCellCount);
            }
        }
        UpdateFogAgents(DeltaSeconds);
    }

    void UpdateFogAgents(float DeltaTime)
    {
        for (int32 i = FogAgents.Num() - 1; i >= 0; i--)
        {
            if (!IsValid(FogAgents[i]))
            {
                FogAgents.RemoveAt(i);
                continue;
            }

            auto& FogAgentRef = FogAgents[i];
            if (FogAgentRef.Type == EMapFogAgentType::Location)
            {
                FogAgentRef.CurrentExploreTime += DeltaTime;
                double Radius = 0;
                bool bRemove = false;
                if (FogAgentRef.ExploreTime <= FogAgentRef.CurrentExploreTime)
                {
                    Radius = FogAgentRef.Radius;
                    bRemove = true;
                }else
                {
                    Radius = FogAgentRef.Radius * FogAgentRef.CurrentExploreTime / FogAgentRef.ExploreTime;
                }
                int32 ExploreRadiusCellCount = Math::FloorToInt(Radius * 100 / CellSize);
                FVector2D GridPosition = WorldPositionToGridPosition(FogAgentRef.Location);
                DrawVisionCircle(GridPosition, ExploreRadiusCellCount);

                if (bRemove)
                {
                    FogAgents.RemoveAt(i);
                }
            }
        }
    }

    //点亮战争迷雾
    UFUNCTION()
    void UpdateHightlightFogOfWar(FVector Location, float Radius, float Duration)
    {
        UNeonMapSubjectComponent_Character SubjectComp = GetMapSubjectComponent_Character();
        if(IsValid(SubjectComp))
        {
            SubjectComp.ServerHighlightFogOfWar(Location, Radius, Duration);
        }
    }

    //Server 根据位置和范围探索迷雾
    void AddFogAgentForLocation(FVector Location, double Radius, double ExploreTime)
    {
        UNeonMapFogAgent FogAgent = NewObject(this, UNeonMapFogAgent);
        FogAgent.Type = EMapFogAgentType::Location;
        FogAgent.Location = Location;
        FogAgent.Radius = Radius;
        FogAgent.ExploreTime = Math::Max(ExploreTime, 0);
        FogAgents.Add(FogAgent);
    }

    //Server 根据Actor和范围探索迷雾
    void AddFogAgentForActor(AActor Agent, double Radius)
    {
        UNeonMapFogAgent FogAgent = NewObject(this, UNeonMapFogAgent);
        FogAgent.Type = EMapFogAgentType::Actor;
        FogAgent.Agent = Agent;
        FogAgent.Radius = Radius;
        FogAgents.Add(FogAgent);
    }
//endregion ENDREGION 战争迷雾

}
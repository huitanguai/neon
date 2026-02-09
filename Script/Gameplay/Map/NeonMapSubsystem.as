class UNeonMapSubsystem : UScriptWorldSubsystem
{

    UPROPERTY()
    UNeonMapCommonDataAsset MapCommonDataAsset;

    UPROPERTY()
    UDataTable MapTaskDataTable;

    UPROPERTY()
    UDataTable PlayablePOIInfoDataTable;

    UPROPERTY()
    TMap<FGuid, int32> TaskGuidToTaskIdMap; //任务Guid到任务ID的映射

    UPROPERTY()
    TMap<FGuid, int32> TaskGuidToPOIIdMap; //任务Guid到POIId的映射

    UPROPERTY()
    TMap<FGuid,ENeonMapPOIType> TaskGuidToPOITypeMap; //任务Guid到POI类型的映射

    UFUNCTION(BlueprintOverride)
    bool ShouldCreateSubsystem(UObject Outer) const
    {
        return true;
    }


    UFUNCTION(BlueprintOverride)
    void Initialize()
    {
        InitMapDatas();
    }

    void InitMapDatas()
    {
        FString CommonDAPath = "/Game/Gameplay/Map/Data/DA_MapCommonData";
        FString TaskDTPath = "/Game/Gameplay/Map/Data/DT_MapTaskInfo";
        FString PlayablePOIDTPath = "/NeonBaseGame/PCG/ToolsHoudini/DT_PlayablePOIInfo";
        
		UObject TempTableObject;
        TempTableObject = LoadObject(this, CommonDAPath);
        if (TempTableObject != nullptr)
        {
            MapCommonDataAsset = Cast<UNeonMapCommonDataAsset>(TempTableObject);
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"NeonMapSubSystem Load MapCommonDataAsset Success");
            TempTableObject = nullptr;
        }

        TempTableObject = LoadObject(this, TaskDTPath);
        if (TempTableObject != nullptr)
        {
            MapTaskDataTable = Cast<UDataTable>(TempTableObject);
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"NeonMapSubSystem Load MapTaskDataTable Success");
            TempTableObject = nullptr;
        }

        TempTableObject = LoadObject(this,PlayablePOIDTPath);
        if (TempTableObject != nullptr)
        {
            PlayablePOIInfoDataTable = Cast<UDataTable>(TempTableObject);
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"NeonMapSubSystem Load PlayablePOIInfoDataTable Success");
        }


    }

    UFUNCTION()
    UScriptNeonMapComponent GetMapComponent()
    {
        UScriptNeonMapComponent MapComponent;
        AGameStateBase GameState = GetWorld().GetGameState();
        if(GameState != nullptr)
        {
            TArray<UScriptNeonMapComponent> Components = LyraSystem::FindComponentsByClass(GameState,UScriptNeonMapComponent);
            if(Components.Num() > 0)
            {
                MapComponent = Components[0];
            }
        }
        return MapComponent;
    }

//region REGION 战争迷雾
    
    //获取玩家迷雾探测范围
    double GetCharacterFogExploreRadius()
    {
        double ExploreRadius = 100.f;
        if(IsValid(MapCommonDataAsset))
        {
            ExploreRadius = MapCommonDataAsset.FogOfWarScanRadius;
        }
        return ExploreRadius;
    }
//endregion ENDREGION 战争迷雾


//region REGION 任务相关
    //根据任务Guid获取对应任务ID
    int32 GetTaskIdByGuid(FGuid TaskGuid)
    {
        FString DebugStr;
        DebugStr += f"NeonMapSubsystem GetTaskIdByGuid TaskGuid : {TaskGuid.ToString()} , TaskId : "; 

        if(TaskGuidToTaskIdMap.Contains(TaskGuid))
        {
            DebugStr += TaskGuidToTaskIdMap[TaskGuid];
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,DebugStr);
            return TaskGuidToTaskIdMap[TaskGuid];
        }

        TaskStateTreeType::UTaskData_ST OutTaskData = UTaskDataProvider::Get().GetTaskDataRef(TaskGuid);
        TaskGuidToTaskIdMap.Add(TaskGuid,OutTaskData.TaskId);

        DebugStr += OutTaskData.TaskId;
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,DebugStr);
        return OutTaskData.TaskId;
    }

    //根据任务Guid获取相关信息
    FNeonMapTaskInfo GetMapTaskInfoByGuid(FGuid TaskGuid)
    {
        int32 TaskId = GetTaskIdByGuid(TaskGuid);
        return GetMapTaskInfo(TaskId);
    }

    //根据任务ID获取相关信息
    FNeonMapTaskInfo GetMapTaskInfo(int32 TaskId)
    {
        FNeonMapTaskInfo TaskInfo;
        FName TaskStrID(String::Conv_IntToString(TaskId));
        if (MapTaskDataTable != nullptr)
        {
            MapTaskDataTable.FindRow(TaskStrID,TaskInfo);
        }
        return TaskInfo;
    }


    //获取某种POI类型的小地图贴边图标最大数量
    int32 GetMiniMapEdgeMaxNumByType(ENeonMapPOIType POIType)
    {
        int32 Result = 0;
        if(MapCommonDataAsset != nullptr)
        {
            if(MapCommonDataAsset.MiniMapTaskEdgeMaxNums.Contains(POIType))
            {
                Result = MapCommonDataAsset.MiniMapTaskEdgeMaxNums[POIType];
            }
        } 
        return Result;
    }

    //当前任务图标是否显示
    bool IsTaskCanShowOnStart(FGuid TaskGuid)
    {
        UTaskDataProvider TaskProvider = UTaskDataProvider::Get();
        if(TaskProvider != nullptr)
        {
            auto TaskData = TaskProvider.GetTaskDataRef(TaskGuid);

            //当前为主线并且已经被接取，则直接显示
            if(TaskData.RuntimeTaskType  == TaskStateTreeType::ETaskType::MainLine && TaskData.TaskState == TaskStateTreeType::ETaskState::Accept)
            {
                return true;
            }

            auto MapTaskInfo = GetMapTaskInfoByGuid(TaskGuid);
            if(MapTaskInfo.bTaskIconShowOnStart) //任务图标配置为开局显示
            {
                return true;
            }
        }
        return false;
    }

//endregion ENDREGION 任务相关


//region REGION POI相关

    //根据任务Guid获取POIId
    int32 GetPOIIdByTaskGuid(FGuid TaskGuid)
    {

        FString DebugStr;
        DebugStr += f"NeonMapSubsystem GetPOIIdByTaskGuid TaskGuid : {TaskGuid.ToString()} , POIId : "; 

        if(TaskGuidToPOIIdMap.Contains(TaskGuid))
        {
            DebugStr += TaskGuidToPOIIdMap[TaskGuid];
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,DebugStr);
            return TaskGuidToPOIIdMap[TaskGuid];
        }

        int32 POIId = 0;
        UTaskDataProvider Provider = UTaskDataProvider::Get();
        if(Provider != nullptr)
        {
            if(Provider.TaskGUID2POIID.Contains(TaskGuid))
            {
                POIId = Provider.TaskGUID2POIID[TaskGuid];
            }
        }

        //为0说明这个任务没有配置POIID
        if(POIId == 0)
        {
            DebugStr += POIId;
            DebugStr += "  当前任务没有配置POIID";
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,DebugStr);
            return POIId;
        }

        TaskGuidToPOIIdMap.Add(TaskGuid,POIId);

        DebugStr += POIId;
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,DebugStr);
        return POIId;
    }


    //根据POIID获取对应的POIInfo
    FPOIInfo GetPOIInfoByPOIId(int32 POIId)
    {
        FPOIInfo Info;
        if(PlayablePOIInfoDataTable != nullptr)
        {
            FName POIIDFName(String::Conv_IntToString(POIId));
            PlayablePOIInfoDataTable.FindRow(POIIDFName,Info);
        }
        return Info;
    }

    //根据任务Guid获取对应的POIInfo
    FPOIInfo GetPOIInfoByTaskGuid(FGuid TaskGuid)
    {
        auto POIId = GetPOIIdByTaskGuid(TaskGuid);
        return GetPOIInfoByPOIId(POIId);
    }

    //根据任务Guid获取POI的实际半径(单位：厘米)，返回值为0时说明未找到
    int32 GetPOINetRadiusByTaskGuid(FGuid TaskGuid)
    {
        int32 Result = 0;
        FPOIInfo Info = GetPOIInfoByTaskGuid(TaskGuid);
        Result = Info.NetRadius;

        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"NeonMapSubsystem GetPOINetRadiusByTaskGuid TaskGuid : " +  TaskGuid.ToString() + "POI NetRadius : " + Result);
        return Result;
    }

    //根据任务Guid获取POI类型
    ENeonMapPOIType GetPOITypeByGuid(FGuid TaskGuid)
    {
        ENeonMapPOIType Result = ENeonMapPOIType::BranchTask; //不是主线/特殊POI类型，则默认为支线任务类型

        //如果已经缓存POI类型，直接取值
        if(TaskGuidToPOITypeMap.Contains(TaskGuid))
        {
            return TaskGuidToPOITypeMap[TaskGuid];
        }

        //主线任务/撤离点任务
        TaskStateTreeType::UTaskData_ST TaskData = UTaskDataProvider::Get().GetTaskDataRef(TaskGuid);
        int32 TaskId = TaskData.TaskId;

        FString DebugStr;
        DebugStr += f"NeonMapSubsystem  GetPOITypeByGuid TaskId : {TaskId}, POIType : ";

        if(TaskData.RuntimeTaskType == TaskStateTreeType::ETaskType::MainLine)
        {
            if(IsEvacTask_Safe(TaskData.TaskId))
            {
                Result = ENeonMapPOIType::Evacuation;

                DebugStr += MapSystemUtil::MapPOITypeToString(Result);
                UE_LOG(n"LogNeonMap",ELogVerbosity::Log,DebugStr);
                
                TaskGuidToPOITypeMap.Add(TaskGuid,Result);
                return Result;
            }

            Result = ENeonMapPOIType::MainTask;

            DebugStr += MapSystemUtil::MapPOITypeToString(Result);
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,DebugStr);

            TaskGuidToPOITypeMap.Add(TaskGuid,Result);
            return Result;
        } 


        if(MapCommonDataAsset == nullptr)
        {
           UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"NeonMapSubsystem  GetPOITypeByGuid MapCommonDataAsset IsNull");
           return Result;
        }
         
        int32 POIId = GetPOIIdByTaskGuid(TaskGuid);
        FGameplayTag POITag = GetPOIInfoByPOIId(POIId).POITag;

        auto ConfigTags = MapCommonDataAsset.POITypeToClassificationTags;
        for (TMapIterator<ENeonMapPOIType, FNeonMapIconClassificationTags>& Pair : ConfigTags)
        {
            ENeonMapPOIType POIType = Pair.GetKey();
            TArray<FGameplayTag> ConfigPOITags = Pair.GetValue().IconClassificationTags;
            for(auto Tag : ConfigPOITags)
            {
                if(POITag.MatchesTag(Tag))
                {
                    DebugStr += MapSystemUtil::MapPOITypeToString(POIType);
                    UE_LOG(n"LogNeonMap",ELogVerbosity::Log,DebugStr);

                    TaskGuidToPOITypeMap.Add(TaskGuid,POIType);
                    return POIType;
                }
            }
        }
        DebugStr += MapSystemUtil::MapPOITypeToString(Result);
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,DebugStr);

        TaskGuidToPOITypeMap.Add(TaskGuid,Result);
        return Result;
    }

    //是否为撤离点 TODO : 当前从 UTaskMainItem 中复制出来的函数，后续可以考虑由任务系统封装接口
    bool IsEvacTask_Safe(int32 InTaskId)
    {
        // 1. 获取 LevelData (配置表数据，客户端绝对有)
         FTaskLineDesc_ST InLevelData;
        if (UTaskDataProvider::Get().GetTaskLineDesc(InLevelData))
        {   
            // EndTask 里面存的就是撤离任务 ID
            if (InLevelData.EndTask.Contains(InTaskId))
            {
                return true;
            }
        }

        // 2. (备用) 如果服务端跑这行代码，也可以读组件缓存
        UTaskGameStateComponent_ST TaskStateComp = UTaskDataProvider::Get().TaskGameStateComponent;
        if (IsValid(TaskStateComp) && TaskStateComp.AllLeaveTasksId.Contains(InTaskId))
        {
            return true;
        }

        return false;
    }

    //获取POI雷达扫描范围
    float GetRadarScanRange(FGuid TaskGuid)
    {
        auto TaskInfo = GetMapTaskInfoByGuid(TaskGuid);
        return TaskInfo.RadarScanRange;
    }


//endregion ENDREGION POI相关

//region REGION 敌人红区

    //当前红区是否开局显示
    bool IsRedZoneCanShowOnStart(FGuid TaskGuid)
    {
        auto MapTaskInfo = GetMapTaskInfoByGuid(TaskGuid);
        if(MapTaskInfo.bEnemyThreatAreaShow && MapTaskInfo.bEnemyThreatAreaShowOnStart) //开局显示敌人红区
        {
            return true;
        }
        return false;
    }

    //当前红区是否显示
    bool IsRedZoneCanShow(FGuid TaskGuid)
    {
        auto MapTaskInfo = GetMapTaskInfoByGuid(TaskGuid);
        if(MapTaskInfo.bEnemyThreatAreaShow) //开局显示敌人红区
        {
            return true;
        }
        return false;
    }
//endregion ENDREGION 敌人红区

}
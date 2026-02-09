class UTaskBase : UScriptWorldSubsystem
{
    UPROPERTY()
    TMap<FString,FTaskLevelDesc> LevelMap;

    UFUNCTION()
    FTaskLevelDesc GetTaskLevelData(FString LevelName)
    {
        if(LevelMap.Num() == 0)
        {
            InitLevelData();
        }
        if(LevelMap.Contains(LevelName))
        {
            return LevelMap[LevelName];
        }else
        {
            FTaskLevelDesc NullData;
            UWorld World = GetWorld();
            UTaskTableMgr  TableMgr = UTaskTableMgr::Get();
            if(World != nullptr && TableMgr != nullptr)
            {
                ALyraWorldSettings LyraWorldSettings = Cast<ALyraWorldSettings>(World.GetWorldSettings());
                if(LyraWorldSettings != nullptr)
                {
                    TableMgr.GetTaskLevelDescCfgDataByKey(LyraWorldSettings.TaskLevelId,NullData);
                }
                
            }
            
            return NullData;
        }
    }

    void InitLevelData()
    {
        UTaskTableMgr  TableMgr = UTaskTableMgr::Get();
        UDataTable DataTable = TableMgr.GetCfgData(n"TaskLevelDesc");
        if(DataTable != nullptr)
        {
            TArray<FTaskLevelDesc> TempList;
            DataTable.GetAllRows(TempList);
            for(auto KeyValue : TempList)
            {
                FString LevelName = KeyValue.LevelName;
                if(LevelMap.Contains(LevelName))
                {
                    LevelMap[LevelName] = KeyValue;
                }else
                {
                    LevelMap.Add(LevelName,KeyValue);
                }
            }
        }
    }


    UFUNCTION()
    int64 GetPlayerUID(ALyraPlayerController PlayerController)
    {
        return TaskUtil::GetPlayerUID(PlayerController);
    }

        UFUNCTION()
    int64 GetServerTime()
    {
        return TaskUtil::GetServerTime();
    }

    UFUNCTION()
    int64 GetServerMillTime()
    {
        return TaskUtil::GetServerMillTime();
    }

    UFUNCTION()
    int32 GetIntParam(TArray<int32>IntParamList,int32 Index)
    {
        return TaskUtil::GetIntParam(IntParamList,Index);
    }

}
class UHallTaskTableMgr : UScriptGameInstanceSubsystem
{
    TMap<FName,FString> TableKeyMap;
    TMap<FName,UDataTable> TableConfig;

    UFUNCTION(BlueprintOverride)
    void Initialize()
    {
        Log("UHallTaskTableMgr Initialized!");
        InitTbaleConfig();
    }

    UFUNCTION()
    void InitTbaleConfig()
    {
        TableKeyMap.Add(FName("TaskNormal"),"/Game/Gameplay/CfgTableExportData/DT_TaskNormal.DT_TaskNormal");
        TableKeyMap.Add(FName("TaskPool"),"/Game/Gameplay/CfgTableExportData/DT_TaskPool.DT_TaskPool");
        TableKeyMap.Add(FName("TaskTemp"),"/Game/Gameplay/CfgTableExportData/DT_TaskTemp.DT_TaskTemp");
        TableKeyMap.Add(FName("PlayMode"),"/Game/Gameplay/CfgTableExportData/DT_PlayMode.DT_PlayMode");
    }

    UFUNCTION()
    UDataTable GetCfgData(FName TableName)
    {
        UDataTable TDataTable;
        TableConfig.Find(TableName,TDataTable);
        if(TDataTable == nullptr)
        {
            FString TablePath;
            TableKeyMap.Find(TableName,TablePath);
            if(!TablePath.IsEmpty())
            {
                UObject TempTableObject = LoadObject(this, TablePath);
                if(TempTableObject != nullptr)
                {
                    TDataTable = Cast<UDataTable>(TempTableObject);
                    TableConfig.Add(TableName,TDataTable);
                }
            }
        }
        return TDataTable;
    }
    

    UFUNCTION()
    bool GetTaskNormalCfgDataByKey(int32 TaskId,FTableCfg_TaskNormal& OutTaskNormal)
    {
        if (TaskId <= 0) return false;
        UDataTable TDataTable = GetCfgData(n"TaskNormal");
        if(TDataTable == nullptr) return false;
        
        FString TempString = String::Conv_IntToString(TaskId);
        return TDataTable.FindRow(FName(TempString),OutTaskNormal);
    }


    UFUNCTION()
    bool GetTaskPoolCfgDataByKey(int32 TaskId,FTableCfg_TaskPool& OutTaskPool)
    {
        if (TaskId <= 0) return false;
        UDataTable TDataTable = GetCfgData(n"TaskPool");
        if(TDataTable == nullptr) return false;
        
        FString TempString = String::Conv_IntToString(TaskId);
        return TDataTable.FindRow(FName(TempString),OutTaskPool);
    }


    UFUNCTION()
    bool GetTaskTempCfgDataByKey(int32 TaskTempID,FTableCfg_TaskTemp& OutTaskTemp)
    {
        if (TaskTempID <= 0) return false;
        UDataTable TDataTable = GetCfgData(n"TaskTemp");
        if(TDataTable == nullptr) return false;
        
        FString TempString = String::Conv_IntToString(TaskTempID);
        return TDataTable.FindRow(FName(TempString),OutTaskTemp);
    }


};
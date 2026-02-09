class UTaskTableMgr : UScriptGameInstanceSubsystem
{
    TMap<FName,FString> TableKeyMap;
    TMap<FName,UDataTable> TableConfig;

    UFUNCTION(BlueprintOverride)
    void Initialize()
    {
        Log("TaskTableMgr Initialized!");
        InitTbaleConfig();
    }

    UFUNCTION()
    void InitTbaleConfig()
    {
        TableKeyMap.Add(FName("TaskDesc"),"/Game/Gameplay/DataTable/DT_TaskDesc.DT_TaskDesc");
        TableKeyMap.Add(FName("BuoyDesc"),"/Game/Gameplay/DataTable/DT_BuoyDesc.DT_BuoyDesc");
        TableKeyMap.Add(FName("SurviveCircleDesc"),"/Game/Gameplay/DataTable/DT_SurviveCircleDesc.DT_SurviveCircleDesc");
        TableKeyMap.Add(FName("TaskLevelDesc"),"/Game/Gameplay/DataTable/DT_TaskLevelDesc.DT_TaskLevelDesc");
        TableKeyMap.Add(FName("TaskTargetConfig_Monster"),"/Game/Gameplay/DataTable/Task/DT_TaskTargetConfig_Monster.DT_TaskTargetConfig_Monster");
        TableKeyMap.Add(FName("TaskTargetConfig_LocationActor"),"/Game/Gameplay/DataTable/Task/DT_TaskTargetConfig_LocationActor.DT_TaskTargetConfig_LocationActor");
        TableKeyMap.Add(FName("TaskTargetConfig_Interaction"),"/Game/Gameplay/DataTable/Task/DT_TaskTargetConfig_Interaction.DT_TaskTargetConfig_Interaction");
        TableKeyMap.Add(FName("TaskTargetConfig_Defense"),"/Game/Gameplay/DataTable/Task/DT_TaskTargetConfig_Defense.DT_TaskTargetConfig_Defense");
        TableKeyMap.Add(FName("TaskScoreDesc"),"/Game/Gameplay/DataTable/Task/DT_TaskScoreDesc.DT_TaskScoreDesc");
        TableKeyMap.Add(FName("TaskScoreTitle"),"/Game/Gameplay/CfgTableExportData/DT_TaskScoreTitle.DT_TaskScoreTitle");
        TableKeyMap.Add(FName("TaskScoreKill"),"/Game/Gameplay/DataTable/Task/DT_TaskScoreKill.DT_TaskScoreKill");
        TableKeyMap.Add(FName("TaskScoreExtra"),"/Game/Gameplay/DataTable/Task/DT_TaskScoreExtra.DT_TaskScoreExtra");
        TableKeyMap.Add(FName("TaskStateTreeTag"),"/Game/Gameplay/DataTable/DT_StateTree.DT_StateTree");
        TableKeyMap.Add(FName("TaskDesc_ST"),"/Game/Gameplay/DataTable/DT_TaskDesc_ST.DT_TaskDesc_ST");
        //TableKeyMap.Add(FName("TaskTargetDesc_ST"),"/Game/Gameplay/DataTable/DT_TaskTargetDesc_ST.DT_TaskTargetDesc_ST");
        TableKeyMap.Add(FName("TaskLevelDesc_ST"),"/Game/Gameplay/DataTable/DT_TaskLevelDesc_ST.DT_TaskLevelDesc_ST");
        TableKeyMap.Add(FName("TaskLineDesc"),"/Game/Gameplay/DataTable/DT_TaskLineDesc_ST.DT_TaskLineDesc_ST");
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
    
    // #define DEFINE_DATA_GETTER(TableName, StructType) \
    // UFUNCTION() \
    // bool Get##StructType##ByKey(int32 TaskId, F##StructType##& OutDesc) { \
    //     UDataTable* Table = GetCfgData(n##TableName##); \
    //     if (!Table) return false; \
    //     return Table->FindRow(FName(FString::FromInt(TaskId)), OutDesc); \
    // }

    // UFUNCTION()
    // bool GetDataFromTable(FName TableName, int32 TaskId, auto& OutDesc) 
    // {
    //     if (TaskId < 0) return false;
    //     UDataTable Table = GetCfgData(TableName);
    //     if (Table == nullptr) return false;
    
    //     FString TempString = String::Conv_IntToString(TaskId);
    //     return Table.FindRow(FName(TempString), OutDesc);
    // }

    UFUNCTION()
    bool GetTaskDescCfgDataByKey(int32 TaskId,FTaskDesc& OutTaskDesc)
    {
        if (TaskId < 0) return false;
        UDataTable TDataTable = GetCfgData(n"TaskDesc");
        if(TDataTable == nullptr) return false;
        
        FString TempString = String::Conv_IntToString(TaskId);
        return TDataTable.FindRow(FName(TempString),OutTaskDesc);
    }

    UFUNCTION()
    bool GetTaskDescCfgDataByKey_ST(int32 TaskId, TaskStateTreeType::FTaskDesc_ST& OutTaskDesc)
    {
        if (TaskId <= 0)
        {
            return false;
        }

        UDataTable TDataTable = GetCfgData(n"TaskDesc_ST");
        if(TDataTable == nullptr) 
        {
            return false;
        }
    
        FString TempString = String::Conv_IntToString(TaskId);
        if (!TDataTable.FindRow(FName(TempString), OutTaskDesc))
        {
            Error(n"LogStateTree", f"UTaskTableMgr::GetTaskDescCfgDataByKey_ST : TaskId {String::Conv_IntToString(TaskId)} is not found!");
            return false;
        }
        return true;
    }

    // UFUNCTION()
    // bool GetTaskTargetDescCfgDataByKey_ST(int32 TaskId, TaskStateTreeType::FTaskTargetDesc_ST& OutTaskTargetDesc)
    // {
    //     if (TaskId <= 0)
    //     {
    //         return false;
    //     }

    //     UDataTable TDataTable = GetCfgData(n"TaskTargetDesc_ST");
    //     if(TDataTable == nullptr) 
    //     {
    //         return false;
    //     }
    
    //     FString TempString = String::Conv_IntToString(TaskId);
    //     return TDataTable.FindRow(FName(TempString), OutTaskTargetDesc);
    // }

    UFUNCTION()
    bool GetBuoyDescCfgDataByKey(int32 ID,FBuoyDesc& OutTaskDesc)
    {
        if (ID < 0) return false;
        UDataTable TDataTable = GetCfgData(n"BuoyDesc");
        if(TDataTable == nullptr) return false;
        
        FString TempString = String::Conv_IntToString(ID);
        return TDataTable.FindRow(FName(TempString),OutTaskDesc);
    }

    UFUNCTION()
    bool GetSurviveCircleDescCfgDataByKey(int32 CircleID,FSurviveCircleDesc& OutTaskDesc)
    {
        if (CircleID < 0) return false;
        UDataTable TDataTable = GetCfgData(n"SurviveCircleDesc");
        if(TDataTable == nullptr) return false;
        
        FString TempString = String::Conv_IntToString(CircleID);
        return TDataTable.FindRow(FName(TempString),OutTaskDesc);
    }

    UFUNCTION()
    bool GetTaskLevelDescCfgDataByKey(int32 ID,FTaskLevelDesc& OutTaskDesc)
    {
        if (ID < 0) return false;
        UDataTable TDataTable = GetCfgData(n"TaskLevelDesc");
        if(TDataTable == nullptr) return false;
        
        FString TempString = String::Conv_IntToString(ID);
        return TDataTable.FindRow(FName(TempString),OutTaskDesc);
    }

    UFUNCTION()
    bool GetTaskLevelDescCfgDataByKey_ST(int32 ID, FTaskLevelDesc_ST& OutTaskDesc)
    {
        // Log(n"LogStateTree", f"UTaskTableMgr::GetTaskLevelDescCfgDataByKey_ST With ID {String::Conv_IntToString(ID)}");
        if (ID < 0) 
        {
            return false;
        }

        UDataTable TDataTable = GetCfgData(n"TaskLevelDesc_ST");
        if(TDataTable == nullptr) 
        {
            Warning(n"LogStateTree", "UTaskTableMgr::GetTaskLevelDescCfgDataByKey_ST if(TDataTable == nullptr)");
            return false;
        }

        FString TempString = String::Conv_IntToString(ID);
        return TDataTable.FindRow(FName(TempString), OutTaskDesc);
    }

    UFUNCTION()
    bool GetTaskLineDescCfgDataByKey(int32 ID, FTaskLineDesc_ST& OutTaskLineDesc)
    {
        // Log(n"LogStateTree", "UTaskTableMgr::GetTaskLineDescCfgDataByKey");
        if (ID < 0) 
        {
            return false;
        }

        UDataTable TDataTable = GetCfgData(n"TaskLineDesc");
        if(TDataTable == nullptr) 
        {
            // Warning(n"LogStateTree", "UTaskTableMgr::GetTaskLineDescCfgDataByKey");
            return false;
        }

        FString TempString = String::Conv_IntToString(ID);
        return TDataTable.FindRow(FName(TempString), OutTaskLineDesc);
    }

    UFUNCTION()
    bool GetTaskTargetConfig(FTaskTargetInfo &TaskTargetInfo,FTaskLevelDesc& OutTaskTarget)
    {
        if (TaskTargetInfo.ID < 0) return false;
        FString DescStr;
         switch(TaskTargetInfo.TargetType)
        {
            case ETaskTargetTypeEnum::Monster:
                DescStr = "TaskTargetConfig_Monster";
            break;
            case ETaskTargetTypeEnum::LocationActor:
                DescStr = "TaskTargetConfig_LocationActor";
            break;

            case ETaskTargetTypeEnum::Interaction:
                DescStr = "TaskTargetConfig_Interaction";
            break;

            case ETaskTargetTypeEnum::Defense:
                DescStr = "TaskTargetConfig_Defense";
            break;

            case ETaskTargetTypeEnum::Customblue:

            break;
        }
        UDataTable TDataTable = GetCfgData(FName(DescStr));
        if(TDataTable == nullptr) return false;
        
        FString TempString = String::Conv_IntToString(TaskTargetInfo.ID);
        return TDataTable.FindRow(FName(TempString),OutTaskTarget);
    }


    UFUNCTION()
    int32 GetTaskScoreDescByKey(ETaskScoreType TaskScoreType)
    {
        int32 BackData = 0;
        UDataTable TDataTable = GetCfgData(n"TaskScoreDesc");
        if(TDataTable != nullptr)
        {
            TArray<FTaskScoreDesc> TempList;
            TDataTable.GetAllRows(TempList);
            for(auto KeyValue : TempList)
            {
                if(KeyValue.TaskScoreType == TaskScoreType)
                {
                    BackData = KeyValue.Score;
                    break;
                }
            }
        }
        return BackData;
    }

    UFUNCTION()
    FTaskScoreTitle GetTaskScoreTitleByKey(int32 Score)
    {
        FTaskScoreTitle BackData;
        UDataTable TDataTable = GetCfgData(n"TaskScoreTitle");
        if(TDataTable != nullptr)
        {
            TArray<FTaskScoreTitle> TempList;
            TDataTable.GetAllRows(TempList);
            int32 Difficulty = UBILogMgr::Get().GetDifficultyID();
            Log(f"GetTaskScoreTitleByKey:{Score},{Difficulty}");
            for(int i = 0; i < TempList.Num(); i++)
            {
                if(Score >= TempList[i].OverScore && TempList[i].Difficulty == Difficulty)
                {
                    BackData = TempList[i];
                    break;
                }
            }
        }
        return BackData;
    }

    UFUNCTION()
    int32 GetTaskScoreIdByKey(int32 Score)
    {
        int32 BackData = 7;
        UDataTable TDataTable = GetCfgData(n"TaskScoreTitle");
        if(TDataTable != nullptr)
        {
            TArray<FTaskScoreTitle> TempList;
            TDataTable.GetAllRows(TempList);
            int32 Difficulty = UBILogMgr::Get().GetDifficultyID();
            Log(f"GetTaskScoreIdByKey:{Score},{Difficulty}");
            for(int i = 0; i < TempList.Num(); i++)
            {
                if(Score >= TempList[i].OverScore && TempList[i].Difficulty == Difficulty)
                {
                    BackData = int32(TempList[i].GradeType) + 1;
                    break;
                }
            }
        }
        return BackData;
    }


    UFUNCTION()
    bool GetTaskScoreKillByKey(EGameDifficultyLevel DifficultyLevel,FTaskScoreKill& OutDesc)
    {
        UDataTable TDataTable = GetCfgData(n"TaskScoreKill");
        if(TDataTable == nullptr) return false;
        
        FString TempString = String::Conv_IntToString(int32(DifficultyLevel));
        return TDataTable.FindRow(FName(TempString),OutDesc);
    }

    UFUNCTION()
    int32 GetTaskScoreExtraByKey(int32 DeathNum)
    {
        int32 BackData = 0;
        UDataTable TDataTable = GetCfgData(n"TaskScoreExtra");
        if(TDataTable != nullptr)
        {
            TArray<FTaskScoreExtra> TempList;
            TDataTable.GetAllRows(TempList);
            for(auto KeyValue : TempList)
            {
                if(DeathNum >= KeyValue.PreRate && DeathNum <= KeyValue.NextRate)
                {
                    BackData = KeyValue.Score;
                    break;
                }
            }
        }
        return BackData;
    }

    UFUNCTION()
    TArray<FGameplayTag> GetTaskStateTreeTags()
    {
        Log(n"LogStateTree", "UTaskTableMgr::GetTaskStateTreeTags");
        TArray<FGameplayTag> OutTags;
        UDataTable TDataTable = GetCfgData(n"TaskStateTreeTag");
        if(TDataTable == nullptr)
        {
            Warning(n"LogStateTree", "UTaskTableMgr::GetTaskStateTreeTags : if(TDataTable == nullptr)");
            return OutTags;
        }

        TArray<FGameplayTagTableRow> TempList;
        TDataTable.GetAllRows(TempList);
        for(auto KeyValue : TempList)
        {
            OutTags.AddUnique(FGameplayTag::RequestGameplayTag(KeyValue.Tag));
        }

        return OutTags;
    }
};
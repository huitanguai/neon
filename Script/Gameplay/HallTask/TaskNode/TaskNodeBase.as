class UTaskNodeBase :UObject
{
    UTaskData TaskData;
    TArray<FGameplayMessageListenerHandle> HandleList;
    int32 TaskTargetType;

    UFUNCTION(BlueprintEvent)
    void OnInit(UTaskData M_TaskData)
    {
       TaskData = M_TaskData;
       TaskTargetType = TaskData.TaskConfig.TaskMode.ID;
    }

    UFUNCTION(BlueprintEvent)
    void StartDoNode()
    {
    }

    UFUNCTION(BlueprintEvent)
    void EndNode()
    {
        for(auto KeyValue : HandleList)
        {
            UGameplayMessageSubsystem::Get().UnregisterListener(KeyValue);
        }
        HandleList.Empty();
    }

    UFUNCTION(BlueprintEvent)
    int32 GetCurRate()
    {
        int32 BackData = 0;
        if(TaskData.ServerData.Valid())
        {
            BackData = TaskData.ServerData.TargetParam;
        }
        return BackData;
    }

    UFUNCTION(BlueprintEvent)
    int32 GetTotal()
    {
        int32 BackData = TaskData.TaskConfig.TaskDetail.TParameter1;
        return BackData;
    }

    UFUNCTION(BlueprintEvent)
    FTaskNodeParam UpdateTarget(FTaskNodeParam Param)
    {
        FTaskNodeParam BackData;
        return BackData;
    }


};


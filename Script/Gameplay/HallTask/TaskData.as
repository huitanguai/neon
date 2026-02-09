class UTaskData:UObject
{
    int32 TaskId = 0;
    FHallTaskDesc TaskConfig;
    bool bConfigHasInit = false;
    FTaskServerData ServerData;
    bool bIsInClient = true;

    UTaskNodeBase TargetNode;

    void UpdateSeverData(FTaskServerData SData)
    {
        int32 OldTaskStatus = ServerData.TaskStatus;
        int32 NewTaskStatus = SData.TaskStatus;
        ServerData = SData;
        if(OldTaskStatus != NewTaskStatus)
        {
            if(NewTaskStatus == UProtoETaskStatus::InProgress())
            {
                TargetNode.StartDoNode();
            }else if(NewTaskStatus == UProtoETaskStatus::Completed())
            {
                TargetNode.EndNode();
            }
        }
        
    }

    void MakeNodeList()
    {
        TargetNode = TaskUtil::MakeTaskNode(this,TaskConfig.TaskMode.ID);
        if(TargetNode != nullptr)
        {
            TargetNode.OnInit(this);
        }
        
    }

    UFUNCTION()
    FText GetTaskName()
    {
        if(bConfigHasInit)
        {
            return TaskConfig.TaskDetail.TaskName;
        }else
        {
            return FText::AsNumber(TaskId,FNumberFormattingOptions::DefaultNoGrouping());
        }
        
    }

    UFUNCTION()
    FText GetTaskDesc()
    {
        if(bConfigHasInit)
        {
            return TaskConfig.TaskDetail.TaskDesc;
        }else
        {
            return FText::AsNumber(TaskId,FNumberFormattingOptions::DefaultNoGrouping());
        }
    }

    TArray<FHallTaskRewardItem> GetHallTaskAwardItem()
    {
        TArray<FHallTaskRewardItem> BackData = TaskUtil::GetHallTaskAwardItem(TaskConfig.TaskNormal);
        return BackData;
    }


    
    
};

//表格结构
struct FHallTaskDesc
{
    // 任务 前置 奖励
    FTableCfg_TaskNormal TaskNormal;

    // 任务 详细
    FTableCfg_TaskPool TaskDetail;

    // 任务模板
    FTableCfg_TaskTemp TaskMode;
}
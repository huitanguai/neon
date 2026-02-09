UCLASS()
class UHallTaskPanel:UWndBase
{

    TArray<FGameplayMessageListenerHandle> HandleList;

    TArray<UTaskData> HallTaskList;

    ULoopScrollBox LoopScrollBox;

    UFUNCTION(BlueprintOverride)
    protected void OnCreated()
    {
        LoopScrollBox = Cast<ULoopScrollBox>(UMGWidget.FindChildWidget(n"ListTask"));

    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        InitEvent();
        LoopScrollBox.OnRefreshItemByStep.AddUFunction(this, FName("Updatetem"));
        LoopScrollBox.bDelayLoad = false;
        SendGetHallTask();
    }

    void InitEvent()
    {
        HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_HallTask_TaskListRead,this,n"TaskListRead",FHallTaskMsg()));
        HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_HallTask_TaskActivateNotify,this,n"TaskActivateNotify",FHallTaskActivateNotifyMsg()));
        HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_HallTask_TaskReward,this,n"HallTaskReward",FHallTaskMsg()));
        HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_HallTask_TaskFinish,this,n"HallTaskReward",FHallTaskMsg()));
        //TaskUtil::BindKey(this,n"InputkeyFuc");
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GPMSubSystem))
        {
            for(auto KeyValue : HandleList)
            {
                UGameplayMessageSubsystem::Get().UnregisterListener(KeyValue);
            }
        }
        HandleList.Empty();
        //TaskUtil::UnBindKey(this,n"InputkeyFuc");
        LoopScrollBox.SetItemCount(0);
        LoopScrollBox.OnRefreshItemByStep.Unbind(this, FName("Updatetem"));
        if(ViewUtil::IsShowWnd(n"HallTaskRewardTip"))
        {
            ViewUtil::HideWnd(n"HallTaskRewardTip");
        }
        
    }

    void SendGetHallTask()
    {
        UTaskMgr::Get().SendTaskInfoReq();
    }

    UFUNCTION()
    void TaskListRead(FGameplayTag GameTag, FHallTaskMsg MsgData)
    {
        InitPanel();
    }

    UFUNCTION()
    void InputkeyFuc(FKey InKey, EInputEvent InInputEvent)
    {
        if (InKey == EKeys::Escape && InInputEvent == EInputEvent::IE_Pressed)
        {
            if(ViewUtil::IsShowWnd(n"HallTaskRewardTip"))
            {
                ViewUtil::HideWnd(n"HallTaskRewardTip");
            }
        }
    }

    void InitPanel()
    {
        HallTaskList.Empty();
        TArray<FTaskDataSort> SortList;
        for(auto KeyValue : UTaskMgr::Get().TaskList)
        {
            UTaskData& TaskData = KeyValue.GetValue();
            if(TaskData.ServerData.TaskStatus < UProtoETaskStatus::Rewarded())
            {
                FTaskDataSort TaskDataSort;
                TaskDataSort.TaskData = TaskData;
                TaskDataSort.Index = TaskData.TaskId;
                if(TaskData.ServerData.TaskStatus == UProtoETaskStatus::Completed())
                {
                    TaskDataSort.TaskStatus = 0;
                }else
                {
                    TaskDataSort.TaskStatus = 1;
                }
                SortList.AddUnique(TaskDataSort);
            }
            
        }

        SortList.Sort();
        for(auto Value : SortList)
        {
            HallTaskList.Add(Value.TaskData);
        }
        LoopScrollBox.SetItemCount(HallTaskList.Num());
    }

    UFUNCTION()
    void Updatetem(UWidget Widget, int32 Index)
    {
        UHallTaskItem Item = Cast<UHallTaskItem>(Widget);
        if(Item != nullptr)
        {
            Item.SetData(Index,HallTaskList[Index]);
        }
    }

    void ClosePanel()
    {
        ViewUtil::HideWnd(n"HallTaskPanel");
        ViewUtil::ShowWnd(n"GameStartLobby");
    }


    UFUNCTION()
    void TaskActivateNotify(FGameplayTag GameTag, FHallTaskActivateNotifyMsg Msg)
    {
        InitPanel();
    }

    UFUNCTION()
    void HallTaskReward(FGameplayTag GameTag, FHallTaskMsg Msg)
    {
        InitPanel();
    }

}

struct FTaskDataSort
{
    UTaskData TaskData;
    int32 TaskStatus;
    int32 Index;

    int opCmp(const FTaskDataSort& Other) const
	{
        if(TaskStatus == Other.TaskStatus)
        {
            if(Index == Other.Index)
            {
                return 0;
            }
            else if (Index < Other.Index)
            {
                return -1;
            }else if (Index > Other.Index)
            {
                return 1;
            }
        }
        else if (TaskStatus < Other.TaskStatus)
        {
            return -1;
        }else if (TaskStatus > Other.TaskStatus)
        {
            return 1;
        }
        
		return 0;
	}
}
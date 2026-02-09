UCLASS()
class UTaskMainItem:UTaskItemBase
{
    UPROPERTY()
    TSubclassOf<UTaskMainTargetItem> MainTargetItemClass;

    UPROPERTY(BindWidget)
    UVerticalBox Contain;

    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_TaskName_1;

    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_TaskName_2;

    UPROPERTY(BindWidget)
    UImage Icon_Mission_1;

    UPROPERTY(BindWidget)
    UImage Icon_Mission_2;

    UPROPERTY(BindWidget)
    UImage Icon_Mission_3;

    UPROPERTY(BindWidget)
    UImage Icon_Mission_4;

    UPROPERTY(BindWidget)
    UCommonActivatableWidgetSwitcher Switcher_TaskName;

    UPROPERTY()
    bool bTickProgress = false;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimSelect;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOut;

    bool bImgVisible;

    bool bLock = false;

    void ConstructEvent_ST() override
    {
        Super::ConstructEvent_ST();

        HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Task_EvacMiniGameSuccess, this, n"Lock", FTaskMessageStruct()));

    }
    UFUNCTION(BlueprintOverride)
    void ShowItemDetail_ST()
    {
        Super::ShowItemDetail_ST();
        Icon_Mission_1.SetBrushFromTexture(TaskData_ST.TaskConfig.Icon,false);
        Icon_Mission_2.SetBrushFromTexture(TaskData_ST.TaskConfig.Icon,false);
        Icon_Mission_3.SetBrushFromTexture(TaskData_ST.TaskConfig.Icon,false);
        Icon_Mission_4.SetBrushFromTexture(TaskData_ST.TaskConfig.Icon,false);
    }

    UFUNCTION(BlueprintOverride)
    void Tick(FGeometry MyGeometry, float InDeltaTime)
    {
        ShowTaskWidget_ST(false);
    }

    void UpdateTaskName_ST() override
    {
        if (!IsValid(TaskData_ST)) return;

        // 1. 默认先设置为配置里的真实名字 (防止非栈顶任务被错误覆盖)
        FText FinalName = TaskData_ST.TaskConfig.Name;

        // 2. 判断是否为撤离任务
        if (IsEvacTask_Safe(TaskData_ST.TaskId))
        {
            UTaskGameStateComponent_ST TaskStateComp = UTaskDataProvider::Get().TaskGameStateComponent;
            if (IsValid(TaskStateComp))
            {
                // 获取栈顶 ID
                int32 TopId = -1;
                if (TaskStateComp.SuspendedTaskStack.Num() > 0)
                {
                    TopId = TaskStateComp.SuspendedTaskStack.Last();
                }

                if(TaskStateComp.SuspendedTaskStack.Num() == 1)
                {
                    FinalName = TaskData_ST.TaskConfig.Name; 
                    Txt_TaskName_1.SetText(FinalName);
                    Txt_TaskName_2.SetText(FinalName);
                    return;
                }
                
                // === 关键修正 ===
                // 只有当我是栈顶任务 (MyId == TopId) 时，才执行改名逻辑
                if (TopId != -1 && TaskData_ST.TaskId == TopId)
                {
                    if (bIsPlayerInRange)
                    {
                        // 进圈：显示真实名字 (保持 FinalName 不变)
                        FinalName = TaskData_ST.TaskConfig.Name; 
                    }
                    else
                    {
                        // 出圈：显示通用名字 (只有栈顶才变这个)
                        FinalName = FText::FromString("前往撤离点"); 
                    }
                }
            }
        }

        // 3. 统一赋值
        Txt_TaskName_1.SetText(FinalName);
        Txt_TaskName_2.SetText(FinalName);
    }

    UFUNCTION(BlueprintOverride)
    void SetTaskProgressVis(bool bVisible,bool bIsST)
    {
        if(bVisible)
        {
            Switcher_TaskName.SetActiveWidgetIndex(0);
            if(bIsST)
            {
                ViewUtil::SetActive(Contain,true);
            }else
            {
                //ViewUtil::SetActive(SizeBox_TaskProgress,true);
            }
            
        }else
        {
            Switcher_TaskName.SetActiveWidgetIndex(1);
            //ViewUtil::SetActive(SizeBox_TaskProgress,false);
            ViewUtil::SetActive(Contain,false);
        }
    }


    UFUNCTION(BlueprintOverride)
    void SetTaskFinished(bool bIsFinished)
    {
        if(bIsFinished)
        {
            Switcher_TaskName.SetRenderOpacity(0.5);
            ExitAnimation();
        }else
        {
            Switcher_TaskName.SetRenderOpacity(1);
        }
    }

    UFUNCTION(BlueprintOverride)
    void UpdateTaskProgress_ST()
    {
        Super::UpdateTaskProgress_ST();

        System::ClearAndInvalidateTimerHandle(TimeHandle);
        
        Contain.ClearChildren();

        if (TaskData_ST.TargetDatas.IsEmpty())
        {
            Warning(n"LogStateTree", "UTaskMainItem::UpdateTaskProgress_ST : if (TaskData_ST.TargetDatas.IsEmpty()) " + f"{String::Conv_IntToString(TaskData_ST.TaskId)}");
            return;
        }
        
        for (int i=0; i<TaskData_ST.TargetDatas.Num(); ++i)
        {
            if (TaskData_ST.TargetDatas[i].TargetState == TaskStateTreeType::ETaskTargetState::Active)
            {
                if (!TaskData_ST.TaskWidgetData.TargetWidgetDatas.IsValidIndex(i))
                {
                    Warning(n"LogStateTree", "UTaskMainItem::UpdateTaskProgress_ST : if (!TaskData_ST.TaskWidgetData.TargetWidgetDatas.IsValidIndex(i))");
                    continue;
                }

                if (!TaskData_ST.TaskWidgetData.TargetWidgetDatas[i].bIsShow)
                {
                    continue;
                }

                UUserWidget Widget = WidgetBlueprint::CreateWidget(MainTargetItemClass, TaskUtil::GetPlayerController());
                Contain.AddChild(Widget);
                UTaskMainTargetItem TargetItem = Cast<UTaskMainTargetItem>(Widget);

                FText TargetStr = TaskData_ST.TargetDatas[i].Desc;
                bImgVisible = false;
                int32 CurNum = TaskData_ST.TargetDatas[i].TargetStateParams[0];
                int32 TotalNum = TaskData_ST.TargetDatas[i].TargetStateParams[1];
                if (TaskData_ST.TaskWidgetData.TargetWidgetDatas[i].BarType == TaskStateTreeType::ETaskProgressBarType::Time)
                {
                    CurNum = TaskData_ST.TaskWidgetData.TargetWidgetDatas[i].bRevertTime ? TotalNum - CurNum : CurNum;
                }
                switch(TaskData_ST.TaskWidgetData.TargetWidgetDatas[i].BarType)
                {
                    case TaskStateTreeType::ETaskProgressBarType::Ratio:
                        TargetStr = FText::FromString(TargetStr.ToString() + f"{FText::AsNumber(CurNum,FNumberFormattingOptions())}/{FText::AsNumber(TotalNum,FNumberFormattingOptions())}");
                        break;
                    case TaskStateTreeType::ETaskProgressBarType::Time:
                        bImgVisible = true;
                        SetBarTaskProgressPercent(TargetItem,CurNum,TotalNum);
                        break;
                    default:
                        break;
                }
                TargetItem.SetTargetStr(TargetStr);
                TargetItem.SetTaskProgressVisible(bImgVisible);
            }
        }
    }

    void SetBarTaskProgressPercent(UTaskMainTargetItem TargetItem,int32 CurNum,int32 TotalNum)
    {
        float Rate = float(CurNum)/float(TotalNum);
        //BarTaskProgress.SetPercent(Rate);
        TargetItem.SetTaskProgress(Rate);
    }

    UFUNCTION(BlueprintOverride)
    void EnterAnimation()
    {
        Super::EnterAnimation();
        PlayAnimation(AnimSelect);
    }

    UFUNCTION(BlueprintOverride)
    void ExitAnimation()
    {
        Super::ExitAnimation();
        PlayAnimation(AnimOut);
    }


    UFUNCTION(BlueprintOverride)
    void ShowTaskWidget_ST(bool bIsShow) 
    {
        if (!IsValid(TaskData_ST)) return;

        // 2. 判断是否为撤离任务
        if (IsEvacTask_Safe(TaskData_ST.TaskId))
        {
            UTaskGameStateComponent_ST TaskStateComp = UTaskDataProvider::Get().TaskGameStateComponent;
            if (IsValid(TaskStateComp))
            {
                // 获取栈顶 ID
                int32 TopId = -1;
                if (TaskStateComp.SuspendedTaskStack.Num() > 0)
                {
                    TopId = TaskStateComp.SuspendedTaskStack.Last();
                }
                
                if (TopId != -1 && TaskData_ST.TaskId == TopId)
                {
                    Super::ShowTaskWidget_ST(true);
                }
                else
                {
                    Super::ShowTaskWidget_ST(false);
                }
               
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void TaskInfoUpdate_ST()
    {
        Super::TaskInfoUpdate_ST(); 
        
        // 强制刷新一次名字 (应对距离没变但堆栈变了，或者单纯需要刷新通用名的情况)
        UpdateTaskName_ST();

        if (IsEvacTask_Safe(TaskData_ST.TaskId))
        {
             ShowTaskWidget_ST(true); 
        }
    }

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

    UFUNCTION()
    void Lock(FGameplayTag GameTag, FTaskMessageStruct InMsg)
    {
        bLock = true;
    }
}
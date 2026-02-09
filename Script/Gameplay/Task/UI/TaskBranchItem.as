UCLASS()
class UTaskBranchItem:UTaskItemBase
{

    UPROPERTY()
    TSubclassOf<UTaskBranchTargetItem> BranchTargetItemClass;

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


    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimStart;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOut;


    bool bImgVisible;

    FTimerHandle TaskFinishedTimer;

    UPROPERTY(BindWidget)
    UOverlay Overlay_Task;



    UFUNCTION(BlueprintOverride)
    void ShowItemDetail_ST()
    {
        Super::ShowItemDetail_ST();
        Icon_Mission_1.SetBrushFromTexture(TaskData_ST.TaskConfig.Icon,false);
        Icon_Mission_2.SetBrushFromTexture(TaskData_ST.TaskConfig.Icon,false);
        Icon_Mission_3.SetBrushFromTexture(TaskData_ST.TaskConfig.Icon,false);
        Icon_Mission_4.SetBrushFromTexture(TaskData_ST.TaskConfig.Icon,false);
    }


    void UpdateTaskName_ST() override
    {
        FText NameStr = TaskData_ST.TaskConfig.Name;
        Txt_TaskName_1.SetText(NameStr);
        Txt_TaskName_2.SetText(NameStr);
    }

    UFUNCTION(BlueprintOverride)
    void SetTaskProgressVis(bool bVisible,bool bIsST)
    {
        if(bVisible)
        {
            Switcher_TaskName.SetActiveWidgetIndex(1);
            ViewUtil::SetSize(Overlay_Task,FVector2D(1080,160));
            if(bIsST)
            {
                ViewUtil::SetActive(Contain,true);
            }else
            {
                //ViewUtil::SetActive(SizeBox_TaskProgress,true);
            }
            
        }else
        {
            Switcher_TaskName.SetActiveWidgetIndex(0);
            //ViewUtil::SetActive(SizeBox_TaskProgress,false);
            ViewUtil::SetSize(Overlay_Task,FVector2D(1080,84));
            ViewUtil::SetActive(Contain,false);
        }
    }

    UFUNCTION(BlueprintOverride)
    void SetTaskFinished(bool bIsFinished)
    {
        ExitAnimation();
        TaskFinishedTimer = System::SetTimer(this,f"WaitShowTaskFinished",0.6,false);
    }

    UFUNCTION()
    void WaitShowTaskFinished()
    {
        System::ClearAndInvalidateTimerHandle(TaskFinishedTimer);
        ViewUtil::SetActive(this,false);
    }


    UFUNCTION(BlueprintOverride)
    void UpdateTaskProgress_ST()
    {
        Super::UpdateTaskProgress_ST();

        System::ClearAndInvalidateTimerHandle(TimeHandle);
        
        Contain.ClearChildren();

        if (TaskData_ST.TargetDatas.IsEmpty())
        {
            Warning(n"LogStateTree", "UTaskBranchItem::UpdateTaskProgress_ST : if (TaskData_ST.TargetDatas.IsEmpty()) " + f"{String::Conv_IntToString(TaskData_ST.TaskId)}");
            return;
        }

        for (int i=0; i<TaskData_ST.TargetDatas.Num(); ++i)
        {
            if (TaskData_ST.TargetDatas[i].TargetState == TaskStateTreeType::ETaskTargetState::Active)
            {
                if (!TaskData_ST.TaskWidgetData.TargetWidgetDatas.IsValidIndex(i))
                {
                    Warning(n"LogStateTree", "UTaskBranchItem::UpdateTaskProgress_ST : if (!TaskData_ST.TaskWidgetData.TargetWidgetDatas.IsValidIndex(i))");
                    continue;
                }

                if (!TaskData_ST.TaskWidgetData.TargetWidgetDatas[i].bIsShow)
                {
                    continue;
                }

                UUserWidget Widget = WidgetBlueprint::CreateWidget(BranchTargetItemClass, TaskUtil::GetPlayerController());
                Contain.AddChild(Widget);
                UTaskBranchTargetItem TargetItem = Cast<UTaskBranchTargetItem>(Widget);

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

    void SetBarTaskProgressPercent(UTaskBranchTargetItem TargetItem,int32 CurNum,int32 TotalNum)
    {
        float Rate = float(CurNum)/float(TotalNum);
        //BarTaskProgress.SetPercent(Rate);
        TargetItem.SetTaskProgress(Rate);
    }

    UFUNCTION(BlueprintOverride)
    void EnterAnimation()
    {
        Super::EnterAnimation();
        PlayAnimation(AnimStart);
    }

    UFUNCTION(BlueprintOverride)
    void ExitAnimation()
    {
        Super::ExitAnimation();
        PlayAnimation(AnimOut);
    }
}
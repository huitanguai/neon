

class UCountDownSubPanel : UInteractionSubPanelBase_AS
{
    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_CountDown_1;
    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_CountDown_2;

    //StateTree相关
    TArray<FGameplayMessageListenerHandle> HandleList;

    bool FinishWork = false;

    float CurrRate = 0;
    
    void Start() override
    {
        Super::Start();
        
        FGameplayMessageListenerHandle InteractEvent = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(InteractDevice, GameplayTags::Event_StateTree_Task_TaskInfoChange,this,n"OnTaskInfoChange",FTaskMessageStruct);
        HandleList.Add(InteractEvent);
    }

    void End() override
    {
        Super::End();
        for(auto msgEvent : HandleList)
        {
            UGameplayMessageSubsystem::Get().UnregisterListener(msgEvent);
        }
    }

    UFUNCTION()
    void OnTaskInfoChange(FGameplayTag GameTag, FTaskMessageStruct TaskInfo)
    {
        //TODO: ZLY
        if(IsValid(InteractDevice) && IsValid(UTaskDataProvider::Get().GetTaskData(InteractDevice.GetOuterLevelInstanceOwnerTaskActorGuid())))
        {
            TaskStateTreeType::UTaskData_ST ST_TaskData = UTaskDataProvider::Get().GetTaskData(InteractDevice.GetOuterLevelInstanceOwnerTaskActorGuid());
            int index = ST_TaskData.TargetDatas.Num() - 1;
            if(index < 0) return;
            // StateTree TODO
            //int32 TotalTime = ST_TaskData.TargetDatas[index].TargetConfig.IntParams[0];
            float Rate = ST_TaskData.TargetDatas[index].TargetStateParams[0];
            CurrRate = Rate;
            if(CurrRate > Rate) return;
            FString RateStr = f"{Math::FloorToInt(Rate)}%";
                    
            UpdateCountDown(RateStr);//HUDUtil::SecondsToHMS(CurNode.LeftTime)
            if(Rate >= 100)
            {
                End();
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void Tick(FGeometry MyGeometry, float InDeltaTime)
    {
        //TODO: ZLY
        // if(IsValid(InteractDevice) && IsValid(InteractDevice.TaskData))
        // {
        //     UTaskDefenseNode CurNode = Cast<UTaskDefenseNode>(InteractDevice.TaskData.GetCurNode());
        //     if(IsValid(CurNode))
        //     {
        //         if(CurNode.GetCurRate() < CurNode.GetTotal())
        //         {
        //             int32 TotalTime = CurNode.GetIntParam(0);
        //             float Rate = (TotalTime - CurNode.LeftTime)*100/TotalTime;
        //             FString RateStr = f"{Math::FloorToInt(Rate)}%";
                    
        //             UpdateCountDown(RateStr);//HUDUtil::SecondsToHMS(CurNode.LeftTime)
        //         }
        //         if(CurNode.LeftTime <= 0 && Panel.WidgetSwitcher.GetActiveWidgetIndex() == 1)
        //         {
        //             End();
        //         }
        //     }
            
        // }
        // if(IsValid(InteractDevice) && IsValid(UTaskDataProvider::Get().GetTaskData(InteractDevice.GetOuterLevelInstanceOwnerTaskActorGuid())) && (!FinishWork))
        // {
        //     TaskStateTreeType::UTaskData_ST ST_TaskData = UTaskDataProvider::Get().GetTaskData(InteractDevice.GetOuterLevelInstanceOwnerTaskActorGuid());
        //     int index = ST_TaskData.TargetDatas.Num() - 1;
        //     if(index < 0) return;
        //     if(ST_TaskData.TargetDatas[index].TargetConfig.TaskTargetId != 100403) return;
        //     int32 TotalTime = ST_TaskData.TargetDatas[index].TargetConfig.IntParams[0];
        //     float Rate = ST_TaskData.TargetDatas[index].TargetStateParams[0];
        //     FString RateStr = f"{Math::FloorToInt(Rate)}%";
                    
        //     UpdateCountDown(RateStr);//HUDUtil::SecondsToHMS(CurNode.LeftTime)
        //     if(Rate >= 100)
        //     {
        //         End();
        //         FinishWork = true;
        //     }
        // }
    }

    void UpdateCountDown(FString InProgress)
    {
        Txt_CountDown_1.SetText(FText::FromString(InProgress));
        Txt_CountDown_2.SetText(FText::FromString(InProgress));
    }   
}
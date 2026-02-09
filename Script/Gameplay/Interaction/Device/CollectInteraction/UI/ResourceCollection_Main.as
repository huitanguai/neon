struct FRC_MainData
{
    FMO_StageTipsData MO_StageTipsData;
    FRC_TipsData RC_TipsData;
    AActor Ddevice;
    FGameplayTag UpInputTag;
    FGameplayTag DownInputTag;
    float MoveSpeed;
    FVector2D MoveRange;
}

class UResourceCollection_Main : UNeonCommonUserWidgetBase
{
    UPROPERTY(BindWidget)
    UMissionOperation_StageTips WBP_MissionOperation_StageTips;
    UPROPERTY(BindWidget)
    UResourceCollection_Tips WBP_ResourceCollection_Tips;
    UPROPERTY(BindWidget)
    UResourceCollection_InProgress WBP_ResourceCollection_InProgress;
    UPROPERTY(BindWidget)
    UOverlay FrameCurrentLine;
    UPROPERTY(BindWidget)
    UOverlay FramePromptLine;
    UPROPERTY(BindWidget)
    UOverlay FrameTitle;
    UPROPERTY(BindWidget)
    UCanvasPanel FramePanel;
    
    UPROPERTY(BindWidgetAnim, Transient)
	UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	UWidgetAnimation AnimCorrect;
    UPROPERTY(BindWidgetAnim, Transient)
	UWidgetAnimation AnimOut;

    UPROPERTY(Category = "Grid|Config")
    UAkAudioEvent RightSound;

    AActor Ddevice;
    FGameplayTag UpInputTag = GameplayTags::InputTag_Interact_Device_W;
    FGameplayTag DownInputTag = GameplayTags::InputTag_Interact_Device_S;
    float MoveSpeed = 100.f;    //滑块移动速度
    FVector2D MoveRange = FVector2D(100.f, 450.f);  //滑块移动范围
    EMoveType MoveType = EMoveType::None;   //滑块移动方向
    bool bUpdateProgress =  false;  //更新进度条
    float CollectRange = 60.f;      //探测对准范围
    bool bIsCovered = false;

    private FVector2D InitPos = FVector2D(0.f, 0.f);

    //StateTree相关
    TArray<FGameplayMessageListenerHandle> HandleList;
    float CurrRate = 0;
    bool bFinishWork = false;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        UCanvasPanelSlot MoveImgSlot = Cast<UCanvasPanelSlot>(FrameCurrentLine.Slot);
        InitPos = MoveImgSlot.GetPosition();
    }

    void SetData(FRC_MainData InData)
    {
        Ddevice = InData.Ddevice;
        UpInputTag = InData.UpInputTag;
        DownInputTag = InData.DownInputTag;
        MoveSpeed = InData.MoveSpeed;
        MoveRange = InData.MoveRange;
        WBP_MissionOperation_StageTips.SetData(InData.MO_StageTipsData);
        WBP_ResourceCollection_Tips.SetData(InData.RC_TipsData);
        WBP_ResourceCollection_InProgress.SetData(FRC_InProgressData());
        
        UCanvasPanelSlot MoveImgSlot = Cast<UCanvasPanelSlot>(FrameCurrentLine.Slot);
        if(IsValid(MoveImgSlot))
            MoveImgSlot.SetPosition(InitPos);

        ViewUtil::SetActive(FrameTitle, false);
        PlayAnimation(AnimStart);

        //UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Task_SartDefInteraction,this,n"OnSartDefInteraction",FDefIneractionData());
    }

    //进度中断
    // UFUNCTION()
    // void OnSartDefInteraction(FGameplayTag GameTag,FDefIneractionData Message)
    // {
    //     if(Message.bSatrtSubNode)
    //     {
    //         WBP_ResourceCollection_InProgress.PlayAnimError();
    //         WBP_ResourceCollection_InProgress.SetTitleState(2);
    //     }
    //     else
    //     {
    //         WBP_ResourceCollection_InProgress.PlayAnimAgain();
    //         WBP_ResourceCollection_InProgress.SetTitleState(0);
    //     }
    // }

    //进度中断
    UFUNCTION()
    void SetSartDefInteractionErrorState(bool bError)
    {
        if(bError)
        {
            bUpdateProgress = false;
            WBP_ResourceCollection_InProgress.PlayAnimError();
            WBP_ResourceCollection_InProgress.SetTitleState(2);
        }
        else
        {
            bUpdateProgress = true;
            WBP_ResourceCollection_InProgress.PlayAnimAgain();
            WBP_ResourceCollection_InProgress.SetTitleState(0);
        }
    }

    /** 完成定位 */
    void CompletePosition()
    {
        FWidgetAnimationDynamicEvent InDelegate;
        UnbindAllFromAnimationFinished(AnimCorrect);
        InDelegate.BindUFunction(this,n"OnAnimCorrectFinished");
        BindToAnimationFinished(AnimCorrect, InDelegate);
        PlayAnimation(AnimCorrect);

        FRC_TipsData RC_TipsData;
        RC_TipsData.State = 2;
        WBP_ResourceCollection_Tips.SetData(RC_TipsData);
        AkGameplay::PostEvent(RightSound, Ddevice, 0);
    }

    UFUNCTION()
    void OnAnimCorrectFinished()
    {
        //ViewUtil::SetActive(FrameTitle, true);
        // if(ViewUtil::GetActive(FramePanel))
        //     ViewUtil::SetActive(FramePanel, false);
                
        // if(!ViewUtil::GetActive(WBP_ResourceCollection_InProgress))
        //     ViewUtil::SetActive(WBP_ResourceCollection_InProgress, true);
        System::SetTimerByName(this, n"OnAnimCorrectFinished_Delay", 0.5f, false);
        
    }

    UFUNCTION()
    void OnAnimCorrectFinished_Delay()
    {
        ViewUtil::SetActive(WBP_ResourceCollection_InProgress.FrameBar, true);
        WBP_ResourceCollection_InProgress.SetTitleState(0);

        FWidgetAnimationDynamicEvent InDelegate;
        UnbindAllFromAnimationFinished(AnimOut);
        InDelegate.BindUFunction(this,n"OnAnimOutFinished");
        BindToAnimationFinished(AnimOut, InDelegate);
        PlayAnimation(AnimOut);
    }

    UFUNCTION()
    void OnAnimOutFinished()
    {
        if(!IsValid(Ddevice))
        {
            Log("UResourceCollection_Main::OnAnimOutFinished Ddevice Is InValid");
            return;
        }

        //TODO: ZLY
        // ACollectInteraction CollectDevice = Cast<ACollectInteraction>(Ddevice);
        // if(IsValid(CollectDevice))
        //     CollectDevice.End_Step2();

        // ACollectInteraction_ST CollectDeviceST = Cast<ACollectInteraction_ST>(Ddevice);
        // if(IsValid(CollectDeviceST))
        //     CollectDeviceST.End_Step2();

        ACollectInteractDevice_AS CollectDeviceAS = Cast<ACollectInteractDevice_AS>(Ddevice);
        if(IsValid(CollectDeviceAS))
            CollectDeviceAS.End_Step2();
    }

    /** 采集中 */
    void InCollect()
    {
        FRC_TipsData RC_TipsData;
        RC_TipsData.State = 2;
        WBP_ResourceCollection_Tips.SetData(RC_TipsData);
    }

    void InputPressed(FInputActionInstance InputActionInstance, FGameplayTag InputTag)
    {
        if(InputTag == UpInputTag)
            MoveType = EMoveType::Up;
        else if(InputTag == DownInputTag)
            MoveType = EMoveType::Down;
        else
            MoveType = EMoveType::None;
    }

    void InputReleased(FInputActionInstance InputActionInstance, FGameplayTag InputTag)
    {
        MoveType = EMoveType::None;
    }

    UFUNCTION(BlueprintOverride)
    void Tick(FGeometry MyGeometry, float InDeltaTime)
    {
        UCanvasPanelSlot MoveImgSlot = Cast<UCanvasPanelSlot>(FrameCurrentLine.Slot);
        if(IsValid(MoveImgSlot))
        {
            FVector2D CurrentPos = MoveImgSlot.GetPosition();
            if(MoveType == EMoveType::Up)
                CurrentPos.Y -= MoveSpeed * InDeltaTime;
            else if(MoveType == EMoveType::Down)
                CurrentPos.Y += MoveSpeed * InDeltaTime;

            CurrentPos.Y = Math::Clamp(CurrentPos.Y, MoveRange.X, MoveRange.Y);
            //Print(f"FrameCurrentLine CurrentPos.Y={CurrentPos.Y}");
            MoveImgSlot.SetPosition(CurrentPos);
        }

        // if(bUpdateProgress && IsValid(Ddevice) && IsValid(WBP_ResourceCollection_InProgress))
        // {
        //     //statetree
        //     //TODO: ZLY
        //     AInteractDeviceBase_AS IDevice = Cast<AInteractDeviceCompatibleBase_AS>(Ddevice);
        //      if(IsValid(IDevice) && IsValid(UTaskDataProvider::Get().GetTaskData(IDevice.GetOuterLevelInstanceOwnerTaskActorGuid())) && (!bFinishWork))
        //      {
        //          TaskStateTreeType::UTaskData_ST& ST_TaskData = UTaskDataProvider::Get().GetTaskDataRef(IDevice.GetOuterLevelInstanceOwnerTaskActorGuid());
        //          int index = ST_TaskData.TargetDatas.Num() - 1;
        //          if(ST_TaskData.TargetDatas[index].TargetConfig.TaskTargetId != 100203) return;
        //          int32 TotalTime = ST_TaskData.TargetDatas[index].TargetConfig.IntParams[0];
        //          float Rate = ST_TaskData.TargetDatas[index].TargetStateParams[0];
        //          WBP_ResourceCollection_InProgress.UpdateProgress(Rate / 100.0f);
        //          if(Rate >= 100)
        //          {
        //              bFinishWork = true;
        //          }
        //      }
        //      else
        //      {
        //         //老任务系统逻辑  
        //         // UTaskDefenseNode DefNode = IsValid(Ddevice.TaskData) ? Cast<UTaskDefenseNode>(Ddevice.TaskData.GetCurNode()) : nullptr;
        //         // if(IsValid(DefNode))
        //         // {
        //         //     float LeftTime = DefNode.LeftTime;
        //         //     float TotalTime = DefNode.GetIntParam(0);
        //         //     if(!DefNode.bInCircle && DefNode.OutCircleTime > 0)
        //         //     {
        //         //         LeftTime = DefNode.OutCircleTime;
        //         //         TotalTime = DefNode.SurviveOutCircleTime;
        //         //         LeftTime = Math::Min(LeftTime,TotalTime);
        //         //         LeftTime = TotalTime - LeftTime;
        //         //     }
        //         //     float ExpendTime = TotalTime - LeftTime;
        //         //     WBP_ResourceCollection_InProgress.UpdateProgress(ExpendTime / TotalTime);
        //         // }
        //     }
        // }

        if(IsCovered() && !bIsCovered)
        {
            bIsCovered = true;
            CompletePosition();
        }
    }

    bool IsCovered()
    {
        UCanvasPanelSlot MoveImgSlot = Cast<UCanvasPanelSlot>(FrameCurrentLine.Slot);
        UCanvasPanelSlot TargetImgSlot = Cast<UCanvasPanelSlot>(FramePromptLine.Slot);
        FVector2D MovePos = MoveImgSlot.GetPosition();
        FVector2D TargetPos = TargetImgSlot.GetPosition();
        return MovePos.Y <= TargetPos.Y + CollectRange && MovePos.Y >= TargetPos.Y - CollectRange;
    }

    void BindEvent()
    {
        FGameplayMessageListenerHandle InteractEvent = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(Ddevice, GameplayTags::Event_StateTree_Task_TaskInfoChange,this,n"OnTaskInfoChange",FTaskMessageStruct);
        HandleList.Add(InteractEvent);
    }

    void ReleaseEvent()
    {
        for(auto msgEvent : HandleList)
        {
            UGameplayMessageSubsystem::Get().UnregisterListener(msgEvent);
        }
    }

    UFUNCTION()
    void OnTaskInfoChange(FGameplayTag GameTag, FTaskMessageStruct TaskInfo)
    {
        if(bUpdateProgress && IsValid(Ddevice) && IsValid(WBP_ResourceCollection_InProgress))
        {
            //statetree
            //TODO: ZLY
            AInteractDeviceBase_AS IDevice = Cast<AInteractDeviceCompatibleBase_AS>(Ddevice);
             if(IsValid(IDevice) && IsValid(UTaskDataProvider::Get().GetTaskData(IDevice.GetOuterLevelInstanceOwnerTaskActorGuid())) && (!bFinishWork))
             {
                 TaskStateTreeType::UTaskData_ST& ST_TaskData = UTaskDataProvider::Get().GetTaskDataRef(IDevice.GetOuterLevelInstanceOwnerTaskActorGuid());
                 int index = ST_TaskData.TargetDatas.Num() - 1;
                 if(index < 0) return;
                 // StateTree TODO
                 //int32 TotalTime = ST_TaskData.TargetDatas[index].TargetConfig.IntParams[0];
                 float Rate = ST_TaskData.TargetDatas[index].TargetStateParams[0];
                 WBP_ResourceCollection_InProgress.UpdateProgress(Rate / 100.0f);
                 if(Rate >= 100)
                 {
                     bFinishWork = true;
                     ReleaseEvent();
                 }
             }
        }
    }
}
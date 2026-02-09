enum ECollectItemStep
{
    //开场UI
    EnterUI,
    //按键
    KeyUI,
    //收集展示
    ItemUI,
    //进度
    LoadingUI,
}

UCLASS()
class UCollectItemUI:UInteractionPanelBase_AS
{
    UPROPERTY(BindWidget)
    UInteractionEnterUI WBP_HUD_OpenConsole;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOnStage1;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimButton;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOnStage2;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimComplete;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOnStage3;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimLoop;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOver;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtNum;

    UPROPERTY(BindWidget)
    UGridPanel GridPanel;

    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_Progress_Task;

    UPROPERTY(BindWidget)
    UProgressBar ProgBar_Task;


    UPROPERTY(EditAnywhere)
    int32 ColumnNum = 3;

    UPROPERTY(EditAnywhere)
	TSubclassOf<UCollectGridItem> GridItemClass;


    UPROPERTY()
    float CountDownTime = 2.0f;

    //显示时间
    float DeliveryTime;

    TArray<FGameplayMessageListenerHandle> HandleList;

    UTaskNodeBase CollectNode;

    bool bSatrtInteraction = false;

    bool bNeedReset = true;

    TaskStateTreeType::UTaskTarget_ST CollectNode_ST;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
       Super::Construct();
       //FGameplayMessageListenerHandle Handle1 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Task_InfoUpdate,this,n"TaskInfoUpdate",FTaskServerData());
        //HandleList.Add(Handle1);
        //StateTree
        FGameplayMessageListenerHandle Handle2 = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(InteractDevice,GameplayTags::Event_StateTree_Task_TaskInfoChange,this,n"TaskInfoUpdate_ST",FTaskMessageStruct());
        HandleList.Add(Handle2);
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        Super::Destruct();
        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GPMSubSystem))
        {
            for(auto KeyValue : HandleList)
            {
                UGameplayMessageSubsystem::Get().UnregisterListener(KeyValue);
            }
        }
        HandleList.Empty();
    }

    UFUNCTION(BlueprintOverride)
    void RefreshUI()
    {
        Super::RefreshUI();
        if(!InteractDevice.IsLocalPlayerInteract())
        {
            CurrentStep = InteractDevice.SaveInteractData.Step;
        }
        switch(ECollectItemStep(CurrentStep))
        {
            case ECollectItemStep::EnterUI:
                OpenConsole();
            break;

            case ECollectItemStep::KeyUI:
                if(!InteractDevice.IsLocalPlayerInteract())
                {
                    WidgetSwitcher.SetActiveWidgetIndex(CurrentStep);
                    ShowStep1();
                }else
                {
                    TaskUtil::BindKey(this,n"KeyboardPress");
                }
            break;

            case ECollectItemStep::ItemUI:
                if(!InteractDevice.IsLocalPlayerInteract())
                {
                    WidgetSwitcher.SetActiveWidgetIndex(CurrentStep);
                    ShowStep2();
                }
            break;

            case ECollectItemStep::LoadingUI:
                if(!InteractDevice.IsLocalPlayerInteract())
                {
                    WidgetSwitcher.SetActiveWidgetIndex(CurrentStep);
                    ShowStep3();
                }
            break;
        }

    }

    UFUNCTION(BlueprintOverride)
    void ReceiveMessage(bool InIsDevce, FName InMessage)
    {
        Super::ReceiveMessage(InIsDevce,InMessage);
        if(InMessage == InteractDeviceMessage::OpenUIMsg)
        {
            bSatrtInteraction = true;
            if(CurrentStep == int32(ECollectItemStep::EnterUI))
            {
                OpenConsole();
            }
        }
        else if(InMessage == InteractDeviceMessage::UCollectItemUI_OnKeyDown)
        {
            if(!InteractDevice.IsLocalPlayerInteract())
            {
                ShowStep1Anm();
            }
            bNeedReset = false;
        }
        if(InMessage == InteractDeviceMessage::RestoreAllInteractionMsg)
        {
            //TODO: 还原
        }
    }


    UFUNCTION(BlueprintOverride)
    void ResetUI()
    {
        StopAllAnimations();
        if(bNeedReset)
        {
            InteractDevice.ResetInteractState();
            CurrentStep = 0;
            WidgetSwitcher.SetActiveWidgetIndex(CurrentStep);
            InteractDevice.SetUIActive(false);
        }else
        {
            if(CurrentStep == int32(ECollectItemStep::LoadingUI))
            {
                CurrentStep = int32(ECollectItemStep::KeyUI);
                DeliveryTime = CountDownTime;
                InteractDevice.SaveInteractState();
                InteractDevice.SetUIActive(false);
                WidgetSwitcher.SetActiveWidgetIndex(CurrentStep);
                
            }
            PlayAnimation(AnimButton, 2.0, 1, EUMGSequencePlayMode::Reverse, 5.0, false);
        }
        
    }

    void OpenConsole()
    {
        DeliveryTime = CountDownTime;
        WBP_HUD_OpenConsole.PlayStartAnim(this);
        bSatrtInteraction = true;
        bNeedReset = true;
    }



    UFUNCTION(BlueprintOverride)
    void OnOpenConsoleFinished()
    {
        if(InteractDevice.IsLocalPlayerInteract())
        {
            StartBy(int32(ECollectItemStep::KeyUI));
            InteractDevice.SaveInteractState();
            ShowStep1();
        } 
    }

    void ShowStep1()
    {
        FWidgetAnimationDynamicEvent InDelegate;
        UnbindAllFromAnimationFinished(AnimOnStage1);
        InDelegate.BindUFunction(this,n"OnAnimStage1Finished");
        BindToAnimationFinished(AnimOnStage1,InDelegate);
        PlayAnimation(AnimOnStage1);
    }

    UFUNCTION()
    void OnAnimStage1Finished()
    {
        UnbindAllFromAnimationFinished(AnimOnStage1);
        ShowItemList();
        ShowItemList_ST();
    }

    UFUNCTION()
    void KeyboardPress(FKey InKey, EInputEvent InInputEvent)
    {
        if(IsValid(InteractDevice) && !InteractDevice.IsInInteract())
        {
            TaskUtil::UnBindKey(this,n"KeyboardPress");
            return;
        }

        if(InKey != EKeys::A || InInputEvent != EInputEvent::IE_Pressed)
            return;
        TaskUtil::UnBindKey(this,n"KeyboardPress");

        UInteractDeviceComponent_AS IComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(IsValid(IComp))
        {
            IComp.AllClient_UIPanel_ReceiveMessage(InteractDevice, false, InteractDeviceMessage::UCollectItemUI_OnKeyDown);
        }
        

        ShowStep1Anm();
        UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/UI/Correct.Correct"));
        AkGameplay::PostEvent(Event, nullptr, 0);
    }


    void ShowStep1Anm()
    {
        UnbindAllFromAnimationFinished(AnimButton);
        FWidgetAnimationDynamicEvent InDelegate;
        InDelegate.BindUFunction(this,n"ShowStep1Jump");
        BindToAnimationFinished(AnimButton,InDelegate);
        PlayAnimation(AnimButton);
    }

    UFUNCTION()
    void ShowStep1Jump()
    {
        UnbindAllFromAnimationFinished(AnimButton);
        //TODO: ZLY
        if(CollectNode_ST != nullptr && CollectNode_ST.TargetIndex > 0)
        {
            if(InteractDevice.IsLocalPlayerInteract())
            {
                StartBy(int32(ECollectItemStep::LoadingUI));
                InteractDevice.SaveInteractState();
                //StateTree     发送交互第一步交互结束
                InteractDevice.DeactiveDevice(true);
                ShowStep3();
            }

        }
        else
        {
            if(InteractDevice.IsLocalPlayerInteract())
            {
                StartBy(int32(ECollectItemStep::ItemUI));
                InteractDevice.SaveInteractState();
                //StateTree     发送交互第一步交互结束
                InteractDevice.DeactiveDevice(true);
                ShowStep2();

                CollectNode_ST = nullptr;
            }
        } 
    }

    void ShowStep2()
    {
        UnbindAllFromAnimationFinished(AnimOnStage2);
        FWidgetAnimationDynamicEvent InDelegate;
        InDelegate.BindUFunction(this,n"AnimOnStage2Enter");
        BindToAnimationFinished(AnimOnStage2,InDelegate);
        PlayAnimation(AnimOnStage2);

    }

    UFUNCTION()
    void AnimOnStage2Enter()
    {
        UnbindAllFromAnimationFinished(AnimOnStage2);
        PlayAnimation(AnimButton, 2.0, 1, EUMGSequencePlayMode::Reverse, 5.0, false);
        // UInteractDeviceComponent IComp = Cast<UInteractDeviceComponent>(InteractDevice.GetInteractionComponent(InteractDevice.GetLocalPlayerCharacter()));
        // if(IsValid(IComp))
        // {
        //     IComp.AllClient_UIPanel_ReceiveMessage(false, InteractDeviceMessage::SubPanelExitAtEndMsg);
        // }
        if(InteractDevice.IsLocalPlayerInteract())
        {
            //TODO： ZLY
            // if(InteractDevice.TaskData != nullptr)
            // {
            //     UTaskNodeBase CurNode = InteractDevice.TaskData.GetCurNode();
            //     if(CurNode != nullptr)
            //     {
            //         Log(f"UCollectItemUI::AnimOnStage2Enter Neon::InteractionToASEvent ActorId={InteractDevice.ActorId} DoneEvent={CurNode.NodePram.DoneEvent}");
            //         Neon::InteractionToASEvent(InteractDevice,InteractDevice.ActorId,CurNode.NodePram.DoneEvent);
            //     }
            // }
            // InteractDevice.OnDeviceEndInteract(InteractDevice.InteractCharacter);
            InteractDeviceUtil::GetLocalDeviceComponent(GetWorld()).TryEndInteract_Server(InteractDevice, InteractDevice.GetTriggerData().InteractPlayerUID);
        }
        

    }


    void ShowItemList()
    {
        //TODO： ZLY
        // if(InteractDevice.TaskData == nullptr) return;
        // if(CollectNode == nullptr)
        // {
        //     for(auto KeyValue : InteractDevice.TaskData.NodeList)
        //     {
        //         if(KeyValue.NodePram.DoneEvent.Equals("TASK_TARGET_COLLECT_INTERACTION"))
        //         {
        //             CollectNode = KeyValue;
        //             break;
        //         }
        //     }
        // }
       
        // if(CollectNode != nullptr)
        // {
        //     int32 CurRate = CollectNode.GetCurRate();
        //     int32 TotalNum = CollectNode.GetTotal();
        //     FString RateText = f"{CurRate}/{TotalNum}";
        //     TxtNum.SetText(FText::FromString(RateText));
        //     GridPanel.ClearChildren();

        //     for(int i = 0 ; i < TotalNum ; i++)
        //     {
        //         int32 InRow = Math::IntegerDivisionTrunc(i , ColumnNum);
        //         int32 InColumn = i % ColumnNum;
        //         bool bHasGet = false;
        //         if(i < CurRate)
        //         {
        //             bHasGet = true;
        //         }

        //         UCollectGridItem Item =  Cast<UCollectGridItem>(WidgetBlueprint::CreateWidget(GridItemClass,Gameplay::GetPlayerController(0)));
        //         if(Item != nullptr)
        //         {
        //             GridPanel.AddChildToGrid(Item,InRow,InColumn);
        //             Item.SetData(bHasGet);
        //         }
        //     }
        // }
    }

    //UFUNCTION()
    //void TaskInfoUpdate(FGameplayTag GameTag, FTaskServerData TaskInfo)
    //{
        //TODO: ZLY
        // if(InteractDevice != nullptr && InteractDevice.TaskData != nullptr && InteractDevice.TaskData.TaskId == TaskInfo.TaskId)
        // {
        //     ShowItemList();
        //     int32 NodeIndex = InteractDevice.TaskData.GetNodeIndex();
        //     if(CollectNode != nullptr && NodeIndex > CollectNode.TargetIndex)
        //     {
        //         StartBy(int32(ECollectItemStep::KeyUI));
        //         InteractDevice.SaveInteractState(true);
        //         ShowStep1();
        //         if(!InteractDevice.HasAuthority())
        //         {
        //             UTaskMgr TaskMgr = UTaskMgr::Get();
        //             TaskMgr.AddBuoyActor(Neon::GetActorName(InteractDevice),InteractDevice);
        //         }
        //     }
        // }
    //}

    UFUNCTION()
    void TaskInfoUpdate_ST(FGameplayTag GameTag, FTaskMessageStruct TaskInfo)
    {
        //TODO: ZLY
        TaskStateTreeType::UTaskData_ST TD_ST = UTaskDataProvider::Get().GetTaskData(InteractDevice.GetOuterLevelInstanceOwnerTaskActorGuid());
        if(InteractDevice != nullptr && TD_ST != nullptr)
        {
            CollectNode_ST = nullptr;
            bool bIsFull = ShowItemList_ST();
            if(CollectNode_ST != nullptr && bIsFull)
            {
                StartBy(int32(ECollectItemStep::KeyUI));
                InteractDevice.SaveInteractState(true);
                ShowStep1();
            }
        }
    }

    bool ShowItemList_ST()
    {
        //TODO: ZLY
        TaskStateTreeType::UTaskData_ST TD_ST = UTaskDataProvider::Get().GetTaskData(InteractDevice.GetOuterLevelInstanceOwnerTaskActorGuid());
        if(TD_ST == nullptr) return false;
        if(CollectNode_ST == nullptr)
        {
            for(auto KeyValue : TD_ST.TargetDatas)
            {
                if(KeyValue.TargetState == TaskStateTreeType::ETaskTargetState::Active)
                {
                    CollectNode_ST = KeyValue;
                    break;
                }
            }
        }
        if(CollectNode_ST == nullptr) return false;
       
       int32 CurRate = 0;
       int32 TotalNum = 0;
        // StateTree TODO
        if(CollectNode_ST != nullptr && CollectNode_ST.TargetStateParams[1] > 1)
        {
            CurRate = CollectNode_ST.TargetStateParams[0];
            // StateTree TODO
            TotalNum = CollectNode_ST.TargetStateParams[1];
            FString RateText = f"{CurRate}/{TotalNum}";
            TxtNum.SetText(FText::FromString(RateText));
            GridPanel.ClearChildren();

            for(int i = 0 ; i < TotalNum ; i++)
            {
                int32 InRow = Math::IntegerDivisionTrunc(i , ColumnNum);
                int32 InColumn = i % ColumnNum;
                bool bHasGet = false;
                if(i < CurRate)
                {
                    bHasGet = true;
                }

                UCollectGridItem Item =  Cast<UCollectGridItem>(WidgetBlueprint::CreateWidget(GridItemClass,Gameplay::GetPlayerController(0)));
                if(Item != nullptr)
                {
                    GridPanel.AddChildToGrid(Item,InRow,InColumn);
                    Item.SetData(bHasGet);
                }
            }
        }
        if(CurRate == TotalNum && TotalNum > 1)
        {
            return true;
        }
        return false;
    }

    void ShowStep3()
    {

        PlayAnimation(AnimLoop,0,0);
        PlayAnimation(AnimOnStage3);

    }

    UFUNCTION(BlueprintOverride)
    void Tick(FGeometry MyGeometry, float InDeltaTime)
    {
        if(CurrentStep == int32(ECollectItemStep::LoadingUI))
        {
            DeliveryTime = DeliveryTime - InDeltaTime;
            if(DeliveryTime <= 0)
            {
                DeliveryTime = 0;
                if(bSatrtInteraction)
                {
                    bSatrtInteraction = false;
                    PlayAnimOver();
                }
                
            }
            float  Rate = (CountDownTime - DeliveryTime)/CountDownTime;
            int32 IntRate = Math::FloorToInt(Rate*100);
            FString TempString = f"{IntRate}%";
            Txt_Progress_Task.SetText(FText::FromString(TempString));
            ProgBar_Task.SetPercent(Rate);
        }
    }

    void PlayAnimOver()
    {
        FWidgetAnimationDynamicEvent InDelegate;
        InDelegate.BindUFunction(this,n"PlayAnimOverFuc");
        BindToAnimationFinished(AnimOver,InDelegate);
        PlayAnimation(AnimOver);
    }

    UFUNCTION()
    void PlayAnimOverFuc()
    {
        if(InteractDevice.IsLocalPlayerInteract())
        {
            // if(InteractDevice.TaskData != nullptr)
            // {
            //     UTaskNodeBase CurNode = InteractDevice.TaskData.GetCurNode();
            //     if(CurNode != nullptr)
            //     {
            //         Log(f"UCollectItemUI::PlayAnimOverFuc Neon::InteractionToASEvent ActorId={InteractDevice.ActorId} DoneEvent={CurNode.NodePram.DoneEvent}");
            //         Neon::InteractionToASEvent(InteractDevice,InteractDevice.ActorId,CurNode.NodePram.DoneEvent);
            //     }
            // }
            // UInteractDeviceComponent IComp = Cast<UInteractDeviceComponent>(InteractDevice.GetInteractionComponent(InteractDevice.GetLocalPlayerCharacter()));
            // if(IsValid(IComp))
            // {
            //     IComp.AllClient_UIPanel_ReceiveMessage(false, InteractDeviceMessage::UTaskCollectConsole_UpDone);
            // }  
        }
        // InteractDevice.ResetInteractState();
        InteractDevice.SetUIActive(false);
        InteractDevice.OnDeviceEndInteract();

        UnbindAllFromAnimationFinished(AnimOver);
        StopAllAnimations();
        
        UInteractDeviceComponent_AS IComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(IsValid(IComp))
        {
            IComp.AllClient_UIPanel_ReceiveMessage(InteractDevice, false, InteractDeviceMessage::SubPanelExitAtEndMsg);
        }   
    }
}
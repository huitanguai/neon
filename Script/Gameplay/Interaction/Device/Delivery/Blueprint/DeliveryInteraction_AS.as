class ADeliveryInteraction_AS : AInteractDeviceCompatibleBase_AS
{
    //大生成器ID
    UPROPERTY()
    int32 BigSpawnerID;
    //道具检查列表
    UPROPERTY()
    TArray<int32> SubmitItemIDList;

    

    TaskStateTreeType::UTaskTarget_ST TaskNode;
    UPROPERTY(BlueprintHidden)
    ATaskPickSpawnerItemActor SpawnerItemActor;

    bool bPlayerGetItem = false;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();
        SetUIActive(false);

    }

    void ResetControl() override
    {
        Super::ResetControl();
        UIPanel.CurrentStep = 0;
        UIPanel.WidgetSwitcher.SetActiveWidgetIndex(0);
        //FinishSubmit();
    }

    bool CanStartInteract(int64 InPlayerUID) override
    {
        //ENetMode NM = GetWorld().GetNetMode();
        //Error(f"__________________ADeliveryInteraction_AS::AnimOnStage2Enter NetMode:{NM}_________________");
        //if(!HasAuthority())return bTaskActive && TriggerData.bCanTrigger;
        if(!bTaskActive) return false;
        //if(TaskNode == nullptr) return false;
        int64 PUID = InPlayerUID;
        if(SubmitItemIDList.Num() == 0) return false;
        if(PUID == 0)
        {
            PUID = InteractDeviceUtil::GetLocalPlayerState(GetWorld()).GetPlayerUID();
        }
        ATaskPickSpawnerItemActor TPSI = GetSpawnerItemActor();
		if(!IsValid(TPSI)) return false;
        TArray<ANeonTaskItemActorBase> ItemActorList =  TPSI.GetAllTaskItemActorSafe();
        if(TaskNode != nullptr)
        {
            // StateTree TODO
            if(TaskNode.TargetStateParams[0] == TaskNode.TargetStateParams[1]) return false;
        }

        if(!HasAuthority())
        {
            return bPlayerGetItem && bTaskActive && TriggerData.bCanTrigger;
        }

        for(auto KeyVaue : ItemActorList)
        {
            int32 CurActorId = ULocationActorSubsystem::Get().GetActorLocationId(KeyVaue);
            ACollectItem_ST Item = Cast<ACollectItem_ST>(KeyVaue);
            if(Item.OwnerPlayer == PUID && (!Item.bHasGet) && (SubmitItemIDList.Contains(CurActorId)))
            {
                return bTaskActive && TriggerData.bCanTrigger;
            }
        }
        return false;
    }

    //TODO:ZLY
    UFUNCTION(BlueprintOverride)
    void BindEvent()
    {
        Super::BindEvent();
        FGameplayMessageListenerHandle InteractEvent1 = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this, GameplayTags::Event_StateTree_Item_GetItem,this,n"OnReciveGetItemTag",TaskStateTreeType::FTaskCollectItemStruct());
        FGameplayMessageListenerHandle InteractEvent2 = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this, GameplayTags::Event_StateTree_Item_ResetItemDevice,this,n"OnReciveResetTag",TaskStateTreeType::FTaskCollectItemStruct());
        FGameplayMessageListenerHandle InteractEvent3 = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this, GameplayTags::Event_StateTree_Task_TaskInfoChange,this,n"OnReciveTaskInfoChangeTag",FTaskMessageStruct());
        HandleList.Add(InteractEvent1);
        HandleList.Add(InteractEvent2);
        HandleList.Add(InteractEvent3);
    }

    UFUNCTION()
    void OnReciveGetItemTag(FGameplayTag GameTag,TaskStateTreeType::FTaskCollectItemStruct InStruct)
    {//玩家捡起所需道具
        if(HasAuthority()) return;
        if(!bTaskActive) return;
        if(TaskNode != nullptr)
        {
            // StateTree TODO
            if(TaskNode.TargetStateParams[0] == TaskNode.TargetStateParams[1]) return;
        }
        if(InStruct.PlayerUID == InteractDeviceUtil::GetLocalPlayerState(GetWorld()).GetPlayerUID())
        {
            if(SubmitItemIDList.Contains(InStruct.ItemActorId))
            {
                bPlayerGetItem = true;
                InteractDeviceUtil::SetBuoyActorUI(this, true);  
            }
        }
    }

    UFUNCTION()
    void OnReciveResetTag(FGameplayTag GameTag,TaskStateTreeType::FTaskCollectItemStruct InStruct)
    {//玩家丢弃、死亡导致的道具掉落事件
        if(InStruct.PlayerUID == InteractDeviceUtil::GetLocalPlayerState(GetWorld()).GetPlayerUID())
        {
            bPlayerGetItem = false;
            InteractDeviceUtil::SetBuoyActorUI(this, false);  
        }
    }

    UFUNCTION()
    void OnReciveTaskInfoChangeTag(FGameplayTag GameTag,FTaskMessageStruct InStruct)
    {
        if(!bTaskActive) return;
        //if(InStruct.ItemActorId != ActorId) return;
        if(TaskNode == nullptr) return;
        // StateTree TODO
        if(TaskNode.TargetStateParams[0] == TaskNode.TargetStateParams[1])
        {//自行关闭检查
            DeactiveDevice();
        }
    }

    void FinishSubmit()
    {
        if(!IsValid(this))
            return;

        if(!InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld())) 
            return;

        //StateTree     发送提交结束
        TaskStateTreeType::FTaskCollectItemStruct Msg;
        Msg.PlayerUID = InteractDeviceUtil::GetLocalPlayerState(GetWorld()).GetPlayerUID();

        FGuid Guid = GetOuterLevelInstanceOwnerTaskActorGuid();
        UTaskDataProvider TaskDataProvider = UTaskDataProvider::Get();
        if(!IsValid(TaskDataProvider) 
        || !TaskDataProvider.TaskActorList.Contains(Guid)
        || !IsValid(TaskDataProvider.TaskActorList[Guid]))
            return;

        FVector Loc = TaskDataProvider.TaskActorList[Guid].GetActorLocation();
        UGameTaskComponent_ST TaskComponent = TaskUtil_ST::GetTaskComponent();
        if(TaskComponent != nullptr)
        {
            TaskComponent.PlayerSubmitItem(this, InteractDeviceUtil::GetLocalPlayerState(GetWorld()).GetPlayerUID(), ActorId, BigSpawnerID, Loc);
        }

        //生成器存在问题？可能会修改
        Msg.ItemActorId = SubmitItemIDList[0];

        //InteractDeviceUtil::SendEventTagToTaskStateTree(GameplayTags::Event_StateTree_Task_FinishActorInteraction, this);
        bPlayerGetItem = false;
        InteractDeviceUtil::SetBuoyActorUI(this, false);
        UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this,GameplayTags::Event_StateTree_Item_SubmitItem,Msg);
        OnDeviceEndInteract();
    }

    UFUNCTION(BlueprintOverride)
    void OnStateChanged()
    {
        if(!IsValid(this))
            return;
        
        Super::OnStateChanged();
        switch(GetTaskItemState())
        {
            case ETaskItemState::State1:
            break;
            case ETaskItemState::State2:
            {
                GetSpawnerItemActor();
            }
            break;
            case ETaskItemState::State3:
            {
                TaskNode = nullptr;
            }
            break;
            case ETaskItemState::State4:
            break;
            case ETaskItemState::State5:
            break;
            case ETaskItemState::State6:
            break;
            case ETaskItemState::State7:
            break;
            case ETaskItemState::State8:
            break;
            default:
            break;
        }
    }

    ATaskPickSpawnerItemActor GetSpawnerItemActor()
    {
        if(SpawnerItemActor == nullptr && TaskData_ST != nullptr)
        {
            for(auto tt : TaskData_ST.TargetDatas)
            {
                // StateTree TODO
                if(tt.TargetState == TaskStateTreeType::ETaskTargetState::Active && tt.TargetStateParams[1] == ActorId)
                {
                    TaskNode = tt;
                }
            }

            float32 DisLen;
            FVector Loc = UTaskDataProvider::Get().TaskActorList[GetOuterLevelInstanceOwnerTaskActorGuid()].GetActorLocation();
            AActor ItemActor = TaskUtil_ST::GetNearestLocationActor(Loc,BigSpawnerID,DisLen);
            SpawnerItemActor = Cast<ATaskPickSpawnerItemActor>(ItemActor);
        }
        return SpawnerItemActor;
    }
}
class ADeliveryInteractionNewItem_AS : AInteractDeviceCompatibleBase_AS
{
    TaskStateTreeType::UTaskTarget_ST TaskNode;

    bool bPlayerGetItem = false;
    //是否可交互Server
	UPROPERTY()
    TMap<int64, int32> PlayerItemMap;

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
        if(Neon::IsClientOrStandalone(this))
		{
			return bPlayerGetItem && bTaskActive && TriggerData.bCanTrigger;
		}
		else
		{
			bool bRes = CanPlayerSubmit(InPlayerUID);
			UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AGeneratorDelivery_AS::CanStartInteract PlayerUID:{InPlayerUID}  Res:{bRes}  NetMode:{GetWorld().GetNetMode()}");
			return bRes && bTaskActive && TriggerData.bCanTrigger;
		}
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
        if(InStruct.PlayerUID == InteractDeviceUtil::GetLocalPlayerState(GetWorld()).GetPlayerUID())
        {
            if(ActorId == InStruct.ItemActorId || InStruct.ItemActorId == 0)
            {
				bPlayerGetItem = true;
                if(bTaskActive)
                {
                    InteractDeviceUtil::SetBuoyActorUI(this, true);
                }
				FInteractDeviceData SendData;
				SendData.IntArr.Add(1);
				SendData.IntArr.Add(InStruct.ItemActorId);
				SendData.IntArr.Add(int32(InStruct.PlayerUID >> 32));
				SendData.IntArr.Add(int32(InStruct.PlayerUID));
				InteractDeviceUtil::GetLocalDeviceComponent(GetWorld()).SendInteractDeviceData(this, SendData);
				UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AGeneratorDelivery_AS::OnReciveGetItemTag SendData:{InStruct.ItemActorId}  {InStruct.PlayerUID}  NetMode:{GetWorld().GetNetMode()}");
            }
        }
    }

    UFUNCTION()
    void OnReciveResetTag(FGameplayTag GameTag,TaskStateTreeType::FTaskCollectItemStruct InStruct)
    {//玩家丢弃、死亡导致的道具掉落事件
        if(InStruct.PlayerUID == InteractDeviceUtil::GetLocalPlayerState(GetWorld()).GetPlayerUID())
        {
			if(ActorId == InStruct.ItemActorId || InStruct.ItemActorId == 0)
            {
				bPlayerGetItem = false;
				InteractDeviceUtil::SetBuoyActorUI(this, false);
				FInteractDeviceData SendData;
				SendData.IntArr.Add(0);
				SendData.IntArr.Add(InStruct.ItemActorId);
				SendData.IntArr.Add(int32(InStruct.PlayerUID >> 32));
				SendData.IntArr.Add(int32(InStruct.PlayerUID));
				InteractDeviceUtil::GetLocalDeviceComponent(GetWorld()).SendInteractDeviceData(this, SendData);  
				UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AGeneratorDelivery_AS::OnReciveResetTag SendData:{InStruct.ItemActorId} PlayerUID:{InStruct.PlayerUID} {SendData.IntArr[2]} {SendData.IntArr[3]} NetMode:{GetWorld().GetNetMode()}");
			}
        }
    }

    void ReceiveData(FInteractDeviceData InData) override
	{
		Super::ReceiveData(InData);
		if(Neon::IsClientOrStandalone(this)) return;
		int64 UID01 = int64(InData.IntArr[2]) << 32;
		int64 UID02 = uint32(InData.IntArr[3]);
		int64 InPlayerUID = (UID01 | UID02);
		UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AGeneratorDelivery_AS::ReceiveData{InData.IntArr[0]} PlayerUID:{InPlayerUID} ActorID:{InData.IntArr[1]} {InData.IntArr[2]} {InData.IntArr[3]} NetMode:{GetWorld().GetNetMode()}");
		if(InData.IntArr[0] == 0)
		{
			if(PlayerItemMap.Contains(InPlayerUID))
			{
				PlayerItemMap.Remove(InPlayerUID);
			}
		}
		else
		{
			if(PlayerItemMap.Contains(InPlayerUID))
			{
				PlayerItemMap.Remove(InPlayerUID);
			}
			PlayerItemMap.Add(InPlayerUID, InData.IntArr[1]);
		}
	}
	//[Server]判断是否可以交互  
	bool CanPlayerSubmit(int64 PUID)
	{
		UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AGeneratorDelivery_AS::CanPlayerSubmit PlayerUID:{PUID} ActorID:{ActorId} NetMode:{GetWorld().GetNetMode()}");
		if(PlayerItemMap.Contains(PUID))
		{
			UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AGeneratorDelivery_AS::CanPlayerSubmit[HasUID] PlayerUID:{PUID} Map:{PlayerItemMap[PUID]} ActorID:{ActorId}  NetMode:{GetWorld().GetNetMode()}");
			return true;
		}
		return false;
	}

    UFUNCTION()
    void OnReciveTaskInfoChangeTag(FGameplayTag GameTag,FTaskMessageStruct InStruct)
    {
        // if(!bTaskActive) return;
        // //if(InStruct.ItemActorId != ActorId) return;
        // if(TaskNode == nullptr) return;
        // // StateTree TODO
        // if(TaskNode.TargetStateParams[0] == TaskNode.TargetStateParams[1])
        // {//自行关闭检查
        //     DeactiveDevice();
        // }
    }

    void FinishSubmit()
    {
        if(!InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld())) return;
        //StateTree     发送提交结束
        TaskStateTreeType::FTaskCollectItemStruct Msg;
        Msg.PlayerUID = InteractDeviceUtil::GetLocalPlayerState(GetWorld()).GetPlayerUID();
        // FVector Loc = UTaskDataProvider::Get().TaskActorList[GetOuterLevelInstanceOwnerTaskActorGuid()].GetActorLocation();
        // UGameTaskComponent_ST TaskComponent = TaskUtil_ST::GetTaskComponent();
        // if(TaskComponent != nullptr)
        // {
        //     TaskComponent.PlayerSubmitItem(this, InteractDeviceUtil::GetLocalPlayerState(GetWorld()).GetPlayerUID(), ActorId, BigSpawnerID, Loc);
        // }

        // //生成器存在问题？可能会修改
        // Msg.ItemActorId = SubmitItemIDList[0];

        InteractDeviceUtil::SendEventTagToTaskStateTree(GameplayTags::Event_StateTree_Task_FinishActorInteraction, this);
        bPlayerGetItem = false;
        InteractDeviceUtil::SetBuoyActorUI(this, false);
        UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this,GameplayTags::Event_StateTree_Item_SubmitItem,Msg);
        OnDeviceEndInteract();
    }

    UFUNCTION(BlueprintOverride, meta = (NoSuperCall))
    void OnStateChanged()
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{this.GetName()} ::OnStateChanged-{GetTaskItemState()} Net:{GetWorld().GetNetMode()}");
        Print(f"InteractDevice=={this.GetName()} ::OnStateChanged-{GetTaskItemState()} Net:{GetWorld().GetNetMode()}");
        if(DeviceStateChangeDelegate.IsBound())
        {
            DeviceStateChangeDelegate.Broadcast(this, GetTaskItemState(), ActorId);
        }
        if(GetTaskItemState() == ETaskItemState::State1)
        {
            bTaskActive = false;
            ResetDeviceToState1();
        }
        else if(GetTaskItemState() == ETaskItemState::State2)
        {
            TaskData_ST = UTaskDataProvider::Get().GetTaskData(GetOuterLevelInstanceOwnerTaskActorGuid());
            bTaskActive = true;
            if(bPlayerGetItem)
            {
                InteractDeviceUtil::SetBuoyActorUI(this, true);
            }
        }
        else if(GetTaskItemState() == ETaskItemState::State3)
        {
            bTaskActive = false;
            TaskNode = nullptr;
            InteractDeviceUtil::SetBuoyActorUI(this, false);
        }
    }

    // ATaskPickSpawnerItemActor GetSpawnerItemActor()
    // {
    //     if(SpawnerItemActor == nullptr && TaskData_ST != nullptr)
    //     {
    //         for(auto tt : TaskData_ST.TargetDatas)
    //         {
    //             // StateTree TODO
    //             if(tt.TargetState == TaskStateTreeType::ETaskTargetState::Active && tt.TargetStateParams[1] == ActorId)
    //             {
    //                 TaskNode = tt;
    //             }
    //         }

    //         float32 DisLen;
    //         FVector Loc = UTaskDataProvider::Get().TaskActorList[GetOuterLevelInstanceOwnerTaskActorGuid()].GetActorLocation();
    //         AActor ItemActor = TaskUtil_ST::GetNearestLocationActor(Loc,BigSpawnerID,DisLen);
    //         SpawnerItemActor = Cast<ATaskPickSpawnerItemActor>(ItemActor);
    //     }
    //     return SpawnerItemActor;
    // }
}
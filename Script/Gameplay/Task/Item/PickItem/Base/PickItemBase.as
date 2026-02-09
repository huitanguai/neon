class APickItemBase : ANeonTaskItemActorBase
{

    UPROPERTY(Category = "任务", DisplayName = "拾取按鍵")
	FKey PickKey = EKeys::F;
    UPROPERTY(Category = "任务", DisplayName = "物品挂点骨骼")
	FString SocketName = "Socket_Item";
    UPROPERTY(Category = "任务", DisplayName = "拾取后模型")
    TSoftObjectPtr<UStaticMesh> Mesh;
    UPROPERTY(Category = "任务", DisplayName = "物品模型挂上后偏移|男")
    FTransform MeshRelativeOffsetMale = FTransform(FRotator(90,90,0), FVector(0,-10,0), FVector(0.3,0.3,0.3));
    UPROPERTY(Category = "任务", DisplayName = "物品模型挂上后偏移|女")
    FTransform MeshRelativeOffsetFemale = FTransform(FRotator(90,90,0), FVector(0,20,0), FVector(0.3,0.3,0.3));
    UPROPERTY(Category = "任务", DisplayName = "拾取GA触发标签")
    FGameplayTag PickGATriggerTag;
    UPROPERTY(Category = "任务", DisplayName = "拾取距离(m)")
    float PickDistance = 2.0f;

    UPROPERTY(Replicated,Category = "任务",DisplayName = "提交控制台ID")
    int32 InteractionId = 0;

    private UStaticMeshComponent RolePartItem;
    FGameplayMessageListenerHandle SubmitHandle;


    private TArray<FGameplayMessageListenerHandle> HandleList;


    /** 是否被提交 */
    UPROPERTY(BlueprintReadOnly,Replicated)
    bool bHasGet = false;

    /** 被谁拾取 */
    UPROPERTY(BlueprintReadOnly,Replicated)
    int64 OwnerPlayer;

    bool bIsInClient;
    UStaticMeshComponent BoxMesh;


    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        BoxMesh = GetComponentByClass(UStaticMeshComponent);
        this.SetReplicates(true);
        bIsInClient = Neon::IsClientOrStandalone(this);
        if(bIsInClient)
        {
            UpdateBuoyShow();
        }
        ULocationActorSubsystem LocationActorSubsystem = ULocationActorSubsystem::Get();
        if(LocationActorSubsystem != nullptr)
        {
            LocationActorSubsystem.ReregisterLocationActor(this.ActorId,this);
        }

    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {

    }

    void RemoveEvent()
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
        //TaskUtil::UnBindKey(this,n"KeyboardPress");

    }

	UFUNCTION(BlueprintOverride)
	void OnStateChanged()
	{
        if(!IsValid(this))
            return;

        ETaskItemState CurState = GetTaskItemState();
		Log(f"APickItemBase::OnStateChanged CurState:{CurState} bIsInClient:{bIsInClient}");
        RemoveEvent();
		switch(CurState)
		{
			case ETaskItemState::State1:// 初始化
                if(IsValid(BoxMesh))
                    BoxMesh.SetHiddenInGame(true);
				break;
			case ETaskItemState::State2:// 任務初始化
                OwnerPlayer = 0;
                bHasGet = false;
                if(IsValid(BoxMesh))
                    BoxMesh.SetHiddenInGame(false);
                if(bIsInClient)
                {
                    FPickItemEventData PickItemEventData;
                    PickItemEventData.ActorId = this.ActorId;
                    PickItemEventData.Key = PickKey;
                    PickItemEventData.PickDistance = PickDistance;
                    PickItemEventData.InteractionId = InteractionId;
                    PickItemEventData.PickGATriggerTag = PickGATriggerTag;
                    PickItemEventData.TaskItemType = ETaskItemType::PickItem;
                    UPickItemMgr::Get().AddPickUpEvent(this.GetOuterLevelInstanceOwnerTaskActorGuid(),PickItemEventData);
                    UpdateBuoyShow();
                }
				break;
            case ETaskItemState::State3:// 被拾取
                bHasGet = false;
                if(IsValid(BoxMesh))
                    BoxMesh.SetHiddenInGame(true);
				break;
            case ETaskItemState::State4:// 已提交
				bHasGet = true;
                if(IsValid(BoxMesh))
                    BoxMesh.SetHiddenInGame(true);
				break;
            case ETaskItemState::State5:// 任务结束
                if(IsValid(BoxMesh))
                    BoxMesh.SetHiddenInGame(true);
                if(bIsInClient)
                {
                    UPickItemMgr::Get().RemovePickUpEvent(this.GetOuterLevelInstanceOwnerTaskActorGuid());
                    SetBuoyShow(false);
                }
				break;
			default :
                if(IsValid(BoxMesh))
                    BoxMesh.SetHiddenInGame(true);
				break;
		}
	}


    /** 设置物品为拾取/提交（服务端调用） */
    void SetPickItemPick(bool bM_HasGet,int64 M_PlayerUID)
    {
        Log(f"SetPickItemPick{bM_HasGet},{M_PlayerUID}");
        if(bM_HasGet)
        {
            OwnerPlayer = M_PlayerUID;
            bHasGet = true;
            SetTaskItemState(ETaskItemState::State4);
            
        }else
        {
            OwnerPlayer = M_PlayerUID;
            if(M_PlayerUID != 0)
            {
                SetTaskItemState(ETaskItemState::State3);
            }else
            {
                SetTaskItemState(ETaskItemState::State2);
            }
        }

    }

    void UpdateBuoyShow()
    {
        if(!IsValid(this))
            return;
        
        SetBuoyShow(false);
        ETaskItemState CurState = GetTaskItemState();
        if(CurState == ETaskItemState::State2)
        {
            TArray<AActor> AllActorList = TaskUtil_ST::GetNearLocationActorList(this.GetActorLocation(),this.ActorId,UPickItemMgr::Get().ActorDistance);
            APickItemBase HasItem = UPickItemMgr::Get().HasPickItem(AllActorList);
            if(HasItem == nullptr)
            {
                if(OwnerPlayer == 0 && !bHasGet)
                {
                    SetBuoyShow(true);
                }
            }
        }
    }

    void SetBuoyShow(bool bValue)
    {
        FString ActorName = Neon::GetActorName(this);
        if(bValue)
        {
            TaskUtil::AddBuoyActor(ActorName,this);
        }else
        {
            TaskUtil::RemoveBuoyActor(ActorName);
        }
    }

    UFUNCTION(NetMulticast)
    void RpcSetLocation_NetMulticast(FVector MyLocation)
    {
        this.SetActorLocation(MyLocation);
    }

    /** 提交/拾取/丢弃 后处理 */
    UFUNCTION(NetMulticast)
    void RpcShowPickItemDetail_NetMulticast(int64 M_PlayerUID,int32 M_ActorId,int64 M_InstanceId,bool bPick, bool bM_HasGet)
    {
        Log(f"[PickMesh] RpcShowPickItemDetail_NetMulticast{M_PlayerUID},{M_ActorId},{M_InstanceId},{bPick},{bM_HasGet},{this.InteractionId}");
        if(bIsInClient)
        {
            //if(M_InstanceId == this.GetActorLocationInstanceId())
            //{
                if(bM_HasGet)   //被提交   
                {
                    UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[PickMesh] 1.1 RpcShowPickItemDetail_NetMulticast Submit");
                    if(TaskUtil::GetMyPlayerUID() == M_PlayerUID)
                    {
                        //移除拾取网格
                        if(IsValid(RolePartItem))
                        {
                            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[PickMesh] 1.2 RpcShowPickItemDetail_NetMulticast Destroy RolePartItem");
                            RolePartItem.DestroyComponent(RolePartItem);
                            RolePartItem = nullptr;
                        }
                        else
                        {
                            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"[PickMesh] 1.2 RpcShowPickItemDetail_NetMulticast RolePartItem Is Null");
                        }

                        //广播重置事件，解除监听提交事件
                        TaskStateTreeType::FTaskCollectItemStruct TaskCollectItem;
                        TaskCollectItem.ItemActorId = InteractionId;
                        TaskCollectItem.PlayerUID = TaskUtil::GetMyPlayerUID();
                        UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this,GameplayTags::Event_StateTree_Item_ResetItemDevice,TaskCollectItem);
                        UGameplayMessageSubsystem::Get().UnregisterListener(SubmitHandle);
                        
                        //更新浮标
                        TArray<AActor> AllActorList = TaskUtil_ST::GetNearLocationActorList(this.GetActorLocation(),this.ActorId,UPickItemMgr::Get().ActorDistance);
                        for(auto ItemValue : AllActorList)
                        {
                            APickItemBase Item = Cast<APickItemBase>(ItemValue);
                            if(Item.OwnerPlayer == 0 && !Item.bHasGet)
                            {
                                Item.SetBuoyShow(true);
                            }
                        }
                    }
                    else
                    {
                        UE_LOG(n"LogNeonInteract", ELogVerbosity::Warning, f"[PickMesh] 1.2 RpcShowPickItemDetail_NetMulticast No Local Player");
                    }
                }else
                {
                    if(bPick)   //被拾取
                    {
                        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[PickMesh] 2.1 RpcShowPickItemDetail_NetMulticast Pick");
                        if(TaskUtil::GetMyPlayerUID() == M_PlayerUID)
                        {
                            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[PickMesh] 2.2 RpcShowPickItemDetail_NetMulticast Attach RolePartItem");
                            //设置拾取网格
                            ACharacter Character = Gameplay::GetPlayerCharacter(0);
                            RolePartItem = IsValid(Character) ? Neon::SetTaskBagComponent(Character, SocketName, Mesh.ToSoftObjectPath().ToString()) : nullptr;
                            if(IsValid(RolePartItem))
                            {
                                RolePartItem.SetCollisionEnabled(ECollisionEnabled::NoCollision);
                                if(BagUtil::GetSexIsMale())
                                {
                                    RolePartItem.SetRelativeTransform(MeshRelativeOffsetMale);
                                } 
                                else
                                {
                                    RolePartItem.SetRelativeTransform(MeshRelativeOffsetFemale);
                                }
                                    
                            }

                            //更新浮标
                            TArray<AActor> AllActorList = TaskUtil_ST::GetNearLocationActorList(this.GetActorLocation(),this.ActorId,UPickItemMgr::Get().ActorDistance);
                            for(auto ItemValue : AllActorList)
                            {
                                APickItemBase Item = Cast<APickItemBase>(ItemValue);
                                Item.SetBuoyShow(false);
                            }

                            //广播被拾取事件，监听提交事件
                            TaskStateTreeType::FTaskCollectItemStruct TaskCollectItem;
                            TaskCollectItem.ItemActorId = InteractionId;
                            TaskCollectItem.PlayerUID = TaskUtil::GetMyPlayerUID();
                            FGuid ContextActorId = GetOuterLevelInstanceOwnerTaskActorGuid();
                            if (UTaskDataProvider::Get().TaskActorList.Contains(ContextActorId))
                            {
                                AScriptStateTreeStartActor ContentActor = UTaskDataProvider::Get().TaskActorList[ContextActorId];
                                UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(ContentActor,GameplayTags::Event_StateTree_Item_GetItem,TaskCollectItem);
                                SubmitHandle = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(ContentActor,GameplayTags::Event_StateTree_Item_SubmitItem,this,n"SubmitItem",TaskStateTreeType::FTaskCollectItemStruct());
                            }

                        }else
                        {
                            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[PickMesh] 2.2 RpcShowPickItemDetail_NetMulticast Other");
                            SetBuoyShow(false);
                        }
                        
                    }else //丢弃
                    {
                        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[PickMesh] 3.1 RpcShowPickItemDetail_NetMulticast GiveUp");
                        if(TaskUtil::GetMyPlayerUID() == M_PlayerUID)
                        {
                            //更新浮标
                            TArray<AActor> AllActorList = TaskUtil_ST::GetNearLocationActorList(this.GetActorLocation(),this.ActorId,UPickItemMgr::Get().ActorDistance);
                            for(auto ItemValue : AllActorList)
                            {
                                APickItemBase Item = Cast<APickItemBase>(ItemValue);
                                if(Item.OwnerPlayer == 0 && !Item.bHasGet)
                                {
                                    Item.SetBuoyShow(true);
                                }
                            }
                            SetBuoyShow(true);

                            //移除拾取网格
                            if(IsValid(RolePartItem))
                            {
                                RolePartItem.DestroyComponent(RolePartItem);
                                RolePartItem = nullptr;
                            }

                            //广播重置事件，移除监听提交事件
                            TaskStateTreeType::FTaskCollectItemStruct TaskCollectItem;
                            TaskCollectItem.ItemActorId = InteractionId;
                            TaskCollectItem.PlayerUID = TaskUtil::GetMyPlayerUID();
                            FGuid ContextActorId = GetOuterLevelInstanceOwnerTaskActorGuid();
                            if (UTaskDataProvider::Get().TaskActorList.Contains(ContextActorId))
                            {
                                AScriptStateTreeStartActor ContentActor = UTaskDataProvider::Get().TaskActorList[ContextActorId];
                                UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(ContentActor,GameplayTags::Event_StateTree_Item_ResetItemDevice,TaskCollectItem);
                                UGameplayMessageSubsystem::Get().UnregisterListener(SubmitHandle);
                            }
                        }else
                        {
                            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[PickMesh] 3.2 RpcShowPickItemDetail_NetMulticast Not Local Player");
                            OwnerPlayer = 0;
                            UpdateBuoyShow();
                        }
                    }
                }
            //}
           
        }
    }

    /** 拾取玩家客户端本地提交回调 */
    UFUNCTION()
    void SubmitItem(FGameplayTag GameTag, TaskStateTreeType::FTaskCollectItemStruct Msg)
    {
        if(Msg.PlayerUID == TaskUtil::GetMyPlayerUID() && this.OwnerPlayer == Msg.PlayerUID && !this.bHasGet)
        {
            UTaskItemComponent TaskItemComponent = TaskUtil_ST::Client_GetTaskItemComponent();
            ACharacter Character = Gameplay::GetPlayerCharacter(0);
            if(TaskItemComponent != nullptr && Character != nullptr)
            {
                int64 InstanceId = this.GetActorLocationInstanceId();
                TaskItemComponent.SendSubmitPickItem_Server(TaskUtil::GetMyPlayerUID(),this);
                this.bHasGet = true;
            }
           
        }
    }
}
class APickMontageItemBase : ANeonTaskItemActorBase
{
    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent SceneRoot;
    UPROPERTY(DefaultComponent, Attach = SceneRoot)
    UStaticMeshComponent ShowMesh;

    UPROPERTY(Category = "任务", DisplayName = "拾取按鍵")
	FKey PickKey = EKeys::F;
    UPROPERTY(Category = "任务", DisplayName = "物件配置表")
    UTaskItemDefinition TaskItemDefinition;
    // UPROPERTY(Category = "任务", DisplayName = "物品挂点手部")
	// FString HandSocketName = "Socket_Item";
    // UPROPERTY(Category = "任务", DisplayName = "手部GameplayCue")
    // FGameplayTag GameplayCueHand;
    // UPROPERTY(Category = "任务", DisplayName = "物品挂点持有")
	// FString HoldSocketName = "Socket_Item";
    // UPROPERTY(Category = "任务", DisplayName = "挂载点GameplayCue")
    // FGameplayTag GameplayCueSocket;
    // UPROPERTY(Category = "任务", DisplayName = "提交GameplayCue")
    // FGameplayTag GameplayCueSubmit;
    // UPROPERTY(Category = "任务", DisplayName = "拾取后模型")
    // TSoftObjectPtr<UStaticMesh> Mesh;
    // UPROPERTY(Category = "任务", DisplayName = "物品模型挂上后偏移|男")
    // FTransform MeshRelativeOffsetMale = FTransform(FRotator(90,90,0), FVector(0,-10,0), FVector(0.3,0.3,0.3));
    // UPROPERTY(Category = "任务", DisplayName = "物品模型挂上后偏移|女")
    // FTransform MeshRelativeOffsetFemale = FTransform(FRotator(90,90,0), FVector(0,20,0), FVector(0.3,0.3,0.3));
    // UPROPERTY(Category = "任务", DisplayName = "拾取GA触发标签")
    // FGameplayTag PickGATriggerTag;
    UPROPERTY(Category = "任务", DisplayName = "拾取距离(m)")
    float PickDistance = 2.0f;

    UPROPERTY(Replicated,Category = "任务",DisplayName = "提交控制台ID")
    int32 InteractionId = 0;


    private TArray<FGameplayMessageListenerHandle> HandleList;
    

    /** 是否被提交 */  //TODO: 待修改
    UPROPERTY(BlueprintReadOnly,Replicated)
    bool bHasGet = false;
    UPROPERTY(BlueprintReadOnly,Replicated)
    bool bHasPick = false;
    UPROPERTY(BlueprintReadOnly,Replicated)
    bool bTaskFinish = false;

    /** 被谁拾取 */
    UPROPERTY(BlueprintReadOnly,Replicated)
    int64 OwnerPlayer;

    bool bIsInClient;

    UFUNCTION(BlueprintOverride)
    void ConstructionScript()
    {
        if(IsValid(TaskItemDefinition))
        {
            if(IsValid(TaskItemDefinition.ItemMesh))
            ShowMesh.SetStaticMesh(TaskItemDefinition.ItemMesh);
            ShowMesh.SetRelativeLocation(TaskItemDefinition.ItemMeahOffset);
            ShowMesh.SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
    }

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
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
                ShowMesh.SetHiddenInGame(true);
				break;
			case ETaskItemState::State2:// 任務初始化
                OwnerPlayer = 0;
                bHasGet = false;
                bHasPick = false;
                ShowMesh.SetHiddenInGame(false);
                if(bIsInClient)
                {
                    if(bTaskFinish)
                    {
                        UPickMontageItemMgr::Get().RemovePickUpEvent(this.GetOuterLevelInstanceOwnerTaskActorGuid());
                        SetBuoyShow(false);
                    }
                    else
                   {
                        FPickMontageItemEventData PickItemEventData;
                        PickItemEventData.ActorId = this.ActorId;
                        PickItemEventData.Key = PickKey;
                        PickItemEventData.PickDistance = PickDistance;
                        PickItemEventData.InteractionId = InteractionId;
                        PickItemEventData.PickGATriggerTag = TaskItemDefinition.PickGATag;
                        PickItemEventData.DropGATriggerTag = TaskItemDefinition.DropGATag;
                        PickItemEventData.TaskItemType = ETaskItemType::PickItem;
                        UPickMontageItemMgr::Get().AddPickUpEvent(this.GetOuterLevelInstanceOwnerTaskActorGuid(),PickItemEventData);
                        UpdateBuoyShow();
                   } 
                }

				break;
            case ETaskItemState::State3:// 被拾取
                bHasGet = false;
                bHasPick = true;
                ShowMesh.SetHiddenInGame(true);
                if(bIsInClient)
                {
                    UpdateBuoyShow();
                }
				break;
            case ETaskItemState::State4:// 已提交
				bHasGet = true;
                bHasPick = false;
                ShowMesh.SetHiddenInGame(true);
				break;
            case ETaskItemState::State5:// 任务结束
                ShowMesh.SetHiddenInGame(true);
                OnPlayerPutDownItem();
                bTaskFinish = true;
                if(bIsInClient)
                {
                    UPickMontageItemMgr::Get().RemovePickUpEvent(this.GetOuterLevelInstanceOwnerTaskActorGuid());
                    SetBuoyShow(false);
                }
				break;
			default :
                ShowMesh.SetHiddenInGame(false);
				break;
		}
	}

    // UFUNCTION(BlueprintOverride)
    // void Tick(float DeltaSeconds)
    // {
    //     System::DrawDebugSphere(GetActorLocation(),  10, 12, FLinearColor::Blue);
    // }


    /** 设置物品为拾取/提交（服务端调用） */
    UFUNCTION(BlueprintCallable)
    void SetPickItemPick(bool bM_HasGet,int64 M_PlayerUID)
    {
        Log(f"SetPickItemPick{bM_HasGet},{M_PlayerUID}");
        if(bM_HasGet)
        {
            OwnerPlayer = M_PlayerUID;
            bHasGet = true;
            bHasPick = false;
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

    //Server调用
    void OnDropSetLocation(FVector NewLocation, FRotator NewRotator)
    {
        SetActorLocation(NewLocation);
        SetActorRotation(NewRotator);
        Multi_OnDropSetLocation(NewLocation, NewRotator);
    }

    UFUNCTION(NetMulticast)
    void Multi_OnDropSetLocation(FVector NewLocation, FRotator NewRotator)
    {
        SetActorLocation(NewLocation);
        SetActorRotation(NewRotator);
    }

    void UpdateBuoyShow()
    {
        if(!IsValid(this))
            return;
        
        SetBuoyShow(false);
        ETaskItemState CurState = GetTaskItemState();
        if(CurState == ETaskItemState::State2)
        {
            TArray<AActor> AllActorList = TaskUtil_ST::GetNearLocationActorList(this.GetActorLocation(),this.ActorId,UPickMontageItemMgr::Get().ActorDistance);
            APickMontageItemBase HasItem = UPickMontageItemMgr::Get().HasPickItem(AllActorList);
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

    UFUNCTION(BlueprintCallable)
    void OnPlayerPickUpItem()
    {
        //广播被拾取事件，监听提交事件
        TaskStateTreeType::FTaskCollectItemStruct TaskCollectItem;
        TaskCollectItem.ItemActorId = InteractionId;
        TaskCollectItem.PlayerUID = TaskUtil::GetMyPlayerUID();
        FGuid ContextActorId = GetOuterLevelInstanceOwnerTaskActorGuid();
        if (UTaskDataProvider::Get().TaskActorList.Contains(ContextActorId))
        {
            AScriptStateTreeStartActor ContentActor = UTaskDataProvider::Get().TaskActorList[ContextActorId];
            UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(ContentActor,GameplayTags::Event_StateTree_Item_GetItem,TaskCollectItem);
        }
    }

    UFUNCTION(BlueprintCallable)
    void OnPlayerPutDownItem()
    {
        if(!Neon::IsClientOrStandalone(this)) return;
        //广播被拾取事件，监听提交事件
        TaskStateTreeType::FTaskCollectItemStruct TaskCollectItem;
        TaskCollectItem.ItemActorId = InteractionId;
        TaskCollectItem.PlayerUID = TaskUtil::GetMyPlayerUID();
        FGuid ContextActorId = GetOuterLevelInstanceOwnerTaskActorGuid();
        if (UTaskDataProvider::Get().TaskActorList.Contains(ContextActorId))
        {
            AScriptStateTreeStartActor ContentActor = UTaskDataProvider::Get().TaskActorList[ContextActorId];
            UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(ContentActor,GameplayTags::Event_StateTree_Item_ResetItemDevice,TaskCollectItem);
        }
    }
}
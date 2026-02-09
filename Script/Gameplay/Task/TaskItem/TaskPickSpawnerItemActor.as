//可拾取大型生成器
UCLASS()
class ATaskPickSpawnerItemActor : AScriptNeonTaskBigSpawnerItemActor
{
    UPROPERTY(Category = "任务|大生成器", DisplayName = "拾取按鍵")
	FKey PickKey = EKeys::F;

    UPROPERTY(Category = "任务|大生成器", DisplayName = "拾取后模型")
    TSoftObjectPtr<UStaticMesh> Mesh;

    UPROPERTY(Category = "任务|大生成器", DisplayName = "角色孔位")
    FString SlotName = "spine_05";

    UPROPERTY(Category = "任务", DisplayName = "物品模型挂上后偏移|男")
    FTransform MeshRelativeOffsetMale = FTransform(FRotator(90,90,0), FVector(0,-10,0), FVector(0.3,0.3,0.3));
    UPROPERTY(Category = "任务", DisplayName = "物品模型挂上后偏移|女")
    FTransform MeshRelativeOffsetFemale = FTransform(FRotator(90,90,0), FVector(0,20,0), FVector(0.3,0.3,0.3));

    UStaticMeshComponent AwardBag;
    TArray<AActor> BuoyActorList;

    UPROPERTY(Replicated,DisplayName = "提交控制台ID")
    int32 InteractionId = 0;

    TArray<FGameplayMessageListenerHandle> HandleList;

    int32 NextShowBuoy = 0;

    UFUNCTION(BlueprintOverride)
    void OnStateChanged()
    {
        Super::OnStateChanged();
        bool bIsNetModeClient = Neon::ActorIsNetModeClient(this);
        if(!bIsNetModeClient)
        {
            ETaskItemState CurState = GetTaskItemState();
            if(CurState == ETaskItemState::State2)
            {
                ServerAddEvent();
            }else if(CurState == ETaskItemState::State3)
            {
                ServerRemoveEvent();
            }
        }
    }

    void ServerAddEvent()
    {
        ClientAddEvent(InteractionId);
        HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Player_OnDeathStarted,this,n"OnDeathStarted",FLyraVerbMessage()));
    }

    void ServerRemoveEvent()
    {
        ClientRemoveEvent();
    }

    UFUNCTION(NetMulticast)
    void ClientAddEvent(int32 M_InteractionId)
    {
        bool bIsInClient = Neon::IsClientOrStandalone(this);
        if(bIsInClient)
        {
            TaskUtil::BindKey(this,n"KeyboardPress");
            FGuid M_ContextActorId = GetOuterLevelInstanceOwnerTaskActorGuid();
            if (UTaskDataProvider::Get().TaskActorList.Contains(M_ContextActorId))
            {
                AScriptStateTreeStartActor ContentActor = UTaskDataProvider::Get().TaskActorList[M_ContextActorId];
                HandleList.Add(UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this,GameplayTags::Event_StateTree_Item_SubmitItem,this,n"SubmitItem",TaskStateTreeType::FTaskCollectItemStruct()));
            }
            HandleList.Add(UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this,GameplayTags::Event_StateTree_Item_BuoyUpdate,this,n"BuoyUpdate",FTaskMessageStruct()));
            
            NextShowBuoy = 5;
        }


    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if(NextShowBuoy > 0)
        {
            CheckInteractionItem();
            NextShowBuoy = NextShowBuoy - 1;
        }
    }

    UFUNCTION(NetMulticast)
    void ClientRemoveEvent()
    {
        bool bIsInClient = Neon::IsClientOrStandalone(this);
        if(bIsInClient)
        {
            TaskUtil::UnBindKey(this,n"KeyboardPress");

            UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
            if(IsValid(GPMSubSystem))
            {
                for(auto KeyValue : HandleList)
                {
                    UGameplayMessageSubsystem::Get().UnregisterListener(KeyValue);
                }
            }
            HandleList.Empty();

            for(auto KeyValue : BuoyActorList)
            {
                FString ActorName = Neon::GetActorName(KeyValue);
                TaskUtil::RemoveBuoyActor(ActorName);
            }
            BuoyActorList.Empty();
            NextShowBuoy = 0;
        }
    }


    UFUNCTION()
    void KeyboardPress(FKey InKey, EInputEvent InInputEvent)
    {
        ACharacter Character = Gameplay::GetPlayerCharacter(0);
        if(Character == nullptr)
        {
            return;
        }
        
        if(InKey == PickKey && InInputEvent == EInputEvent::IE_Pressed)
        {
            ACollectItem_ST  MyCollectItem = HasCollectItem();
            if(MyCollectItem == nullptr)
            {
                UGameTaskComponent_ST TaskComponent = TaskUtil_ST::GetTaskComponent();
                if(TaskComponent != nullptr)
                {
                    TaskComponent.SendCollectItem_Server(TaskUtil::GetMyPlayerUID(),Character.GetActorLocation(),this.ActorId);
                }
            }
            
        }
    }

     // 服务端
    void SendCollectItem_Server(int64 M_PlayerUID,FVector CharacterLoc)
    {
        ACollectItem_ST  MyCollectItem = HasCollectItem();
        if(MyCollectItem != nullptr)
        {
            return;
        }
        ACollectItem_ST CanGetItem;
        float MinLen = 4;
        TArray<ANeonTaskItemActorBase> ItemActorList =  GetAllTaskItemActorSafe();
        for(auto KeyVaue : ItemActorList)
        {
            ACollectItem_ST Item = Cast<ACollectItem_ST>(KeyVaue);
            if(Item.OwnerPlayer == 0 && !Item.bHasGet)
            {
                FVector ItemLoc = Item.GetActorLocation();
                float Dis = CharacterLoc.Distance(ItemLoc) / 100.f;
                if(Dis <= 3 && Dis< MinLen)
                {
                    CanGetItem = Item;
                    MinLen = Dis;
                }
            }
        }
        if(CanGetItem != nullptr)
        {
            CanGetItem.SetCollectItemPick(false,M_PlayerUID);
            RpcShowCollectDetail_NetMulticast(true,M_PlayerUID,false);
        }

    }


    ACollectItem_ST HasCollectItem()
    {
        ACollectItem_ST BackData = nullptr;
        TArray<ANeonTaskItemActorBase> ItemActorList =  GetAllTaskItemActorSafe();
        for(auto KeyVaue : ItemActorList)
        {
            ACollectItem_ST Item = Cast<ACollectItem_ST>(KeyVaue);
            if(Item.OwnerPlayer == TaskUtil::GetMyPlayerUID() && !Item.bHasGet)
            {
                BackData = Item;
                break;
            }
        }
        return BackData;
    }

    UFUNCTION(NetMulticast)
    void RpcShowCollectDetail_NetMulticast(bool bPick,int64 M_PlayerUID,bool bM_HasGet)
    {
        bool bIsInClient = Neon::IsClientOrStandalone(this);
        if(bIsInClient)
        {
            ShowCollectDetail(bPick,M_PlayerUID,bM_HasGet);
        }
    }

    // client
    void ShowCollectDetail(bool bPick,int64 M_PlayerUID,bool bM_HasGet)
    {
        if(TaskUtil::GetMyPlayerUID() == M_PlayerUID)
        {
            if(bPick)
            {
                if(AwardBag == nullptr)
                {
                    ACharacter Character = Gameplay::GetPlayerCharacter(0);
                    if(Character != nullptr && !Mesh.IsNull())
                    {
                        
                        AwardBag = Neon::SetTaskBagComponent(Character,SlotName,Mesh.ToSoftObjectPath().ToString());//"/Game/Temp/HD2Resource/HELLDIVERS_2/PROPS/SUPER_EARTH/SAND_BOX_01/SM_SAND_BOX_01.SM_SAND_BOX_01"
                        if(AwardBag != nullptr)
                        {
                            //FRotator NewRotation = FRotator(90,90,0);
                            AwardBag.SetCollisionEnabled(ECollisionEnabled::NoCollision);
                            if(BagUtil::GetSexIsMale())
                            {
                                AwardBag.SetRelativeTransform(MeshRelativeOffsetMale);
                            } 
                            else
                            {
                                AwardBag.SetRelativeTransform(MeshRelativeOffsetFemale);
                            }
                        }
                    }
                }
            }else
            {
                if(AwardBag != nullptr)
                {
                    AwardBag.DestroyComponent(AwardBag);
                    AwardBag = nullptr;
                }
            }
            //CheckInteractionItem();
            NextShowBuoy = 2;
        }
    }

    // client
    void CheckInteractionItem()
    {
        for(auto KeyValue : BuoyActorList)
        {
            FString ActorName = Neon::GetActorName(KeyValue);
            TaskUtil::RemoveBuoyActor(ActorName);
        }
        BuoyActorList.Empty();

        ACollectItem_ST  MyCollectItem = HasCollectItem();
        if(MyCollectItem != nullptr)
        {
            TaskStateTreeType::FTaskCollectItemStruct TaskCollectItem;
            int32 CurActorId = ULocationActorSubsystem::Get().GetActorLocationId(MyCollectItem);
            TaskCollectItem.ItemActorId = CurActorId;
            TaskCollectItem.PlayerUID = TaskUtil::GetMyPlayerUID();
            FGuid ContextActorId = GetOuterLevelInstanceOwnerTaskActorGuid();
            if (UTaskDataProvider::Get().TaskActorList.Contains(ContextActorId))
            {
                AScriptStateTreeStartActor ContentActor = UTaskDataProvider::Get().TaskActorList[ContextActorId];
                UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(ContentActor,GameplayTags::Event_StateTree_Item_GetItem,TaskCollectItem);
            }
        }else
        {
            TArray<ANeonTaskItemActorBase> ItemActorList =  GetAllTaskItemActorSafe();
            for(auto KeyVaue : ItemActorList)
            {
                ACollectItem_ST Item = Cast<ACollectItem_ST>(KeyVaue);
                if((Item.OwnerPlayer == 0)&& !Item.bHasGet)
                {
                    FString ActorName = Neon::GetActorName(KeyVaue);
                    TaskUtil::AddBuoyActor(ActorName,KeyVaue);
                    BuoyActorList.Add(KeyVaue);
                }
            }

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


    UFUNCTION()
    void SubmitItem(FGameplayTag GameTag, TaskStateTreeType::FTaskCollectItemStruct Msg)
    {
        if(Msg.PlayerUID == TaskUtil::GetMyPlayerUID())// && Msg.ItemActorId == InteractionId
        {
            UGameTaskComponent_ST TaskComponent = TaskUtil_ST::GetTaskComponent();
            ACharacter Character = Gameplay::GetPlayerCharacter(0);
            if(TaskComponent != nullptr && Character != nullptr)
            {
                TaskComponent.SendSubmitItem_Server(TaskUtil::GetMyPlayerUID(),Character.GetActorLocation(),this.ActorId);
            }
           
        }
    }

    // 服务端
    void SendSubmitItem_Server(int64 M_PlayerUID)
    {
        TArray<ANeonTaskItemActorBase> ItemActorList =  GetAllTaskItemActorSafe();
        for(auto KeyVaue : ItemActorList)
        {
            ACollectItem_ST Item = Cast<ACollectItem_ST>(KeyVaue);
            if(Item.OwnerPlayer == M_PlayerUID && !Item.bHasGet)
            {
                Item.SetCollectItemPick(true,M_PlayerUID);
            }
        }
        RpcSubmitItem_NetMulticast(M_PlayerUID);
    }

    UFUNCTION(NetMulticast)
    void RpcSubmitItem_NetMulticast(int64 M_PlayerUID)
    {
        bool bIsInClient = Neon::IsClientOrStandalone(this);
        if(bIsInClient)
        {
            if(TaskUtil::GetMyPlayerUID() == M_PlayerUID)
            {
                //CheckInteractionItem();
                NextShowBuoy = 1;
                ShowCollectDetail(false,M_PlayerUID,true);
            }
        }
    }

    UFUNCTION()
    void BuoyUpdate(FGameplayTag GameTag, FTaskMessageStruct Msg)
    {
       CheckInteractionItem();
    }

    UFUNCTION()
    void OnDeathStarted(FGameplayTag GameTag,FLyraVerbMessage Message)
    {
        ALyraCharacter Character = Cast<ALyraCharacter>(Message.Instigator);
        if(Character != nullptr)
        {
            ALyraPlayerState PlayerState = Character.GetLyraPlayerState();
            if(PlayerState != nullptr)
            {
                int64 PlayerUID = PlayerState.GetPlayerUID();
                TArray<ANeonTaskItemActorBase> ItemActorList =  GetAllTaskItemActorSafe();
                for(auto KeyVaue : ItemActorList)
                {
                    ACollectItem_ST Item = Cast<ACollectItem_ST>(KeyVaue);
                    if(Item.OwnerPlayer == PlayerUID && !Item.bHasGet)
                    {
                        Item.SetCollectItemPick(false,0);

                        FVector MyLocation = Character.GetActorLocation();
                        FHitResult HitResult = FHitResult();
                        ACharacter MyCharacter = Gameplay::GetPlayerCharacter(0);
                        bool bHit = Neon::TraceLine(GetWorld(),HitResult,MyLocation,FVector(MyLocation.X,MyLocation.Y,MyLocation.Z-1000),ECollisionChannel::ECC_Visibility,MyCharacter);
                        if(bHit)
                        {
                            MyLocation =  HitResult.ImpactPoint;
                        }else
                        {
                            MyLocation = FVector(MyLocation.X,MyLocation.Y,MyLocation.Z-104);
                        }
                        Item.SetActorLocation(MyLocation);

                        RpcShowCollectDetail_NetMulticast(false,PlayerUID,false);
                    }
                }
                
            }
        }
        
    }
    

}
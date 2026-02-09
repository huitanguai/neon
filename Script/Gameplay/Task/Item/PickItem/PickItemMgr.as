class UPickItemMgr : UScriptWorldSubsystem
{
    TMap<FGuid,FPickItemEventData> EventMap;

    float ActorDistance = 120;
    FGameplayMessageListenerHandle DeathHandle;

    int64 LastPressKeyTime = 0;


    UFUNCTION(BlueprintOverride)
    void Initialize()
    {
        
    }

    UFUNCTION(BlueprintOverride)
    void Deinitialize()
    {
        
    }

    void AddPickUpEvent(FGuid GuidId,FPickItemEventData Data)
    {
        if(!EventMap.Contains(GuidId))
        {
            EventMap.Add(GuidId,Data);

            if(EventMap.Num() == 1)
            {
                TaskUtil::BindKey(this,n"KeyboardPress");
                DeathHandle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Player_OnDeathStarted,this,n"OnDeathStarted",FLyraVerbMessage());
            }
        }else
        {
            EventMap[GuidId] = Data;
        }
        
    }

    void RemovePickUpEvent(FGuid GuidId)
    {
        if(EventMap.Contains(GuidId))
        {
            EventMap.Remove(GuidId);
        }
        if(EventMap.IsEmpty())
        {
            TaskUtil::UnBindKey(this,n"KeyboardPress");
            UGameplayMessageSubsystem::Get().UnregisterListener(DeathHandle);

        }
    }

    UFUNCTION()
    void KeyboardPress(FKey InKey, EInputEvent InInputEvent)
    {
        ACharacter Character = Gameplay::GetPlayerCharacter(0);
        if(!IsValid(Character) || !IsValid(this))
        {
            return;
        }
        FVector CharacterLoc = Character.GetActorLocation();
        bool bIsItemKey = false;

        if(LastPressKeyTime + 1000 > TaskUtil::GetServerMillTime())
        {
            Log(f"too quick{LastPressKeyTime}");
            return;
        }
        
        for(auto KeyValue : EventMap)
        {
            FPickItemEventData& PickItemEventData = KeyValue.GetValue();
            if(InKey == PickItemEventData.Key && InInputEvent == EInputEvent::IE_Pressed)
            {
                bIsItemKey = true;
                TArray<AActor> AllActorList = TaskUtil_ST::GetNearLocationActorList(CharacterLoc,PickItemEventData.ActorId,ActorDistance);
                APickItemBase HasItem = HasPickItem(AllActorList);
                if(HasItem == nullptr)  //拾取
                {
                    //找最近的
                    TArray<AActor> ActorList = TaskUtil_ST::GetNearLocationActorList(CharacterLoc,PickItemEventData.ActorId,PickItemEventData.PickDistance);
                    APickItemBase CurPickItem;
                    for(auto ItemValue : ActorList)
                    {
                        APickItemBase Item = Cast<APickItemBase>(ItemValue);
                        if(Item != nullptr && Item.OwnerPlayer == 0 && !Item.bHasGet)
                        {
                            if(CurPickItem == nullptr)
                            {
                                CurPickItem = Item;
                            }else
                            {
                                FVector ItemFVector = Item.GetActorLocation();
                                FVector CurItemFVector = CurPickItem.GetActorLocation();
                                float ItemLen = TaskUtil_ST::GetVectorToScreenLen(ItemFVector);
                                float CurItemLen = TaskUtil_ST::GetVectorToScreenLen(CurItemFVector);
                                if(ItemLen >= 0 && CurItemLen >= 0 && ItemLen < CurItemLen)
                                {
                                    CurPickItem = Item;
                                }
                            }
                            
                        }
                    }

                    //找到了
                    if(CurPickItem != nullptr)
                    {
                        UTaskItemComponent TaskItemComponent = TaskUtil_ST::Client_GetTaskItemComponent();
                        if(TaskItemComponent != nullptr)
                        {
                            int64 InstanceId = CurPickItem.GetActorLocationInstanceId();
                            TaskItemComponent.SendPickItem_Server(TaskUtil::GetMyPlayerUID(),CharacterLoc,PickItemEventData.ActorId,InstanceId);
                            InteractDeviceUtil::SendGameplayEvent(TaskUtil::GetMyPlayerUID(), PickItemEventData.PickGATriggerTag, FGameplayEventData());     //拾取期间GA 

                            ALyraPlayerController PlayerController = TaskUtil::GetPlayerController();
                            if (PlayerController != nullptr)
                            {
                                ULyraAbilitySystemComponent LyraAbilitySystemComponent =  PlayerController.GetLyraAbilitySystemComponent();
                                if (LyraAbilitySystemComponent != nullptr)
                                {
                                    LyraAbilitySystemComponent.SendGameplayEvent(PickItemEventData.PickGATriggerTag, FGameplayEventData());
                                }
                            }
                            
                        }
                    }
                }else //丢弃
                {   
                    bool bCanDrop = true;
                    UItemManagerSubsystem ItemManagerSubsystem = UItemManagerSubsystem::Get();
                    if(ItemManagerSubsystem != nullptr && ItemManagerSubsystem.HasInteractItem())
                    {
                        bCanDrop = false;
                    }
                    //提交设备一定范围内不能丢弃
                    TArray<AActor> TempActorList = TaskUtil_ST::GetNearLocationActorList(CharacterLoc,HasItem.InteractionId,PickItemEventData.PickDistance + 3);
                    if(TempActorList.Num() > 0)
                    {
                        bCanDrop = false;
                    }
                    
                    if(bCanDrop)
                    {
                        UTaskItemComponent TaskItemComponent = TaskUtil_ST::Client_GetTaskItemComponent();
                        if(TaskItemComponent != nullptr)
                        {
                            int64 InstanceId = HasItem.GetActorLocationInstanceId();
                            TaskItemComponent.PlayerDeathStarted_Server(TaskUtil::GetMyPlayerUID(),CharacterLoc,PickItemEventData.ActorId,InstanceId);
                        }
                    }
                   
                }

            }
        }

        if(bIsItemKey)
        {
            LastPressKeyTime = TaskUtil::GetServerMillTime();
        }


    }

    private void PickItemByTarget_Inter(APickItemBase InTarget, const FPickItemEventData& InPickItemEventData)
    {
        ACharacter Character = Gameplay::GetPlayerCharacter(0);
        if(!IsValid(Character) || !IsValid(this) || !IsValid(InTarget)) 
        {
            return;
        }
        FVector CharacterLoc = Character.GetActorLocation();

        UTaskItemComponent TaskItemComponent = TaskUtil_ST::Client_GetTaskItemComponent();
        if(TaskItemComponent != nullptr)
        {
            int64 InstanceId = InTarget.GetActorLocationInstanceId();
            TaskItemComponent.SendPickItem_Server(TaskUtil::GetMyPlayerUID(),CharacterLoc,InPickItemEventData.ActorId,InstanceId);
            InteractDeviceUtil::SendGameplayEvent(TaskUtil::GetMyPlayerUID(), InPickItemEventData.PickGATriggerTag, FGameplayEventData());     //拾取期间GA 

            ALyraPlayerController PlayerController = TaskUtil::GetPlayerController();
            if (PlayerController != nullptr)
            {
                ULyraAbilitySystemComponent LyraAbilitySystemComponent =  PlayerController.GetLyraAbilitySystemComponent();
                if (LyraAbilitySystemComponent != nullptr)
                {
                    LyraAbilitySystemComponent.SendGameplayEvent(InPickItemEventData.PickGATriggerTag, FGameplayEventData());
                }
            }
            
        }
    }

    /** 拾取指定物品（拾取玩家客户端本地调） */
    void PickItemByTarget_Client(APickItemBase InTarget)
    {
        if(!IsValid(InTarget))
            return;

        for(auto KeyValue : EventMap)
        {
            FPickItemEventData& PickItemEventData = KeyValue.GetValue();
            if(PickItemEventData.ActorId == InTarget.ActorId)
                PickItemByTarget_Inter(InTarget, PickItemEventData);
        }
    }

    // 服务端调用
    UFUNCTION()
    void ServerPickItem(int64 M_PlayerUID,FVector CharacterLoc,int32 ActorId,int64 M_InstanceId)
    {
        APickItemBase CurPickItem;
        TArray<AActor> ActorList = TaskUtil_ST::GetNearLocationActorList(CharacterLoc,ActorId,ActorDistance);
        for(auto ItemValue : ActorList)
        {
            APickItemBase Item = Cast<APickItemBase>(ItemValue);
            if(!IsValid(Item)) return;
            int64 InstanceId = Item.GetActorLocationInstanceId();
            if(Item != nullptr && Item.OwnerPlayer == 0 && !Item.bHasGet && InstanceId == M_InstanceId)
            {
                Item.SetPickItemPick(false,M_PlayerUID);
                CurPickItem = Item;
                break;
            }
        }
        if(CurPickItem != nullptr)
        {
           CurPickItem.RpcShowPickItemDetail_NetMulticast(M_PlayerUID,ActorId,M_InstanceId,true,false);
        }
        
    }

    /** 获取本地玩家已拾取的物品 */
    APickItemBase HasPickItem(TArray<AActor> ItemActorList)
    {
        return PlayerHasPickItem(ItemActorList, TaskUtil::GetMyPlayerUID());
    }

    /** 获取指定玩家已拾取的物品 */
    APickItemBase PlayerHasPickItem(TArray<AActor> ItemActorList, int64 InPlayerUID)
    {
        APickItemBase BackData = nullptr;
        for(auto KeyVaue : ItemActorList)
        {
            if(!IsValid(KeyVaue))
                continue;

            APickItemBase Item = Cast<APickItemBase>(KeyVaue);
            if(IsValid(Item) && Item.OwnerPlayer == InPlayerUID && !Item.bHasGet)
            {
                BackData = Item;
                break;
            }
        }
        return BackData;
    }


    // // 服务端
    // void SendSubmitItem_Server(int64 M_PlayerUID,FVector CharacterLoc,int32 M_ActorId,int64 M_InstanceId)
    // {
    //     APickItemBase CurPickItem;
    //     TArray<AActor> ActorList = TaskUtil_ST::GetNearLocationActorList(CharacterLoc,M_ActorId,ActorDistance);
    //     for(auto ItemValue : ActorList)
    //     {
    //         APickItemBase Item = Cast<APickItemBase>(ItemValue);
    //         int64 InstanceId = Item.GetActorLocationInstanceId();
    //         if(Item != nullptr && Item.OwnerPlayer == M_PlayerUID && !Item.bHasGet && InstanceId == M_InstanceId)
    //         {
    //             Item.SetPickItemPick(true,M_PlayerUID);
    //             CurPickItem = Item;
    //             break;
    //         }
    //     }
    //     if(CurPickItem != nullptr)
    //     {
    //        //InteractDeviceUtil::SendGameplayEvent(M_PlayerUID, PickGATriggerTag, FGameplayEventData());
    //        CurPickItem.RpcShowPickItemDetail_NetMulticast(M_PlayerUID,M_ActorId,M_InstanceId,true,true);
    //     }
    // }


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
                if(TaskUtil::GetMyPlayerUID() == PlayerUID && EventMap.Num() > 0)
                {
                    FVector CharacterLoc = Character.GetActorLocation();
                    for(auto KeyValue : EventMap)
                    {
                        FPickItemEventData& PickItemEventData = KeyValue.GetValue();
                        TArray<AActor> AllActorList = TaskUtil_ST::GetNearLocationActorList(CharacterLoc,PickItemEventData.ActorId,ActorDistance);
                        APickItemBase HasItem = HasPickItem(AllActorList);
                        if(HasItem != nullptr)
                        {
                            UTaskItemComponent TaskItemComponent = TaskUtil_ST::Client_GetTaskItemComponent();
                            if(TaskItemComponent != nullptr)
                            {
                                int64 InstanceId = HasItem.GetActorLocationInstanceId();
                                TaskItemComponent.PlayerDeathStarted_Server(PlayerUID,CharacterLoc,PickItemEventData.ActorId,InstanceId);
                            }
                        }

                    }

                }
                
            }
        }
        
    }

    //服务端
    UFUNCTION()
    void ServerPlayerDeathStarted(int64 M_PlayerUID,FVector CharacterLoc,int32 M_ActorId,int64 M_InstanceId)
    {
        APickItemBase CurPickItem;
        TArray<AActor> ActorList = TaskUtil_ST::GetNearLocationActorList(CharacterLoc,M_ActorId,ActorDistance);
        for(auto ItemValue : ActorList)
        {
            APickItemBase Item = Cast<APickItemBase>(ItemValue);
            if(!IsValid(Item)) return;
            int64 InstanceId = Item.GetActorLocationInstanceId();
            if(Item != nullptr && Item.OwnerPlayer == M_PlayerUID && !Item.bHasGet && InstanceId == M_InstanceId)
            {
                CurPickItem = Item;
                break;
            }
        }
        if(CurPickItem != nullptr)
        {
            //FVector MyLocation = CharacterLoc;
            FHitResult HitResult = FHitResult();
            ACharacter MyCharacter = Gameplay::GetPlayerCharacter(0);
            FRotator CurRotator =  MyCharacter.GetActorRotation();
            FVector ForwardVector = CurRotator.GetForwardVector() * 100;
            FVector MyLocation = FVector(CharacterLoc.X + ForwardVector.X,CharacterLoc.Y + ForwardVector.Y,CharacterLoc.Z);

            bool bHit = Neon::TraceLine(GetWorld(),HitResult,MyLocation,FVector(MyLocation.X,MyLocation.Y,MyLocation.Z-1000),ECollisionChannel::ECC_Visibility,CurPickItem);
            if(bHit)
            {
                MyLocation =  HitResult.ImpactPoint;
            }else
            {
                MyLocation = FVector(MyLocation.X,MyLocation.Y,MyLocation.Z-104);
            }

            CurPickItem.SetActorLocation(MyLocation);
            CurPickItem.RpcSetLocation_NetMulticast(MyLocation);
            CurPickItem.SetPickItemPick(false,0);
            CurPickItem.RpcShowPickItemDetail_NetMulticast(M_PlayerUID,M_ActorId,M_InstanceId,false,false);
        }
    }



}

struct FPickItemEventData
{
    FKey Key;
    int32 ActorId;
    float PickDistance;
    int32 InteractionId;
    FGameplayTag PickGATriggerTag;
    ETaskItemType TaskItemType;
}

enum ETaskItemType
{
    // 普通拾取物品
    PickItem,
    // 拾取 放置后激活功能物品
    PlacedItem,
}
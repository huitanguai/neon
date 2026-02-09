class UPickMontageItemMgr : UScriptWorldSubsystem
{
    TMap<FGuid,FPickMontageItemEventData> EventMap;

    float ActorDistance = 120;
    FGameplayMessageListenerHandle DeathHandle;


    UFUNCTION(BlueprintOverride)
    void Initialize()
    {
        
    }

    UFUNCTION(BlueprintOverride)
    void Deinitialize()
    {
        
    }

    void AddPickUpEvent(FGuid GuidId,FPickMontageItemEventData Data)
    {
        if(!EventMap.Contains(GuidId))
        {
            EventMap.Add(GuidId,Data);

            if(EventMap.Num() == 1)
            {
                TaskUtil::BindKey(this,n"KeyboardPress");
            }
        }else
        {
            EventMap[GuidId] = Data;
        }
        
    }

    void RemovePickUpEvent(FGuid GuidId)
    {
        if(!EventMap.Contains(GuidId)) return;
        FPickMontageItemEventData& PickItemEventData = EventMap[GuidId];

        ACharacter Character = Gameplay::GetPlayerCharacter(0);
        if(!IsValid(Character) || !IsValid(this))
        {
            return;
        }
        FVector CharacterLoc = Character.GetActorLocation();

        TArray<AActor> AllActorList = TaskUtil_ST::GetNearLocationActorList(CharacterLoc,PickItemEventData.ActorId,ActorDistance);
        for(auto ItemValue : AllActorList)
        {
            APickMontageItemBase Item = Cast<APickMontageItemBase>(ItemValue);
            if(IsValid(Item))
            {
                if(Item.bHasPick)
                {
                    return;
                }
            }
        }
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
        
        for(auto KeyValue : EventMap)
        {
            FPickMontageItemEventData& PickItemEventData = KeyValue.GetValue();
            if(InKey == PickItemEventData.Key && InInputEvent == EInputEvent::IE_Pressed)
            {
                TArray<AActor> AllActorList = TaskUtil_ST::GetNearLocationActorList(CharacterLoc,PickItemEventData.ActorId,ActorDistance);
                APickMontageItemBase HasItem = HasPickItem(AllActorList);
                if(HasItem == nullptr)  //拾取
                {
                    //找最近的
                    TArray<AActor> ActorList = TaskUtil_ST::GetNearLocationActorList(CharacterLoc,PickItemEventData.ActorId,PickItemEventData.PickDistance);
                    APickMontageItemBase CurPickItem;
                    for(auto ItemValue : ActorList)
                    {
                        APickMontageItemBase Item = Cast<APickMontageItemBase>(ItemValue);
                        if(Item != nullptr && Item.OwnerPlayer == 0 && !Item.bHasGet && Item.GetTaskItemState() == ETaskItemState::State2)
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
                            //TaskItemComponent.SendPickItem_Server(TaskUtil::GetMyPlayerUID(),CharacterLoc,PickItemEventData.ActorId,InstanceId);
                            //InteractDeviceUtil::SendGameplayEvent(TaskUtil::GetMyPlayerUID(), PickItemEventData.PickGATriggerTag, FGameplayEventData());     //拾取期间GA 

                            ALyraPlayerController PlayerController = TaskUtil::GetPlayerController();
                            if (PlayerController != nullptr)
                            {
                                ULyraAbilitySystemComponent LyraAbilitySystemComponent =  PlayerController.GetLyraAbilitySystemComponent();
                                if (LyraAbilitySystemComponent != nullptr)
                                {
                                    FGameplayEventData Data;
                                    Data.Instigator = CurPickItem;
                                    Data.EventMagnitude = PickItemEventData.ActorId;
                                    AbilitySystem::SendGameplayEventToActor(PlayerController.GetControlledPawn(), PickItemEventData.PickGATriggerTag, Data);
                                    //LyraAbilitySystemComponent.SendGameplayEvent(PickItemEventData.PickGATriggerTag, FGameplayEventData());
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
                            FGameplayEventData Data;
                            Data.Instigator = HasItem;
                            Data.EventMagnitude = HasItem.ActorId;
                            //TaskItemComponent.PlayerDeathStarted_Server(TaskUtil::GetMyPlayerUID(),CharacterLoc,PickItemEventData.ActorId,InstanceId);
                            AbilitySystem::SendGameplayEventToActor(Neon::GetCharacterByPlayerUID(this, TaskUtil::GetMyPlayerUID()), PickItemEventData.DropGATriggerTag, Data);
                        }
                    }
                   
                }

            }
        }
    }

    /** 获取本地玩家已拾取的物品 */
    APickMontageItemBase HasPickItem(TArray<AActor> ItemActorList)
    {
        return PlayerHasPickItem(ItemActorList, TaskUtil::GetMyPlayerUID());
    }

    /** 获取指定玩家已拾取的物品 */
    APickMontageItemBase PlayerHasPickItem(TArray<AActor> ItemActorList, int64 InPlayerUID)
    {
        APickMontageItemBase BackData = nullptr;
        for(auto KeyVaue : ItemActorList)
        {
            if(!IsValid(KeyVaue))
                continue;

            APickMontageItemBase Item = Cast<APickMontageItemBase>(KeyVaue);
            if(IsValid(Item) && Item.OwnerPlayer == InPlayerUID && !Item.bHasGet)
            {
                BackData = Item;
                break;
            }
        }
        return BackData;
    }
}

struct FPickMontageItemEventData
{
    FKey Key;
    int32 ActorId;
    float PickDistance;
    int32 InteractionId;
    FGameplayTag PickGATriggerTag;
    FGameplayTag DropGATriggerTag;
    ETaskItemType TaskItemType;
    AActor SelfItem;
}

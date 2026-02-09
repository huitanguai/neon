class UTaskGameStateComponent:UGameStateComponent
{

    TArray<FGameplayMessageListenerHandle> HandleList;

    bool bIsInClient;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        AActor Oer = GetOwner();
        bIsInClient = Neon::ActorInClient(Oer);
        bool bIsNetModeClient = Neon::ActorIsNetModeClient(Oer);
        if(!bIsNetModeClient)
        {
            HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Task_KillMonster,this,n"TaskKillMonster",FLyraLocationActorBaseParam()));
            HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Task_KillSceneDestroyable,this,n"KillSceneDestroyable",FLyraLocationActorBaseParam()));
            HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::MessageTag_Backpack_ItemChanged,this,n"OnItemChanged",FBackpackItemChangeMessage()));
        }
       
        this.SetComponentTickEnabled(true);
        this.SetIsReplicated(true);
        Log(f"UTaskGameStateComponent:{bIsNetModeClient}");
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        AActor Oer = GetOwner();
        bool bIsNetModeClient = Neon::ActorIsNetModeClient(Oer);
        if(!bIsNetModeClient)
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
        }
    }


    UFUNCTION()
    void TaskKillMonster(FGameplayTag GameTag,FLyraLocationActorBaseParam& Param)
    {
        Log(f"TaskKillMonster{Param.ActorTarget}");
        if(Param.ActorTarget != nullptr)
        {
            ANeonAICharacter Monster = Cast<ANeonAICharacter>(Param.ActorTarget);
            if(Monster != nullptr)
            {
                int32 ActorId = Monster.ActorId;
                if(ActorId == 0)
                {
                    UNeonAIManager  NeonAIManager = UNeonAIManager::Get();
                    if(NeonAIManager != nullptr)
                    {
                        FNeonAICharacterConfigTableRow ConfigRow;
                        bool bHas = NeonAIManager.GetCharacterConfigTableRow(Monster.AITag,ConfigRow);
                        if(bHas)
                        {
                            ActorId = ConfigRow.ID;
                        }
                    }
                    
                }
                Log(f"TaskKillMonster ActorId :{ActorId}");
                if(ActorId> 0)
                {
                    int64 PlayerUID = 0;
                    
                    if(Param.DamageContext.Instigator != nullptr)
                    {
                        ALyraCharacter Character = Cast<ALyraCharacter>(Param.DamageContext.Instigator.Get());
                    if(Character != nullptr)
                        {
                            ALyraPlayerState PlayerState = Character.GetLyraPlayerState();
                            if(PlayerState != nullptr)
                            {
                                PlayerUID = PlayerState.GetPlayerUID();
                            }
                        }
                    }
                    FTaskTargetUpdateParam TaskTargetUpdateParam;
                    TaskTargetUpdateParam.TaskTargetType = HallTaskDef::TaskTargetMode::Monster_1002;
                    TaskTargetUpdateParam.Param.IntParam1 = 1;
                    TaskTargetUpdateParam.Param.IntParam2 = ActorId;
                    TaskTargetUpdateParam.Param.PlayerUID = PlayerUID;
                    UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Task_TargetUpdate,TaskTargetUpdateParam);

                }
            }
        }
    }


    UFUNCTION()
    void KillSceneDestroyable(FGameplayTag GameTag, FLyraLocationActorBaseParam& Param)
    {
        Log("KillSceneDestroyable");
        int32 DestroyableActorId = 0;
        if(Param.Target != nullptr)
        {
            DestroyableActorId = Param.Target.ActorId;
        }
        else if(Param.ActorTarget != nullptr)
        {
            ULocationActorSubsystem LocationActorSubsystem = ULocationActorSubsystem::Get();
            if(LocationActorSubsystem != nullptr)
            {
                DestroyableActorId = LocationActorSubsystem.GetActorLocationId(Param.ActorTarget);
            }
        }

        if(DestroyableActorId > 0)
        {
            int64 PlayerUID = 0;
            if(Param.DamageContext.Instigator != nullptr)
            {
                ALyraCharacter Character = Cast<ALyraCharacter>(Param.DamageContext.Instigator.Get());
                if(Character != nullptr)
                {
                    ALyraPlayerState PlayerState = Character.GetLyraPlayerState();
                    if(PlayerState != nullptr)
                    {
                        PlayerUID = PlayerState.GetPlayerUID();
                    }
                }
            }
            
            FTaskTargetUpdateParam TaskTargetUpdateParam;
            TaskTargetUpdateParam.TaskTargetType = HallTaskDef::TaskTargetMode::Monster_1002;
            TaskTargetUpdateParam.Param.IntParam1 = 1;
            TaskTargetUpdateParam.Param.IntParam2 = DestroyableActorId;
            TaskTargetUpdateParam.Param.PlayerUID = PlayerUID;
            UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Task_TargetUpdate,TaskTargetUpdateParam);
        }
    }

    UFUNCTION()
    void OnItemChanged(FGameplayTag GameTag, FBackpackItemChangeMessage ItemChangeMessage)
    {
        bool bHasInit = TaskUtil::GetFlag(ESTTaskFlagEnum::InitStartTaskTime);
        if(ItemChangeMessage.Delta > 0 && bHasInit)
        {
            int64 PlayerUID = 0;
            AActor PState = ItemChangeMessage.BackpackComponent.GetOwner();
            if(PState != nullptr)
            {
                ALyraPlayerState PlayerState = Cast<ALyraPlayerState>(PState);
                if(PlayerState != nullptr)
                {
                    PlayerUID = PlayerState.GetPlayerUID();
                }
            }
            if(ItemChangeMessage.BackpackComponent != nullptr)
            {
                if( ItemChangeMessage.NewCount > 0)
                {
                    UBackpackItemEntry Item = NewObject(this,UBackpackItemEntry);
                    Item.SetItemID(ItemChangeMessage.ItemID);
                    Item.SetItemNum(ItemChangeMessage.NewCount);
                    FTaskTargetUpdateParam TaskTargetUpdateParam;
                    TaskTargetUpdateParam.TaskTargetType = HallTaskDef::TaskTargetMode::Item_2001;
                    TaskTargetUpdateParam.Param.IntParam1 = ItemChangeMessage.Delta;
                    TaskTargetUpdateParam.Param.IntParam2 = int32(Item.GetItemQuality());
                    TaskTargetUpdateParam.Param.PlayerUID = PlayerUID;
                    UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Task_TargetUpdate,TaskTargetUpdateParam);
                    
                }
            }


        }
        
    }


    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if(!bIsInClient)
        {
            
        }
    }

}

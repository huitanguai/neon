class UGA_Interact_PickTaskItem : UNeonGameplayAbility
{

//#region REGION Var
    UPROPERTY(NotVisible)
    TWeakObjectPtr<USkeletalMeshComponent> PlayerMesh;
    UPROPERTY(NotVisible)
    TWeakObjectPtr<APickMontageItemBase> Item;
    int64 PUID;
    bool bHasPutDown = false;
    UTaskItemComponent TIC;
//#endregion REGION Var
//#region REGION Config
    UPROPERTY(Category = "Neon|状态")
    TSubclassOf<UGameplayEffect> HoldGE_One;
    UPROPERTY(Category = "Neon|状态")
    TSubclassOf<UGameplayEffect> HoldGE_Two;
    UPROPERTY(Category = "Neon|基础状态")
    FGameplayTag StatusTagBase;
    UPROPERTY(Category = "Neon|单手状态")
    FGameplayTag StatusTagSingle;
    UPROPERTY(Category = "Neon|双手状态")
    FGameplayTag StatusTagTwo;
    UPROPERTY(Category = "Neon|动画事件")
    FGameplayTag EventHandIn;
    UPROPERTY(Category = "Neon|动画事件")
    FGameplayTag EventHandOut;
    UPROPERTY(Category = "Neon|动画事件")
    FGameplayTag EventSocketIn;
    UPROPERTY(Category = "Neon|动画事件")
    FGameplayTag EventSocketOut;
    UPROPERTY(Category = "Neon|动画事件")
    FGameplayTag EventSubmit;
    UPROPERTY(Category = "Neon|特殊打断")
    TArray<TSubclassOf<UGameplayAbility>> AbilityList;
    UPROPERTY(Category = "Neon|特殊打断")
    FGameplayTagContainer AbilityTagsList;
//#endregion REGION Config

    FGameplayMessageListenerHandle DamageHandle;
    FGameplayMessageListenerHandle DeathHandle;
    FActiveGameplayEffectHandle ActiveGEHandle;

    UFUNCTION(BlueprintOverride)
    void ActivateAbilityFromEvent(FGameplayEventData EventData)
    {
        if(!IsValid(EventData.Instigator))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Warning, f"{this.GetName()} ::item Not Valid Net:{GetWorld().GetNetMode()}");
            return;
        }

        Item = Cast<APickMontageItemBase>(EventData.Instigator);
        if(!IsValid(Item.Get()))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Warning, f"{this.GetName()} ::item Not APickMontageItemBase Net:{GetWorld().GetNetMode()}");
            return;
        }

        ALyraCharacter Player = Cast<ALyraCharacter>(GetAvatarActorFromActorInfo());
        if(!IsValid(Player))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Warning, f"{this.GetName()} :Player Not ALyraCharacter Net:{GetWorld().GetNetMode()}");
            return;
        }
        PlayerMesh = Cast<ALyraCharacter>(Player).Mesh;
        ALyraPlayerState PS = Player.GetLyraPlayerState();
        if(!IsValid(Player))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Warning, f"{this.GetName()} :Player Not ALyraCharacter Net:{GetWorld().GetNetMode()}");
            return;
        }
        PUID = PS.GetPlayerUID();
        if(PUID == 0)
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Warning, f"{this.GetName()} :PUID Not Valid Net:{GetWorld().GetNetMode()}");
            return;
        }
        TIC = PS.GetLyraPlayerController().GetComponentByClass(UTaskItemComponent);
        if(!IsValid(Player))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Warning, f"{this.GetName()} :UTaskItemComponent Not Valid Net:{GetWorld().GetNetMode()}");
            return;
        }
        TIC.PlayerPickItem = Item.Get();

        // 停止当前角色的移动
        UNeonCharacterMovementComponentBase NMoveComp = Cast<UNeonCharacterMovementComponentBase>(Player.GetComponentByClass(UMovementComponent));
        if(IsValid(NMoveComp))
        {
            NMoveComp.StopMovement();
        }

        //状态判断
        FGameplayEffectSpecHandle SpecHandle;
        if(Item.Get().TaskItemDefinition.HandStatus == ETaskItemHandStatus::TwoHand)
        {
            SpecHandle = MakeOutgoingGameplayEffectSpec(HoldGE_Two);
        }
        else//(Item.Get().TaskItemDefinition.HandStatus == ETaskItemHandStatus::LeftHand)
        {
            SpecHandle = MakeOutgoingGameplayEffectSpec(HoldGE_One);
        }
        ActiveGEHandle = ApplyGameplayEffectSpecToOwner(SpecHandle);
        bHasPutDown = false;
        PickLogic();
        BreakLogic();
    }

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        RemoveGameplayEffectFromOwnerWithHandle(ActiveGEHandle);
        //解绑事件监听
        DeathHandle.Unregister();
        DamageHandle.Unregister();

        if(!GetAngelscriptAbilitySystemComponentFromActorInfo().HasAnyGameplayTags(AbilityTagsList))
        {
            RemoveGameplayCue(Item.Get().TaskItemDefinition.InSocket);
            DropItem();
            if(Neon::IsClientOrStandalone(this))
            {
                ULyraEquipmentManagerComponent::FindEquipmentManagerComp(GetAvatarActorFromActorInfo()).RemoveActiveWeaponInst();
            }
        }
        
    }

//#region REGION Pick
    void PickLogic()
    {
        GunLogic();

        // //更完善的同步
        // FGameplayTagContainer TC;
        // TC.AddTag(EventHandIn);
        // TC.AddTag(EventSocketIn);
        // UNeonAbilityTask_PlayMontageWaitForEvent Task = Neon::PlayMontageAndWaitForEvent(this, n"Task_PlayPickMontageAndWait", TIC.PlayerPickItem.TaskItemDefinition.PickMontage, TC);
        // Task.OnCancelled.AddUFunction(this, n"OnMontageEndAbility");
        // //Task.OnInterrupted.AddUFunction(this, n"OnMontageEndAbility");
        // //Task.OnCompleted.AddUFunction(this, n"OnMontageEndAbility");
        // Task.EventReceived.AddUFunction(this, n"OnRevicedEvent");
        // Task.ReadyForActivation();

        UAbilityTask_PlayMontageAndWait Task_PlayPickMontageAndWait = AngelscriptAbilityTask::PlayMontageAndWait(this,n"Task_PlayPickMontageAndWaitFunc",TIC.PlayerPickItem.TaskItemDefinition.PickMontage);
        Task_PlayPickMontageAndWait.ReadyForActivation();

        UAbilityTask_WaitGameplayEvent Task_WaitHandGameplayEvent = AngelscriptAbilityTask::WaitGameplayEvent(this, EventHandIn,nullptr, true);
        Task_WaitHandGameplayEvent.EventReceived.AddUFunction(this, n"OnReceiveHandEventTag");
        Task_WaitHandGameplayEvent.ReadyForActivation();

        UAbilityTask_WaitGameplayEvent Task_WaitSocketGameplayEvent = AngelscriptAbilityTask::WaitGameplayEvent(this, EventSocketIn,nullptr, true);
        Task_WaitSocketGameplayEvent.EventReceived.AddUFunction(this, n"OnReceiveSocketEventTag");
        Task_WaitSocketGameplayEvent.ReadyForActivation();

    }

    UFUNCTION()
    void OnMontageEndAbility(FGameplayTag EventTag, FGameplayEventData EventData)
    {
        EndAbility();
    }

    UFUNCTION()
    void OnRevicedEvent(FGameplayTag EventTag, FGameplayEventData EventData)
    {
        if(EventTag.MatchesTag(EventHandIn))
        {
            OnReceiveHandEventTag(EventData);
        }
        else if(EventTag.MatchesTag(EventSocketIn))
        {
            OnReceiveSocketEventTag(EventData);
        }
    }

    UFUNCTION()
    void OnReceiveHandEventTag(FGameplayEventData Payload)
    {
        //将实际物品绑定在根骨骼，防止因为距离过远导致空指针
        FGameplayCueParameters GCP;
        GCP.GameplayEffectLevel = 1;
        GCP.Location = FVector::ZeroVector;
        GCP.TargetAttachComponent = PlayerMesh;
        GCP.Instigator = Item.Get();
        GCP.SourceObject = Item.Get().TaskItemDefinition;
        AddGameplayCueWithParams(Item.Get().TaskItemDefinition.InHand, GCP);
        if(Neon::IsDedicatedServerOrStandalone(this))
        {
            Item.Get().SetPickItemPick(false, PUID);
        }
        else
        {
            if(Neon::IsLocalPlayerByUID(this, PUID))
            {
                Item.Get().OnPlayerPickUpItem();
            }
        }

    }

    UFUNCTION()
    void OnReceiveSocketEventTag(FGameplayEventData Payload)
    {
        Item.Get().AttachToComponent(PlayerMesh.Get(),n"root");
        FGameplayCueParameters GCP;
        GCP.GameplayEffectLevel = 1;
        GCP.TargetAttachComponent = PlayerMesh;
        GCP.Location = FVector::ZeroVector;
        GCP.Instigator = Item.Get();
        GCP.SourceObject = Item.Get().TaskItemDefinition;
        RemoveGameplayCue(Item.Get().TaskItemDefinition.InHand);
        AddGameplayCueWithParams(Item.Get().TaskItemDefinition.InSocket, GCP);
    }

    void GunLogic()
    {
        ANeonCharacterBase OwningNeonCharacter = Cast<ANeonCharacterBase>(GetOwningActorFromActorInfo());
        if(IsValid(OwningNeonCharacter) && Neon::IsClientOrStandalone(this))
        {
            bool bIsHeroHasWeapon = !OwningNeonCharacter.GetCurrentPlayerIsEmptyHand();
            if(bIsHeroHasWeapon)
            {
                ULyraEquipmentManagerComponent::FindEquipmentManagerComp(OwningNeonCharacter).ChangePlayerToEmptyHand(true);
            }
        }
    }
//#endregion REGION Pick

//#region REGION Break
    void BreakLogic()
    {
        DeathHandle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Player_OnDeathStarted,this,n"OnBreakGA",FLyraVerbMessage());
        DamageHandle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Lyra_Damage_Taken_Message,this,n"OnBreakGA",FLyraVerbMessage());
    }

    UFUNCTION()
    void OnBreakGA(FGameplayTag GameTag,FLyraVerbMessage Message)
    {
        EndAbility();
    }

//#endregion REGION Break

    void DropItem()
    {
        if(bHasPutDown) return;
        bHasPutDown = true;
        TIC.OnPlayerDropItem();
    }
};
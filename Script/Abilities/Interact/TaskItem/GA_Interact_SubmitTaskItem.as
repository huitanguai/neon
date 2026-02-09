class UGA_Interact_SubmitTaskItem : UNeonGameplayAbility
{
//#region REGION Var
    UPROPERTY(NotVisible)
    TWeakObjectPtr<USkeletalMeshComponent> PlayerMesh;
    int64 PUID;
    UPROPERTY(NotVisible)
    TWeakObjectPtr<UDeviceGiveAbilityComponent_AS> DGAC;
    bool bHasSubmit = false;
    UTaskItemComponent TIC;
//#endregion REGION Var
//#region REGION Config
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
//#endregion REGION Config

    FGameplayMessageListenerHandle DamageHandle;
    FGameplayMessageListenerHandle DeathHandle;

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {

        Log(n"LogNeonInteract", f"{this.GetName()}::ActivateAbility()  Net:{GetWorld().GetNetMode()}");
        DGAC = Cast<AActor>(GetCurrentSourceObject()).GetComponentByClass(UDeviceGiveAbilityComponent_AS);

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

        //Hold姿势
        FGameplayCueParameters GCP;
        GCP.GameplayEffectLevel = 1;
        GCP.TargetAttachComponent = PlayerMesh;
        GCP.Location = FVector::ZeroVector;
        GCP.Instigator = TIC.PlayerPickItem;
        GCP.SourceObject = TIC.PlayerPickItem.TaskItemDefinition;
        AddGameplayCueWithParams(TIC.PlayerPickItem.TaskItemDefinition.InSocket, GCP);

        bHasSubmit = false;

        UAbilityTask_WaitDelay PlayerMoveToDeviceTargetTask = AngelscriptAbilityTask::WaitDelay(this,1.0f);
        PlayerMoveToDeviceTargetTask.OnFinish.AddUFunction(this, n"OnPlayerReacheTargetLocation");
        PlayerMoveToDeviceTargetTask.ReadyForActivation();
        BreakLogic();
    }

    UFUNCTION()
    void OnReviceSubmitResult(const FGameplayAbilityTargetDataHandle&in Data)
    {
    }

    UFUNCTION()
    void OnPlayerReacheTargetLocation()
    {
        Log(n"LogNeonInteract", f"{this.GetName()}::OnPlayerReacheTargetLocation()  Net:{GetWorld().GetNetMode()}");
        SubmitLogic();
    }

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        //解绑事件监听
        DeathHandle.Unregister();
        DamageHandle.Unregister();
        RemoveGameplayCue(GameplayTags::GameplayCue_Interact_TaskItem_Socket);
        if(!bHasSubmit)
        {
            DropItem();
        }
        if(Neon::IsClientOrStandalone(this))
        {
            ULyraEquipmentManagerComponent::FindEquipmentManagerComp(GetAvatarActorFromActorInfo()).RemoveActiveWeaponInst();
        }
    }

//#region REGION Submit
    void SubmitLogic()
    {
        // UAbilityTask_PlayMontageAndWait Task_PlaySubmitMontageAndWait = AngelscriptAbilityTask::PlayMontageAndWait(this,n"SubmitMontage",TIC.PlayerPickItem.TaskItemDefinition.SubmitMontage);
        // Task_PlaySubmitMontageAndWait.OnCancelled.AddUFunction(this, n"OnMontageEndAbility");
        // Task_PlaySubmitMontageAndWait.OnInterrupted.AddUFunction(this, n"OnMontageEndAbility");
        // Task_PlaySubmitMontageAndWait.OnCompleted.AddUFunction(this, n"OnMontageEndAbility");
        // Task_PlaySubmitMontageAndWait.ReadyForActivation();
        //更完善的同步
        FGameplayTagContainer TC;
        TC.AddTag(EventHandIn);
        TC.AddTag(EventSubmit);
        UNeonAbilityTask_PlayMontageWaitForEvent Task = Neon::PlayMontageAndWaitForEvent(this, n"SubmitMontage", TIC.PlayerPickItem.TaskItemDefinition.SubmitMontage, TC);
        Task.OnCancelled.AddUFunction(this, n"OnMontageEndAbility");
        Task.OnInterrupted.AddUFunction(this, n"OnMontageEndAbility");
        Task.OnCompleted.AddUFunction(this, n"OnMontageEndAbility");
        Task.EventReceived.AddUFunction(this, n"OnRevicedEvent");
        Task.ReadyForActivation();

        UAbilityTask_WaitGameplayEvent Task_WaitHandGameplayEvent = AngelscriptAbilityTask::WaitGameplayEvent(this, EventHandIn,nullptr, true);
        Task_WaitHandGameplayEvent.EventReceived.AddUFunction(this, n"OnReceiveHandEventTag");
        Task_WaitHandGameplayEvent.ReadyForActivation();

        // UAbilityTask_WaitGameplayEvent Task_WaitSuccessGameplayEvent = AngelscriptAbilityTask::WaitGameplayEvent(this, EventSubmit,nullptr, true);
        // Task_WaitSuccessGameplayEvent.EventReceived.AddUFunction(this, n"OnReceiveSuccessEventTag");
        // Task_WaitSuccessGameplayEvent.ReadyForActivation();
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
            //OnReceiveHandEventTag(EventData);
        }
        else if(EventTag.MatchesTag(EventSubmit))
        {
            OnReceiveSuccessEventTag(EventData);
        }
    }

    UFUNCTION()
    void OnReceiveHandEventTag(FGameplayEventData Payload)
    {
        FGameplayCueParameters GCP;
        GCP.GameplayEffectLevel = 11;
        GCP.Location = FVector::ZeroVector;
        GCP.TargetAttachComponent = PlayerMesh;
        GCP.SourceObject = TIC.PlayerPickItem.TaskItemDefinition;
        AddGameplayCueWithParams(GameplayTags::GameplayCue_Interact_TaskItem_Submit, GCP);
        RemoveGameplayCue(GameplayTags::GameplayCue_Interact_TaskItem_Socket);
    }

    UFUNCTION()
    void OnReceiveSuccessEventTag(FGameplayEventData Payload)
    {
        bHasSubmit = true;
        TIC.PlayerPickItem.DetachFromActor();
        if(Neon::IsDedicatedServerOrStandalone(this))
        {
            TIC.PlayerPickItem.SetPickItemPick(true, PUID);
        }
        if(IsValid(DGAC.Get()))
        {
            DGAC.Get().OnDeviceGiveAbilityEnd();
            RemoveGameplayCue(GameplayTags::GameplayCue_Interact_TaskItem_Submit);
        }
        else
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Warning, f"{this.GetName()} :Device{DGAC.Get().GetOwner().GetName()} Not Have UDeviceGiveAbilityComponent_AS:{GetWorld().GetNetMode()}");
        }
    }

    void DropItem()
    {
        TIC.OnPlayerDropItem(-1);
    }

//#endregion REGION Submit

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
};
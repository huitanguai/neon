class UGameplayAbility_Interact_DeviceMontage : UUNeonGameplayAbility_DeviceMontage
{
    /* 配置 */
	UPROPERTY(EditAnywhere, Category = "Neon|Config", meta=(DisplayName="设备交互蒙太奇数据"))
	FInteractDeviceMontageData DeviceMontageData;

    private AGeneratorTransformer_AS InteractDevice;
    private UNeonAbilityTask_PlayMontageAndWaitWithNotify CurrentMontageTask;

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        Log(n"LogNeonInteract", f"UGA_Interact_Device::ActivateAbility()  Net:{GetWorld().GetNetMode()}");
        InteractDevice = Cast<AGeneratorTransformer_AS>(GetCurrentSourceObject());
        UAbilityTask_MoveToLocation PlayerMoveToDeviceTargetTask = AngelscriptAbilityTask::MoveToLocation(this, n"Task_MoveToLocation_DeviceTarget",  InteractDevice.GetIdleMontageWorldLocation(DeviceMontageData.StandOffset),1.0f);
        PlayerMoveToDeviceTargetTask.OnTargetLocationReached.AddUFunction(this, n"OnPlayerReacheTargetLocation");
        PlayerMoveToDeviceTargetTask.ReadyForActivation();
    }

    //private UAbilityTask_PlayMontageAndWait Teset;
    UFUNCTION()
    void OnPlayerReacheTargetLocation()
    {
        Log(n"LogNeonInteract", f"UGA_Interact_Device::OnPlayerReacheTargetLocation()  Net:{GetWorld().GetNetMode()}");
        if (IsValid(CurrentMontageTask))
        {
            CurrentMontageTask.EndTask();
        }
        // Teset = AngelscriptAbilityTask::PlayMontageAndWait(this, n"Task_PlayMontageAndWaitWithNotify_IdleDevice", IdleMontage,1,n"InteractStart",true,1.0f,0,true);
        // Teset.ReadyForActivation();
        CurrentMontageTask = CreatePlayMontageAndWaitWithNotify_AS(this, n"Task_PlayMontageAndWaitWithNotify_IdleDevice", DeviceMontageData.InteractMontage,1, DeviceMontageData.InDeviceInteractMontageSection);
        CurrentMontageTask.OnNotifyBegin.AddUFunction(this,n"OnPlayInDeviceIdleMontage");
        CurrentMontageTask.OnInterrupted.AddUFunction(this,n"OnPlayInDeviceIdleMontageInterrupted");
        CurrentMontageTask.ReadyForActivation();
    }

    UFUNCTION()
    void OnPlayInDeviceIdleMontageInterrupted(FName NotifyName)
    {
        Log(n"LogNeonInteract", f"UGA_Interact_Device::OnPlayInDeviceIdleMontageInterrupted()  Net:{GetWorld().GetNetMode()} {CurrentMontageTask}");
    }

    UFUNCTION()
    void OnPlayInDeviceIdleMontage(FName NotifyName)
    {
        Log(n"LogNeonInteract", f"UGA_Interact_Device::OnPlayInDeviceIdleMontage()  Net:{GetWorld().GetNetMode()}");
        InteractDevice.StartDeviceInteract();
        RegisterDeviceSuccInuptEvent();
        RegisterDeviceFailInuptEvent();
        RegisterDeviceNormalInuptEvent();
    }

    void RegisterDeviceSuccInuptEvent()
    {
        Log(n"LogNeonInteract", f"UGA_Interact_Device::RegisterDeviceSuccInuptEvent()  Net:{GetWorld().GetNetMode()}");
        UAbilityTask_WaitGameplayEvent WaitDeviceInputTaskSucc = AngelscriptAbilityTask::WaitGameplayEvent(this, DeviceMontageData.Opt01DeviceInteractEventTag, nullptr, true);
        WaitDeviceInputTaskSucc.EventReceived.AddUFunction(this, n"OnDeviceInputTagSucc");
        WaitDeviceInputTaskSucc.ReadyForActivation();
    }

     void RegisterDeviceFailInuptEvent()
    {
        Log(n"LogNeonInteract", f"UGA_Interact_Device::RegisterDeviceFailInuptEvent()  Net:{GetWorld().GetNetMode()}");
        UAbilityTask_WaitGameplayEvent WaitDeviceInputTaskFail = AngelscriptAbilityTask::WaitGameplayEvent(this, DeviceMontageData.Opt02DeviceInteractEventTag, nullptr, true);
        WaitDeviceInputTaskFail.EventReceived.AddUFunction(this, n"OnDeviceInputTagFail");
        WaitDeviceInputTaskFail.ReadyForActivation();
    }

     void RegisterDeviceNormalInuptEvent()
    {
        Log(n"LogNeonInteract", f"UGA_Interact_Device::RegisterDeviceNormalInuptEvent()  Net:{GetWorld().GetNetMode()}");
        // UAbilityTask_WaitGameplayEvent WaitDeviceInputTaskNormal = AngelscriptAbilityTask::WaitGameplayEvent(this, DeviceMontageData.NormalDeviceInteractEventTag, nullptr, true);
        // WaitDeviceInputTaskNormal.EventReceived.AddUFunction(this, n"OnDeviceInputTagNormal");
        // WaitDeviceInputTaskNormal.ReadyForActivation();
    }

    UFUNCTION()
    void OnDeviceInputTagSucc(FGameplayEventData Payload)
    {
        Log(n"LogNeonInteract", f"UGA_Interact_Device::OnDeviceInputTagSucc()  Net:{GetWorld().GetNetMode()}");
        if (IsValid(CurrentMontageTask))
        {
            CurrentMontageTask.EndTask();
        }
        CurrentMontageTask = CreatePlayMontageAndWaitWithNotify_AS(this, n"Task_PlayMontageAndWaitWithNotify_IdleDevice", DeviceMontageData.InteractMontage, 1, DeviceMontageData.Opt01DeviceInteractMontageSectio);
        CurrentMontageTask.OnNotifyBegin.AddUFunction(this,n"OnPlayInDeviceSuccMontage");
        CurrentMontageTask.ReadyForActivation();
    }

    UFUNCTION()
    void OnPlayInDeviceSuccMontage(FName NotifyName)
    {
        Log(n"LogNeonInteract", f"UGA_Interact_Device::OnPlayInDeviceSuccMontage()  Net:{GetWorld().GetNetMode()}");
        if(n"IKEnd" == NotifyName)
        {
            InteractDevice.OnDeciveIKEnd();
        }
        else if(n"IntteractEnd" == NotifyName)
        {
            RegisterDeviceSuccInuptEvent();
        }
    }

    UFUNCTION()
    void OnDeviceInputTagFail(FGameplayEventData Payload)
    {
        Log(n"LogNeonInteract", f"UGA_Interact_Device::OnDeviceInputTagFail()  Net:{GetWorld().GetNetMode()}");
        if (IsValid(CurrentMontageTask))
        {
            CurrentMontageTask.EndTask();
        }
        CurrentMontageTask = CreatePlayMontageAndWaitWithNotify_AS(this, n"Task_PlayMontageAndWaitWithNotify_IdleDevice", DeviceMontageData.InteractMontage, 1, DeviceMontageData.Opt02DeviceInteractMontageSection);
        CurrentMontageTask.OnNotifyBegin.AddUFunction(this,n"OnPlayInDeviceFailMontage");
        CurrentMontageTask.ReadyForActivation();
    }

    UFUNCTION()
    void OnPlayInDeviceFailMontage(FName NotifyName)
    {
        Log(n"LogNeonInteract", f"UGA_Interact_Device::OnPlayInDeviceFailMontage()  Net:{GetWorld().GetNetMode()}");
        InteractDevice.OnResetDeciveAnimFinish();
        RegisterDeviceFailInuptEvent();
    }

    UFUNCTION()
    void OnDeviceInputTagNormal(FGameplayEventData Payload)
    {
        Log(n"LogNeonInteract", f"UGA_Interact_Device::OnDeviceInputTagNormal()  Net:{GetWorld().GetNetMode()}");
        if (IsValid(CurrentMontageTask))
        {
            CurrentMontageTask.EndTask();
        }
        CurrentMontageTask = CreatePlayMontageAndWaitWithNotify_AS(this, n"Task_PlayMontageAndWaitWithNotify_IdleDevice", DeviceMontageData.InteractMontage, 1, DeviceMontageData.NormalDeviceInteractMontageSection);
        CurrentMontageTask.OnNotifyBegin.AddUFunction(this,n"OnPlayInDeviceNormalMontage");
        CurrentMontageTask.ReadyForActivation();
    }

    UFUNCTION()
    void OnPlayInDeviceNormalMontage(FName NotifyName)
    {
        RegisterDeviceNormalInuptEvent();
    }

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        ALyraCharacter Player = Cast<ALyraCharacter>(GetAvatarActorFromActorInfo());
        if(IsValid(Player))
        {
            Log(n"LogNeonInteract", f"UGA_Interact_Device::OnEndAbility() Net:{GetWorld().GetNetMode()}");
            ALyraPlayerState PS = Player.GetLyraPlayerState();
            if(!IsValid(PS)) return;
            UInteractDeviceComponent_AS InteractDeviceComponent = PS.GetComponentByClass(UInteractDeviceComponent_AS);
            if(!IsValid(InteractDeviceComponent)) return;
            if(HasAuthority())
            {
                InteractDeviceComponent.ForceStopDeviceMontage_Multi(Player, DeviceMontageData.InteractMontage);
            }
        }
        else
        {
            Log(n"LogNeonInteract", f"UGA_Interact_Device::OnEndAbility() Error  Net:{GetWorld().GetNetMode()}");
        }

        if (IsValid(CurrentMontageTask))
        {
            CurrentMontageTask.EndTask();
            CurrentMontageTask = nullptr;
        }
    }

};

struct FInteractDeviceMontageData
{
    UPROPERTY(EditAnywhere, Category = "Neon|Config", meta=(DisplayName="设备交互蒙太奇"))
	TObjectPtr<UAnimMontage> InteractMontage;
    UPROPERTY(EditAnywhere, Category = "Neon|Config", meta=(DisplayName="设备交互位置偏移"))
	FVector StandOffset = FVector(69.627397, 0.595473,0);
    UPROPERTY(EditAnywhere, Category = "Neon|Config", meta=(DisplayName="蒙太奇片段-进入交互"))
	FName InDeviceInteractMontageSection = n"InteractStart";
    UPROPERTY(EditAnywhere, Category = "Neon|Config", meta=(DisplayName="交互动作01-蒙太奇片段"))
	FName Opt01DeviceInteractMontageSectio = n"InteractOpt01";
    UPROPERTY(EditAnywhere, Category = "Neon|Config", meta=(DisplayName="交互动作01-触发事件"))
    FGameplayTag Opt01DeviceInteractEventTag = GameplayTags::InputTag_Interact_Device_A;
    UPROPERTY(EditAnywhere, Category = "Neon|Config", meta=(DisplayName="交互动作02-蒙太奇片段"))
	FName Opt02DeviceInteractMontageSection = n"InteractOpt02";
    UPROPERTY(EditAnywhere, Category = "Neon|Config", meta=(DisplayName="交互动作02-触发事件"))
    FGameplayTag Opt02DeviceInteractEventTag = GameplayTags::InputTag_Interact_Device_S;
    UPROPERTY(EditAnywhere, Category = "Neon|Config", meta=(DisplayName="通用交互动作-蒙太奇片段"))
	FName NormalDeviceInteractMontageSection = n"InteractOpt01";
    UPROPERTY(EditAnywhere, Category = "Neon|Config", meta=(DisplayName="通用交互动作-触发事件"))
    FGameplayTag NormalDeviceInteractEventTag;
}
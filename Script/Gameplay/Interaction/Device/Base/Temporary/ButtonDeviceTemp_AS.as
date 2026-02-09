class AButtonDeviceTemp_AS : AInteractDeviceTriggerBase_AS
{
    UPROPERTY(DefaultComponent, EditAnywhere, Attach = SceneRoot)
    USkeletalMeshComponent AnimMesh;

    UGeneratorTransformer_ABP DeviceAninInstance;

    //State3 非激活不可交互  State4激活可交互
    UPROPERTY(Category = "交互", DisplayName = "初始交互状态")
    ETaskItemState InitState = ETaskItemState::State3;

    void StartInteract() override
    {
        Super::StartInteract();
        if(Neon::IsClientOrStandalone(this))
        {
            if(IsValid(DeviceAninInstance))
            {
                DeviceAninInstance.bIsGameSuccess = true;
            }
            //申请开始交互
            ALyraPlayerState LyraPS = InteractDeviceUtil::GetLocalPlayerState(GetWorld());
            if(!IsValid(LyraPS))
            {
                Error("AInteractDeviceTriggerBase_AS::Input_Action: LyraPlayerState is not valid");
                return;
            }
            int64 LocalPlayerUID = LyraPS.GetPlayerUID();
            UInteractDeviceComponent_AS InteractionComponent = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
            if(!IsValid(InteractionComponent))
            {
                Error("AInteractDeviceTriggerBase_AS::Input_Action: InteractionComponent is not valid");
                return;
            }
            //InteractionComponent.TryEndInteract_Server(this, LocalPlayerUID);
            
            // Lijiale Modify: 切换到新的交互设备框架
            TryToEndInteract();
        }
        else
        {
            bTaskActive = false;
            SetTaskItemState(ETaskItemState::State3);
        }
        OnPlayerPressButton();
    }

    UFUNCTION(BlueprintEvent)
    void OnPlayerPressButton()
    {

    }

    UFUNCTION(BlueprintOverride)
    void OnStateChanged()
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{this.GetName()} ::OnStateChanged-{GetTaskItemState()} Net:{GetWorld().GetNetMode()}");
        if(GetTaskItemState() == ETaskItemState::State2)
        {
            if(Neon::IsClientOrStandalone(this)) return;
            bTaskActive = true;
        }
        else if(GetTaskItemState() == ETaskItemState::State3)
        {
            if(Neon::IsClientOrStandalone(this))
            {
                if(IsValid(DeviceAninInstance))
                {
                    DeviceAninInstance.bIsGameSuccess = true;
                }
            }
            else
            {
                bTaskActive = false;
            }
        }
        else if(GetTaskItemState() == ETaskItemState::State4)
        {
            if(Neon::IsClientOrStandalone(this))
            {
                if(IsValid(DeviceAninInstance))
                {
                    DeviceAninInstance.bIsGameSuccess = false;
                }
            }
            else
            {
                bTaskActive = true;
            }
        }
    }

    UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Super::BeginPlay();
		if(HasAuthority())return;
		DeviceAninInstance = Cast<UGeneratorTransformer_ABP>(AnimMesh.GetAnimInstance());
	}

    void OnRep_TaskActive() override
    {
        Super::OnRep_TaskActive();
        if(Neon::IsClientOrStandalone(this))
        {
            SetBuoyShow(bTaskActive);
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
    void UpdateButtonState()
    {
        if(Neon::IsDedicatedServerOrStandalone(this))
        {
            SetTaskItemState(InitState);
        }
    }
};
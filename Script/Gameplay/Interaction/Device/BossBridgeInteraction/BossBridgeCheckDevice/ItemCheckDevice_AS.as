class AItemCheckDevice_AS : AInteractDeviceBase_AS
{
    //#region REGION Component
    UPROPERTY(DefaultComponent, Attach = SceneRoot)
    USkeletalMeshComponent AnimMesh;
    UPROPERTY(DefaultComponent)
    UBoxComponent Box;
    UPROPERTY(DefaultComponent, Attach=MeshScene)
    UStaticMeshComponent MeshComp1;
    UPROPERTY(DefaultComponent, Attach=MeshScene)
    UStaticMeshComponent MeshComp2;
    /** 交互UI组件 */
    UPROPERTY(DefaultComponent, Attach=SceneRoot)
    UWidgetComponent DeviceMainWidget;
    UPROPERTY(DefaultComponent, Attach=DeviceMainWidget)
    UWidgetComponent DeviceWidgetStart;
    UPROPERTY(DefaultComponent, Attach=DeviceMainWidget)
    UWidgetComponent DeviceWidgetWarning;
    UPROPERTY(DefaultComponent, Attach=DeviceMainWidget)
    UWidgetComponent DeviceWidgetLoadong;
    UPROPERTY(DefaultComponent, Attach=DeviceMainWidget)
    UWidgetComponent DeviceWidgetComplete;
	//#endregion REGION Component

    private UMissionCom_Authentication UIDeviceMainWidget = nullptr;
    private UMissionCom_Authentication_Start UIDeviceWidgetStart = nullptr;
    private UMissionCom_Authentication_Warning UIDeviceWidgetWarning = nullptr;
    private UMissionCom_Authentication_Loading UIDeviceWidgetLoadong = nullptr;
    private UMissionCom_Authentication_Complete UIDeviceWidgetComplete = nullptr;
    private UInteractionDeviceBase_ABP DeviceAninInstance = nullptr;

    //#region REGION Var
    UPROPERTY(BlueprintReadWrite, DisplayName="所需物品ID[优先级自上而下]")
    TArray<int32> ItemIDList;
    UPROPERTY(BlueprintReadWrite, DisplayName="是否需要消耗物品")
    bool bNeedUsed = false;
    UPROPERTY(BlueprintReadWrite, DisplayName="消耗物品数量",meta = (EditCondition = "bNeedUsed", EditConditionHides))
    int32 CheckItemCount = 1;
    UPROPERTY(BlueprintReadWrite, NotVisible, Replicated, ReplicatedUsing = OnRep_bPlayerSubmitRes)
    bool bPlayerSubmitRes = false;
    //#endregion REGION Var

    
    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();
        if(Neon::IsClientOrStandalone(this))
        {
            InitUI();
            BindUIPanel();
            if(bTaskActive)
            {
                SetTaskItemState(ETaskItemState::State2);
            }
            if(GetTaskItemState() == ETaskItemState::State3 && bPlayerSubmitRes)
            {
                DeviceMainWidget.SetHiddenInGame(false);
                UIDeviceMainWidget.PlayAnimBy(EMO_ProgressAnimType::Start);
                DeviceWidgetComplete.SetHiddenInGame(false);
                UIDeviceWidgetComplete.PlayAnimBy(EMO_ProgressAnimType::Start);
            }
            else
            {
                BindUIAnimDelegate();
            }
        }
    }

    void OnDeviceBeginInteract() override
    {
        Super::OnDeviceBeginInteract();
        if(Neon::IsClientOrStandalone(this))
        {
            OnPlayerOpenDevice();
        }
    }

    void OnDeviceEndInteract() override
    {
        Super::OnDeviceEndInteract();
        if(Neon::IsClientOrStandalone(this))
        {
            OnPlayerLeave();
        }
    }

//#region REGION StateTree

    UFUNCTION(BlueprintOverride, Meta = (NoSuperCall))
    void OnStateChanged()
    {
        if(GetTaskItemState() == ETaskItemState::State1)
        {
            bTaskActive = false;
            ResetDeviceToState1();
        }
        else if(GetTaskItemState() == ETaskItemState::State2)
        {
            bTaskActive = true;
            InteractDeviceUtil::SetBuoyActorUI(this, true);
        }
        else if(GetTaskItemState() == ETaskItemState::State3)
        {
            if(bNeedUsed)
            {
                if(Neon::IsDedicatedServerOrStandalone(this))
                {
                    bool bRes = false;
                    for(auto ItemID : ItemIDList)
                    {
                        if(InteractDeviceUtil::ConsumeRequiredItem(TriggerData.InteractPlayerUID, ItemID, CheckItemCount))
                        {
                            bRes = true;
                            break;
                        }
                    }
                    if(bRes != bPlayerSubmitRes)
                    {
                        bPlayerSubmitRes = bRes;
                        OnRep_bPlayerSubmitRes();
                    }
                }
            }
            else
            {
                if(Neon::IsDedicatedServerOrStandalone(this))
                {
                    bPlayerSubmitRes = true;
                    OnRep_bPlayerSubmitRes();
                }
                bTaskActive = false;
                InteractDeviceUtil::SetBuoyActorUI(this, false);
            }
        }
    }

//#endregion REGION StateTree


//#region REGION InitDevice

    //初始化绑定UI
    void InitUI()
    {
        Log(n"LogNeonInteract", f"AItemCheckDevice_AS::InitUI()  Net:{GetWorld().GetNetMode()}");
        DeviceMainWidget.SetHiddenInGame(true);
        DeviceWidgetStart.SetHiddenInGame(true);
        DeviceWidgetWarning.SetHiddenInGame(true);
        DeviceWidgetLoadong.SetHiddenInGame(true);
        DeviceWidgetComplete.SetHiddenInGame(true);
        ViewUtil::SetActive(DeviceMainWidget.GetWidget(), true);
        ViewUtil::SetActive(DeviceWidgetStart.GetWidget(), true);
        ViewUtil::SetActive(DeviceWidgetWarning.GetWidget(), true);
        ViewUtil::SetActive(DeviceWidgetLoadong.GetWidget(), true);
        ViewUtil::SetActive(DeviceWidgetComplete.GetWidget(), true);
    }

    void BindUIPanel()
    {
        Log(n"LogNeonInteract", f"AItemCheckDevice_AS::BindUIPanel()  Net:{GetWorld().GetNetMode()}");
        UIDeviceMainWidget = Cast<UMissionCom_Authentication>(DeviceMainWidget.GetWidget());
        UIDeviceWidgetStart = Cast<UMissionCom_Authentication_Start>(DeviceWidgetStart.GetWidget());
        UIDeviceWidgetWarning = Cast<UMissionCom_Authentication_Warning>(DeviceWidgetWarning.GetWidget());
        UIDeviceWidgetLoadong  = Cast<UMissionCom_Authentication_Loading>(DeviceWidgetLoadong.GetWidget());
        UIDeviceWidgetComplete = Cast<UMissionCom_Authentication_Complete>(DeviceWidgetComplete.GetWidget());
    }

    void BindUIAnimDelegate()
    {
        Log(n"LogNeonInteract", f"AItemCheckDevice_AS::BindUIAnimDelegate()  Net:{GetWorld().GetNetMode()}");
        FWidgetAnimationDynamicEvent DevicePanelStartAnim;
        DevicePanelStartAnim.BindUFunction(this, n"OnDevicePanelStartAnimFinish_Main");
        FWidgetAnimationDynamicEvent DevicePanelOutAnim;
        DevicePanelOutAnim.BindUFunction(this, n"OnDevicePanelOutAnimFinish_Main");
        if(IsValid(UIDeviceMainWidget))
        {
            Log(n"LogNeonInteract", f"AItemCheckDevice_AS::BindUIAnimDelegate(Main) Success  Net:{GetWorld().GetNetMode()}");
            UIDeviceMainWidget.BindToAnimFinishedBy(EMO_ProgressAnimType::Start, DevicePanelStartAnim);
            UIDeviceMainWidget.BindToAnimFinishedBy(EMO_ProgressAnimType::Out, DevicePanelOutAnim);
        }

        FWidgetAnimationDynamicEvent DevicePanelWarningStartAnim;
        DevicePanelWarningStartAnim.BindUFunction(this, n"OnDevicePanelStartAnimFinish_Warning");
        FWidgetAnimationDynamicEvent DevicePanelWarningOutAnim;
        DevicePanelWarningOutAnim.BindUFunction(this, n"OnDevicePanelOutAnimFinish_Warning");
        if(IsValid(UIDeviceWidgetWarning))
        {
            Log(n"LogNeonInteract", f"AItemCheckDevice_AS::BindUIAnimDelegate(Warning) Success  Net:{GetWorld().GetNetMode()}");
            UIDeviceWidgetWarning.BindToAnimFinishedBy(EMO_ProgressAnimType::Start, DevicePanelWarningStartAnim);
            UIDeviceWidgetWarning.BindToAnimFinishedBy(EMO_ProgressAnimType::Out, DevicePanelWarningOutAnim);
        }

        FWidgetAnimationDynamicEvent DevicePanelStartStartAnim;
        DevicePanelStartStartAnim.BindUFunction(this, n"OnDevicePanelStartAnimFinish_Start");
        FWidgetAnimationDynamicEvent DevicePanelStartOutAnim;
        DevicePanelStartOutAnim.BindUFunction(this, n"OnDevicePanelOutAnimFinish_Start");
        if(IsValid(UIDeviceWidgetStart))
        {
            Log(n"LogNeonInteract", f"AItemCheckDevice_AS::BindUIAnimDelegate(Start) Success  Net:{GetWorld().GetNetMode()}");
            UIDeviceWidgetStart.BindToAnimFinishedBy(EMO_ProgressAnimType::Start, DevicePanelStartStartAnim);
            UIDeviceWidgetStart.BindToAnimFinishedBy(EMO_ProgressAnimType::Out, DevicePanelStartOutAnim);
        }

        FWidgetAnimationDynamicEvent DevicePanelLoadingStartAnim;
        DevicePanelLoadingStartAnim.BindUFunction(this, n"OnDevicePanelStartAnimFinish_Loading");
        FWidgetAnimationDynamicEvent DevicePanelLoadingOutAnim;
        DevicePanelLoadingOutAnim.BindUFunction(this, n"OnDevicePanelOutAnimFinish_Loading");
        if(IsValid(UIDeviceWidgetLoadong))
        {
            Log(n"LogNeonInteract", f"AItemCheckDevice_AS::BindUIAnimDelegate(Loading) Success  Net:{GetWorld().GetNetMode()}");
            UIDeviceWidgetLoadong.BindToAnimFinishedBy(EMO_ProgressAnimType::Start, DevicePanelLoadingStartAnim);
            UIDeviceWidgetLoadong.BindToAnimFinishedBy(EMO_ProgressAnimType::Out, DevicePanelLoadingOutAnim);
        }

        FWidgetAnimationDynamicEvent DevicePanelCompleteStartAnim;
        DevicePanelCompleteStartAnim.BindUFunction(this, n"OnDevicePanelStartAnimFinish_Complete");
        if(IsValid(UIDeviceWidgetComplete))
        {
            Log(n"LogNeonInteract", f"AItemCheckDevice_AS::BindUIAnimDelegate(Complete) Success  Net:{GetWorld().GetNetMode()}");
            UIDeviceWidgetComplete.BindToAnimFinishedBy(EMO_ProgressAnimType::Start, DevicePanelCompleteStartAnim);
        }
    }

    //初始化绑定Anim
    void InitAnimInstance()
    {
        Log(n"LogNeonInteract", f"AItemCheckDevice_AS::InitAnimInstance()  Net:{GetWorld().GetNetMode()}");
        DeviceAninInstance = Cast<UInteractionDeviceBase_ABP>(AnimMesh.GetAnimInstance());
    }

//#endregion REGION InitDevice

//#region REGION UIAnimDele

    UFUNCTION()
    void OnDevicePanelStartAnimFinish_Main()
    {
        UIDeviceMainWidget.PlayAnimBy(EMO_ProgressAnimType::Refresh);
        CheckPlayerItem();
    }

    UFUNCTION()
    void OnDevicePanelOutAnimFinish_Main()
    {//退出逻辑
        UIDeviceMainWidget.StopAllAnimations();
        DeviceMainWidget.SetHiddenInGame(true);
        DeviceWidgetStart.SetHiddenInGame(true);
        DeviceWidgetWarning.SetHiddenInGame(true);
        DeviceWidgetLoadong.SetHiddenInGame(true);
        DeviceWidgetComplete.SetHiddenInGame(true);
    }

    UFUNCTION()
    void OnDevicePanelStartAnimFinish_Warning()
    {
        UIDeviceWidgetWarning.PlayAnimBy(EMO_ProgressAnimType::Refresh);
        //TODO: 一定时间退出
        System::SetTimer(this, "OnPlayerCheckFail", 3,false);
    }

    UFUNCTION()
    void OnPlayerCheckFail()
    {
        UIDeviceWidgetWarning.StopAllAnimations();
        UIDeviceWidgetWarning.PlayAnimBy(EMO_ProgressAnimType::Out);
    }

    UFUNCTION()
    void OnDevicePanelOutAnimFinish_Warning()
    {
        DeactiveDevice(false,true,false);
    }

    UFUNCTION()
    void OnDevicePanelStartAnimFinish_Start()
    {//001
        UIDeviceWidgetStart.PlayAnimBy(EMO_ProgressAnimType::Out);
    }

    UFUNCTION()
    void OnDevicePanelOutAnimFinish_Start()
    {//002
        DeviceWidgetStart.SetHiddenInGame(true);
        UIDeviceWidgetLoadong.PlayAnimBy(EMO_ProgressAnimType::Start);
        DeviceWidgetLoadong.SetHiddenInGame(false);
    }

    UFUNCTION()
    void OnDevicePanelStartAnimFinish_Loading()
    {//003
        UIDeviceWidgetLoadong.PlayAnimBy(EMO_ProgressAnimType::Refresh);
        //TODO: 一段时间后成功
        System::SetTimer(this, "OnPlayerCheckWait", 5,false);
    }

    UFUNCTION()
    void OnPlayerCheckWait()
    {
        UIDeviceWidgetLoadong.StopAllAnimations();
        UIDeviceWidgetLoadong.PlayAnimBy(EMO_ProgressAnimType::Out);
    }

    UFUNCTION()
    void OnDevicePanelOutAnimFinish_Loading()
    {//005
        Log(n"LogNeonInteract", f"AItemCheckDevice_AS::OnPlayerCheckSuccess  Net:{GetWorld().GetNetMode()}");
        DeviceWidgetLoadong.SetHiddenInGame(true);
        //触发服务端逻辑==》State3
        DeactiveDevice(false,false);
    }

    UFUNCTION()
    void OnRep_bPlayerSubmitRes()
    {
        if(bPlayerSubmitRes)
        {
            if(Neon::IsClientOrStandalone(this))
            {
                UIDeviceWidgetComplete.PlayAnimBy(EMO_ProgressAnimType::Start);
                DeviceWidgetComplete.SetHiddenInGame(false);
            }
        }
        else
        {
            if(Neon::IsClientOrStandalone(this))
            {
                UIDeviceWidgetWarning.PlayAnimBy(EMO_ProgressAnimType::Start);
                DeviceWidgetWarning.SetHiddenInGame(false);
            }
        }
    }

    UFUNCTION()
    void OnDevicePanelStartAnimFinish_Complete()
    {//006   执行退出类逻辑
        DeactiveDevice(false,true);
    }

//#endregion REGION UIAnimDele

//#region REGION UIFunc

    void ShowWhenPlayerOpen()
    {
        Log(n"LogNeonInteract", f"AItemCheckDevice_AS::ShowWhenPlayerOpen()  Net:{GetWorld().GetNetMode()}");
        UIDeviceMainWidget.PlayAnimBy(EMO_ProgressAnimType::Start);
        DeviceMainWidget.SetHiddenInGame(false);
    }

    void HideWhenPlayerLeave()
    {
        Log(n"LogNeonInteract", f"AItemCheckDevice_AS::HideWhenPlayerLeave()  Net:{GetWorld().GetNetMode()}");

    }

    //检查玩家身上的物品判断下一步
    void CheckPlayerItem()
    {
        for(auto ItemID : ItemIDList)
        {
            int32 ItemCount = InteractDeviceUtil::CheckHasRequiredItem(TriggerData.InteractPlayerUID, ItemID);
            if(ItemCount >= CheckItemCount)
            {//成功进入检查
                Log(n"LogNeonInteract", f"AItemCheckDevice_AS::CheckPlayerItem() Yes Net:{GetWorld().GetNetMode()}");
                UIDeviceWidgetStart.PlayAnimBy(EMO_ProgressAnimType::Start);
                DeviceWidgetStart.SetHiddenInGame(false);
                return;
            }
        }
        //物品数量不足
        Log(n"LogNeonInteract", f"AItemCheckDevice_AS::CheckPlayerItem() No Net:{GetWorld().GetNetMode()}");
        UIDeviceWidgetWarning.PlayAnimBy(EMO_ProgressAnimType::Start);
        DeviceWidgetWarning.SetHiddenInGame(false);
    }

    int32 GetFirstItemIDCanUse()
    {
        for(auto ItemID : ItemIDList)
        {
            if(InteractDeviceUtil::ConsumeRequiredItem(TriggerData.InteractPlayerUID, ItemID, CheckItemCount))
            {
                return ItemID;
            }
        }
        return -1;
    }

//#endregion REGION UIFunc

//#region REGION UIStep

    //玩家打开设备
    void OnPlayerOpenDevice()
    {
        Log(n"LogNeonInteract", f"AItemCheckDevice_AS::OnPlayerOpenDevice() No Net:{GetWorld().GetNetMode()}");
        UIDeviceMainWidget.PlayAnimBy(EMO_ProgressAnimType::Start);
        DeviceMainWidget.SetHiddenInGame(false);
    }

    void OnPlayerLeave()
    {
        Log(n"LogNeonInteract", f"AItemCheckDevice_AS::OnPlayerLeave() No Net:{GetWorld().GetNetMode()}");
        if(!bPlayerSubmitRes)
        {
            UIDeviceMainWidget.StopAllAnimations();
            UIDeviceMainWidget.PlayAnimBy(EMO_ProgressAnimType::Out);
            UIDeviceWidgetStart.StopAllAnimations();
            UIDeviceWidgetWarning.StopAllAnimations();
            UIDeviceWidgetLoadong.StopAllAnimations();
            UIDeviceWidgetComplete.StopAllAnimations();
        }
    }

//#endregion REGION UIStep
};

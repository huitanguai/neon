
/** 发电机交互装置 */
UCLASS()
class AGeneratorInteraction_AS : AInteractDeviceBase_AS
{
	//#region REGION Component
    UPROPERTY(DefaultComponent, EditAnywhere, Attach = SceneRoot)
    USkeletalMeshComponent AnimMesh;
    UPROPERTY(DefaultComponent)
    UBoxComponent Box;
    UPROPERTY(DefaultComponent, Attach=MeshScene)
    UStaticMeshComponent MeshComp1;
    UPROPERTY(DefaultComponent, Attach=MeshScene)
    UStaticMeshComponent MeshComp2;
    /** 交互UI组件 */
    UPROPERTY(DefaultComponent, Attach=SceneRoot)
    UWidgetComponent EndWidget;
    UPROPERTY(DefaultComponent, Attach=SceneRoot)
    UWidgetComponent DeviceWidget;
    UPROPERTY(DefaultComponent, Attach=SceneRoot)
    UWidgetComponent DeviceBtnWidget;
    UPROPERTY(EditAnywhere,DefaultComponent, Attach=SceneRoot)
    UNiagaraComponent DeviceNiagaraWidget;
    /** 状态UI组件 */
    UPROPERTY(DefaultComponent, Attach=SceneRoot)
    UWidgetComponent CollectDeviceStateWidget;
    UPROPERTY(DefaultComponent, Attach=SceneRoot)
    UWidgetComponent Transform01StateWidget;
    UPROPERTY(DefaultComponent, Attach=SceneRoot)
    UWidgetComponent Transform02StateWidget;
	//#endregion REGION Component

    //#region REGION start
    UPROPERTY(DefaultComponent, Attach=SceneRoot)
    USceneComponent StartNiagara;
    //#endregion REGION start

    //#region REGION RelatedDevice
    UPROPERTY()
    FLinearColor NormalColor;
    UPROPERTY()
    FLinearColor ActiveColor;
    UPROPERTY()
    FLinearColor ErrorColor;
    UPROPERTY()
    TWeakObjectPtr<AInteractDeviceBase_AS> CollectDevice;
    UPROPERTY()
    TWeakObjectPtr<AInteractDeviceBase_AS> Transform01Device;
    UPROPERTY()
    TWeakObjectPtr<AInteractDeviceBase_AS> Transform02Device;
    //#endregion REGION RelatedDevice

    private UWidgetComponent DeviceBg = nullptr;
    private UMissionCom_Back UIDeviceBgPanel = nullptr;
    private UNiagaraComponent DeviceEndNS = nullptr;
    private TArray<UNiagaraComponent> LoadingNiagaras;
    private UMissionCom_Completed UIEndPanel = nullptr;

    //private UMissionCom_Progress UIDevicePanel = nullptr;
    private UMissionCom_Position UIDevicePanel = nullptr;
    private UMissionCom_ConfirmBtn UIDevicePanelBtn = nullptr;

    private URepairPowerStation_Worning UICollectPanel = nullptr;
    private URepairPowerStation_Tips UITransform01Panel = nullptr;
    private URepairPowerStation_Tips UITransform02Panel = nullptr;

    private UGeneratorInteractConfig DeviceCfg;
    private TArray<FTaskDevice_Step> UIStepData;
    private TaskStateTreeType::UTaskTarget_ST CurrentStepTaskData;
    private UInteractionDeviceBase_ABP DeviceAninInstance;
    private bool bFirst = true;
    //#region REGION NetworkSync
    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_NetTaskStep)
    int32 NetTaskStep = 0;
    int32 DeviceTaskStep = -1;
    UPROPERTY(NotEditable)
    TMap<int32,int32> SetToUIProgressMap;
    //#endregion REGION NetworkSync

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();
        //设备UI数据初始化与同步
        OnRep_NetTaskStep();
        //DeviceNetLoadSync();
        if(Neon::IsClientOrStandalone(this))
        {
		    DeviceAninInstance = Cast<UInteractionDeviceBase_ABP>(AnimMesh.GetAnimInstance());
        }
    }

    UFUNCTION(BlueprintOverride)
    void BindEvent()
    {
        Super::BindEvent();
        FGameplayMessageListenerHandle InteractEvent3 = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this, GameplayTags::Event_StateTree_Task_TaskInfoChange,this,n"OnReciveTaskInfoChangeTag",FTaskMessageStruct());
        HandleList.Add(InteractEvent3);
    }

    UFUNCTION(BlueprintOverride)
    void OnStateChanged()
    {
        Super::OnStateChanged();
        switch(GetTaskItemState())
        {
            case ETaskItemState::State1:
            break;
            case ETaskItemState::State2:
            break;
            case ETaskItemState::State3:
            break;
            case ETaskItemState::State4:
            {
                //DeviceTaskStep = 2;
                if(Neon::IsDedicatedServerOrStandalone(this))
                {
                    NetTaskStep = 2;
                }
                bTaskActive = true;
                // if(Neon::IsClientOrStandalone(this))
                // {
                //     //ToStep_2();
                //     InteractDeviceUtil::SetBuoyActorUI(this, true);
                //     ViewUtil::SetActive(UICollectPanel, false);
                //     if(IsValid(UIDevicePanel))
                //     {
                //         UIDevicePanel.PlayAnimBy(EMO_ProgressAnimType::Refresh);
                //         UIDevicePanel.SetData(UIStepData[2].StepData);
                //     }
                //     if(IsValid(DeviceNiagaraWidget))
                //     {
                //         DeviceNiagaraWidget.SetNiagaraVariableLinearColor("Qibaoqi", ActiveColor);
                //         DeviceNiagaraWidget.SetNiagaraVariableInt("Active_BYQ_UI_01", 0);
                //         DeviceNiagaraWidget.Activate(true);
                //     }
                //     if(UIStepData.Num() > 0)
                //     {
                //         UIStepData[2].StepData.CurProgressNum = UIStepData[2 -1].StepData.TotalProgressNum;
                //         UIStepData[2].StepData.TotalProgressNum = UIStepData[2 -1].StepData.TotalProgressNum;
                //     }
                // }
            }
            break;
            case ETaskItemState::State5:
            {
                //DeviceTaskStep = 4;
                if(Neon::IsDedicatedServerOrStandalone(this))
                {
                    NetTaskStep = 4;
                }
                bTaskActive = true;
            }
            break;
            case ETaskItemState::State6:
            break;
            case ETaskItemState::State7:
            break;
            case ETaskItemState::State8:
            break;
            default:
            break;
        }
    }

    UFUNCTION()
    void OnReciveTaskInfoChangeTag(FGameplayTag GameTag,FTaskMessageStruct InStruct)
    {//更新显示数据
        if(DeviceTaskStep == 1)
        {
            CurrentStepTaskData = GetActiveSubTask();
            if(IsValid(CurrentStepTaskData))
            {
                UIStepData[DeviceTaskStep].StepData.CurProgressNum = CurrentStepTaskData.TargetStateParams[0];
                // StateTree TODO
                UIStepData[DeviceTaskStep].StepData.TotalProgressNum = CurrentStepTaskData.TargetStateParams[1];
                UIDevicePanel.SetData(GetPositionData(UIStepData[DeviceTaskStep].StepData));
                UIDevicePanelBtn.SetData(GetConfirmBtnData(UIStepData[DeviceTaskStep].StepData));
            }
            else
            {
                Log(n"LogNeonInteract", "AGeneratorInteraction_AS::Get Current TaskData Fail");
            }
        }
    }

    void Input_InteractDevicePressed(FInputActionInstance InputActionInstance, FGameplayTag InputTag) override
    {
        Super::Input_InteractDevicePressed(InputActionInstance, InputTag);
        if(DeviceTaskStep == 2 || DeviceTaskStep == 4)
        {
            if(UIDevicePanelBtn.KeyPress(InputTag))
            {
                AkGameplay::PostEvent(DeviceCfg.RightSound, this, 0);
                //结束交互002  004
                if(DeviceTaskStep == 2)
                {
                    TryEndLocalInteractDelay(DeviceCfg.Step2WaitTime);
                }
                else
                {
                    TryEndLocalInteractDelay(DeviceCfg.Step4WaitTime);
                    System::SetTimer(this, "DeactiveDeviceTimer", DeviceCfg.Step4WaitTime + 0.5f, false);
                }
            }
        }
        FInteractDeviceData SendData;
        SendData.TagArr.Add(InputTag);
        InteractDeviceUtil::GetLocalDeviceComponent(GetWorld()).SendInteractDeviceData(this, SendData);
    }

    void ReceiveData(FInteractDeviceData InData) override
    {
        Super::ReceiveData(InData);
        if(!InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
		{
            if(InData.TagArr.IsEmpty())
            {
                if(Neon::IsDedicatedServerOrStandalone(this))
                {
                    NetTaskStep = InData.IntArr[0];
                }
            }
            else
            {
                if(DeviceTaskStep == 2 || DeviceTaskStep == 4)
                {
                    if(UIDevicePanelBtn.KeyPress(InData.TagArr[0]))
                    {
                        AkGameplay::PostEvent(DeviceCfg.RightSound, this, 0);
                    }
                }
            }
            
        }
    }

    /************************************第0步：加载************************************/
    bool IsOpenning = false;
    /** 进入交互流程 */
    void OnDeviceBeginInteract() override
    {
        Super::OnDeviceBeginInteract();

        if (!Neon::IsClientOrStandalone(this))
        {
            return;
        }

        // 以下逻辑仅在客户端执行

		if (DeviceTaskStep == 0 && !IsOpenning)
        {
            ViewUtil::SetActive(UIDevicePanel, true);
            // 设置动画实例变量, Close => Open&Loop
            DeviceAninInstance.bDeviceUIActive = true;
            auto TimerHandle = System::SetTimer(this, "OnGameOpenAnimFinish", 1.0f, false);
            
            // 避免重复激活交互无人机动画
            IsOpenning = true;
        }

        UpdateWidgetBlock();
    }

    /** 退出交互流程 */
    void OnDeviceEndInteract() override
    {
        Super::OnDeviceEndInteract();

        UpdateWidgetBlock();
    }

    UFUNCTION()
	void OnGameOpenAnimFinish()
	{
		//StartNiagaraLoading();
        BeginPlayStartNS();
	}

    int32 StartNsStep = 0;
    /** 开始播放启动特效序列 */
    void BeginPlayStartNS()
    {
        StartNsStep = 0;
        PlayStartNS();
    }
    
    /** 启动特效步进 */
    UFUNCTION()
    private void PlayStartNS()
    {
        int32 StartNSArrLen = LoadingNiagaras.Num();
        int32 StartNSTimeLen = DeviceCfg.StartNSTime.Num();
        if (StartNsStep<StartNSArrLen && StartNsStep<StartNSTimeLen)
        {
            // 隐藏上一个特效
            if (StartNsStep>0 && StartNsStep-1<StartNSArrLen && StartNsStep-1<StartNSTimeLen)
            {
                LoadingNiagaras[StartNsStep].SetVisibility(false);
            }

            // 激活当前特效
            LoadingNiagaras[StartNsStep].SetVisibility(true);
            LoadingNiagaras[StartNsStep].Activate(true);

            // 设置下一个定时器
            System::SetTimer(this, "PlayStartNS", DeviceCfg.StartNSTime[StartNsStep], false);

            //标记累加
            StartNsStep++;
        }
        else
        {
            //标志超出，结束
            FinishStartNS();
        }
    }

    /** 隐藏启动特效序列 */
    private void FinishStartNS()
    {
        for(int i = 0; i< LoadingNiagaras.Num() - 1 ; i++)
        {
            LoadingNiagaras[i].SetVisibility(false);
        }
        UIDevicePanel.PlayAnimBy(EMO_ProgressAnimType::Start);
        DeviceWidget.SetHiddenInGame(false);
        DeactiveDevice(true, false);
    }

    /************************************第1步：收集起爆器************************************/
    UFUNCTION()
    void OnDevicePanelStartAnimFinish()
    {
        //初始化配置第1步的UI显示
        //DeviceTaskStep = 1;
        SetDeviceStep(1);
        CurrentStepTaskData = GetActiveSubTask();
        if(IsValid(CurrentStepTaskData))
        {
            UIStepData[DeviceTaskStep].StepData.CurProgressNum = CurrentStepTaskData.TargetStateParams[0];
            // StateTree TODO
            UIStepData[DeviceTaskStep].StepData.TotalProgressNum = CurrentStepTaskData.TargetStateParams[1];
        }
        else
        {
            Log(n"LogNeonInteract", "AGeneratorInteraction_AS::Step2 Get Current TaskData Fail");
        }
        //文字
        UIDevicePanel.SetData(GetPositionData(UIStepData[DeviceTaskStep].StepData));
        UIDevicePanelBtn.SetData(GetConfirmBtnData(UIStepData[DeviceTaskStep].StepData));
        //显示
        //SetNiagaraTimer("Opacity", 0,10, 0.1f, 0.2f);
        DeviceNiagaraWidget.SetNiagaraVariableLinearColor("Qibaoqi", ErrorColor);
        //设备状态UI
        DeviceNiagaraWidget.SetNiagaraVariableFloat("Opacity",1);
        DeviceNiagaraWidget.SetNiagaraVariableFloat("UI_Opacity",1);
        DeviceNiagaraWidget.SetNiagaraVariableInt("Active_BYQ_UI_01", 1);
        DeviceNiagaraWidget.SetActive(true, true);
        CollectDeviceStateWidget.SetHiddenInGame(false);
        ViewUtil::SetActive(UICollectPanel, true);
        UICollectPanel.PlayAnimBy(EMO_ProgressAnimType::Start);
        //结束交互001
        TryEndLocalInteractDelay(DeviceCfg.Step1WaitTime);
    }

    /************************************第2步：激活反应核心************************************/
    UFUNCTION()
    void OnDevicePanelPressAnimFinish()
    {
        if(DeviceTaskStep == 2)
        {//进入第3步,通知StateTree
            //DeviceTaskStep = 3;
            SetDeviceStep(3);
            DeactiveDevice(true, false);
            UIDevicePanel.PlayAnimBy(EMO_ProgressAnimType::Refresh);
            CurrentStepTaskData = GetActiveSubTask();
            if(IsValid(CurrentStepTaskData))
            {
                UIStepData[DeviceTaskStep].StepData.CurProgressNum = 0;
                UIStepData[DeviceTaskStep].StepData.TotalProgressNum = 0;
            }
            else
            {
                Log(n"LogNeonInteract", "AGeneratorInteraction_AS::Step3 Get Current TaskData Fail");
            }
            UIDevicePanel.SetData(GetPositionData(UIStepData[DeviceTaskStep].StepData));
            UIDevicePanelBtn.SetData(GetConfirmBtnData(UIStepData[DeviceTaskStep].StepData));
            UIDevicePanelBtn.PlayAnimBy(EMO_ProgressAnimType::Start);
            DeviceNiagaraWidget.SetNiagaraVariableLinearColor("Biandianzhan", ErrorColor);
            DeviceNiagaraWidget.SetNiagaraVariableFloat("UI_Biandianzhan", DeviceCfg.TwinkleIntensity);
            DeviceNiagaraWidget.SetNiagaraVariableLinearColor("Qibaoqi", NormalColor);
            DeviceNiagaraWidget.Activate(true);
            Transform01StateWidget.SetHiddenInGame(false);
            ViewUtil::SetActive(UITransform01Panel, true);
            UITransform01Panel.PlayAnimBy(EMO_ProgressAnimType::Start);
            Transform02StateWidget.SetHiddenInGame(false);
            ViewUtil::SetActive(UITransform02Panel, true);
            UITransform02Panel.PlayAnimBy(EMO_ProgressAnimType::Start);
        }
        else if(DeviceTaskStep == 4)
        {//进入第五步,任务完成,通知StateTree
            //DeviceTaskStep = 5;
            SetDeviceStep(5);
            //DeactiveDevice(true, false);
            ToStep_5();
        }
    }

    /************************************第3步：稳定变压器************************************/
    UFUNCTION()
    void OnDevicePanelRefreshAnimFinish()
    {//设备状态UI
        if(DeviceTaskStep == 3)
        {
            CurrentStepTaskData = GetActiveSubTask();
            if(IsValid(CurrentStepTaskData))
            {
                UIStepData[DeviceTaskStep].StepData.CurProgressNum = CurrentStepTaskData.TargetStateParams[0];
                // StateTree TODO
                UIStepData[DeviceTaskStep].StepData.TotalProgressNum = CurrentStepTaskData.TargetStateParams[1];
            }
            else
            {
                Log(n"LogNeonInteract", "AGeneratorInteraction_AS::Step3 Get Current TaskData Fail");
            }
            UIDevicePanel.SetData(GetPositionData(UIStepData[DeviceTaskStep].StepData));
            UIDevicePanelBtn.SetData(GetConfirmBtnData(UIStepData[DeviceTaskStep].StepData));
            DeviceNiagaraWidget.SetNiagaraVariableLinearColor("Biandianzhan", ErrorColor);
            DeviceNiagaraWidget.SetNiagaraVariableFloat("UI_Biandianzhan", DeviceCfg.TwinkleIntensity);
            DeviceNiagaraWidget.Activate(true);
            Transform01StateWidget.SetHiddenInGame(false);
            ViewUtil::SetActive(UITransform01Panel, true);
            UITransform01Panel.PlayAnimBy(EMO_ProgressAnimType::Start);
            Transform02StateWidget.SetHiddenInGame(false);
            ViewUtil::SetActive(UITransform02Panel, true);
            UITransform02Panel.PlayAnimBy(EMO_ProgressAnimType::Start);
        }
        else if(DeviceTaskStep == 4)
        {
            DeviceNiagaraWidget.SetNiagaraVariableFloat("UI_Opacity",0);
            UITransform01Panel.PlayAnimBy(EMO_ProgressAnimType::Out);
            UITransform02Panel.PlayAnimBy(EMO_ProgressAnimType::Out);
            DeviceNiagaraWidget.SetNiagaraVariableLinearColor("Biandianzhan", ActiveColor);
            DeviceNiagaraWidget.SetNiagaraVariableLinearColor("Qibaoqi", ActiveColor);
            DeviceNiagaraWidget.SetActive(true, true);
        }
    }

    /************************************第4步：启动发电机************************************/

    /************************************第5步：结束界面************************************/
    UFUNCTION()
    void OnDevicePanelOutAnimFinish()
    {
        DeviceWidget.SetHiddenInGame(true);
        DeviceBtnWidget.SetHiddenInGame(true);
        ViewUtil::SetActive(UIDevicePanel, false);
        UIEndPanel.PlayAnimBy(EMO_ProgressAnimType::Start);
        EndWidget.SetHiddenInGame(false);
        ViewUtil::SetActive(UIEndPanel, true);
        DeviceEndNS.SetVisibility(true);
        DeviceEndNS.Activate(true);
    }

    UFUNCTION()
    void DeactiveDeviceTimer()
    {
        DeactiveDevice(true, false);
    }

    /************************************任务期间的UI显示************************************/
    UFUNCTION()
    void OnTransform01StateChange(UObject Object, ETaskItemState DeviceState, int32 ActorID)
    {//变电箱01
        if(DeviceState == ETaskItemState::State2)
        {
            DeviceNiagaraWidget.SetNiagaraVariableInt("Active_BYQ_UI_02", 1);
            DeviceNiagaraWidget.SetNiagaraVariableLinearColor("BianyaqiA", ErrorColor);
            DeviceNiagaraWidget.SetNiagaraVariableFloat("BianyaqiA_Twinkle", DeviceCfg.TwinkleIntensity);
            DeviceNiagaraWidget.Activate(true);
            UITransform01Panel.SetTipsState(false);
            UIStepData[DeviceTaskStep].StepData.CurProgressNum = 0;
            UIDevicePanel.SetData(GetPositionData(UIStepData[DeviceTaskStep].StepData));
            //UIDevicePanelBtn.SetData(GetConfirmBtnData(UIStepData[DeviceTaskStep].StepData));
        }
        else if(DeviceState == ETaskItemState::State3 || DeviceState == ETaskItemState::State4 || DeviceState == ETaskItemState::State5)
        {
            if(Transform01Device.Get().bTaskActive) return;
            DeviceNiagaraWidget.SetNiagaraVariableInt("Active_BYQ_UI_02", 0);
            DeviceNiagaraWidget.SetNiagaraVariableLinearColor("BianyaqiA", ActiveColor);
            DeviceNiagaraWidget.SetNiagaraVariableFloat("BianyaqiA_Twinkle", 0);
            DeviceNiagaraWidget.Activate(true);
            UITransform01Panel.SetTipsState(true);
            UIStepData[DeviceTaskStep].StepData.CurProgressNum = 1;
            UIDevicePanel.SetData(GetPositionData(UIStepData[DeviceTaskStep].StepData));
            //UIDevicePanelBtn.SetData(GetConfirmBtnData(UIStepData[DeviceTaskStep].StepData));
        }
    }

    UFUNCTION()
    void OnTransform02StateChange(UObject Object, ETaskItemState DeviceState, int32 ActorID)
    {//变电箱02
        if(DeviceState == ETaskItemState::State2)
        {
            DeviceNiagaraWidget.SetNiagaraVariableInt("Active_BYQ_UI_03", 1);
            DeviceNiagaraWidget.SetNiagaraVariableLinearColor("BianyaqiB", ErrorColor);
            DeviceNiagaraWidget.SetNiagaraVariableFloat("BianyaqiB_Twinkle", DeviceCfg.TwinkleIntensity);
            DeviceNiagaraWidget.Activate(true);
            UITransform02Panel.SetTipsState(false);
            UIStepData[DeviceTaskStep].StepData.CurProgressNum = 0;
            UIDevicePanel.SetData(GetPositionData(UIStepData[DeviceTaskStep].StepData));
            //UIDevicePanelBtn.SetData(GetConfirmBtnData(UIStepData[DeviceTaskStep].StepData));
        }
        else if(DeviceState == ETaskItemState::State3 || DeviceState == ETaskItemState::State4 || DeviceState == ETaskItemState::State5)
        {
            if(Transform02Device.Get().bTaskActive) return;
            DeviceNiagaraWidget.SetNiagaraVariableInt("Active_BYQ_UI_03", 0);
            DeviceNiagaraWidget.SetNiagaraVariableLinearColor("BianyaqiB", ActiveColor);
            DeviceNiagaraWidget.SetNiagaraVariableFloat("BianyaqiB_Twinkle", 0);
            DeviceNiagaraWidget.Activate(true);
            UITransform02Panel.SetTipsState(true);
            UIStepData[DeviceTaskStep].StepData.CurProgressNum = 1;
            UIDevicePanel.SetData(GetPositionData(UIStepData[DeviceTaskStep].StepData));
            //UIDevicePanelBtn.SetData(GetConfirmBtnData(UIStepData[DeviceTaskStep].StepData));
        }
    }

    UFUNCTION()
    void OnCollectDeviceStateChange(UObject Object, ETaskItemState DeviceState, int32 ActorID)
    {//发电机
        if(DeviceState == ETaskItemState::State2)
        {
            //DeviceNiagaraWidget.SetNiagaraVariableInt("Active_BYQ_UI_01", 1);
            
        }
        else if(DeviceState == ETaskItemState::State3)
        {
            UICollectPanel.PlayAnimBy(EMO_ProgressAnimType::Out);
        }
    }

    /************************************工具方法************************************/
    //计时器
    float StartFloat, TickTime, PerTick, TickDeltaTime;
    FString NiagaraParam;
    void SetNiagaraTimer(FString Niagaraparam, float Startfloat, float Ticktime, float Pertick, float TickDeltatime)
    {
        NiagaraParam = Niagaraparam;
        StartFloat = Startfloat;
        TickTime = Ticktime;
        TickDeltaTime = TickDeltatime;
        PerTick = Pertick;  
        auto TimerHandle = System::SetTimer(this, "OnNiagaraTimer", TickDeltaTime, false);
        DeviceNiagaraWidget.SetNiagaraVariableFloat(NiagaraParam,StartFloat);
    }

    UFUNCTION()
    void OnNiagaraTimer()
    {
        TickTime--;
        StartFloat = StartFloat + PerTick;
        if(TickTime >= 0)
        {
            
            DeviceNiagaraWidget.SetNiagaraVariableFloat(NiagaraParam,StartFloat);
            DeviceNiagaraWidget.Activate(false);
            auto TimerHandle = System::SetTimer(this, "OnNiagaraTimer", TickDeltaTime, false);
        }
    }

    //获取目前激活的子任务
    TaskStateTreeType::UTaskTarget_ST GetActiveSubTask()
    {
        for(auto st: GetStTaskData().TargetDatas)
        {
            if(st.TargetState == TaskStateTreeType::ETaskTargetState::Active)
            {
                return st;
            }
        }
        return nullptr;
    }

    void TryEndLocalInteractDelay(float DeltaTime = 1.0f)
    {
        auto TimerHandle = System::SetTimer(this, "OnEndInteractBegin", DeltaTime, false);
    }

    UFUNCTION()
    void OnEndInteractBegin()
    {
        // 通知服务器结束交互
        UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(IsValid(InteractComp) && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            //InteractComp.TryEndInteract_Server(this, TriggerData.InteractPlayerUID);
            
            // Lijiale Modify: 切换到新的交互设备框架
            TryToEndInteract();
        }
    }

    void SetDeviceStep(int32 Step)
    {
        Log(n"LogNeonInteract", f"AGeneratorInteraction_AS::Step{Step} SetDeviceStep");
        DeviceTaskStep = Step;
        FInteractDeviceData SendData;
        SendData.IntArr.Add(Step);
        InteractDeviceUtil::GetLocalDeviceComponent(GetWorld()).SendInteractDeviceData(this, SendData);
        ChangeInternalStep();
    }

    void InitUI()
    {
        DeviceBg = GetComponent(UWidgetComponent, n"Widget_back");
        EndWidget.SetHiddenInGame(true);
        DeviceWidget.SetHiddenInGame(true);
        CollectDeviceStateWidget.SetHiddenInGame(true);
        Transform01StateWidget.SetHiddenInGame(true);
        Transform02StateWidget.SetHiddenInGame(true);
        ViewUtil::SetActive(EndWidget.GetWidget(), true);
        ViewUtil::SetActive(DeviceWidget.GetWidget(), true);
        ViewUtil::SetActive(CollectDeviceStateWidget.GetWidget(), true);
        ViewUtil::SetActive(Transform01StateWidget.GetWidget(), true);
        ViewUtil::SetActive(Transform02StateWidget.GetWidget(), true);
        DeviceNiagaraWidget.SetNiagaraVariableFloat("Opacity",0);
        DeviceNiagaraWidget.SetNiagaraVariableFloat("UI_Opacity",0);
        DeviceNiagaraWidget.SetNiagaraVariableFloat("Line_Opacity",0);
        DeviceNiagaraWidget.SetNiagaraVariableInt("Active_BYQ_UI_01", 0);
        DeviceNiagaraWidget.SetNiagaraVariableInt("Active_BYQ_UI_02", 0);
        DeviceNiagaraWidget.SetNiagaraVariableInt("Active_BYQ_UI_03", 0);
        DeviceNiagaraWidget.SetNiagaraVariableFloat("BianyaqiA_Twinkle", 0);
        DeviceNiagaraWidget.SetNiagaraVariableFloat("BianyaqiB_Twinkle", 0);
        DeviceNiagaraWidget.SetNiagaraVariableFloat("UI_Biandianzhan", 0);
        DeviceNiagaraWidget.Activate(true);
        //设备显示初始化
        UIEndPanel = Cast<UMissionCom_Completed>(EndWidget.GetWidget());
        UIDevicePanel = Cast<UMissionCom_Position>(DeviceWidget.GetWidget());
        UIDevicePanelBtn = Cast<UMissionCom_ConfirmBtn>(DeviceBtnWidget.GetWidget());
        UICollectPanel = Cast<URepairPowerStation_Worning>(CollectDeviceStateWidget.GetWidget());
        UITransform01Panel = Cast<URepairPowerStation_Tips>(Transform01StateWidget.GetWidget());
        UITransform02Panel = Cast<URepairPowerStation_Tips>(Transform02StateWidget.GetWidget());
        UIDeviceBgPanel = Cast<UMissionCom_Back>(DeviceBg.GetWidget());
    }

    void InitData()
    {
        //设备配置初始化
        FInteractDeviceConfig Cfg = InteractDeviceUtil::GetDeviceConfig(InteractDeviceConfigID);
        if(!Cfg.DeviceConfig.IsNull() && Cfg.DeviceConfig.IsPending())
        {
            Cfg.DeviceConfig.LoadAsync(FOnSoftObjectLoaded(this, n"OnDataAssetCfgLoaded"));
        }
        else if(!Cfg.DeviceConfig.IsNull() && !Cfg.DeviceConfig.IsPending())
        {
            OnDataAssetCfgLoaded(Cfg.DeviceConfig.Get());
        }
    }

    UFUNCTION()
    void OnDataAssetCfgLoaded(UObject LoadedObject)
    {
        DeviceCfg = Cast<UGeneratorInteractConfig>(LoadedObject);
        if(IsValid(DeviceCfg))
        {
            UIStepData = DeviceCfg.UIData;
            SetToUIProgressMap = DeviceCfg.SetToUIProgressMap;
        }
        if(HasAuthority()) return;
        UIStepData[1].StepData.CurProgressNum = 0;
        UIStepData[1].StepData.TotalProgressNum = 0;
        UIDevicePanel.SetTaskNum(0,SetToUIProgressMap.Num());
        UIDevicePanel.SetData(GetPositionData(UIStepData[1].StepData));
        UIDevicePanelBtn.SetData(GetConfirmBtnData(UIStepData[1].StepData));
    }

    void InitRelatedDevice()
    {
        //绑定关联设备
        if(CollectDevice.IsValid())
        {
            CollectDevice.Get().DeviceStateChangeDelegate.AddUFunction(this, n"OnCollectDeviceStateChange");
        }
        if(Transform01Device.IsValid())
        {
            Transform01Device.Get().DeviceStateChangeDelegate.AddUFunction(this, n"OnTransform01StateChange");
        }
        if(Transform02Device.IsValid())
        {
            Transform02Device.Get().DeviceStateChangeDelegate.AddUFunction(this, n"OnTransform02StateChange");
        }
    }

    void InitAnimEvent()
    {
        //设备代理绑定
        ////初始化界面
        //LoadingNiagaras = StartNiagara.GetChildrenComponentsByClass(UNiagaraComponent,false);Widget_back
        LoadingNiagaras.Add(GetComponent(UNiagaraComponent, n"StartNiagara1"));
        LoadingNiagaras.Add(GetComponent(UNiagaraComponent, n"StartNiagara2"));
        LoadingNiagaras.Add(GetComponent(UNiagaraComponent, n"StartNiagara3"));
        LoadingNiagaras.Add(GetComponent(UNiagaraComponent, n"StartNiagara4"));
        LoadingNiagaras.Add(GetComponent(UNiagaraComponent, n"StartNiagara5"));
        DeviceEndNS = GetComponent(UNiagaraComponent, n"NS_Hologram_UI_02");
        if(LoadingNiagaras.Num() != 5)
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error,f"{this.GetName()}::loading Niagara Fail");
        }
        else
        {
            for(auto ni : LoadingNiagaras)
            {
                //ni.SetNiagaraVariableFloat("UI_Opacity", 0);
                ni.SetVisibility(false);
            }
        }
        if(IsValid(DeviceBg))
        {
            DeviceBg.SetVisibility(false);
        }
        else
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error,f"{this.GetName()}::loading DeviceBg Fail");
        }
        if(IsValid(DeviceEndNS))
        {
            DeviceEndNS.SetVisibility(false);
        }
        else
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error,f"{this.GetName()}::loading DeviceEndNS Fail");
        }
        ////运行界面
        FWidgetAnimationDynamicEvent DevicePanelStartAnim;
        DevicePanelStartAnim.BindUFunction(this, n"OnDevicePanelStartAnimFinish");
        FWidgetAnimationDynamicEvent DevicePanelRefreshAnim;
        DevicePanelRefreshAnim.BindUFunction(this, n"OnDevicePanelRefreshAnimFinish");
        FWidgetAnimationDynamicEvent DevicePanelPressAnim;
        DevicePanelPressAnim.BindUFunction(this, n"OnDevicePanelPressAnimFinish");
        FWidgetAnimationDynamicEvent DevicePanelOutAnim;
        DevicePanelOutAnim.BindUFunction(this, n"OnDevicePanelOutAnimFinish");
        if(IsValid(UIDevicePanel))
        {
            UIDevicePanel.BindToAnimFinishedBy(EMO_ProgressAnimType::Start, DevicePanelStartAnim);
            UIDevicePanel.BindToAnimFinishedBy(EMO_ProgressAnimType::Refresh, DevicePanelRefreshAnim);
            UIDevicePanel.BindToAnimFinishedBy(EMO_ProgressAnimType::Out, DevicePanelOutAnim);
        }
        if(IsValid(UIDevicePanelBtn))
        {
            UIDevicePanelBtn.BindToAnimFinishedBy(EMO_ProgressAnimType::Press, DevicePanelPressAnim);
        }
        ////背景界面
        FWidgetAnimationDynamicEvent DeviceBgPanelOutAnim;
        DeviceBgPanelOutAnim.BindUFunction(this, n"OnDeviceBgPanelOutAnimFinish");
        if(IsValid(UIDeviceBgPanel))
        {
            UIDeviceBgPanel.BindToAnimFinishedBy(EMO_ProgressAnimType::Out, DeviceBgPanelOutAnim);
        }
    }

    UFUNCTION()
    void OnDeviceBgPanelOutAnimFinish()
    {
        DeviceBg.SetVisibility(false);
    }

    UFUNCTION()
    void UpdateWidgetBlock()
    {
        if(IsValid(DeviceBg))
        {
            DeviceBg.SetVisibility(true);
            if(IsInInteract() && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
            {
                UIDeviceBgPanel.PlayAnimBy(EMO_ProgressAnimType::Start);
            }
            else
            {
                UIDeviceBgPanel.PlayAnimBy(EMO_ProgressAnimType::Out);
            }
            
        }
    }

    FMO_PositionData GetPositionData(FMO_ProgressData StepData)
    {
        FMO_PositionData NewData;
        NewData.TxtTitle = StepData.TxtTitle;
        NewData.TxtProgress = StepData.TxtProgress;
        NewData.CurProgressNum = StepData.CurProgressNum;
        NewData.TotalProgressNum = StepData.CurProgressNum;
        NewData.AnimType = StepData.AnimType;
        NewData.ProgressItemDataArr = StepData.ProgressItemDataArr;
        return NewData;
    }

    FMO_ConfirmBtnData GetConfirmBtnData(FMO_ProgressData StepData)
    {
        FMO_ConfirmBtnData NewData;
        NewData.TxtProgram = StepData.TxtProgram;
        NewData.AnimType = StepData.AnimType;
        NewData.ProgramBtnDataArr = StepData.ProgramBtnDataArr;
        return NewData;
    }

//#region REGION NetworkSync
    void DeviceNetLoadSync()
    {//首次加载的同步
        if(!Neon::IsClientOrStandalone(this)) return;
        ChangeInternalStep();
        if(DeviceTaskStep==0)
        {
            if(NetTaskStep == 1)
            {
                ToStep_1();
            }
            else if(NetTaskStep == 2)
            {
                ToStep_2();
            }
            else if(NetTaskStep == 3)
            {
                ToStep_3();
            }
            else if(NetTaskStep == 4)
            {
                ToStep_4();
            }
            else if(NetTaskStep == 5)
            {
                ToStep_5();
            }
            DeviceTaskStep = NetTaskStep;
        }
    }

    UFUNCTION()
    void OnRep_NetTaskStep()
    {
        if(DeviceTaskStep == -1)
        {//首次加载的初始化
            DeviceTaskStep = NetTaskStep;
            InitUI();
            InitRelatedDevice();
            InitData();
            InitAnimEvent();
        }
        if(!Neon::IsClientOrStandalone(this)) return;
        ChangeInternalStep();
        if(DeviceTaskStep >= NetTaskStep) return;
        DeviceTaskStep = NetTaskStep;
        DeviceWidget.SetHiddenInGame(false);
        DeviceBtnWidget.SetHiddenInGame(false);
        DeviceNiagaraWidget.SetNiagaraVariableFloat("Opacity",1);
        if(NetTaskStep == 1)
        {
            ToStep_1();
        }
        else if(NetTaskStep == 2)
        {
            ToStep_2();
        }
        else if(NetTaskStep == 3)
        {
            ToStep_3();
        }
        else if(NetTaskStep == 4)
        {
            ToStep_4();
        }
        else if(NetTaskStep == 5)
        {
            ToStep_5();
        }
    }

    void ChangeInternalStep()
    {
        if(SetToUIProgressMap.Contains(Math::Max(DeviceTaskStep,NetTaskStep)))
        {   
            int temp = Math::Max(DeviceTaskStep,NetTaskStep);
            int CurTaskNum = SetToUIProgressMap[temp];
            int TotalTaskNum = SetToUIProgressMap.Num() - 1;

            UIDevicePanel.SetTaskNum(CurTaskNum,TotalTaskNum);
        }
    }

    void ToStep_1()
    {
        if(IsValid(LoadingNiagaras[4]))
        {
            LoadingNiagaras[4].SetVisibility(false);
            LoadingNiagaras[4].Activate();
        }
        if(IsValid(UIDevicePanel))
        {
            UIDevicePanel.PlayAnimBy(EMO_ProgressAnimType::Start);
        }
        if(IsValid(DeviceWidget))
        {
            DeviceWidget.SetHiddenInGame(false);
        }
    }

    void ToStep_2()
    {
        InteractDeviceUtil::SetBuoyActorUI(this, true);
        ViewUtil::SetActive(UICollectPanel, false);
        if(IsValid(UIDevicePanel))
        {
            UIDevicePanel.PlayAnimBy(EMO_ProgressAnimType::Refresh);
            UIDevicePanel.SetData(GetPositionData(UIStepData[2].StepData));
            UIDevicePanelBtn.SetData(GetConfirmBtnData(UIStepData[2].StepData));
            UIDevicePanelBtn.PlayAnimBy(EMO_ProgressAnimType::Start);
        }
        if(IsValid(DeviceNiagaraWidget))
        {
            DeviceNiagaraWidget.SetNiagaraVariableLinearColor("Qibaoqi", ActiveColor);
            DeviceNiagaraWidget.SetNiagaraVariableInt("Active_BYQ_UI_01", 0);
            DeviceNiagaraWidget.Activate(true);
        }
        if(UIStepData.Num() > 0)
        {
            UIStepData[2].StepData.CurProgressNum = UIStepData[2 -1].StepData.TotalProgressNum;
            UIStepData[2].StepData.TotalProgressNum = UIStepData[2 -1].StepData.TotalProgressNum;
        }
        CloseOldWidget();
    }

    void ToStep_3()
    {
        CurrentStepTaskData = GetActiveSubTask();
        if(IsValid(CurrentStepTaskData))
        {
            UIStepData[3].StepData.CurProgressNum = 0;
            UIStepData[3].StepData.TotalProgressNum = 0;
        }
        else
        {
            Log(n"LogNeonInteract", "AGeneratorInteraction_AS::Step3 Get Current TaskData Fail");
        }
        if(IsValid(CurrentStepTaskData))
        {
            UIStepData[3].StepData.CurProgressNum = CurrentStepTaskData.TargetStateParams[0];
            // StateTree TODO
            UIStepData[3].StepData.TotalProgressNum = CurrentStepTaskData.TargetStateParams[1];
        }
        else
        {
            Log(n"LogNeonInteract", "AGeneratorInteraction_AS::Step3 Get Current TaskData Fail");
        }
        if(IsValid(UIDevicePanel))
        {
            UIDevicePanel.SetData(GetPositionData(UIStepData[3].StepData));
            UIDevicePanelBtn.SetData(GetConfirmBtnData(UIStepData[3].StepData));
            
        }
        if(IsValid(DeviceNiagaraWidget))
        {
            DeviceNiagaraWidget.SetNiagaraVariableLinearColor("Qibaoqi", NormalColor);
            DeviceNiagaraWidget.SetNiagaraVariableLinearColor("Biandianzhan", ErrorColor);
            DeviceNiagaraWidget.SetNiagaraVariableFloat("UI_Biandianzhan", DeviceCfg.TwinkleIntensity);
            DeviceNiagaraWidget.Activate(true);
        }
        if(IsValid(UITransform01Panel))
        {
            Transform01StateWidget.SetHiddenInGame(false);
            ViewUtil::SetActive(UITransform01Panel, true);
            UITransform01Panel.PlayAnimBy(EMO_ProgressAnimType::Start);
        }
        if(IsValid(UITransform02Panel))
        {
            Transform02StateWidget.SetHiddenInGame(false);
            ViewUtil::SetActive(UITransform02Panel, true);
            UITransform02Panel.PlayAnimBy(EMO_ProgressAnimType::Start);
        }
        CloseOldWidget();
    }

    void ToStep_4()
    {
        InteractDeviceUtil::SetBuoyActorUI(this, true);
        if(IsValid(UIDevicePanel) && (UIStepData.Num() > 0))
        {
            UIStepData[4].StepData.TotalProgressNum = 0;
            UIDevicePanel.PlayAnimBy(EMO_ProgressAnimType::Refresh);
            UIDevicePanel.SetData(GetPositionData(UIStepData[4].StepData));
            UIDevicePanelBtn.SetData(GetConfirmBtnData(UIStepData[4].StepData));
        }
        if(IsValid(DeviceNiagaraWidget))
        {
            DeviceNiagaraWidget.SetNiagaraVariableInt("Active_BYQ_UI_02", 0);
            DeviceNiagaraWidget.SetNiagaraVariableLinearColor("BianyaqiA", ActiveColor);
            DeviceNiagaraWidget.SetNiagaraVariableInt("Active_BYQ_UI_03", 0);
            DeviceNiagaraWidget.SetNiagaraVariableLinearColor("BianyaqiB", ActiveColor);
            DeviceNiagaraWidget.SetNiagaraVariableFloat("BianyaqiB_Twinkle", 0);
            DeviceNiagaraWidget.SetNiagaraVariableFloat("BianyaqiA_Twinkle", 0);
            DeviceNiagaraWidget.SetNiagaraVariableFloat("UI_Biandianzhan", 0);
        }
        DeviceNiagaraWidget.SetNiagaraVariableFloat("UI_Opacity",0);
        UITransform01Panel.PlayAnimBy(EMO_ProgressAnimType::Out);
        UITransform02Panel.PlayAnimBy(EMO_ProgressAnimType::Out);
        DeviceNiagaraWidget.SetNiagaraVariableLinearColor("Biandianzhan", ActiveColor);
        DeviceNiagaraWidget.SetNiagaraVariableLinearColor("Qibaoqi", ActiveColor);
        DeviceNiagaraWidget.SetActive(true, true);
        CloseOldWidget();
    }

    void ToStep_5()
    {
        UIDevicePanelBtn.PlayAnimBy(EMO_ProgressAnimType::Out);
        UIDevicePanel.PlayAnimBy(EMO_ProgressAnimType::Out);
        DeviceNiagaraWidget.SetNiagaraVariableLinearColor("Color", ActiveColor);
        DeviceNiagaraWidget.SetNiagaraVariableFloat("Line_Opacity",1);
        SetNiagaraTimer("XianDonghua",1,25, -1.0f/25,1.0f/25);
        CloseOldWidget();
        DeviceNiagaraWidget.SetNiagaraVariableLinearColor("Qibaoqi", ActiveColor);
        DeviceNiagaraWidget.SetNiagaraVariableLinearColor("Biandianzhan", ActiveColor);

    }
    

    void CloseOldWidget()
    {
        CollectDeviceStateWidget.SetHiddenInGame(true);
        DeviceNiagaraWidget.SetNiagaraVariableInt("Active_BYQ_UI_01", 0);
    }

//#endregion REGION NetworkSync

}
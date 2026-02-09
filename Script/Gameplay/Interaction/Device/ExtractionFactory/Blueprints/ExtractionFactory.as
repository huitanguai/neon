enum EExtractionFactoryState
{
    Init,
    Step1,//开场
    Step2,//loading
    Step3,
    Completed,
}
class AExtractionFactory : AInteractDeviceBase_AS
{
    TArray<UNiagaraComponent> StartNSArr;
    TArray<UNiagaraComponent> LoadingNSArr;
    UMissionCom_Loading LoadingWidget;

    UStaticMeshComponent Widget_back;

    UPROPERTY(Replicated,NotVisible,ReplicatedUsing = OnRep_ExtractionFactoryState)
    EExtractionFactoryState ExState = EExtractionFactoryState::Init;

    bool bIsClientInitData = false;
    int32 StartNsStep = 0;
    int32 LoadingNsStep = 0;
    UExtractionFactoryCfg DACfg;

    bool bIsNetClent;
    bool bIsClient;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();
        bIsNetClent = Neon::ActorIsNetModeClient(this);
        bIsClient = Neon::IsClientOrStandalone(this);
        if(bIsClient)
        {
            InitDevice();
        }
        SetTaskItemState(ETaskItemState::State2);
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        Super::EndPlay(EndPlayReason);
    }

    void InitDevice()
    {
        UObject DAObj = LoadObject(this,"/Game/Gameplay/Interaction/InteractionDevice/Device/ExtractionFactory/DA_ExtractionFactoryCfg.DA_ExtractionFactoryCfg");
        DACfg = Cast<UExtractionFactoryCfg>(DAObj);

        Widget_back = GetComponent(UStaticMeshComponent, n"Widget_back");
        Widget_back.SetVisibility(false);

        StartNSArr.Add(GetComponent(UNiagaraComponent,n"StartNiagara1"));
        StartNSArr.Add(GetComponent(UNiagaraComponent,n"StartNiagara2"));
        StartNSArr.Add(GetComponent(UNiagaraComponent,n"StartNiagara3"));
        StartNSArr.Add(GetComponent(UNiagaraComponent,n"StartNiagara4"));

        LoadingNSArr.Add(GetComponent(UNiagaraComponent, n"LoadingNiagara1"));
        LoadingNSArr.Add(GetComponent(UNiagaraComponent, n"LoadingNiagara2"));
        LoadingNSArr.Add(GetComponent(UNiagaraComponent, n"LoadingNiagara3"));
        LoadingNSArr.Add(GetComponent(UNiagaraComponent, n"LoadingNiagara4"));

        for(auto Vlaue : StartNSArr)
        {
            Vlaue.SetActive(false);
            Vlaue.SetVisibility(false);
        }

        for(auto Vlaue : LoadingNSArr)
        {
            Vlaue.SetActive(false);
            Vlaue.SetVisibility(false);
        }

        UWidgetComponent LoadingWidgetComp = GetComponent(UWidgetComponent, n"LoadingWidget");
        LoadingWidget = Cast<UMissionCom_Loading>(LoadingWidgetComp.GetWidget());
        LoadingWidget.SetVisibility(ESlateVisibility::Collapsed);

        bIsClientInitData = true;

    }

    protected void StartInteract() override
    {
        Super::StartInteract();
        if(bIsClient)
        {
            if(ExState == EExtractionFactoryState::Init)
            {
                FInteractDeviceData SendData;
                SendData.IntArr.Add(1);
                SendData.IntArr.Add(int32(EExtractionFactoryState::Step1));
                InteractDeviceUtil::GetLocalDeviceComponent(GetWorld()).SendInteractDeviceData(this, SendData);
            }else
            {
                ShowDeviceClip();
            }
            Widget_back.SetVisibility(true);
        }
    }
    // 1 设置交互步骤
    void ReceiveData(FInteractDeviceData InData) override
    {
        Super::ReceiveData(InData);
        Log(f"AExtractionFactory ReceiveData {InData.IntArr.Num()}");
        if(InData.IntArr[0] == 1)//设置交互步骤
        {
            ExState = EExtractionFactoryState(InData.IntArr[1]);
            if(bIsClient)
            {
                ShowDeviceClip();
            }
        } 
    }

    void ShowDeviceClip()
    {
        if(ExState == EExtractionFactoryState::Step1)
        {
            PlayStartNS();
        }else if(ExState == EExtractionFactoryState::Step2)
        {
            SatrtLoading();
        }
    }

    void EndInteract() override
    {
        Super::EndInteract();
        ClosePanel();
        
    }

    void ClosePanel()
    {
        if(bIsClient)
        {
            Widget_back.SetVisibility(false);
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnStateChanged()
    {
        Super::OnStateChanged();
        
    }


    UFUNCTION()
    void OnRep_ExtractionFactoryState()
    {
        if(!bIsClientInitData)
        {
            InitDevice();
        }
        ShowDeviceClip();
    }


    /** 启动特效步进 */
    UFUNCTION()
    private void PlayStartNS()
    {
       
        int32 StartNSArrLen = StartNSArr.Num();
        int32 StartNSTimeLen = DACfg.StartNSTime.Num();
        if(StartNsStep < StartNSArrLen && StartNsStep < StartNSTimeLen)
        {
            //隐藏上一个特效
            if(StartNsStep > 0 && StartNsStep - 1 < StartNSArrLen && StartNsStep - 1 < StartNSTimeLen)
            {
                StartNSArr[StartNsStep].SetVisibility(false);
            }  

            //激活当前特效
            StartNSArr[StartNsStep].SetVisibility(true);
            StartNSArr[StartNsStep].SetActive(true);

            //下一个计时
            System::SetTimer(this, "PlayStartNS", DACfg.StartNSTime[StartNsStep], false);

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
        int32 Len = StartNSArr.Num();
        for(int32 i = 0; i < Len; i++)
        {
            if(StartNSArr.IsValidIndex(i))
            {
                if(i != 2)
                    StartNSArr[i].SetVisibility(false);
                else
                {
                    StartNSArr[i].SetDesiredAge(1.1f);
                    StartNSArr[i].SetPaused(true);
                } 
            }
                
        }
        if(this.TriggerData.InteractPlayerUID == TaskUtil::GetMyPlayerUID())
        {
            FInteractDeviceData SendData;
            SendData.IntArr.Add(1);
            SendData.IntArr.Add(int32(EExtractionFactoryState::Step2));
            InteractDeviceUtil::GetLocalDeviceComponent(GetWorld()).SendInteractDeviceData(this, SendData);
        }
    }

    void SatrtLoading()
    {
        FWidgetAnimationDynamicEvent InDelegate;
        InDelegate.BindUFunction(this, n"OnLoadingWidgetStartFinish");
        LoadingWidget.SetVisibility(ESlateVisibility::Visible);
        LoadingWidget.BindToAnimFinishedBy(EMO_ProgressAnimType::Start, InDelegate);
        LoadingWidget.PlayAnimBy(EMO_ProgressAnimType::Start);
        LoadingWidget.OnLoadingFinish.AddUFunction(this, n"OnLoadingFinishHandle");
        LoadingWidget.AutoProgress(DACfg.LoadingTime);
        PlayLoadingNS();
    }

    UFUNCTION()
    void OnLoadingWidgetStartFinish()
    {
        LoadingWidget.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Start);
    }


    /** 加载特效步进 */
    UFUNCTION()
    private void PlayLoadingNS()
    {
        if(LoadingNsStep == 1)
        {
            for(auto Vlaue : StartNSArr)
            {
                Vlaue.SetActive(false);
                Vlaue.SetVisibility(false);
            }
        }

        int32 LoadingNSArrLen = LoadingNSArr.Num();
        int32 LoadingNSTimeLen = DACfg.LoadingNSTime.Num();
        if(LoadingNsStep < LoadingNSArrLen && LoadingNsStep < LoadingNSTimeLen)
        {
            //激活当前特效
            LoadingNSArr[LoadingNsStep].SetVisibility(true);
            LoadingNSArr[LoadingNsStep].Activate(true);

            //下一个计时
            System::SetTimer(this, "PlayLoadingNS", DACfg.LoadingNSTime[LoadingNsStep], false);

            //标记累加
            LoadingNsStep++;
        }
        else
        {
            //标志超出，结束
            //FinishLoadingNS();
        }
    }
    
    /** 加载特效序列结束播放 */
    private void FinishLoadingNS()
    {
        for(auto Vlaue : StartNSArr)
        {
            Vlaue.SetActive(false);
            Vlaue.SetVisibility(false);
        }

        for(auto Vlaue : LoadingNSArr)
        {
            Vlaue.SetActive(false);
            Vlaue.SetVisibility(false);
        }
        LoadingWidget.SetVisibility(ESlateVisibility::Collapsed);
        
    }


    /** 加载结束 */
    UFUNCTION()
    private void OnLoadingFinishHandle()
    {
        FinishLoadingNS();
        if(this.TriggerData.InteractPlayerUID == TaskUtil::GetMyPlayerUID())
        {
            FInteractDeviceData SendData;
            SendData.IntArr.Add(1);
            SendData.IntArr.Add(int32(EExtractionFactoryState::Step3));
            InteractDeviceUtil::GetLocalDeviceComponent(GetWorld()).SendInteractDeviceData(this, SendData);
        }
    }

    private void SetUIVisible(ESlateVisibility InVisible)
    {
        
    }

}
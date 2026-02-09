UCLASS()
class ATrainStationInteractDevice_AS : AInteractStepDeviceBase_AS
{
    // 车站交互设备（新步骤体系 AInteractStepDeviceBase_AS）
    // 目标：用脚本跑通“界面显示→空格确认→界面动画→下一阶段”的通用过渡，并最小接入 DeviceWidget 里的按键小游戏。
    //
    // 约定：
    // - UI 组件（EvacuateStationPanelComp / ReturnRoutePanelComp / TokenProgressWidgetComp / DeviceWidget）均在蓝图中配置 WidgetClass 与显示参数。
    // - 步骤之间不直接 TrySetStep，而是先触发 BP_OnStepTransitionRequested 让你播放动画，动画结束后调用 NotifyStepTransitionFinished 再推进步骤。
    //
    // 典型流程：
    // Step1(显示起始面板) --空格--> 过渡(动画) --> Step2(Token 校验)
    // Step2(Token 通过) ---------------------------> Step3(DeviceWidget 小游戏)
    // Step3(小游戏通过) ---------------------------> Step4(回程面板)
    // Step4(回程面板) --空格--> 过渡(动画) --> Step5(最终动画) --完成--> 结束交互

//#region REGION Var
    UPROPERTY(DefaultComponent, Attach=SceneRoot)
    UWidgetComponent EvacuateStationPanelComp;
    private UWBP_EvacuateStation_Panel_As EvacuateStationPanel;

    UPROPERTY(DefaultComponent, Attach=SceneRoot)
    UWidgetComponent ReturnRoutePanelComp;
    private UWBP_EvacuateStation_ReturnRoute_Panel_AS ReturnRoutePanel;

    private UMissionCom_TokenProgress TokenProgressWidget;

    UPROPERTY(DefaultComponent)
    UTokenConsumptionComponent_AS TokenCheckComp;

    UPROPERTY(DefaultComponent, Attach=MeshScene)
    UStaticMeshComponent MeshComp1;
    UPROPERTY(DefaultComponent, Attach=MeshScene)
    UStaticMeshComponent MeshComp2;
    UPROPERTY(DefaultComponent, Attach=SceneRoot)
    UWidgetComponent DeviceWidget;
    UPROPERTY(DefaultComponent, Attach=SceneRoot)
    UWidgetComponent TokenProgressWidgetComp;

    UPROPERTY(EditAnywhere, Category = "TrainStation")
    private bool bEnableTokenCheck = false;

    private bool bWaitingStepTransition = false;
    private int32 PendingNextStep = -1;

    private UMissionCom_ConfirmBtn MiniGameConfirmBtn;
    private UMissionCom_Progress MiniGameProgress;
    private UCommonActivatableWidgetSwitcher MiniGameWidgetSwitcher;
    private UInteractionPanelBase_AS MiniGameInteractionPanel;
    private bool bStartPanelConfirmPressed = false;
    private bool bReturnPanelConfirmPressed = false;
    private bool bReturnConfirmReady = false;
    private FTimerHandle ShowMiniGameWidgetHandle;
//#endregion REGION Var

//#region REGION Other
    UFUNCTION(BlueprintOverride)
    void BeginPlay() override
    {
        // 设备初始化：缓存各 Widget 指针并把 UI 复位到隐藏状态
        RefreshWidgetRefs();
        Super::BeginPlay();
        ResetClientUI();
    }

    protected void StartInteract() override
    {
        Super::StartInteract();
        ResetClientUI();
    }

    protected void EndInteract() override
    {
        Super::EndInteract();
        ResetClientUI();
    }

    void OnDeviceBeginInteract() override
    {
        Super::OnDeviceBeginInteract();
        if(Neon::IsClientOrStandalone(this))
        {
            // 客户端进入交互后，由 Step 统一驱动 UI 与流程
            StartByStep();
        }
    }

    private void RefreshWidgetRefs()
    {
        // 从蓝图配置的 WidgetComponent 获取 Widget 实例（避免按名 GetComponent）
        if(IsValid(EvacuateStationPanelComp))
            EvacuateStationPanel = Cast<UWBP_EvacuateStation_Panel_As>(EvacuateStationPanelComp.GetWidget());
        else
            EvacuateStationPanel = nullptr;

        if(IsValid(ReturnRoutePanelComp))
            ReturnRoutePanel = Cast<UWBP_EvacuateStation_ReturnRoute_Panel_AS>(ReturnRoutePanelComp.GetWidget());
        else
            ReturnRoutePanel = nullptr;

        if(IsValid(TokenProgressWidgetComp))
            TokenProgressWidget = Cast<UMissionCom_TokenProgress>(TokenProgressWidgetComp.GetWidget());
        else
            TokenProgressWidget = nullptr;

        MiniGameConfirmBtn = nullptr;
        MiniGameProgress = nullptr;
        MiniGameWidgetSwitcher = nullptr;
        MiniGameInteractionPanel = nullptr;
        if(IsValid(DeviceWidget))
        {
            UUserWidget DeviceUI = DeviceWidget.GetWidget();
            MiniGameConfirmBtn = Cast<UMissionCom_ConfirmBtn>(DeviceUI);
            MiniGameProgress = Cast<UMissionCom_Progress>(DeviceUI);
            UInteractionPanelBase_AS Panel = Cast<UInteractionPanelBase_AS>(DeviceUI);
            MiniGameInteractionPanel = Panel;
            if(IsValid(Panel))
                MiniGameWidgetSwitcher = Panel.WidgetSwitcher;
            else
                MiniGameWidgetSwitcher = Cast<UCommonActivatableWidgetSwitcher>(DeviceUI.FindChildWidget(n"WidgetSwitcher"));
        }
    }

    private void ResetClientUI()
    {
        if(!Neon::IsClientOrStandalone(this))
            return;

        System::ClearAndInvalidateTimerHandle(ShowMiniGameWidgetHandle);

        RefreshWidgetRefs();

        bStartPanelConfirmPressed = false;
        if(IsValid(EvacuateStationPanel) && IsValid(EvacuateStationPanel.WBP_MissionCom_ConfirmBtn))
            EvacuateStationPanel.WBP_MissionCom_ConfirmBtn.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Out);

        bReturnPanelConfirmPressed = false;
        if(IsValid(ReturnRoutePanel) && IsValid(ReturnRoutePanel.WBP_MissionCom_ConfirmBtn))
            ReturnRoutePanel.WBP_MissionCom_ConfirmBtn.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Out);

        if(IsValid(MiniGameInteractionPanel))
            MiniGameInteractionPanel.OnSubPanelFinished.Clear();

        if(IsValid(EvacuateStationPanel))
            EvacuateStationPanel.SetVisibility(ESlateVisibility::Collapsed);
        if(IsValid(ReturnRoutePanel))
            ReturnRoutePanel.SetVisibility(ESlateVisibility::Collapsed);
        if(IsValid(TokenProgressWidget))
            TokenProgressWidget.SetVisibility(ESlateVisibility::Collapsed);
        if(IsValid(DeviceWidget))
            DeviceWidget.SetHiddenInGame(true);
        ReturnRoutePanelComp.SetHiddenInGame(true);
    }
//#endregion REGION Other

//#region REGION Step
    void StartByStep() override
    {
        // 进入某个步骤：只负责“显示/隐藏哪些 UI + 启动该步骤的关键流程”，动画过渡由 BP_OnStepTransitionRequested 触发。
        //
        // 示例：在蓝图动画结束时推进步骤（不会要求你写蓝图逻辑，只需要在动画 Finished 里调用即可）
        // NotifyStepTransitionFinished(); // 动画播完后进入 PendingNextStep
        Super::StartByStep();

        if(!Neon::IsClientOrStandalone(this))
            return;

        bWaitingStepTransition = false;
        PendingNextStep = -1;

        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{GetName()}::StartByStep Step:{Step} NetMode:{NetMode}");

        if(Step == 1)
        {
            // Step1：显示起始面板（WBP_EvacuateStation_Panel），等待空格触发过渡动画 → Step2
            ResetClientUI();
            if(IsValid(EvacuateStationPanel))
                EvacuateStationPanel.SetShowTitle(true);
            if(IsValid(EvacuateStationPanel))
                EvacuateStationPanel.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            if(IsValid(DeviceWidget))
                DeviceWidget.SetHiddenInGame(true);
            ApplyStartPanelTitleFromCfg_Local();
            PrepareStartPanelConfirmBtn_Local();
            BP_OnStepEntered(Step);
        }
        else if(Step == 2)
        {
            // Step2：在起始面板子节点下播放认证动画（WBP_MissionCom_Authentication_Start）
            if(IsValid(EvacuateStationPanel))
                EvacuateStationPanel.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            if(IsValid(ReturnRoutePanel))
                ReturnRoutePanel.SetVisibility(ESlateVisibility::Collapsed);
            if(IsValid(DeviceWidget))
                DeviceWidget.SetHiddenInGame(true);
            BP_OnStepEntered(Step);
            StartAuthenticationAnim_Local();
        }
        else if(Step == 3)
        {
            // Step3：DeviceWidget 小游戏阶段
            // 推荐最小接入：
            // - 让 DeviceWidget 的 WidgetClass 指向 UMissionCom_ConfirmBtn 或 UMissionCom_Progress（它们自带 KeyPress(InputTag)）
            // - 本脚本会在 Step3 把输入转发给 KeyPress，并在 ConfirmBtn 的 Out 动画完成后自动调用 NotifyKeyMiniGameFinished(true)
            if(IsValid(TokenProgressWidget))
                TokenProgressWidget.SetVisibility(ESlateVisibility::Collapsed);
            if(IsValid(EvacuateStationPanel))
                EvacuateStationPanel.SetVisibility(ESlateVisibility::Collapsed);
            if(IsValid(ReturnRoutePanel))
                ReturnRoutePanel.SetVisibility(ESlateVisibility::Collapsed);

            PrepareMiniGameWidget();
            RequestShowMiniGameWidgetNextFrame_Local();
            BP_OnStepEntered(Step);
        }
        else if(Step == 4)
        {
            // Step4：显示回程面板（WBP_EvacuateStation_ReturnRoute_Panel），等待空格触发过渡动画 → Step5
            ReturnRoutePanelComp.SetHiddenInGame(false);
            if(IsValid(EvacuateStationPanel))
                EvacuateStationPanel.SetVisibility(ESlateVisibility::Collapsed);
            if(IsValid(ReturnRoutePanel))
                ReturnRoutePanel.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            if(IsValid(DeviceWidget))
                DeviceWidget.SetHiddenInGame(true);
            StartReturnRouteEnterFlow_Local();
            BP_OnStepEntered(Step);
        }
        else if(Step == 5)
        {
            // Step5：最终动画阶段（你在 BP_OnStepEntered(5) 播放进度条最终动画，播完调用 NotifyReturnRouteFinalAnimFinished 结束交互）
            if(IsValid(ReturnRoutePanel))
                ReturnRoutePanel.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            if(IsValid(DeviceWidget))
                DeviceWidget.SetHiddenInGame(true);
            BP_OnStepEntered(Step);
            NotifyReturnRouteFinalAnimFinished();
        }
        else
        {
            BP_OnStepEntered(Step);
        }
    }
//#endregion REGION Step

    private UTrainStationInteractDeviceConfig GetTrainStationCfg() const
    {
        return Cast<UTrainStationInteractDeviceConfig>(DACfg);
    }

    private void ApplyStartPanelTitleFromCfg_Local()
    {
        if(!IsLocalInteractingClient())
            return;

        UTrainStationInteractDeviceConfig Cfg = GetTrainStationCfg();
        if(!IsValid(Cfg) || !IsValid(EvacuateStationPanel))
            return;

        EvacuateStationPanel.SetStage2TitleKeys(Cfg.StartTitleTextKey2, Cfg.StartDetailsTextKey2);

        if(IsValid(EvacuateStationPanel.WBP_MissionCom_StartTitle))
        {
            EvacuateStationPanel.WBP_MissionCom_StartTitle.SetTitleByTextId(Cfg.StartTitleTextKey1, Cfg.StartDetailsTextKey1, "01");
            return;
        }

        if(!Cfg.StartTitleTextKey1.IsEmpty() || !Cfg.StartDetailsTextKey1.IsEmpty())
            EvacuateStationPanel.SetTitle(Cfg.StartTitleTextKey1, Cfg.StartDetailsTextKey1, "01");
    }

    private void ApplyReturnPanelTitleFromCfg_Local()
    {
        if(!IsLocalInteractingClient())
            return;

        UTrainStationInteractDeviceConfig Cfg = GetTrainStationCfg();
        if(!IsValid(Cfg) || !IsValid(ReturnRoutePanel))
            return;

        ReturnRoutePanel.SetTitleKeys(Cfg.ReturnTitleTextKey, Cfg.ReturnDetailsTextKey1, Cfg.ReturnDetailsTextKey2);
        ReturnRoutePanel.ApplyTitleStage1();
    }

    private void StartReturnRouteEnterFlow_Local()
    {
        if(!IsLocalInteractingClient())
            return;
        if(Step != 4)
            return;

        bReturnConfirmReady = false;
        bReturnPanelConfirmPressed = false;

        RefreshWidgetRefs();
        if(!IsValid(ReturnRoutePanel))
            return;

        if(IsValid(ReturnRoutePanel.WBP_MissionCom_ConfirmBtn))
            ReturnRoutePanel.WBP_MissionCom_ConfirmBtn.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Out);

        ApplyReturnPanelTitleFromCfg_Local();
        ReturnRoutePanel.SetConfirmVisible(false);
        ReturnRoutePanel.SetReturnRouteFramesVisible(true);

        FWidgetAnimationDynamicEvent Delegate;
        Delegate.BindUFunction(this, n"OnReturnRouteEnterAnimFinished");
        ReturnRoutePanel.PlayEnterAnim(Delegate);
    }

    UFUNCTION()
    private void OnReturnRouteEnterAnimFinished()
    {
        if(!IsLocalInteractingClient())
            return;
        if(Step != 4)
            return;

        bReturnConfirmReady = true;

        if(IsValid(ReturnRoutePanel))
        {
            ReturnRoutePanel.ApplyTitleStage2();
            ReturnRoutePanel.SetConfirmVisible(true);
        }

        PrepareReturnPanelConfirmBtn_Local();
    }

    private void RequestShowMiniGameWidgetNextFrame_Local()
    {
        if(!IsLocalInteractingClient())
            return;
        if(Step != 3)
            return;
        if(!IsValid(DeviceWidget))
            return;

        DeviceWidget.SetHiddenInGame(true);

        System::ClearAndInvalidateTimerHandle(ShowMiniGameWidgetHandle);
        ShowMiniGameWidgetHandle = System::SetTimerByName(this, n"ShowMiniGameWidgetNextFrame_Local", 0.01f, false);
    }

    UFUNCTION()
    private void ShowMiniGameWidgetNextFrame_Local()
    {
        if(!IsLocalInteractingClient())
            return;
        if(Step != 3)
            return;
        if(!IsValid(DeviceWidget))
            return;

        PrepareMiniGameWidget();
        DeviceWidget.SetHiddenInGame(false);
    }

//#region REGION Transition
    private bool IsLocalInteractingClient() const
    {
        // 仅允许“发起交互的本地客户端”驱动换步，避免其他客户端误触发流程
        if(NetMode == ENetMode::NM_Standalone)
            return true;
        if(NetMode != ENetMode::NM_Client)
            return false;
        return InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld());
    }

    private void RequestStepTransition(int32 InNextStep, FGameplayTag InTriggerTag)
    {
        // 请求“步骤过渡”：
        // - 这里不直接 TrySetStep
        // - 先通知蓝图播放对应动画（BP_OnStepTransitionRequested）
        // - 动画完成后由蓝图调用 NotifyStepTransitionFinished 再真正推进步骤
        //
        // 示例（动画完成回调里调用）：
        // NotifyStepTransitionFinished(); // 使用 PendingNextStep
        // NotifyStepTransitionFinished(2); // 显式指定要进入的步骤
        if(!IsLocalInteractingClient())
            return;

        if(bWaitingStepTransition)
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{GetName()}::RequestStepTransition ignored (waiting) Step:{Step} PendingNextStep:{PendingNextStep}");
            return;
        }

        bWaitingStepTransition = true;
        PendingNextStep = InNextStep;
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{GetName()}::RequestStepTransition Step:{Step} -> {InNextStep} Tag:{InTriggerTag}");
        BP_OnStepTransitionRequested(Step, InNextStep, InTriggerTag);
    }

    UFUNCTION(BlueprintCallable)
    void NotifyStepTransitionFinished(int32 InNextStep = -1)
    {
        // 由蓝图在“过渡动画完成”时调用，用于推进步骤
        // 示例：NotifyStepTransitionFinished(); // 动画完成后进入下一步
        if(!IsLocalInteractingClient())
            return;

        int32 NextStep = InNextStep;
        if(NextStep <= 0)
            NextStep = PendingNextStep;

        bWaitingStepTransition = false;
        PendingNextStep = -1;

        if(NextStep <= 0)
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"{GetName()}::NotifyStepTransitionFinished invalid NextStep Step:{Step}");
            return;
        }

        TrySetStep(NextStep);
    }
//#endregion REGION Transition

//#region REGION Authentication
    private void StartAuthenticationAnim_Local()
    {
        if(!IsLocalInteractingClient())
            return;
        if(Step != 2)
            return;

        RefreshWidgetRefs();

        UTrainStationInteractDeviceConfig Cfg = GetTrainStationCfg();
        if(IsValid(Cfg) && IsValid(EvacuateStationPanel))
            EvacuateStationPanel.SetStage2TitleKeys(Cfg.StartTitleTextKey2, Cfg.StartDetailsTextKey2);

        if(IsValid(TokenProgressWidget))
            TokenProgressWidget.SetVisibility(ESlateVisibility::Collapsed);

        if(!IsValid(EvacuateStationPanel) || !IsValid(EvacuateStationPanel.WBP_MissionCom_Authentication_Start))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"{GetName()}::StartAuthenticationAnim_Local AuthenticationStart missing");
            TrySetStep(3);
            return;
        }

        FWidgetAnimationDynamicEvent Delegate;
        Delegate.BindUFunction(this, n"OnAuthenticationStartFinished");
        EvacuateStationPanel.PlayAuthenticationSequence(Delegate);

        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{GetName()}::StartAuthenticationAnim_Local PlayAuthenticationSequence");
    }

    UFUNCTION()
    private void OnAuthenticationStartFinished()
    {
        if(!IsLocalInteractingClient())
            return;
        if(Step != 2)
            return;

        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{GetName()}::OnAuthenticationStartFinished");
        TrySetStep(3);
    }
//#endregion REGION Authentication

//#region REGION StartPanelConfirm
    private void PrepareStartPanelConfirmBtn_Local()
    {
        if(!IsLocalInteractingClient())
            return;

        RefreshWidgetRefs();
        if(!IsValid(EvacuateStationPanel) || !IsValid(EvacuateStationPanel.WBP_MissionCom_ConfirmBtn))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Warning, f"{GetName()}::PrepareStartPanelConfirmBtn_Local ConfirmBtn missing");
            return;
        }

        bStartPanelConfirmPressed = false;

        UMissionCom_ConfirmBtn ConfirmBtn = EvacuateStationPanel.WBP_MissionCom_ConfirmBtn;
        ConfirmBtn.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Out);

        FMO_ConfirmBtnData Data;
        UTrainStationInteractDeviceConfig Cfg = GetTrainStationCfg();
        if(IsValid(Cfg))
            Data = Cfg.StartConfirmBtnData;

        Data.AnimType = EMO_ProgressAnimType::Start;

        if(!Data.HasInputTag(GameplayTags::InputTag_Interact_Device_Space))
        {
            FMO_ProgramBtn_ItemData KeyItem;
            KeyItem.InputTag = GameplayTags::InputTag_Interact_Device_Space;
            Data.ProgramBtnDataArr.Add(KeyItem);
        }

        ConfirmBtn.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        ConfirmBtn.SetData(Data);

        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{GetName()}::PrepareStartPanelConfirmBtn_Local Tags:{Data.ProgramBtnDataArr.Num()}");
    }

    private bool TryHandleStartPanelConfirmInput_Local(const FGameplayTag& InputTag)
    {
        if(!IsLocalInteractingClient())
            return false;
        if(Step != 1)
            return false;
        if(bStartPanelConfirmPressed)
            return true;

        if(!IsValid(EvacuateStationPanel) || !IsValid(EvacuateStationPanel.WBP_MissionCom_ConfirmBtn))
            return false;

        UMissionCom_ConfirmBtn ConfirmBtn = EvacuateStationPanel.WBP_MissionCom_ConfirmBtn;

        FWidgetAnimationDynamicEvent Delegate;
        Delegate.BindUFunction(this, n"OnStartPanelConfirmBtnOutFinished");
        ConfirmBtn.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Out);
        ConfirmBtn.BindToAnimFinishedBy(EMO_ProgressAnimType::Out, Delegate);

        if(!ConfirmBtn.KeyPress(InputTag, true))
        {
            ConfirmBtn.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Out);
            return false;
        }

        bStartPanelConfirmPressed = true;
        return true;
    }

    UFUNCTION()
    private void OnStartPanelConfirmBtnOutFinished()
    {
        if(IsValid(EvacuateStationPanel) && IsValid(EvacuateStationPanel.WBP_MissionCom_ConfirmBtn))
            EvacuateStationPanel.WBP_MissionCom_ConfirmBtn.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Out);

        bStartPanelConfirmPressed = false;

        if(!IsLocalInteractingClient())
            return;
        if(Step != 1)
            return;

        TrySetStep(2);
    }
//#endregion REGION StartPanelConfirm

//#region REGION ReturnPanelConfirm
    private void PrepareReturnPanelConfirmBtn_Local()
    {
        if(!IsLocalInteractingClient())
            return;

        RefreshWidgetRefs();
        if(!IsValid(ReturnRoutePanel) || !IsValid(ReturnRoutePanel.WBP_MissionCom_ConfirmBtn))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Warning, f"{GetName()}::PrepareReturnPanelConfirmBtn_Local ConfirmBtn missing");
            return;
        }

        bReturnPanelConfirmPressed = false;

        UMissionCom_ConfirmBtn ConfirmBtn = ReturnRoutePanel.WBP_MissionCom_ConfirmBtn;
        ConfirmBtn.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Out);

        FMO_ConfirmBtnData Data;
        UTrainStationInteractDeviceConfig Cfg = GetTrainStationCfg();
        if(IsValid(Cfg))
            Data = Cfg.ReturnConfirmBtnData;

        Data.AnimType = EMO_ProgressAnimType::Start;

        if(!Data.HasInputTag(GameplayTags::InputTag_Interact_Device_Space))
        {
            FMO_ProgramBtn_ItemData KeyItem;
            KeyItem.InputTag = GameplayTags::InputTag_Interact_Device_Space;
            Data.ProgramBtnDataArr.Add(KeyItem);
        }

        ConfirmBtn.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        ConfirmBtn.SetData(Data);
    }

    private bool TryHandleReturnPanelConfirmInput_Local(const FGameplayTag& InputTag)
    {
        if(!IsLocalInteractingClient())
            return false;
        if(Step != 4)
            return false;
        if(!bReturnConfirmReady)
            return false;
        if(bReturnPanelConfirmPressed)
            return true;

        if(!IsValid(ReturnRoutePanel) || !IsValid(ReturnRoutePanel.WBP_MissionCom_ConfirmBtn))
            return false;

        UMissionCom_ConfirmBtn ConfirmBtn = ReturnRoutePanel.WBP_MissionCom_ConfirmBtn;

        FWidgetAnimationDynamicEvent Delegate;
        Delegate.BindUFunction(this, n"OnReturnPanelConfirmBtnOutFinished");
        ConfirmBtn.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Out);
        ConfirmBtn.BindToAnimFinishedBy(EMO_ProgressAnimType::Out, Delegate);

        if(!ConfirmBtn.KeyPress(InputTag, true))
        {
            ConfirmBtn.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Out);
            return false;
        }

        bReturnPanelConfirmPressed = true;
        return true;
    }

    UFUNCTION()
    private void OnReturnPanelConfirmBtnOutFinished()
    {
        if(IsValid(ReturnRoutePanel) && IsValid(ReturnRoutePanel.WBP_MissionCom_ConfirmBtn))
            ReturnRoutePanel.WBP_MissionCom_ConfirmBtn.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Out);

        bReturnPanelConfirmPressed = false;

        if(!IsLocalInteractingClient())
            return;
        if(Step != 4)
            return;

        if(IsValid(ReturnRoutePanel))
            ReturnRoutePanel.SetConfirmVisible(false);

        StartReturnRoutePanelSequence_Local();
    }

    private bool StartReturnRoutePanelSequence_Local()
    {
        if(!IsLocalInteractingClient())
            return false;
        if(Step != 4)
            return false;
        if(!IsValid(ReturnRoutePanel))
            return false;

        bReturnConfirmReady = false;

        FWidgetAnimationDynamicEvent Delegate;
        Delegate.BindUFunction(this, n"OnReturnRoutePanelSequenceFinished");
        ReturnRoutePanel.PlayExitSequence(Delegate);
        return true;
    }

    UFUNCTION()
    private void OnReturnRoutePanelSequenceFinished()
    {
        if(!IsLocalInteractingClient())
            return;
        if(Step != 4)
            return;

        TrySetStep(5);
    }
//#endregion REGION ReturnPanelConfirm

//#region REGION MiniGame
    private void BindMiniGameInteractionPanel()
    {
        RefreshWidgetRefs();
        if(!IsValid(MiniGameInteractionPanel))
            return;

        MiniGameInteractionPanel.OnSubPanelFinished.Clear();
        MiniGameInteractionPanel.OnSubPanelFinished.BindUFunction(this, n"OnMiniGameInteractionPanelFinished");
    }

    UFUNCTION()
    private void OnMiniGameInteractionPanelFinished(bool bSuccess)
    {
        if(!IsLocalInteractingClient())
            return;
        if(Step != 3)
            return;

        NotifyKeyMiniGameFinished(bSuccess);
    }

    private void TrySwitchDeviceWidgetToInputSubPanel()
    {
        if(!IsValid(DeviceWidget))
            return;

        UUserWidget DeviceUI = DeviceWidget.GetWidget();
        if(!IsValid(DeviceUI))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"{GetName()}::TrySwitchDeviceWidgetToInputSubPanel DeviceUI is null");
            return;
        }

        RefreshWidgetRefs();

        if(!IsValid(MiniGameWidgetSwitcher))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"{GetName()}::TrySwitchDeviceWidgetToInputSubPanel WidgetSwitcher not found");
            return;
        }

        UWidget InputSubPanelWidget = DeviceUI.FindChildWidget(n"WBP_InputSubPanel");
        if(!IsValid(InputSubPanelWidget))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"{GetName()}::TrySwitchDeviceWidgetToInputSubPanel WBP_InputSubPanel not found");
            return;
        }

        int32 TargetIndex = MiniGameWidgetSwitcher.GetChildIndex(InputSubPanelWidget);
        if(TargetIndex < 0)
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"{GetName()}::TrySwitchDeviceWidgetToInputSubPanel invalid index:{TargetIndex}");
            return;
        }

        MiniGameWidgetSwitcher.SetActiveWidgetIndex(TargetIndex);
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{GetName()}::TrySwitchDeviceWidgetToInputSubPanel switch to index:{TargetIndex}");
    }

    private void PrepareMiniGameWidget()
    {
        // Step3 初始化小游戏 Widget 的绑定/状态
        // 最小推荐：DeviceWidget.WidgetClass 配为 UMissionCom_ConfirmBtn，并在其配置里设置需要的按键序列/提示
        RefreshWidgetRefs();
        TrySwitchDeviceWidgetToInputSubPanel();
        BindMiniGameInteractionPanel();

        if(IsValid(MiniGameConfirmBtn))
        {
            MiniGameConfirmBtn.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Out);
        }

        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{GetName()}::PrepareMiniGameWidget ConfirmBtn:{IsValid(MiniGameConfirmBtn)} Progress:{IsValid(MiniGameProgress)}");
    }

    private bool TryHandleMiniGameInput_Local(const FGameplayTag& InputTag)
    {
        // 将输入最小转发给 DeviceWidget 内置的 KeyPress，实现“无需蓝图逻辑”的小游戏输入接入
        // - UMissionCom_ConfirmBtn：KeyPress(InputTag, true)，并在 Out 动画结束后自动判定成功
        // - UMissionCom_Progress：KeyPress(InputTag)（仅负责按键反馈，是否结束由你后续按需求扩展）
        //
        // 示例：在 Step3 下按下某个键时自动转发
        // TryHandleMiniGameInput_Local(GameplayTags::InputTag_Interact_Device_A);
        if(!IsLocalInteractingClient())
            return false;

        if(IsValid(MiniGameConfirmBtn))
        {
            if(MiniGameConfirmBtn.KeyPress(InputTag, true))
            {
                FWidgetAnimationDynamicEvent Delegate;
                Delegate.BindUFunction(this, n"OnMiniGameConfirmBtnOutFinished");
                MiniGameConfirmBtn.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Out);
                MiniGameConfirmBtn.BindToAnimFinishedBy(EMO_ProgressAnimType::Out, Delegate);
                return true;
            }
            return false;
        }

        if(IsValid(MiniGameProgress))
        {
            return MiniGameProgress.KeyPress(InputTag);
        }

        return false;
    }

    UFUNCTION()
    private void OnMiniGameConfirmBtnOutFinished()
    {
        // ConfirmBtn “Out 动画结束”视为小游戏成功（最小跑通版本）
        if(IsValid(MiniGameConfirmBtn))
            MiniGameConfirmBtn.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Out);

        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{GetName()}::OnMiniGameConfirmBtnOutFinished");
        NotifyKeyMiniGameFinished(true);
    }
//#endregion REGION MiniGame

//#region REGION Input
    private void Input_Pressed_AllClient(FGameplayTag InputTag) override
    {
        // 步骤输入入口（来自 AInteractStepDeviceBase_AS 的输入同步）
        // - Step1/Step4：空格触发过渡动画请求
        // - Step3：转发给小游戏 DeviceWidget（最小接入），然后再回落到 BP_OnMiniGameInputPressed 作为可扩展点
        if(NetMode != ENetMode::NM_Client)
            return;

        if(Step == 1)
        {
            if(InputTag == GameplayTags::InputTag_Interact_Device_Space)
            {
                if(TryHandleStartPanelConfirmInput_Local(InputTag))
                    return;
                EvacuateStationPanelComp.SetVisibility(false);
                RequestStepTransition(2, InputTag);
            }
        }
        else if(Step == 3)
        {
            if(!IsLocalInteractingClient())
                return;

            bool bHandledByMiniGame = false;
            if(IsValid(MiniGameInteractionPanel))
            {
                FInputActionInstance DummyInput;
                MiniGameInteractionPanel.Input_InteractPressed(DummyInput, InputTag);
                bHandledByMiniGame = true;
            }
            else
            {
                bHandledByMiniGame = TryHandleMiniGameInput_Local(InputTag);
            }
            if(!bHandledByMiniGame)
                BP_OnMiniGameInputPressed(InputTag);
        }
        else if(Step == 4)
        {
            if(InputTag == GameplayTags::InputTag_Interact_Device_Space)
            {
                TryHandleReturnPanelConfirmInput_Local(InputTag);
            }
        }
    }

    private void Input_Released_AllClient(FGameplayTag InputTag) override
    {
        if(NetMode != ENetMode::NM_Client)
            return;

        if(Step == 3)
        {
            if(!IsLocalInteractingClient())
                return;

            if(IsValid(MiniGameInteractionPanel))
            {
                FInputActionInstance DummyInput;
                MiniGameInteractionPanel.Input_InteractReleased(DummyInput, InputTag);
                return;
            }
            BP_OnMiniGameInputReleased(InputTag);
        }
    }
//#endregion REGION Input

//#region REGION Blueprint
    UFUNCTION(BlueprintEvent)
    void BP_OnStepEntered(int32 InStep)
    {
        // 每次进入步骤都会调用：
        // - 建议只做“动画播放/界面细节显隐”的轻量操作（不做流程推进）
        //
        // 示例：
        // - InStep==1：显示起始面板的部分 UI
        // - InStep==2：播放认证 UI 细节动画（StartAuthenticationAnim_Local 负责播放 WBP_MissionCom_Authentication_Start）
        // - InStep==4：切换到回程面板并播放“进度条切换”动画
        // - InStep==5：播放最终进度条动画，动画结束调用 NotifyReturnRouteFinalAnimFinished()

    }

    UFUNCTION(BlueprintEvent)
    void BP_OnMiniGameInputPressed(FGameplayTag InputTag)
    {
        // 小游戏输入扩展点：
        // - 如果你未来不用 UMissionCom_ConfirmBtn/UMissionCom_Progress，而是自定义 Widget，可在这里处理 InputTag
        //
        // 示例：自定义 Widget 里提供一个函数 OnMiniGameInput(FGameplayTag)，在这里调用它
    }

    UFUNCTION(BlueprintEvent)
    void BP_OnMiniGameInputReleased(FGameplayTag InputTag)
    {
    }

    UFUNCTION(BlueprintEvent)
    void BP_OnStepTransitionRequested(int32 FromStep, int32 ToStep, FGameplayTag TriggerTag)
    {
        // “步骤过渡动画”入口：这里播放 FromStep -> ToStep 的过渡动画
        // 动画播完后调用 NotifyStepTransitionFinished(ToStep) 推进到下一步
        //
        // 示例（在蓝图动画 Finished 里调用）：
        // NotifyStepTransitionFinished(ToStep); // 过渡动画完成，推进步骤
        NotifyStepTransitionFinished(ToStep);
    }

    UFUNCTION(BlueprintCallable)
    void NotifyKeyMiniGameFinished(bool bSuccess)
    {
        // 小游戏结束回调：由脚本/Widget 调用，用于推进步骤
        // 示例：NotifyKeyMiniGameFinished(true); // 小游戏成功进入回程面板
        if(!bSuccess)
        {
            TrySetStep(1);
            return;
        }

        TrySetStep(4);
    }

    UFUNCTION(BlueprintCallable)
    void NotifyReturnRouteFinalAnimFinished()
    {
        // 最终动画结束回调：由蓝图在“列车进度条最终动画播完”时调用，用于结束交互
        // 示例：NotifyReturnRouteFinalAnimFinished(); // 结束交互并退出 UI
        if(!InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
            return;

        UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(IsValid(InteractComp))
        {
            InteractDeviceUtil::SendEventTagToTaskStateTree(GameplayTags::Event_StateTree_Task_FinishActorInteraction, this);
            InteractComp.TryEndInteract_Server(this, TriggerData.InteractPlayerUID);
        }
        else
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"{GetName()}::NotifyReturnRouteFinalAnimFinished InteractComp is null");
    }
//#endregion REGION Blueprint
}

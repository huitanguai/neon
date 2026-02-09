enum EMoveType
{
    None,
    Up,
    Down
}

struct FSonarData
{
    UPROPERTY()
    FTransform Transform;

    UPROPERTY()
    UNiagaraSystem NSAsset; 

    UPROPERTY()
    float SCALE_1;
}

struct FCircleData
{
    UPROPERTY()
    UNiagaraSystem NSAsset; 

    UPROPERTY()
    float All_scale;
}


UCLASS()
class ACollectInteractDevice_AS : AInteractDeviceCompatibleBase_AS
{
	/** 交互步骤1 */
    UPROPERTY(DefaultComponent, EditAnywhere)
    UNiagaraComponent Base;
    UPROPERTY(DefaultComponent, EditAnywhere)
    UNiagaraComponent Sonar;
    UPROPERTY(DefaultComponent, EditAnywhere)
    UNiagaraComponent Circle01;
    UPROPERTY(DefaultComponent, EditAnywhere)
    UNiagaraComponent Circle02;
    UPROPERTY(DefaultComponent, EditAnywhere)
    UNiagaraComponent Circle03;
    UPROPERTY(DefaultComponent)
    UWidgetComponent Widget01;
    UPROPERTY(DefaultComponent)
    UWidgetComponent Widget02;
    UPROPERTY(DefaultComponent)
    UWidgetComponent Widget03;
    UPROPERTY(DefaultComponent)
    UWidgetComponent Step1_DeviceWidget;

    private UAkAudioEvent RightSound;
    private UAkAudioEvent WrongSound;
    private TArray<FVector2D> InteractRange;
    private TArray<FGameplayTag> InputTagCfg;
    private TArray<FSonarData> SonarCfg;
    private TArray<FCircleData> CircleCfg;
    private TArray<FGameplayTag> InputTagCfgApply = TArray<FGameplayTag>();
    private int32 Step = 1;
    private float CurNiagaraTime = 0.f;
    private float TotalNiagaraTime = 2.5f;
    bool bCanInput = true;

    /** 交互步骤2 */
    UPROPERTY(DefaultComponent)
    UWidgetComponent Step2_DeviceWidget;
    private FGameplayTag UpInputTag = GameplayTags::InputTag_Interact_Device_W;
    private FGameplayTag DownInputTag = GameplayTags::InputTag_Interact_Device_S;
    private float MoveSpeed = 100.f;
    private FVector2D MoveRange = FVector2D(100.f, 450.f);
    FTimerHandle CircleTH;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TArray<TObjectPtr<UNiagaraComponent>> testlist;


    ACollectInteractDevice_AS()
    {
    }

    UFUNCTION(BlueprintOverride)
    void ConstructionScript()
    {
        Super::ConstructionScript();
        ResetWidgetAndNiagara();
    }

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        Super::Tick(DeltaSeconds);
        
        if(SaveInteractData.Step == 0)
        {
            Tick_Step1(DeltaSeconds);
        }
        else if(SaveInteractData.Step == 1)
        {
            Tick_Step2(DeltaSeconds);
        }
    }

    void OnDataAssetCfgLoaded(UObject LoadedObject) override
    {
        Super::OnDataAssetCfgLoaded(LoadedObject);
        if(LoadedObject == nullptr)
        {
            Error("InteractDeviceUtil::OnDataAssetCfgLoaded: LoadedObject is null");
            return;
        }
        UCollectInteractDeviceConfig DataAssetCfg = Cast<UCollectInteractDeviceConfig>(LoadedObject);
        if(IsValid(DataAssetCfg))
        {
            RightSound = DataAssetCfg.RightSound;
            WrongSound = DataAssetCfg.WrongSound;
            InteractRange = DataAssetCfg.InteractRange;
            InputTagCfg = DataAssetCfg.InputTagCfg;
            SonarCfg = DataAssetCfg.SonarCfg;
            CircleCfg = DataAssetCfg.CircleCfg;
            UpInputTag = DataAssetCfg.UpInputTag;
            DownInputTag = DataAssetCfg.DownInputTag;
            MoveSpeed = DataAssetCfg.MoveSpeed;
            MoveRange = DataAssetCfg.MoveRange;
        }
        else
        {
            Error("InteractDeviceUtil::OnDataAssetCfgLoaded: LoadedObject is not UCollectInteractDeviceConfig");
        }
    }

    void Input_InteractDevicePressed(FInputActionInstance InputActionInstance, FGameplayTag InputTag) override
    {
        Super::Input_InteractDevicePressed(InputActionInstance, InputTag);

        if(InputTag == GameplayTags::InputTag_Interact_Device_F)
            return;
        
        UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(!IsValid(InteractComp))
            return;
        
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{this.GetName()} ::Step:{SaveInteractData.Step} Input_InteractDevicePressed(){InputTag.ToString()} Net:{GetWorld().GetNetMode()}");
        if(SaveInteractData.Step == 0)
        {
            InteractComp.AllClient_CollectInteraction_InputPressed_Step(this, 1, true, InputActionInstance, InputTag);
        }
        else if(SaveInteractData.Step >= 1)
        {
            InteractComp.AllClient_CollectInteraction_InputPressed_Step(this, 2, true, InputActionInstance, InputTag);
        }
    }

    void Input_InteractDeviceReleased(FInputActionInstance InputActionInstance, FGameplayTag InputTag) override
    {
        Super::Input_InteractDeviceReleased(InputActionInstance, InputTag);
        
        UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(!IsValid(InteractComp))
            return;

        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{this.GetName()} ::Step:{SaveInteractData.Step} Input_InteractDeviceReleased(){InputTag.ToString()} Net:{GetWorld().GetNetMode()}");
        if(SaveInteractData.Step == 0)
        {
        }
        else if(SaveInteractData.Step >= 1)
        {
            InteractComp.AllClient_CollectInteraction_InputPressed_Step(this, 2, false, InputActionInstance, InputTag);
        }
    }

    void LoadInteractState() override
    {
        StartBy(SaveInteractData.Step);
    }

    void StartInteractState() override
    {
        SaveInteractData.Step = 0;
        LoadInteractState();
    }

    /** 从指定步骤开始交互 */
    void StartBy(int32 InStep)
    {
        SaveInteractData.Step = InStep - 1;
        Next();
    }

    /** 下一步 */
    UFUNCTION()
    void Next()
    {
        SaveInteractData.Step++;
        Log(f"SaveInteractData.Step = {SaveInteractData.Step}");

        if(GetWorld().GetNetMode() != ENetMode::NM_Client)
        {
            return;
        }
        int32 Len = 2;
        if(SaveInteractData.Step >= 0 && SaveInteractData.Step < Len)
        {
            OnStepChange();
        }
        else if(SaveInteractData.Step > 0)
        {
            UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
            if(IsValid(InteractComp))
            {
                //InteractComp.Server_SendUIStateMessage(this, InteractDeviceMessage::DeviceCompleteMsg);
            }
        }
    }

    void RestoreAllInteraction() override
    {
        Super::RestoreAllInteraction();
        
        ResetWidgetAndNiagara();

        Step = 1;
        CurNiagaraTime = 0.f;
        TotalNiagaraTime = 2.5f;
        InputTagCfgApply.Empty();
        Log(f"ACollectInteractionST::RestoreAllInteraction InputTagCfgApply={InputTagCfgApply.Num()}");
    }

    private void ResetWidgetAndNiagara()
    {
        Widget01.SetVisibility(false);
        Widget02.SetVisibility(false);
        Widget03.SetVisibility(false);
        Circle01.SetVisibility(false);
        Circle01.SetAutoActivate(false);
        Circle02.SetVisibility(false);
        Circle02.SetAutoActivate(false);
        Circle03.SetVisibility(false);
        Circle03.SetAutoActivate(false);
        Base.SetNiagaraVariableFloat("All_scale", 0.6);
        Base.SetAutoActivate(false);
        Base.SetTickBehavior(ENiagaraTickBehavior::UseComponentTickGroup);
        Base.SetVisibility(false, true);
        Sonar.SetAutoActivate(false);
        Sonar.SetTickBehavior(ENiagaraTickBehavior::UseComponentTickGroup);
        Sonar.SetVisibility(false, true);
        Step1_DeviceWidget.SetVisibility(false, true);
        Step2_DeviceWidget.SetVisibility(false, true);
    } 

    void OnStepChange()
    {
        if(SaveInteractData.Step == 0)
        {
            Start_Step1();
        }
        else if(SaveInteractData.Step == 1)
        {
            Start_Step2();
        }
    }

//#region REGION 交互步骤1
    /*****************************交互步骤1*****************************/
    void Start_Step1()
    {
        System::SetTimerByName(this, n"Start_Step1_Delay", 1, false);
        
        Base.SetVisibility(true, true);
        Sonar.SetVisibility(true, true);
        
        CurNiagaraTime = 0.f;
        
        Base.Activate(true);
        Sonar.DeactivateImmediate();
        // Sonar.ClearSystemFixedBounds();
        // Sonar.ResetSystem();
        Sonar.Activate(true);
        Step1_DeviceWidget.SetVisibility(true, true);

        if(InputTagCfgApply.IsEmpty())
        {
            InputTagCfgApply = InputTagCfg;
            ShuffleArray_Step1(InputTagCfgApply);
        }
        Step = 1;
        UpdateSonar();
        
        UMissionOperation_StageTips StageTips = Cast<UMissionOperation_StageTips>(Step1_DeviceWidget.GetWidget());
        if(IsValid(StageTips))
        {
            FMO_StageTipsData InData;
            InData.KeyTags = InputTagCfgApply;
            InData.TxtTitle = NeonL10N::GetCodeText("CalibrateInProgress");
            StageTips.SetData(InData);
        }
    }

    UFUNCTION()
    void Start_Step1_Delay()
    {
        Widget01.SetVisibility(true);
        Widget02.SetVisibility(true);
        Widget03.SetVisibility(true);
        Circle01.SetVisibility(true);
        Circle02.SetVisibility(true);
        Circle03.SetVisibility(true);
        Circle01.DeactivateImmediate();
        Circle02.DeactivateImmediate();
        Circle03.DeactivateImmediate();

        UResourceCollection_PointItem PointItem1 = Cast<UResourceCollection_PointItem>(GetKeyWidgetBy_Step1(1));
        UResourceCollection_PointItem PointItem2 = Cast<UResourceCollection_PointItem>(GetKeyWidgetBy_Step1(2));
        UResourceCollection_PointItem PointItem3 = Cast<UResourceCollection_PointItem>(GetKeyWidgetBy_Step1(3));
        if(IsValid(PointItem1) && IsValid(PointItem2) && IsValid(PointItem3))
        {
            FRC_PointItemData InData;
            InData.KeyTag = InputTagCfgApply[0];
            PointItem1.SetData(InData, this);
            InData.KeyTag = InputTagCfgApply[1];
            PointItem2.SetData(InData, this);
            InData.KeyTag = InputTagCfgApply[2];
            PointItem3.SetData(InData, this);
        }
    }

    UFUNCTION()
    void End_Step1()
    {
        UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(IsValid(InteractComp))
            InteractComp.AllClient_CollectInteraction_Next(this);
    }

    void Tick_Step1(float DeltaSeconds)
    {
        if(IsInInteract())
        {
            CurNiagaraTime += DeltaSeconds;
            CurNiagaraTime %= TotalNiagaraTime;

            Base.AdvanceSimulationByTime(DeltaSeconds, 1);
            Base.MarkRenderStateDirty();
        }
    }

    void InputPressed_Step1(FInputActionInstance InputActionInstance, FGameplayTag InputTag)
    {
        Log("InputPressed_Step1");
        if(Step >= 1 && Step <= 3)
            Check_Step1(InputTag);
    }

    void Check_Step1(FGameplayTag InTag)
    {
        if(!bCanInput) return;
        float TotalTime = TotalNiagaraTime;
        float CurrentTime = CurNiagaraTime;
        UResourceCollection_PointItem PointItem = Cast<UResourceCollection_PointItem>(GetKeyWidgetBy_Step1(Step));
        if(!IsValid(PointItem))
            return;
        
        Log(f"CurrentTime = {CurrentTime}");
        if(InputTagCfgApply.IsValidIndex(Step - 1)
        && InTag == InputTagCfgApply[Step - 1] 
        && CurrentTime >= InteractRange[Step - 1].X 
        && CurrentTime <= InteractRange[Step - 1].Y)
        {
            UpdateCircle(Step, true);
            PointItem.PlayAnimComplete();
            Step++;
            UpdateSonar();
            Log(f"Step = {Step}");
            if(Step >= 4)
                System::SetTimerByName(this, n"End_Step1", 1.f, false);

            AkGameplay::PostEvent(RightSound, this, 0);
        }
        else
        {
            UpdateCircle(Step, false);
            PointItem.PlayAnimError();
            UMissionOperation_StageTips StageTips = Cast<UMissionOperation_StageTips>(Step1_DeviceWidget.GetWidget());
            if(IsValid(StageTips))
            {
                StageTips.PlayAnimError();
            }
            AkGameplay::PostEvent(WrongSound, this, 0);
        }
    }

    void UpdateSonar()
    {
        if(SonarCfg.Num() >= 3 && SonarCfg.IsValidIndex(Step - 1))
        {
            CurNiagaraTime = 0.f;
            FSonarData Cfg = SonarCfg[Step - 1];
            Sonar.SetRelativeTransform(Cfg.Transform);
            Sonar.SetAsset(Cfg.NSAsset);
            Sonar.SetVariableFloat(n"SCALE_1", Cfg.SCALE_1);
        }
    }

    void UpdateCircle(int32 InStep, bool bIsActive)
    {
        bCanInput = false;
        int32 Index = InStep - 1 + (bIsActive ? 3 : 0);
        UNiagaraComponent NiaComp = GetCircleBy_Step1(InStep);
        if(CircleCfg.IsValidIndex(Index))
        {
            NiaComp.SetAsset(CircleCfg[Index].NSAsset);
            NiaComp.SetVariableFloat(n"All_scale", CircleCfg[Index].All_scale);
            NiaComp.Activate(true);
            if(!bIsActive)
            {
                if(System::IsTimerActiveHandle(CircleTH))
                {
                    System::ClearTimer(this, "OnCircleEnd");
                }
                CircleTH = System::SetTimerByName(this, n"OnCircleEnd", 2.f, false);
            }
            
            
        }
    }

    UFUNCTION()
    void OnCircleEnd()
    {
        UNiagaraComponent NiaComp = GetCircleBy_Step1(Step);
        if(IsValid(NiaComp))
        {
            NiaComp.DeactivateImmediate();
        }
        bCanInput = true;
    }

    UUserWidget GetKeyWidgetBy_Step1(int32 InStep)
    {
        if(InStep == 1)
            return Widget01.GetWidget();
        else if(InStep == 2)
            return Widget02.GetWidget();
        
        return Widget03.GetWidget();
    }
    
    UNiagaraComponent GetCircleBy_Step1(int32 InStep)
    {
        if(InStep == 1)
            return Circle01;
        else if(InStep == 2)
            return Circle02;
        
        return Circle03;
    }

    void ShuffleArray_Step1(TArray<FGameplayTag>& Array)
    {
        if(Array.Num() <= 0)
            return;

        while(true)
        {
            int32 Index_1 = Math::RandRange(0, 2);
            int32 Index_2 = Math::RandRange(0, 2);
            if (Index_1 != Index_2)
            {
                Array.Swap(Index_1, Index_2);
                break;
            }
        }
    }
//#endregion REGION 交互步骤1

//#region REGION 交互步骤2
    /*****************************交互步骤2*****************************/
    UResourceCollection_Main RC_Main = nullptr;
    void Start_Step2()
    {
        Step1_DeviceWidget.SetVisibility(false, true);
        Widget01.SetVisibility(false, true);
        Widget02.SetVisibility(false, true);
        Widget03.SetVisibility(false, true);
        Circle01.SetVisibility(false, true);
        Circle02.SetVisibility(false, true);
        Circle03.SetVisibility(false, true);
        Base.SetVisibility(false, true);
        Sonar.SetVisibility(false, true);
        Circle01.DeactivateImmediate();
        Circle02.DeactivateImmediate();
        Circle03.DeactivateImmediate();
        Base.DeactivateImmediate();
        Sonar.DeactivateImmediate();

        Step2_DeviceWidget.SetVisibility(true, true);
        RC_Main = Cast<UResourceCollection_Main>(Step2_DeviceWidget.GetWidget());
        if(IsValid(RC_Main))
        {
            FRC_MainData InData;
            InData.Ddevice = this;
            InData.DownInputTag = DownInputTag;
            InData.UpInputTag = UpInputTag;
            InData.MoveRange = MoveRange;
            InData.MoveSpeed = MoveSpeed;

            InData.MO_StageTipsData.ParentUI = nullptr;
            InData.MO_StageTipsData.KeyTags.Empty();
            InData.MO_StageTipsData.KeyTags.Add(GameplayTags::InputTag_Interact_Device_W);
            InData.MO_StageTipsData.KeyTags.Add(GameplayTags::InputTag_Interact_Device_S);
            InData.MO_StageTipsData.TxtTitle = NeonL10N::GetCodeText("CalibrateAcquisitionDepth");
            InData.RC_TipsData.State = 1;
            
            RC_Main.SetData(InData);
        }
    }

    void End_Step2()
    {
        Next();
        //TODO： 任务树 任务上报
        if(IsValid(UTaskDataProvider::Get().GetTaskData(GetOuterLevelInstanceOwnerTaskActorGuid())))
        {
            //StateTree     发送交互第一步交互结束
            DeactiveDevice(true);
            Log(f"ACollectInteraction_ST::Next Neon::InteractionToASEvent  StateTree_Task_FinishActorInteraction");
            if(IsValid(RC_Main))
            {
                RC_Main.bUpdateProgress = true;
            }
        }
        UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(IsValid(InteractComp))
            InteractComp.AllClient_CollectInteraction_Next(this);
    }

    void Tick_Step2(float DeltaSeconds)
    {
        
    }

    void InputPressed_Step2(FInputActionInstance InputActionInstance, FGameplayTag InputTag)
    {
        Log("InputPressed_Step2");
        if(IsValid(RC_Main))
            RC_Main.InputPressed(InputActionInstance, InputTag);
    }

    void InputReleased_Step2(FInputActionInstance InputActionInstance, FGameplayTag InputTag)
    {
        if(IsValid(RC_Main))
            RC_Main.InputReleased(InputActionInstance, InputTag);
    }
//#endregion REGION 交互步骤2

//#region REGION 任务状态树
    //TODO: ZLY
	// UFUNCTION(BlueprintOverride, Meta=(nosupercall))
	// void OnReciveInteractionTag(FGameplayTag GameTag, FTaskMessageStruct InStruct)
	// {
 	// 	if(ActorId == InStruct.ItemActorId)
    //     {
            
	// 		if(Step == 1)
	// 		{
	// 			AScriptNeonTaskLevelInstance TLI = Cast<AScriptNeonTaskLevelInstance>(Neon::GetActorOuterLevelInstance(this));
	// 			if(IsValid(UTaskDataProvider::Get().GetTaskData(InStruct.TaskActorId)))
    //         	{
    //            		SetData_ST(UTaskDataProvider::Get().GetTaskDataRef(InStruct.TaskActorId), true);
    //             	TaskActorId = InStruct.TaskActorId;
	// 				UTaskMgr TaskMgr = UTaskMgr::Get();
    //         		TaskMgr.AddBuoyActor(Neon::GetActorName(this), this);
    //         	}
	// 		}
	// 		else if(Step == 2)
	// 		{
	// 			//开始更新进度条
    //         	if(IsValid(RC_Main))
    //             	RC_Main.bUpdateProgress = true;
	// 		}
    //     }
	// }

	// UFUNCTION(BlueprintOverride)
	// void OnReciveInteractionErrorTag(FGameplayTag GameTag, FTaskMessageStruct InStruct)
	// {
	// 	Super::OnReciveInteractionErrorTag(GameTag, InStruct);
	// 	if(ActorId == InStruct.ItemActorId)
	// 	{
	// 		if(IsValid(RC_Main))
	// 		{
	// 			if(GameTag == GameplayTags::Event_StateTree_Task_FaultFix)
	// 			{
	// 				RC_Main.SetSartDefInteractionErrorState(false);
	// 			}
	// 			else if(GameTag == GameplayTags::Event_StateTree_Task_FaultOccur)
	// 			{
	// 				RC_Main.SetSartDefInteractionErrorState(true);
	// 			}
	// 		}
	// 	}
	// }

    UFUNCTION(BlueprintOverride, Meta=(nosupercall))
    void OnStateChanged()
    {
        switch(GetTaskItemState())
        {
            case ETaskItemState::State1:
            {//重置逻辑？
            }
            break;
            case ETaskItemState::State2:
            {//激活逻辑
                if(Step == 1)
	 		    {
                    if(HasAuthority())
                    {
                        bTaskActive = true;
                    }
                    else
                    {
                        InteractDeviceUtil::SetBuoyActorUI(this, true);
                    }
	 		    }
	 		    else if(Step == 2)
	 		    {
	 		    	//开始更新进度条
                 	if(IsValid(RC_Main))
                    {
                     	RC_Main.bUpdateProgress = true;
                        RC_Main.BindEvent();
                    }
	 		    }
            }
            break;
            case ETaskItemState::State4:
            {//故障逻辑
                if(IsValid(RC_Main))
                {
                    RC_Main.SetSartDefInteractionErrorState(true);
                    RC_Main.bUpdateProgress = false;
                }
            }
            break;
            case ETaskItemState::State5:
            {//故障修复逻辑
                if(IsValid(RC_Main))
                {
                    RC_Main.SetSartDefInteractionErrorState(false);
                    RC_Main.bUpdateProgress = true;
                }
            }
            break;
            case ETaskItemState::State3:
            {
                bTaskActive = false;
                InteractDeviceUtil::SetBuoyActorUI(this, false);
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
//#endregion REGION 任务状态树
}
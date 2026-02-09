
/*
*    实现交互分步基础结构，步骤自动切换，同步输入到所有客户端
* */
UCLASS(Abstract)
class AInteractStepDeviceBase_AS : AInteractDeviceBase_AS
{
//#region REGION Var
    protected UInteractStepDeviceConfigBase DACfg = nullptr;

    protected ENetMode NetMode;

    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_Step)
    int32 Step = 1;
//#endregion REGION Var

//#region REGION Other
    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();

        NetMode = GetWorld().GetNetMode();
        
        FLoadData Data;
        Data.Object = this;
        Data.CallBackName = n"OnDataAssetCfgLoadedForInit";
        FInteractDeviceConfig Cfg = InteractDeviceUtil::GetDeviceConfig(InteractDeviceConfigID);
        InteractDeviceUtil::LoadAssetBySoftPtr(Cfg.DeviceConfig, Data);
    }

    UFUNCTION()
    void OnDataAssetCfgLoadedForInit(UObject LoadedObject)
    {
        if(!IsValid(LoadedObject))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error,f"{GetName()}::OnDataAssetCfgLoadedForInit: LoadedObject is null NetMode:{NetMode}");
            return;
        }
        DACfg = Cast<UInteractStepDeviceConfigBase>(LoadedObject);
    }

    void ReceiveData(FInteractDeviceData InData) override
    {
        Super::ReceiveData(InData);
        NetMode = GetWorld().GetNetMode();
        FName Name = GetName();
        if(InData.IntArr[0] == 1)   //1:输入按下/松开
        {
            if(NetMode == ENetMode::NM_Client)
            {
                if(InData.IntArr[1] == 0)
                {
                    Input_Pressed_AllClient(InData.TagArr[0]);
                }
                else
                {
                    Input_Released_AllClient(InData.TagArr[0]);
                }
            }
        }
        else if(InData.IntArr[0] == 2) //2:设置交互步骤
        {
            if(NetMode == ENetMode::NM_DedicatedServer) //仅服务器处理 
            {
                Step = InData.IntArr[1];
                UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{Name}::ReceiveData: Step:{Step}");
                OnRep_Step();
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnStateChanged()
    {
        Super::OnStateChanged();
        
        ETaskItemState CurState = GetTaskItemState();

        //根据TaskState 设置对应配置的Step
        FName Name = GetName();
        if(NormalCheck("OnStateChanged") && DACfg.StateToStepDic.Contains(CurState) && Neon::IsDedicatedServerOrStandalone(this))
        {
            int32 NewStep = DACfg.StateToStepDic[CurState];
            TrySetStep(NewStep);
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{Name}::OnStateChanged Step:{NewStep} NetMode:{NetMode}");
        }

        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{Name}::OnStateChanged CurState:{CurState} NetMode:{NetMode}");
    }
//#endregion REGION Other

//#region REGION Input
    void Input_InteractDevicePressed(FInputActionInstance InputActionInstance, FGameplayTag InputTag) override
    {
        Super::Input_InteractDevicePressed(InputActionInstance, InputTag);

        if(InputTag == GameplayTags::InputTag_Interact_Device_F)
            return;

        FInteractDeviceData SendData;
        SendData.IntArr.Add(1);
        SendData.IntArr.Add(0);
        SendData.TagArr.Add(InputTag);
        InteractDeviceUtil::GetLocalDeviceComponent(GetWorld()).SendInteractDeviceData(this, SendData);
    }

    void Input_InteractDeviceReleased(FInputActionInstance InputActionInstance, FGameplayTag InputTag) override
    {
        Super::Input_InteractDeviceReleased(InputActionInstance, InputTag);
        
        FInteractDeviceData SendData;
        SendData.IntArr.Add(1);
        SendData.IntArr.Add(1);
        SendData.TagArr.Add(InputTag);
        InteractDeviceUtil::GetLocalDeviceComponent(GetWorld()).SendInteractDeviceData(this, SendData);
    }

    protected void Input_Pressed_AllClient(FGameplayTag InputTag)
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{GetName()}::Input_Pressed_AllClient NetMode:{NetMode} InputTag:{InputTag} Step:{Step}");
        if(NetMode != ENetMode::NM_Client)
            return;
    }

    protected void Input_Released_AllClient(FGameplayTag InputTag)
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{GetName()}::Input_Released_AllClient NetMode:{NetMode} InputTag:{InputTag} Step:{Step}");
        if(NetMode != ENetMode::NM_Client)
            return;

    }
//#endregion REGION Input

//#region REGION Check
    /** 常规检查 */
    protected bool NormalCheck(FString FuncName)
    {
        FName DeviceName = GetName();
        if(!IsValid(DACfg))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" {DeviceName}::NormalCheck: DACfg is null");
            return false;
        }

        return true;
    }
//#endregion REGION Check

//#region REGION Step
    /** 尝试设置交互步骤 */
    protected void TrySetStep(int32 InStep)
    {
        if(NetMode == ENetMode::NM_DedicatedServer || (NetMode == ENetMode::NM_Client && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld())))    //仅交互本地玩家发送下一步请求
        {
            FInteractDeviceData SendData;
            SendData.IntArr.Add(2);
            SendData.IntArr.Add(InStep);

            UInteractDeviceComponent_AS InterComp = 
                NetMode == ENetMode::NM_Client ? 
                InteractDeviceUtil::GetLocalDeviceComponent(GetWorld()) :
                InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID);

            if(IsValid(InterComp))
                InterComp.SendInteractDeviceData(this, SendData);
            else
                UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"{GetName()}::TrySetStep InterComp Is Null NetMode:{NetMode}");
        }
    }

    /** 进入某个交互步骤 */
    protected void StartByStep()
    {
        
    }
//#endregion REGION Step

//#region REGION Net
    UFUNCTION()
    void OnRep_Step()
    { 
        if(IsInInteract() || 
            (NormalCheck("OnRep_Step") && DACfg.StepToDescDic.Contains(Step) && DACfg.StepToDescDic[Step].bAutoEnter))
        {
            StartByStep();
        }  

        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{GetName()}::OnRep_Step Step:{Step} NetMode:{NetMode}");
    }
//#endregion REGION Net
}

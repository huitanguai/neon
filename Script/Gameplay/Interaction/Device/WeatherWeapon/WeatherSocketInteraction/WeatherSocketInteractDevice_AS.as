
enum EWeatherSocketState
{
    None,
    Empty,      //无插销
    HasPin      //有插销
};

struct FWeatherSocketData
{
    EWeatherSocketState State = EWeatherSocketState::Empty;
    //int32 PinType; //有插销时的插销类型 （0 ~ WeatherWeaponUtil::SocketPinTypeNum-1）
    TWeakObjectPtr<AWeatherPin_PickItem> SocketPin; //有插销时的插销对象

    int32 GetPinType() const
    {
        int32 BackData = 0;
        if(SocketPin.IsValid())
        {
            BackData = SocketPin.Get().GetPinType();
        }
        return BackData;
    }

    void PrintString(FString Prefix = "")
    {
        FString PinTypeStr = "-1";
        if(SocketPin.IsValid())
            PinTypeStr = "" + GetPinType();
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{Prefix}::FWeatherSocketData: State:{State} PinType:{PinTypeStr}");
    }
};

UCLASS()
class AWeatherSocketInteractDevice_AS : AInteractDeviceTriggerBase_AS
{
//#region REGION Val
    private ENetMode NetMode;
    private UWeatherInteractDeviceConfig DACfg = nullptr;
    
    UPROPERTY(DefaultComponent)
    private UInteractReceiveDataComponent_AS InteractReceiveDataComp;

    private UStaticMeshComponent SocketPinMesh = nullptr;

    UPROPERTY(EditAnywhere, Category = "InteractDevice|Config|WeatherSocket")
    int32 SocketIndex; 

    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_SocketData)
    FWeatherSocketData SocketData;  //当前插座状态
//#endregion REGION Val

//#region REGION Other
    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();

        NetMode = GetWorld().GetNetMode();

        SocketPinMesh = GetComponent(UStaticMeshComponent, n"SocketPinMesh");
        if(IsValid(SocketPinMesh))
            SocketPinMesh.SetVisibility(false);
        InteractReceiveDataComp.OnInteractReceiveDataEvent.AddUFunction(this, n"ReceiveData");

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
            Error(f"AWeatherInteractDevice_AS::OnDataAssetCfgLoadedForInit: LoadedObject is null NetMode:{NetMode}");
            return;
        }
        DACfg = Cast<UWeatherInteractDeviceConfig>(LoadedObject);
        
    }

    /** 玩家是否拾取插销 */
    bool IsPlayerHasPin(int64 InPlayerUID)
    {
        if(!NormalCheck("IsLocalPlayerHasPin"))
            return false;
        
        return IsValid(WeatherWeaponUtil::GetPlayerHasPin(InPlayerUID, GetActorLocation(), DACfg.SocketPinActorID));
    }

    /** 获取当前插座上的插销类型 */
    int32 GetCurrentPinType()
    {
        return SocketData.GetPinType();
    }
//#endregion REGION Other

//#region REGION Check
    /** 常规检查 */
    private bool NormalCheck(FString FuncName)
    {
        NetMode = GetWorld().GetNetMode();
        if(!IsValid(DACfg))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AWeatherSocketInteractDevice_AS::NormalCheck: DACfg is null NetMode:{NetMode}");
            return false;
        }

        if(!IsValid(SocketPinMesh))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AWeatherSocketInteractDevice_AS::NormalCheck: SocketPinMesh is null NetMode:{NetMode}");
            return false;
        }

        return true;
    }
//#endregion REGION Check

//#region REGION Interact
    protected void StartInteract() override
    {
        Super::StartInteract();

        //确保TriggerData已完成同步
        if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            FInteractDeviceData SendData;
            SendData.IntArr.Add(5);
            InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData, ESendDataRPCType::Server);
        }
    }

    protected void EndInteract() override
    {
        Super::EndInteract();
    }

    bool CanStartInteract(int64 InPlayerUID) override
    {
        //可以提交/拔下才能交互
        return Super::CanStartInteract(InPlayerUID) && (IsCanSubmit(InPlayerUID) || IsCanRemove(InPlayerUID));
    }

    /** 是否可以提交（由于网络延时客户端小概率判断不准） */
    protected bool IsCanSubmit(int64 InPlayerUID)
    {
        bool bIsPlayerHasPin = IsPlayerHasPin(InPlayerUID);
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[State] [Flow] AWeatherSocketInteractDevice_AS::IsCanSubmit {SocketData.State} Player {InPlayerUID} bIsPlayerHasPin:{bIsPlayerHasPin} NetMode:{NetMode}");
        return SocketData.State == EWeatherSocketState::Empty && bIsPlayerHasPin;
    }

    /** 是否可以拔下（由于网络延时客户端小概率判断不准） */
    protected bool IsCanRemove(int64 InPlayerUID)
    {
        bool bIsPlayerHasPin = IsPlayerHasPin(InPlayerUID);
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[State] [Flow] AWeatherSocketInteractDevice_AS::IsCanRemove {SocketData.State} Player {InPlayerUID} bIsPlayerHasPin:{bIsPlayerHasPin} NetMode:{NetMode}");
        return SocketData.State == EWeatherSocketState::HasPin && !bIsPlayerHasPin;
    }

    private void BroadcastOperator_Server()
    {
        if(!Neon::IsDedicatedServerOrStandalone(this))
        {
            // Lijiale Modify: 切换到新的交互设备框架
            TryToEndInteract();
            return;
        }

        FInteractDeviceData SendData;
        SendData.IntArr.Add(4);
        if(IsCanSubmit(TriggerData.InteractPlayerUID))
        {   
            SendData.IntArr.Add(1);
        }
        else if(IsCanRemove(TriggerData.InteractPlayerUID))
        {
            SendData.IntArr.Add(2);
        }
        else
        {
            // Lijiale Modify: 切换到新的交互设备框架
            TryToEndInteract();
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Warning, f"[Flow] AWeatherSocketInteractDevice_AS::StartInteract: Not Submit Or Remove NetMode:{NetMode}");
            return;
        }
        //AWeatherPin_PickItem SocketPin = WeatherWeaponUtil::GetPlayerHasPin(TriggerData.InteractPlayerUID, GetActorLocation(), DACfg.SocketPinActorID);
        //SendData.ObjectArr.Add(SocketPin);
        UInteractDeviceComponent_AS DeviceComp = InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID);
        if(IsValid(DeviceComp))
        {
            DeviceComp.SendInteractDeviceData(this, SendData);
        }
        else
        {
            // Lijiale Modify: 切换到新的交互设备框架
            TryToEndInteract();
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"AWeatherSocketInteractDevice_AS::StartInteract: DeviceComp Is Null PlayerUID:{TriggerData.InteractPlayerUID} NetMode:{NetMode}");
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnStateChanged()
    {
        if(!Neon::IsDedicatedServerOrStandalone(this))
            return;

        ETaskItemState CurState = GetTaskItemState();
        switch(CurState)
        {
            case ETaskItemState::State1:    //不激活
                bTaskActive = false;
                break;
            case ETaskItemState::State2:    //激活
                bTaskActive = true;
                break;
            default:
            break;
        }
    }
//#endregion REGION Interact

//#region REGION Net
    UFUNCTION()
    void OnRep_SocketData()
    {
        SocketData.PrintString(f"AWeatherSocketInteractDevice_AS::OnRep_SocketData NetMode:{NetMode}");
        if(SocketData.State == EWeatherSocketState::Empty)
        {
            End_Remove();
        }
        else if(SocketData.State == EWeatherSocketState::HasPin)
        {
            End_Submit();
        }

        //if(Neon::IsDedicatedServerOrStandalone(this))
        {
            FTaskMessageStruct MessData;
            MessData.ItemActorId = ActorId;
            
            //IntParams[0]是插销索引
            MessData.IntParams.Add(SocketIndex);
            
            //有插销的时候IntParams[1]的值是插销类型
            MessData.IntParams.Add(-1);
            if(SocketData.State == EWeatherSocketState::HasPin)
                MessData.IntParams[1] = SocketData.GetPinType();

            UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this, GameplayTags::Event_StateTree_Task_Weather_SocketStateChange, MessData);
        }
    }

    /** 接收别端往这个设备发的数据，所有端都会执行（数据字段含义自己定） */
    UFUNCTION()
    private void ReceiveData(FInteractDeviceData InData)
    {
        InData.PrintString(GetName() + "::ReceiveData");
        NetMode = GetWorld().GetNetMode();
        if(InData.IntArr[0] == 1)   //1:服务器处理 提交结束
        {
            ChangeStateForSubmit_Server();
        }
        else if(InData.IntArr[0] == 2) //2:提交的插销状态修改完成
        {
            DoRemove_Client();
        }
        else if(InData.IntArr[0] == 3) //3:服务器处理 拔下结束
        {
            ChangeStateForRemove_Server();
        }
        else if(InData.IntArr[0] == 4) //4:开始提交/拾取
        {
            if(InData.IntArr[1] == 1)
                Start_Submit();
            else if(InData.IntArr[1] == 2)
                Start_Remove();
        }
        else if(InData.IntArr[0] == 5) //5:客户端准备好后 服务器分发 提交/拔出 操作
        {
            BroadcastOperator_Server();
        }
    }
//#endregion REGION Net

//#region REGION 交互步骤-提交
    /** 提交开始 */
    protected void Start_Submit()
    {
        //交互本地发提交事件
        if(Neon::IsClientOrStandalone(this) && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[Flow] AWeatherSocketInteractDevice_AS::Start_Submit NetMode:{NetMode} 1");
            DoSubmit();   
        }
    }

    /** 提交结束 */
    protected void End_Submit()
    {
        if(!NormalCheck("End_Submit"))
            return;

        if(Neon::IsClientOrStandalone(this) && SocketData.SocketPin.IsValid())
        {
            SocketPinMesh.SetVisibility(true);
            UStaticMeshComponent PinStaticMeshComp = SocketData.SocketPin.Get().GetComponent(UStaticMeshComponent, n"StaticMesh");
            if(IsValid(PinStaticMeshComp))
                SocketPinMesh.SetStaticMesh(PinStaticMeshComp.StaticMesh);
        }

        if(Neon::IsClientOrStandalone(this) && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[Flow] AWeatherSocketInteractDevice_AS::End_Submit NetMode:{NetMode} 4");
            // Lijiale Modify: 切换到新的交互设备框架
            //InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).TryEndInteract_Server(this, TriggerData.InteractPlayerUID);
            System::SetTimerForNextTick(this, "TryToEndInteract");
        }
    }

    /** 提交 */
    private void DoSubmit()
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[Flow] AWeatherSocketInteractDevice_AS::DoSubmit NetMode:{NetMode} 2");
        FInteractDeviceData SendData;
        SendData.IntArr.Add(1);
        InteractDeviceUtil::GetLocalDeviceComponent(GetWorld()).SendInteractDeviceData(this, SendData, ESendDataRPCType::Server);
        

        TaskStateTreeType::FTaskCollectItemStruct Msg;
        Msg.PlayerUID = InteractDeviceUtil::GetLocalPlayerState(GetWorld()).GetPlayerUID();
        UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this,GameplayTags::Event_StateTree_Item_SubmitItem, Msg);
    }

    /** 修改状态 */
    private void ChangeStateForSubmit_Server()
    {
        if(!Neon::IsDedicatedServerOrStandalone(this))
            return;   
        
        AWeatherPin_PickItem SocketPin = WeatherWeaponUtil::GetPlayerHasPin(TriggerData.InteractPlayerUID, GetActorLocation(), DACfg.SocketPinActorID);
        if(IsValid(SocketPin))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[Flow] AWeatherSocketInteractDevice_AS::DoSubmitFinish_Server NetMode:{NetMode} 3");
            SocketData.State = EWeatherSocketState::HasPin;
            SocketData.SocketPin = SocketPin;
            OnRep_SocketData();
        }
        else
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"[Flow] AWeatherSocketInteractDevice_AS::DoSubmitFinish_Server: InSocketPin is null NetMode:{NetMode}");
        }
    }
//#endregion REGION 交互步骤-提交

//#region REGION 交互步骤-拔下
    FGameplayMessageListenerHandle PickItemDH;
    /** 拔下开始 */
    protected void Start_Remove()
    {
        if(Neon::IsDedicatedServerOrStandalone(this) && SocketData.SocketPin.IsValid())
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[Remove] [Flow] AWeatherSocketInteractDevice_AS::Start_Remove NetMode:{NetMode} 1");
            DoRemove();
        }
    }

    /** 拔下结束 */
    protected void End_Remove()
    {
        if(!NormalCheck("End_Remove"))
            return;

        if(Neon::IsClientOrStandalone(this))
            SocketPinMesh.SetVisibility(false);
        
        if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[Remove] [Flow] AWeatherSocketInteractDevice_AS::End_Remove NetMode:{NetMode} 6");
            // Lijiale Modify: 切换到新的交互设备框架
            //InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).TryEndInteract_Server(this, TriggerData.InteractPlayerUID);
            System::SetTimerForNextTick(this, "TryToEndInteract");
        }
        else
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Warning, f"[Remove] [Flow] AWeatherSocketInteractDevice_AS::End_Remove Not Local NetMode:{NetMode}");
    }

    /** 拔下 */
    private void DoRemove()
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[Remove] [Flow] AWeatherSocketInteractDevice_AS::DoRemove NetMode:{NetMode} 2");

        AWeatherPin_PickItem Pin = SocketData.SocketPin.Get();
        Pin.SetTaskItemState(ETaskItemState::State2);

        FInteractDeviceData SendData;
        SendData.IntArr.Add(2);
        InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData, ESendDataRPCType::Multicast);
    }

    UFUNCTION()
    private void DoRemove_Client()
    {
        if(!InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
            return;

        if(!SocketData.SocketPin.IsValid())
            return;

        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[Remove] [Flow] AWeatherSocketInteractDevice_AS::DoRemove_Client NetMode:{NetMode} 3");

        //交互本地重新拾取
        PickItemDH = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this, GameplayTags::Event_StateTree_Item_GetItem, this, n"OnPickItemReady", TaskStateTreeType::FTaskCollectItemStruct());
        AWeatherPin_PickItem Pin = SocketData.SocketPin.Get();
        UPickItemMgr::Get().PickItemByTarget_Client(Pin);
    }

    /** 拾取完成回调 */
    UFUNCTION()
    protected void OnPickItemReady(FGameplayTag InTag, TaskStateTreeType::FTaskCollectItemStruct InData)
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[Remove] [Flow] AWeatherSocketInteractDevice_AS::OnPickItemReady NetMode:{NetMode} 4");
        UGameplayMessageSubsystem::Get().UnregisterListener(PickItemDH);

        FInteractDeviceData SendData;
        SendData.IntArr.Add(3);
        InteractDeviceUtil::GetLocalDeviceComponent(GetWorld()).SendInteractDeviceData(this, SendData, ESendDataRPCType::Server);
    }

    /** 修改状态 */
    private void ChangeStateForRemove_Server()
    {
        if(Neon::IsDedicatedServerOrStandalone(this))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[Remove] [Flow] AWeatherSocketInteractDevice_AS::DoRemoveFinish NetMode:{NetMode} 5");

            SocketData.State = EWeatherSocketState::Empty;
            SocketData.SocketPin = nullptr;
            OnRep_SocketData();
        }       
    }
//#endregion REGION 交互步骤-拔下
}
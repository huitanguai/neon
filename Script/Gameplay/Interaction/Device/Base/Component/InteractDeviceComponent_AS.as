enum ESendDataRPCType
{
    Server,
    Multicast
};

/** 挂载于玩家PlayerState上的组件, 用于RPC等操作 */
class UInteractDeviceComponent_AS : UPlayerStateComponent
{
    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        SetIsReplicated(true);
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"-----------------UInteractDeviceComponent_AS Begin O=Owner:{GetOwner().GetName()} NetMode:{GetWorld().GetNetMode()}-----------------");
    }

//#region REGION AInteractDeviceBase_AS
    /** 开始交互 C2S */
    UFUNCTION(Server)
    void TryStartInteract_Server(AInteractDeviceTriggerBase_AS InDevice, int64 InPlayerUID)
    {
        // 判断交互设备能否交互
        if(!IsValid(InDevice) || !InDevice.CanStartInteract(InPlayerUID))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"InteractDeviceComponent_AS::TryStartInteract_Server: InDevice={InDevice.GetName()} CanStartInteract failed, PlayerUID={InPlayerUID}");
            return;
        }

        UNeonInteractDeviceSubsystemAS DeviceMgr = UNeonDsSysMgr::Get().InteractDeviceSubSys;
        if(!IsValid(DeviceMgr))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"InteractDeviceComponent_AS::TryStartInteract_Server: DeviceMgr Is Null");
            return;
        }

        // 记录交互设备占用信息
        if(!DeviceMgr.OnPlayerStartInteractHandle_Server(InPlayerUID, InDevice))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"InteractDeviceComponent_AS::TryStartInteract_Server: Occupation Faile");
            return;
        }

        // 设置交互设备的触发数据
        FInteractTriggerData Data = FInteractTriggerData();
        Data.bCanTrigger = false;  // 当设备被交互后, 此处设为false
        Data.InteractPlayerUID = InPlayerUID;
        InDevice.SetTriggerData(Data);

        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"InteractDeviceComponent_AS::TryStartInteract_Server: InDevice={InDevice.GetName()} InteractPlayerUID={InPlayerUID}");
    }

    /** 结束交互 */
    UFUNCTION(Server)
    void TryEndInteract_Server(AInteractDeviceTriggerBase_AS InDevice, int64 InPlayerUID)
    {
        if(!IsValid(InDevice) || !InDevice.CanEndInteract(InPlayerUID))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"InteractDeviceComponent_AS::TryEndInteract_Server: InDevice={InDevice.GetName()} CanEndInteract failed, PlayerUID={InPlayerUID}");
            return;
        }

        UNeonInteractDeviceSubsystemAS DeviceMgr = UNeonDsSysMgr::Get().InteractDeviceSubSys;
        if(!IsValid(DeviceMgr))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"InteractDeviceComponent_AS::TryEndInteract_Server: DeviceMgr Is Null");
            return;
        }

        //清除占用信息
        if(!DeviceMgr.OnPlayerEndInteractHandle_Server(InPlayerUID))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"InteractDeviceComponent_AS::TryEndInteract_Server:Remove Occupation Faile");
            return;
        }

        FInteractTriggerData Data = FInteractTriggerData();
        Data.bCanTrigger = true;
        Data.InteractPlayerUID = InDevice.GetTriggerData().InteractPlayerUID;
        InDevice.SetTriggerData(Data);
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"InteractDeviceComponent_AS::TryEndInteract_Server: InDevice={InDevice.GetName()} InteractPlayerUID={InPlayerUID}");
    }

    UFUNCTION(Server)
    void AllClientCall_OnDeviceBeginInteract(AInteractDeviceTriggerBase_AS InDevice)
    {
        OnDeviceBeginInteract_Multicast(InDevice);
    }

    UFUNCTION(NetMulticast)
    private void OnDeviceBeginInteract_Multicast(AInteractDeviceTriggerBase_AS InDevice)
    {
        AInteractDeviceBase_AS Device = Cast<AInteractDeviceBase_AS>(InDevice);
        if(IsValid(Device))
            Device.OnDeviceBeginInteract();
    }

    UFUNCTION(Server)
    void AllClientCall_OnDeviceEndInteract(AInteractDeviceTriggerBase_AS InDevice)
    {
        OnDeviceEndInteract_Multicast(InDevice);
    }

    UFUNCTION(NetMulticast)
    private void OnDeviceEndInteract_Multicast(AInteractDeviceTriggerBase_AS InDevice)
    {
        AInteractDeviceBase_AS Device = Cast<AInteractDeviceBase_AS>(InDevice); 
        if(IsValid(Device))
            Device.OnDeviceEndInteract();
    }

    /** 设置旧任务系统的任务激活标志 */
    UFUNCTION(Server)
    void SetbTaskActive_Server(AInteractDeviceTriggerBase_AS InDevice, bool InTaskActive)
    {
        if(IsValid(InDevice))
            InDevice.bTaskActive = InTaskActive;
    }

    // /** 设置交互设备状态, 客户端调调用于切换至关闭状态 */
    // UFUNCTION(Server)
    // void SetDeviceState_Server(AInteractDeviceTriggerBase_AS InDevice, ETaskItemState DeviceState = ETaskItemState::State3)
    // {
    //     if(IsValid(InDevice))
    //         InDevice.SetTaskItemState(DeviceState);
    // }

    /** C2S: 交互设备相关数据 */
    UFUNCTION(Server)
    void SendInteractDeviceData(AActor InDevice, FInteractDeviceData InData, ESendDataRPCType RPCType = ESendDataRPCType::Multicast)
    {
        //InData.PrintString("SendInteractDeviceData");
        if (RPCType == ESendDataRPCType::Multicast)
        {
            SendInteractDeviceData_NetMulticast(InDevice, InData);
        }
        else if(RPCType == ESendDataRPCType::Server)
        {
            DeviceReceiveData(InDevice, InData);
        }
    }

    /** 多播RPC */
    UFUNCTION(NetMulticast)
    private void SendInteractDeviceData_NetMulticast(AActor InDevice, FInteractDeviceData InData)
    {
        DeviceReceiveData(InDevice, InData);
    }

    /** 接收RPC数据回调函数 */
    private void DeviceReceiveData(AActor InDevice, FInteractDeviceData InData)
    {
        // 有组件往里面发
        UInteractReceiveDataComponent_AS ReceiveDataComp = InDevice.GetComponentByClass(UInteractReceiveDataComponent_AS);
        if (IsValid(ReceiveDataComp))
        {
            ReceiveDataComp.ReceiveData(InData);
        }
            
        // 调用交互设备的成员函数
        AInteractDeviceBase_AS Device = Cast<AInteractDeviceBase_AS>(InDevice);
        if(IsValid(Device))
        {
            Device.ReceiveData(InData); 
        }
    }
//#endregion REGION AInteractDeviceBase_AS

//#region REGION Compatible
    UFUNCTION(Server)
    void AllClient_UIPanel_Input_InteractPressed(AInteractDeviceTriggerBase_AS InDevice, FInputActionInstance InputActionInstance, FGameplayTag InputTag)
    {
        UIPanel_Input_InteractPressed_Multicast(InDevice, InputActionInstance, InputTag);
    }

    UFUNCTION(NetMulticast)
    private void UIPanel_Input_InteractPressed_Multicast(AInteractDeviceTriggerBase_AS InDevice, FInputActionInstance InputActionInstance, FGameplayTag InputTag)
    {
        AInteractDeviceCompatibleBase_AS Device = Cast<AInteractDeviceCompatibleBase_AS>(InDevice);
        UInteractionPanelBase_AS UIPanel = IsValid(Device) ? Device.UIPanel : nullptr;
        if(IsValid(UIPanel))
            UIPanel.Input_InteractPressed(InputActionInstance, InputTag);
    }

    UFUNCTION(Server)
    void AllClient_UIPanel_Input_InteractReleased(AInteractDeviceTriggerBase_AS InDevice, FInputActionInstance InputActionInstance, FGameplayTag InputTag)
    {
        UIPanel_Input_InteractReleased_Multicast(InDevice, InputActionInstance, InputTag);
    }

    UFUNCTION(NetMulticast)
    private void UIPanel_Input_InteractReleased_Multicast(AInteractDeviceTriggerBase_AS InDevice, FInputActionInstance InputActionInstance, FGameplayTag InputTag)
    {
        AInteractDeviceCompatibleBase_AS Device = Cast<AInteractDeviceCompatibleBase_AS>(InDevice);
        UInteractionPanelBase_AS UIPanel = IsValid(Device) ? Device.UIPanel : nullptr;
        if(IsValid(UIPanel))
            UIPanel.Input_InteractReleased(InputActionInstance, InputTag);
    }

    UFUNCTION(Server)
    void SetbControl_Server(AInteractDeviceTriggerBase_AS InDevice, bool InControl)
    {
        AInteractDeviceCompatibleBase_AS Device = Cast<AInteractDeviceCompatibleBase_AS>(InDevice);
        if(IsValid(Device))
            Device.bControl = InControl;
    }

    UFUNCTION(Server)
    void SetSaveInteractData_Server(AInteractDeviceCompatibleBase_AS InDevice, FSaveInteractData InData)
    {
        if(IsValid(InDevice))
            InDevice.SaveInteractData = InData;
    }

    UFUNCTION(Server)
    void Server_SendUIStateMessage(AInteractDeviceCompatibleBase_AS InDevice, const FName& Message)
    {
        Multicast_SendUIStateMessage(InDevice, Message);
    }

    UFUNCTION(NetMulticast)
    private void Multicast_SendUIStateMessage(AInteractDeviceCompatibleBase_AS InDevice,const FName& Message)
    {
        // ENetMode NetMode = InDevice.GetNetMode();
        // if (NetMode == ENetMode::NM_DedicatedServer) return;
        if (IsValid(InDevice))
        {
            InDevice.ReceiveMessage(Message);
        }
    }

    UFUNCTION(Server)
    void AllClient_UIPanel_ReceiveMessage(AInteractDeviceCompatibleBase_AS InDevice, bool InIsDevce, FName InMessage)
    {
        UIPanel_ReceiveMessage_Multicast(InDevice, InIsDevce, InMessage);
    }

    UFUNCTION(NetMulticast)
    private void UIPanel_ReceiveMessage_Multicast(AInteractDeviceCompatibleBase_AS InDevice, bool InIsDevce, FName InMessage)
    {
        UInteractionPanelBase_AS UIPanel = IsValid(InDevice) ? InDevice.UIPanel : nullptr;
        if(IsValid(UIPanel))
            UIPanel.ReceiveMessage(InIsDevce, InMessage);
    }

    UFUNCTION(Server)
    void AllClient_CollectInteraction_InputPressed_Step(AInteractDeviceCompatibleBase_AS InDevice, int32 InStep, bool InIsPressed, FInputActionInstance InputActionInstance, FGameplayTag InputTag)
    {
        CollectInteraction_InputPressed_Step_Multicast(InDevice, InStep, InIsPressed, InputActionInstance, InputTag);
    }

    UFUNCTION(NetMulticast)
    private void CollectInteraction_InputPressed_Step_Multicast(AInteractDeviceCompatibleBase_AS InDevice, int32 InStep, bool InIsPressed, FInputActionInstance InputActionInstance, FGameplayTag InputTag)
    {
        ACollectInteractDevice_AS Device = Cast<ACollectInteractDevice_AS>(InDevice);
        if(IsValid(Device))
        {
            if(InIsPressed)
            {
                if(InStep == 1)
                    Device.InputPressed_Step1(InputActionInstance, InputTag);
                else
                    Device.InputPressed_Step2(InputActionInstance, InputTag);
            }
            else
            {
                if(InStep == 1)
                {
                    //Device.InputReleased_Step1(InputActionInstance, InputTag);
                }
                else
                    Device.InputReleased_Step2(InputActionInstance, InputTag);
            }
        }
            
    }

    UFUNCTION(Server)
    void AllClient_CollectInteraction_Next(AInteractDeviceCompatibleBase_AS InDevice)
    {
        CollectInteraction_Next_Multicast(InDevice);
    }

    UFUNCTION(NetMulticast)
    private void CollectInteraction_Next_Multicast(AInteractDeviceCompatibleBase_AS InDevice)
    {
        ACollectInteractDevice_AS Device = Cast<ACollectInteractDevice_AS>(InDevice);
        if(IsValid(Device))
            Device.Next();
    }

    UFUNCTION(Server)
    void AllClient_Device_ReceiveMessage(AInteractDeviceCompatibleBase_AS InDevice, FName InMessage)
    {
        Device_ReceiveMessage_Multicast(InDevice, InMessage);
    }

    UFUNCTION(NetMulticast)
    private void Device_ReceiveMessage_Multicast(AInteractDeviceCompatibleBase_AS InDevice, FName InMessage)
    {
        if(IsValid(InDevice))
            InDevice.ReceiveMessage(InMessage);
    }
//#endregion REGION Compatible


//region REGION BeaconInteract
    UFUNCTION(Server)
    void Server_BeaconInteractInputPressed(ABeaconInteraction InDevice, EBeaconInteractState InState, FGameplayTag InputTag)
    {
        Multicast_BeaconInteractInputPressed(InDevice, InState, InputTag);
    }

    UFUNCTION(NetMulticast)
    void Multicast_BeaconInteractInputPressed(ABeaconInteraction InDevice, EBeaconInteractState InState, FGameplayTag InputTag)
    {
        if(IsValid(InDevice))
        {
            InDevice.OnBeaconInputPressed(InState, InputTag);
        }
    }

    UFUNCTION(Server)
    void Server_BeaconInteractInputReleased(ABeaconInteraction InDevice, EBeaconInteractState InState, FGameplayTag InputTag)
    {
        Multicast_BeaconInteractInputReleased(InDevice, InState, InputTag);
    }

    UFUNCTION(NetMulticast)
    void Multicast_BeaconInteractInputReleased(ABeaconInteraction InDevice, EBeaconInteractState InState, FGameplayTag InputTag)
    {
        if(IsValid(InDevice))
        {
            InDevice.OnBeaconInputReleased(InState, InputTag);
        }
    }

    UFUNCTION(Server)
    void Server_ChangeInteractState(ABeaconInteraction InDevice, EBeaconInteractState NewState)
    {
        if(IsValid(InDevice))
        {
            //直接复制到客户端
            InDevice.SetCurrentState(NewState);
        }
    }

    UFUNCTION(Server)
    void Server_ChangeFirstInteract(ABeaconInteraction InDevice,bool bFirst)
    {
        if(IsValid(InDevice))
        {
            //直接复制到客户端
            InDevice.SetIsFirstInteract(bFirst);
        }
    }
//endregion
//region REGION PlayerGA
    UFUNCTION(Client)
    void GetPlayerInputEvent_Client(const int64& InPlayerUID, FGameplayTag InputTag, AActor Device)
    {
        ALyraCharacter Player = InteractDeviceUtil::GetPlayerCharacterByPlayerUID(InPlayerUID);
        if (!IsValid(Player)) return;
        UAbilitySystemComponent ASC = UAbilitySystemComponent::Get(Player);
        if (!IsValid(ASC)) return;
        FGameplayEventData DeviceData;
        DeviceData.Instigator = Device;
        ASC.SendGameplayEvent(InputTag, DeviceData);
        GetPlayerInputEvent_Server(InPlayerUID, InputTag, Device);
    }

    UFUNCTION(Server)
    void GetPlayerInputEvent_Server(const int64& InPlayerUID, FGameplayTag InputTag, AActor Device)
    {
        GetPlayerInputEvent_Multi(InPlayerUID, InputTag, Device);
    }

    UFUNCTION(NetMulticast)
    void GetPlayerInputEvent_Multi(const int64& InPlayerUID, FGameplayTag InputTag, AActor Device)
    {
        if(!InteractDeviceUtil::IsLocalPlayer(InPlayerUID, GetWorld()))
        {
            ALyraCharacter Player = InteractDeviceUtil::GetPlayerCharacterByPlayerUID(InPlayerUID);
            if(!IsValid(Player)) return;
            UAbilitySystemComponent ASC = UAbilitySystemComponent::Get(Player);
            if (!IsValid(ASC)) return;
            FGameplayEventData DeviceData;
            DeviceData.Instigator = Device;
            ASC.SendGameplayEvent(InputTag, DeviceData);
        }
    }

    UFUNCTION(NetMulticast)
    void ForceStopDeviceMontage_Multi(ALyraCharacter Player, UAnimMontage MontageToStop)
    {
        UAnimInstance AnimInst = Player.Mesh.GetAnimInstance();
        if (IsValid(AnimInst) && IsValid(MontageToStop) )
        {
            FName CurrentSection = AnimInst.Montage_GetCurrentSection(MontageToStop);
            if (CurrentSection != NAME_None)
            {
                AnimInst.Montage_SetNextSection(CurrentSection, NAME_None, MontageToStop);
            }
            AnimInst.Montage_Stop(0.25f, MontageToStop);
        }
    }

//endregion

UFUNCTION(Server) 
void Server_AirDropRequestInteract(AAWildernessAirdropPod TargetDevice,int64 PlayerUID)
{
    ALyraCharacter Character = Cast<ALyraCharacter>(InteractDeviceUtil::GetPlayerCharacterByPlayerUID(PlayerUID));
    
    // B. if (!IsValid(TargetDevice) || !IsValid(Character)) return;
    Log(f"Server: RPC Received!t:{GetWorld().GetNetMode()}");
    TargetDevice.Server_ExecuteInteract(Character);
}

UFUNCTION(Server)
void Server_RequestUnlock(AAWildernessAirdropPod TargetDevice,int64 PlayerUID)
{
    ALyraCharacter Character = Cast<ALyraCharacter>(InteractDeviceUtil::GetPlayerCharacterByPlayerUID(PlayerUID));
    
    // B.  if (!IsValid(TargetDevice) || !IsValid(Character)) return;

    TargetDevice.Server_ExecuteUnlock(Character);
}

}
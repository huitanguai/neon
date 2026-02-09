struct FLoadData
{
    UObject Object;
    FName CallBackName;
}

event void FSoftLoadedCallBack(UObject LoadedObject);

namespace InteractDeviceUtil
{
    /** 获取配置 */
    FInteractDeviceConfig GetDeviceConfig(const int32& InDeviceCfgID)
    {
        FInteractDeviceConfig Cfg;
        if(InDeviceCfgID <= 0)
        {
            Error("InteractDeviceUtil::GetInteractDeviceConfig: InDeviceCfgID is invalid");
            return Cfg;
        }

        if(!UDTAccessSystem::Get().FindRow(n"InteractDeviceConfig", FName(String::Conv_IntToString(InDeviceCfgID)), Cfg))
        {
            Error(f"InteractDeviceUtil::GetInteractDeviceConfig: InDeviceCfgID:{InDeviceCfgID} is not found");
        }
            
        return Cfg;
    }

    /** 获取交互设备组件 */
    UInteractDeviceComponent_AS GetDeviceComponent(ALyraPlayerState LPS)
    {
        if(IsValid(LPS))
        {
            UInteractDeviceComponent_AS InteractDeviceComponent = LPS.GetComponentByClass(UInteractDeviceComponent_AS);
            if(IsValid(InteractDeviceComponent))
            {
                return InteractDeviceComponent;
            }
            else
            {
                Error("InteractDeviceUtil::GetDeviceComponent: InteractDeviceComponent is not valid");
            }
        }
        else
        {
            Error("InteractDeviceUtil::GetDeviceComponent: InCharacter is not valid");
        }

        return nullptr;
    }

    /** 获取交互设备组件 */
    UInteractDeviceComponent_AS GetDeviceComponentByPlayerUID(const int64& InInteractPlayerUID)
    {
        ALyraPlayerState LPS = GetPlayerStateByPlayerUID(InInteractPlayerUID);
        return GetDeviceComponent(LPS);
    }

    /** 根据玩家UID获取玩家状态 */
    ALyraPlayerState GetPlayerStateByPlayerUID(const int64& InInteractPlayerUID)
    {
        if(InInteractPlayerUID <= 0)
        {
            Error("InteractDeviceUtil::GetPlayerStateByPlayerUID: InInteractPlayerUID is invalid");
            return nullptr;
        }

        int32 NumControllers = Gameplay::GetNumPlayerStates();
        for(int32 Index = 0; Index < NumControllers; Index++)
        {
            ALyraPlayerState PS = Cast<ALyraPlayerState>(Gameplay::GetPlayerState(Index));
            if(IsValid(PS))
            {
                if(PS.GetPlayerUID() == InInteractPlayerUID)
                {
                    return PS;
                }
            }
        }

        return nullptr;
    }

    /** 根据玩家UID获取玩家角色 */
    ALyraCharacter GetPlayerCharacterByPlayerUID(const int64& InInteractPlayerUID)
    {
        if(InInteractPlayerUID <= 0)
        {
            Error("InteractDeviceUtil::GetPlayerCharacterByPlayerUID: InInteractPlayerUID is invalid");
            return nullptr;
        }

        //APlayerController PC = GetPlayerControllerByPlayerUID(InInteractPlayerUID);
        ALyraPlayerState PS = GetPlayerStateByPlayerUID(InInteractPlayerUID);
        if(!IsValid(PS))
        {
            Error("InteractDeviceUtil::GetPlayerCharacterByPlayerUID: PlayerState is not valid");
            return nullptr;
        }

        return Cast<ALyraCharacter>(PS.GetPawn());
    }

    /** 根据玩家UID获取玩家控制器 */
    ALyraPlayerController GetPlayerControllerByPlayerUID(const int64& InInteractPlayerUID)
    {
        if(InInteractPlayerUID <= 0)
        {
            Error("InteractDeviceUtil::GetPlayerControllerByPlayerUID: InInteractPlayerUID is invalid");
            return nullptr;
        }
        
        ALyraPlayerState PS = GetPlayerStateByPlayerUID(InInteractPlayerUID);
        if(!IsValid(PS))
        {
            Error("InteractDeviceUtil::GetPlayerControllerByPlayerUID: PlayerState is not valid");
            return nullptr;
        }
        return PS.GetLyraPlayerController();
    }

    /** 获取本地玩家交互设备组件(仅客户端有效) */
    UInteractDeviceComponent_AS GetLocalDeviceComponent(UWorld InWorld)
    {
        ALyraPlayerState LPS = GetLocalPlayerState(InWorld);
        return GetDeviceComponent(LPS);
    }

    /** 获取本地玩家角色 */
    ALyraCharacter GetLocalPlayerCharacter(UWorld InWorld)
    {
        UGameInstance GI = IsValid(InWorld) ? InWorld.GetGameInstance() : nullptr;
        ALyraPlayerController PC = IsValid(GI) ? Cast<ALyraPlayerController>(GI.GetFirstLocalPlayerController(InWorld)) : nullptr;
        return IsValid(PC) ? Cast<ALyraCharacter>(PC.GetControlledPawn()) : nullptr;
    }

    /** 获取本地玩家控制器 */
    ALyraPlayerController GetLocalPlayerController(UWorld InWorld)
    {
        UGameInstance GI = IsValid(InWorld) ? InWorld.GetGameInstance() : nullptr;
        ALyraPlayerController PC = IsValid(GI) ? Cast<ALyraPlayerController>(GI.GetFirstLocalPlayerController(InWorld)) : nullptr;
        return PC;
    }

    /** 获取本地玩家状态 */
    ALyraPlayerState GetLocalPlayerState(UWorld InWorld)
    {
        ALyraPlayerController PC = GetLocalPlayerController(InWorld);
        return IsValid(PC) ? PC.GetLyraPlayerState() : nullptr;
    }
   
    /** 是否本地玩家 */
    bool IsLocalPlayer(const int64& InPlayerUID, UWorld InWorld)
    {
        if(!IsValid(InWorld))
        {
            Error("InteractDeviceUtil::IsLocalPlayer: InWorld is not valid");
            return false;
        }

        ALyraPlayerState LocalPS = GetLocalPlayerState(InWorld);
        int64 LocalPlayerUID = IsValid(LocalPS) ? LocalPS.GetPlayerUID() : 0;
        if(LocalPlayerUID <= 0)
        {
            Error(f"InteractDeviceUtil::IsLocalPlayer: LocalPlayerUID:{InPlayerUID} is not valid");
            return false;
        }
        
        return InPlayerUID == LocalPlayerUID;
    }

    /** 发送GameplayEvent给指定玩家的ASC */
    void SendGameplayEvent(const int64& PlayerUID, FGameplayTag GameplayTag, FGameplayEventData GameplayEventData)
    {
        ALyraCharacter InteractCharacter = GetPlayerCharacterByPlayerUID(PlayerUID);
        if(!IsValid(InteractCharacter))
        {
            Error("InteractDeviceUtil::SendGameplayEvent InteractCharacter Is InValid");
            return;
        }

        ULyraAbilitySystemComponent LASC = InteractCharacter.GetLyraAbilitySystemComponent();
        if(!IsValid(LASC))
        {
            Error("InteractDeviceUtil::SendGameplayEvent LASC Is InValid");
            return;
        }

        LASC.SendGameplayEvent(GameplayTag, GameplayEventData);
    }

    /** 发送EventTag给关卡实例的任务树 StateTree_XXXX_XXX 如果有特殊需求则修改int32 ActorID*/
    void SendEventTagToTaskStateTree(FGameplayTag GameTag, ANeonTaskItemActorBase Device, int32 ActorID = 0)
    {
        UGameTaskComponent_ST TaskComponentST = TaskUtil_ST::GetTaskComponent();
        if(IsValid(TaskComponentST))
        {
            TaskComponentST.SendTaskMessageTagN_Server(GameTag, Device, ActorID);
        }
    }

    /** 修改设备状态至关闭状态【State3】*/
    void DeactiveDevice(ANeonTaskItemActorBase Device)
    {
        // UInteractDeviceComponent_AS InteractCompp = GetLocalDeviceComponent(Device.GetWorld());
        // if(IsValid(InteractCompp) && IsLocalPlayer(Device.TriggerData.InteractPlayerUID, Device.GetWorld()))
        // {
        //     InteractCompp.SetDeviceState_Server(Device);
        // }
        UGameTaskComponent_ST TaskComponentST = TaskUtil_ST::GetTaskComponent();
        if(IsValid(TaskComponentST))
        {
            TaskComponentST.SetDeviceState_Server(Device);
        }
    }

    /** 配置穿透UI状态 */
    void SetBuoyActorUI(AActor InActor, bool IsVisable)
    {
        if(InActor.HasAuthority()) return;
        if(IsVisable)
        {
            UTaskDataProvider TaskMgr = UTaskDataProvider::Get();
            TaskMgr.AddBuoyActor(Neon::GetActorName(InActor), InActor);
        }
        else
        {
            UTaskDataProvider TaskMgr = UTaskDataProvider::Get();
            TaskMgr.RemoveBuoyActor(Neon::GetActorName(InActor));
        }

        FName ActorName = InActor.GetName();
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"InteractDeviceUtil::SetBuoyActorUI Set {ActorName} BuoyActorUI Visible:{IsVisable}");
    }

    /** 加载软引用资源 */
    void LoadAssetBySoftPtr(TSoftObjectPtr<UObject> InSoftPtr, FLoadData InData)
    {
        if(!IsValid(InData.Object)) // && !Neon::ActorInClient(Cast<AActor>(InData.Object))
            return;
        
        if(!InSoftPtr.IsNull() && InSoftPtr.IsPending())
        {
            InSoftPtr.LoadAsync(FOnSoftObjectLoaded(InData.Object, InData.CallBackName));
        }
        else if(!InSoftPtr.IsNull() && !InSoftPtr.IsPending())
        {
            FSoftLoadedCallBack CallBack;
            CallBack.AddUFunction(InData.Object, InData.CallBackName);
            CallBack.Broadcast(InSoftPtr.Get());
        }
    }

//#region REGION 背包道具检测

    /**检查背包是否有设备所需道具 */
    int32 CheckHasRequiredItem(const int64& PlayerUID, int32 ItemID)
    {
        ALyraPlayerState PlayerState = GetPlayerStateByPlayerUID(PlayerUID);
		if (!IsValid(PlayerState)) return 0;
			
        ULyraInventoryManagerComponent IMC=  PlayerState.GetComponentByClass(ULyraInventoryManagerComponent);
	    if (!IsValid(IMC)) return 0;
		
        int32 CardCount = IMC.GetTotalItemCountByConfigID(ItemID);
        
        return CardCount;
    }

    /**消耗设备所需道具 [Server权威端]*/
    bool ConsumeRequiredItem(const int64& PlayerUID, int32 ItemID, int32 Count = 1)
    {
        ALyraPlayerState PlayerState = GetPlayerStateByPlayerUID(PlayerUID);
		if (!IsValid(PlayerState)) return false;
        
        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
        if(BackpackComponent != nullptr)
        {
            return BackpackComponent.ConsumeItemsByConfigID(ItemID, Count, EInventoryChangeReason::Task);
        }

        return false;
    }
//#endregion REGION 背包道具检测

}

namespace InteractDeviceMessage
{ 
    const FName OpenUIMsg = n"OpenUI";
    const FName CloseUIMsg = n"CloseUI";
    const FName OpenCountDownMsg = n"OpenCountDown";
    const FName UnlockAllMsg = n"UnlockAll";

    const FName PanelCompleteMsg = n"PanelComplete";                //所有面板交互结束
    const FName DeviceCompleteMsg = n"DeviceComplete";                //设备交互结束
    const FName SubPanelCompleteMsg = n"SubPanelComplete";          //子面板交互结束
    const FName SubPanelExitAtEndMsg = n"SubPanelExitAtEnd";        //子面板交互结束后提前退出
    const FName TroubleFlowCompleteMsg = n"TroubleFlowComplete";        //完成故障修复子流程
    const FName RestoreAllInteractionMsg = n"RestoreAllInteraction";             //还原所有交互状态

    const FName UTaskCollectConsole_OnKeyDown = n"UTaskCollectConsole_OnKeyDown";  //收集按键
    const FName UTaskCollectConsole_UpDone = n"UTaskCollectConsole_UpDone";  //收集Ok
    const FName UCollectItemUI_OnKeyDown = n"UCollectItemUI_OnKeyDown";  //收集提交按键
}

/** 多端数据传输包，一次RPC能传的数据量有限，数据尽量言简意赅 */
struct FInteractDeviceData
{
    TArray<int32> IntArr = TArray<int32>();
    TArray<float> FloatArr = TArray<float>();
    TArray<FGameplayTag> TagArr = TArray<FGameplayTag>();
    TArray<UObject> ObjectArr = TArray<UObject>();

    void PrintString(FString FuncName = "") const
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"=========={FuncName} Start PrintString==========");
        FString Str = "";
        for(const int32& Val : IntArr)
        {
            Str += " " + Val;
        }
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"IntArr: [{Str}]");
        Str = "";
        for(const float& Val : FloatArr)
        {
            Str += " " + Val;
        }
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"FloatArr: [{Str}]");
        Str = "";
        for(const FGameplayTag& Tag : TagArr)
        {
            Str += "" + Tag + "\0";
        }
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"TagArr: {Str}");
        Str = "";
        for(UObject Obj : ObjectArr)
        {
            if(IsValid(Obj))
                Str += "" + Obj.GetName() + "\0";
            else
                Str += "nullptr\0";
        }
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"ObjectArr: {Str}");
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"=========={FuncName} End PrintString==========");
    }
}


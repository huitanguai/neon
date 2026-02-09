struct FStepChangeParam
{
    UPROPERTY()
    int32 Step = -1;

    UPROPERTY()
    int32 MaxStep = 0;
}

delegate void FOnInteractionPanelSubPanelFinished(bool bSuccess);

UCLASS(Abstract)
class UInteractionPanelBase_AS : UNeonCommonUserWidgetBase
{
    UPROPERTY(BindWidget)
    UCanvasPanel CanvasPanel;

    UPROPERTY(BindWidget)
    UCommonActivatableWidgetSwitcher WidgetSwitcher;

    /** 当前所处的交互步骤 */
    UPROPERTY()
    int32 CurrentStep = 0;

    /** 当前所处的交互步骤UI */
    UPROPERTY()
    UInteractionSubPanelBase_AS CurrentSubPanel = nullptr;

    /** 对应的交互设备 */
    UPROPERTY()
    AInteractDeviceCompatibleBase_AS InteractDevice = nullptr;

    bool bIsComplete = false;

    UPROPERTY()
    FOnInteractionPanelSubPanelFinished OnSubPanelFinished;

    UFUNCTION()
    void NotifySubPanelFinished(bool bSuccess)
    {
        OnSubPanelFinished.ExecuteIfBound(bSuccess);
    }


    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        WidgetSwitcher.OnActiveWidgetIndexChangedBP.AddUFunction(this, n"OnActiveWidgetIndexChange");
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        WidgetSwitcher.OnActiveWidgetIndexChangedBP.Unbind(this, n"OnActiveWidgetIndexChange");
    }

    /******************************************************************/
    UFUNCTION()
    void SetInteractDevice(AInteractDeviceCompatibleBase_AS InDevice)
    {
        InteractDevice = InDevice;
    }

//#region REGION Input
    /**********************************Input********************************/
    UFUNCTION()
    void Input_InteractPressed(FInputActionInstance InputActionInstance, FGameplayTag InputTag)
    {       
        if(IsValid(CurrentSubPanel))
            CurrentSubPanel.Input_InteractPressed(InputActionInstance, InputTag); 
    }

    UFUNCTION()
    void Input_InteractReleased(FInputActionInstance InputActionInstance, FGameplayTag InputTag)
    {
        if(IsValid(CurrentSubPanel))
            CurrentSubPanel.Input_InteractReleased(InputActionInstance, InputTag); 
    }
//#endregion REGION Input

//#region REGION Message
    /**********************************Message********************************/
    UFUNCTION(BlueprintEvent)
    void ReceiveMessage(bool InIsDevce, FName InMessage)
    {
        if(InMessage == InteractDeviceMessage::OpenUIMsg)
        {
            InteractDevice.SetUIActive(true);
        }

        if(InIsDevce && InMessage == InteractDeviceMessage::RestoreAllInteractionMsg)
        {
            RestoreAllInteraction();
            return;
        }
        
        if(InIsDevce) //来自InteractDevice向下传
        {
            if(IsValid(CurrentSubPanel))
                CurrentSubPanel.ReceiveMessage(InMessage);
        }
        else    //来自SubPanel向上传
        {
            if(InMessage == InteractDeviceMessage::SubPanelCompleteMsg || InMessage == InteractDeviceMessage::SubPanelExitAtEndMsg)
                Next();

            UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
            if(IsValid(InteractComp))
                InteractComp.Server_SendUIStateMessage(InteractDevice, InMessage);
        }
        
    }
//#endregion REGION Message

//#region REGION SubPanel
    /**********************************SubPanel********************************/
    /** 还原所有交互状态 */
    UFUNCTION(BlueprintEvent)
    void RestoreAllInteraction()
    {
        CurrentStep = 0;
        bIsComplete = false;

        for(UWidget Widget : WidgetSwitcher.GetAllChildren())
        {
            UInteractionSubPanelBase_AS SubPanel = Cast<UInteractionSubPanelBase_AS>(Widget);
            if(IsValid(SubPanel))
            {
                SubPanel.ReceiveMessage(InteractDeviceMessage::RestoreAllInteractionMsg);
            }
        }
    }

    /** 刷新UI */
    UFUNCTION(BlueprintEvent)
    void RefreshUI()
    {
        
    }

    UFUNCTION(BlueprintEvent)
    void ResetUI()
    {
        
    }

    /** 从指定步骤开始交互 */
    void StartBy(int32 InStep)
    {
        CurrentStep = InStep - 1;
        Next();
    }

    /** 下一步 */
    UFUNCTION()
    void Next()
    {
        CurrentStep++;
        int32 Len = WidgetSwitcher.GetNumWidgets();
        if(CurrentStep >= 0 && CurrentStep < Len)
        {
            int32 ActiveWidgetIndex = WidgetSwitcher.GetActiveWidgetIndex();
            if( ActiveWidgetIndex== CurrentStep)
            {
                WidgetSwitcher.SetActiveWidgetIndex(CurrentStep);
                OnActiveWidgetIndexChange(WidgetSwitcher.GetActiveWidget(), CurrentStep);
            }
            else
                WidgetSwitcher.SetActiveWidgetIndex(CurrentStep);

            //广播
            UGameplayMessageSubsystem MessMgr = UGameplayMessageSubsystem::Get();
            if(IsValid(MessMgr))
            {
                FStepChangeParam InParam;
                InParam.Step = CurrentStep;
                InParam.MaxStep = WidgetSwitcher.GetNumWidgets();
                MessMgr.BroadcastMessage(GameplayTags::Event_Interact_Device_StepChange, InParam);
            }
        }
        else if(CurrentStep > 0)
        {
            UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
            if(IsValid(InteractComp))
                InteractComp.AllClient_Device_ReceiveMessage(InteractDevice, bIsComplete ? InteractDeviceMessage::DeviceCompleteMsg : InteractDeviceMessage::PanelCompleteMsg);
        }
        else
        {
            
        }
    }

    UFUNCTION()
    void OnActiveWidgetIndexChange(UWidget ActiveWidget, int32 ActiveIndex)
    {
        CurrentSubPanel = Cast<UInteractionSubPanelBase_AS>(ActiveWidget);
        if(IsValid(CurrentSubPanel))
        {
            CurrentSubPanel.SetData(InteractDevice, this);
            CurrentSubPanel.Start();
        }
        RefreshUI();

    }

    UFUNCTION(BlueprintEvent)
    void OnOpenConsoleFinished()
    {
        
    }
//#region REGION SubPanel
}

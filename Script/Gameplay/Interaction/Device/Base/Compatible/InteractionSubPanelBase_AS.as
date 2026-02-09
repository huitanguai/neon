UCLASS(Abstract)
class UInteractionSubPanelBase_AS : UNeonCommonUserWidgetBase
{
    /** 交互结束时是否提前退出 */
    UPROPERTY(EditAnywhere, Category = "Config")
    bool bIsExitAtEnd = false;

    /** 对应的交互设备 */
    AInteractDeviceCompatibleBase_AS InteractDevice = nullptr;
    /** 主UI */
    UInteractionPanelBase_AS Panel = nullptr;
    /** Switcher对应索引 */
    int32 IndexInSwitcher = -1;

    UFUNCTION()
    void SetData(AInteractDeviceCompatibleBase_AS InDevice, UInteractionPanelBase_AS InPanel)
    {
        InteractDevice = InDevice;
        Panel = InPanel;
    }

    UInteractDeviceComponent_AS GetInteractionComponent()
    {
        if(!IsValid(InteractDevice))
            return nullptr;
        UInteractDeviceComponent_AS InteractComp = Cast<UInteractDeviceComponent_AS>(InteractDeviceUtil::GetLocalDeviceComponent(GetWorld()));
        return InteractComp;
    }

    /**********************************Input********************************/
    UFUNCTION()
    void Input_InteractPressed(FInputActionInstance InputActionInstance, FGameplayTag InputTag)
    {        
    }

    UFUNCTION()
    void Input_InteractReleased(FInputActionInstance InputActionInstance, FGameplayTag InputTag)
    {
    }

    UFUNCTION()
    void ReceiveMessage(FName InMessage)
    {
        
    }

    /**********************************Interact********************************/
    /** 子面板开始交互 */
    UFUNCTION()
    void Start()
    {
        if(IsValid(Panel))
            IndexInSwitcher = Panel.WidgetSwitcher.GetChildIndex(this);
    }

    /** 子面板结束交互 */
    UFUNCTION()
    void End()
    {
        UInteractDeviceComponent_AS IComp = GetInteractionComponent();
        if(IsValid(IComp) && IsValid(Panel))
            IComp.AllClient_UIPanel_ReceiveMessage(InteractDevice, false, bIsExitAtEnd ? InteractDeviceMessage::SubPanelExitAtEndMsg : InteractDeviceMessage::SubPanelCompleteMsg);
    }
}
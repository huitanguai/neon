class UTroubleCompleteSubPanel : UInteractionSubPanelBase_AS
{
    UPROPERTY(BindWidgetAnim, Transient)
	UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	UWidgetAnimation AnimLoop;

    void Start() override
    {
        Super::Start();

        // UGameplayMessageSubsystem GameplayMessageSubsystem = UGameplayMessageSubsystem::Get();
        // if(IsValid(GameplayMessageSubsystem))
        // {
        //     FSubFlowParam P;
        //     P.Msg = InteractDeviceMessage::TroubleFlowCompleteMsg;
        //     GameplayMessageSubsystem.BroadcastMessage(GameplayTags::Event_Interact_Device_SubFlow, P);
        // }
        FWidgetAnimationDynamicEvent AnimStartFinish;
        AnimStartFinish.BindUFunction(this, n"End"); 
        BindToAnimationFinished(AnimStart, AnimStartFinish);
        PlayAnimation(AnimStart);
    }

    void End() override
    {
        PlayAnimation(AnimLoop, 0.f, 0);

        Super::End();
        
    }

    void ReceiveMessage(FName InMessage) override
    {
        Super::ReceiveMessage(InMessage);
        
        if(InMessage == InteractDeviceMessage::RestoreAllInteractionMsg)
        {
            //TODO: ZYY 还原
        }
    }

}
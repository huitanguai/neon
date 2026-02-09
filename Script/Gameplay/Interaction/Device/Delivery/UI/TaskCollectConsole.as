enum ETaskCollectWidget
{
    //按键
    SubmitUI,
    //进度
    LoadingUI,
}


UCLASS()
class UTaskCollectConsole:UInteractionPanelBase_AS
{

    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_Progress_Task;

    UPROPERTY(BindWidget)
    UProgressBar ProgBar_Task;

    // UPROPERTY(BindWidget)
    // UInteractionEnterUI WBP_HUD_OpenConsole;

    UPROPERTY(BindWidget)
    UOverlay FrameButton;
    

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOnStage1;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimDelivery;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOnStage2;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimLoop;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOver;

    UPROPERTY()
    float CountDownTime = 1.5f;

    //显示时间
    float DeliveryTime;

    FTimerHandle TimeHandle;

    bool bSatrtInteraction = false;

    UFUNCTION(BlueprintOverride)
    void RefreshUI()
    {
        Super::RefreshUI();
        if(CurrentStep  == int32(ETaskCollectWidget::SubmitUI))
        {
            //OnOpenConsoleFinished() 已自动跳转
        }else if(CurrentStep  == int32(ETaskCollectWidget::LoadingUI))
        {
            //OnAnimDeliveryFinished();已自动跳转
        }
    }

    UFUNCTION(BlueprintOverride)
    void ResetUI()
    {
        StopAllAnimations();
        InteractDevice.SetUIActive(false);
        UnbindAllFromAnimationFinished(AnimOnStage1);
        UnbindAllFromAnimationFinished(AnimDelivery);
        UnbindAllFromAnimationFinished(AnimOnStage2);
        UnbindAllFromAnimationFinished(AnimOver);
        PlayAnimation(AnimDelivery, 2.0, 1, EUMGSequencePlayMode::Reverse, 5.0, false);
    }


    UFUNCTION(BlueprintOverride)
    void ReceiveMessage(bool InIsDevce, FName InMessage)
    {
        Super::ReceiveMessage(InIsDevce,InMessage);
        if(InMessage == InteractDeviceMessage::OpenUIMsg)
        {
            OpenConsole();
        }
        else if(InMessage == InteractDeviceMessage::UTaskCollectConsole_OnKeyDown)
        {
            if(!InteractDevice.IsLocalPlayerInteract())
            {
                ShowDeliveryStart();
            }
        }
        else if(InMessage == InteractDeviceMessage::RestoreAllInteractionMsg)
        {
            //TODO: 还原
        }
    }


    void OpenConsole()
    {
        bool bIsInClient = Neon::ActorInClient(this.GetOwningPlayer());
        Print(f"OpenConsole,{bIsInClient}");
        DeliveryTime = CountDownTime;
        //WBP_HUD_OpenConsole.PlayStartAnim(this);
        bSatrtInteraction = true;
        //SetColorAndOpacity(FLinearColor(1,1,1,1));
        //TimeHandle = System::SetTimer(this,f"OnOpenConsoleFinished",2,false);
        OnOpenConsoleFinished();
    }



    UFUNCTION(BlueprintOverride)
    void OnOpenConsoleFinished()
    {
        //System::ClearAndInvalidateTimerHandle(TimeHandle);
        FWidgetAnimationDynamicEvent InDelegate;
        InDelegate.BindUFunction(this,n"OnAnimStage1Finished");
        BindToAnimationFinished(AnimOnStage1,InDelegate);
        PlayAnimation(AnimOnStage1,0,1,EUMGSequencePlayMode::Forward,1.5);
        //FrameButton.SetRenderOpacity(1);
       
    }

    UFUNCTION()
    void OnAnimStage1Finished()
    {
        if(InteractDevice.IsLocalPlayerInteract())
        {
            TaskUtil::BindKey(this,n"KeyboardPress");
        }
        UnbindAllFromAnimationFinished(AnimOnStage1);
        PlayAnimation(AnimOver, 1.0, 1, EUMGSequencePlayMode::Reverse, 5.0, false);
    }


    UFUNCTION()
    void KeyboardPress(FKey InKey, EInputEvent InInputEvent)
    {
        if(IsValid(InteractDevice) && !InteractDevice.IsInInteract())
        {
            TaskUtil::UnBindKey(this,n"KeyboardPress");
            return;
        }
        if(InKey != EKeys::A || InInputEvent != EInputEvent::IE_Pressed)
            return;
        TaskUtil::UnBindKey(this,n"KeyboardPress");

        ShowDeliveryStart();

        UInteractDeviceComponent_AS IComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(IsValid(IComp))
        {
            IComp.AllClient_UIPanel_ReceiveMessage(InteractDevice, false, InteractDeviceMessage::UTaskCollectConsole_OnKeyDown);
        }  
        UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/UI/Correct.Correct"));
        AkGameplay::PostEvent(Event, nullptr, 0);

    }

    void ShowDeliveryStart()
    {
        FWidgetAnimationDynamicEvent InDelegate;
        InDelegate.BindUFunction(this,n"OnAnimDeliveryFinished");
        BindToAnimationFinished(AnimDelivery,InDelegate);
        PlayAnimation(AnimDelivery,0,1,EUMGSequencePlayMode::Forward,1.5);
    }


    UFUNCTION()
    void OnAnimDeliveryFinished()
    {
        UnbindAllFromAnimationFinished(AnimDelivery);
        StartBy(1);
        FWidgetAnimationDynamicEvent InDelegate;
        InDelegate.BindUFunction(this,n"OnAnimStage2Finished");
        BindToAnimationFinished(AnimOnStage2,InDelegate);
        PlayAnimation(AnimOnStage2,0,1,EUMGSequencePlayMode::Forward,1.5);
        PlayAnimation(AnimLoop,0,0);
        CurrentStep = int32(ETaskCollectWidget::LoadingUI);
        if(InteractDevice.IsLocalPlayerInteract())
        {
            InteractDevice.SaveInteractState();
        }
        ADeliveryInteraction_AS DDevice = Cast<ADeliveryInteraction_AS>(InteractDevice);
        if(IsValid(DDevice))
        {
            DDevice.FinishSubmit();
        }
        else
        {
            ADeliveryInteractionNewItem_AS DDeviceN = Cast<ADeliveryInteractionNewItem_AS>(InteractDevice);
            if(IsValid(DDeviceN))
            {
                DDeviceN.FinishSubmit();
            }
        }
    }

    UFUNCTION()
    void OnAnimStage2Finished()
    {
        UnbindAllFromAnimationFinished(AnimOnStage2);
    }



    // void OnAnimOverFinished()
    // {
    //     SetColorAndOpacity(FLinearColor(1,1,1,0));
    // }

    UFUNCTION(BlueprintOverride)
    void Tick(FGeometry MyGeometry, float InDeltaTime)
    {
        if(CurrentStep == int32(ETaskCollectWidget::LoadingUI))
        {
            DeliveryTime = DeliveryTime - InDeltaTime;
            if(DeliveryTime <= 0)
            {
                DeliveryTime = 0;
                if(bSatrtInteraction)
                {
                    bSatrtInteraction = false;
                    PlayAnimOver();
                }
                
            }
            float  Rate = (CountDownTime - DeliveryTime)/CountDownTime;
            int32 IntRate = Math::FloorToInt(Rate*100);
            FString TempString = f"{IntRate}%";
            Txt_Progress_Task.SetText(FText::FromString(TempString));
            ProgBar_Task.SetPercent(Rate);
        }
    }

    void PlayAnimOver()
    {
        UInteractDeviceComponent_AS IComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        FWidgetAnimationDynamicEvent InDelegate;
        InDelegate.BindUFunction(this,n"PlayAnimOverFuc");
        BindToAnimationFinished(AnimOver,InDelegate);
        PlayAnimation(AnimOver,0,1,EUMGSequencePlayMode::Forward,1.5);
        if(InteractDevice.IsLocalPlayerInteract())
        {
            //TODO: ZLY
            // if(InteractDevice.TaskData != nullptr)
            // {
            //     UTaskNodeBase CurNode = InteractDevice.TaskData.GetCurNode();
            //     if(CurNode != nullptr)
            //     {
            //         Log(f"UTaskCollectConsole::PlayAnimOverFuc Neon::InteractionToASEvent ActorId={InteractDevice.ActorId} DoneEvent={CurNode.NodePram.DoneEvent}");
            //         Neon::InteractionToASEvent(InteractDevice,InteractDevice.ActorId,CurNode.NodePram.DoneEvent);
            //     }
            // }
            if(IsValid(IComp))
            {
                IComp.AllClient_UIPanel_ReceiveMessage(InteractDevice, false, InteractDeviceMessage::UTaskCollectConsole_UpDone);
            }  
        }

        CurrentStep = 0;
        if(IsValid(IComp))
        {
            IComp.AllClient_UIPanel_ReceiveMessage(InteractDevice, false, InteractDeviceMessage::SubPanelExitAtEndMsg);
        }
    }

    UFUNCTION()
    void PlayAnimOverFuc()
    {
        UnbindAllFromAnimationFinished(AnimOver);
        StopAllAnimations();
        PlayAnimation(AnimDelivery, 2.0, 1, EUMGSequencePlayMode::Reverse, 5.0, false);
        InteractDevice.SetUIActive(false);

    }
}
class UGameMarkComponent_AS : UActorComponent
{   
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    UInputAction MouseAction;

    TMap<int64, uint32> IABindHandles;

    private int64 _SingleClickTimeStamp = 0;
    private int64 MouseButtonDownTime = 0;
    private int64 CheckDoubleClickTime = 0;
    private EMarkInput _LastInputClick = EMarkInput::MMBClick;

    private float WaitDoubleClickTime = 0.2f;
    private float LongPressTriggerTime = 0.15f;
    private bool bIsWaitingForDoubleClick = false;
    private int MouseDownCount = 0;
    private bool bIsPressed = false;

    FTimerHandle SingleClickTimerHandle;
    bool bBindedInput = false;
    bool bIsClient = false;

    // 控件组件
    UPROPERTY(EditAnywhere, Category = "Config|ItemWheel")
    TSubclassOf<UUserWidget> WidgetClass;
	UPROPERTY()
	UWidgetComponent ItemWheelWidgetComp;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        bIsClient = Neon::IsClientOrStandalone(this.GetOwner());
    }
    
    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if(bIsClient && bBindedInput == false)
        {
           BindInput();
           this.SetComponentTickEnabled(false);
        }
    }

    UFUNCTION()
    void BindInput()
    {
        bIsWaitingForDoubleClick = false;
        ALyraPlayerController LyraPC = MarkUtil::GetLocalPlayerController(GetWorld());
        if(!IsValid(LyraPC))
        {
            Error("UGameMarkComponent_AS BindInput ALyraPlayerController Is InValid111");
            ALyraPlayerState LyraPS = Cast<ALyraPlayerState>(this.GetOwner());
            LyraPC = Cast<ALyraPlayerController>(LyraPS.GetPlayerController());
            if(!IsValid(LyraPC))
            {
                Error("UGameMarkComponent_AS BindInput ALyraPlayerController Is InValid222");
                return;
            }
        }

        ALyraPlayerState LyraPS = MarkUtil::GetLocalPlayerState(GetWorld());
        if(!IsValid(LyraPS))
        {
            Error("UGameMarkComponent_AS BindInput ALyraPlayerState Is InValid");
            return;
        }
        
        bBindedInput = true;
        ULyraInputComponent LyraInputComponent = ULyraInputComponent::Get(LyraPC);
        int64 PlayerUID = LyraPS.GetPlayerUID(); 
        ALyraPlayerState SelfLyraPS = Cast<ALyraPlayerState>(GetOwner());
        int64 SelfPlayerUID = SelfLyraPS.GetPlayerUID();
        if(SelfPlayerUID != PlayerUID) return;

        Log(f"UGameMarkComponent_AS BindInput PlayerUID:{PlayerUID} SelfPlayerUID:{SelfPlayerUID}");
        if(IsValid(LyraInputComponent) && !IABindHandles.Contains(PlayerUID))
        {
            uint32 ActionEventBindingHandle = LyraInputComponent.BindAction(MouseAction, 
                    ETriggerEvent::Triggered,
                    FEnhancedInputActionHandlerDynamicSignature(this, n"Input_Action")).GetHandle();
            IABindHandles.Add(PlayerUID, ActionEventBindingHandle);      
        }
    }

    void UnBindInput()
    {
        ALyraPlayerController LyraPC = MarkUtil::GetLocalPlayerController(GetWorld());
        ALyraPlayerState LyraPS = MarkUtil::GetLocalPlayerState(GetWorld());
        if(!IsValid(LyraPC) )
        {
            Error("UGameMarkComponent_AS UnBindInput ALyraPlayerController Is InValid");
            return;
        }

        if(!IsValid(LyraPS))
        {
            Error("UGameMarkComponent_AS UnBindInput ALyraPlayerState Is InValid");
            return;
        }

        ULyraInputComponent LyraInputComponent = ULyraInputComponent::Get(LyraPC);
        if(!IsValid(LyraInputComponent))
        {
            return;
        }

        int64 PlayerUID = LyraPS.GetPlayerUID();
        if(IABindHandles.Contains(PlayerUID))
        {
            LyraInputComponent.RemoveBindingByHandle(IABindHandles[PlayerUID]);
            IABindHandles.Remove(PlayerUID);
        }
    }

    UFUNCTION()
    void Input_Action(FInputActionValue ActionValue, float32 ElapsedTime, float32 TriggeredTime, UInputAction SourceAction)
    {
        ALyraPlayerState LPS = MarkUtil::GetLocalPlayerState(GetWorld());
        ALyraPlayerController LyraPC = MarkUtil::GetLocalPlayerController(GetWorld());
        if(!IsValid(LPS) || !IsValid(LyraPC)) return;

        UGameMarkComponent_AS MarkComp = MarkUtil::GetLocalMarkComponent(GetWorld());
        if(!IsValid(MarkComp))
        {
            Error("UGameMarkComponent_AS::Input_Action: UGameMarkComponent_AS is not valid");
            return;
        }
        
        //检查是否倒地,倒地后不能打标记
        APawn Pawn = LyraPC.GetControlledPawn();
        if(IsValid(Pawn))
        {
            ULyraHealthComponent HealthComp = ULyraHealthComponent::FindHealthComponent(Pawn);
            if(IsValid(HealthComp) && HealthComp.IsDowned()) 
            {
                Log("UGameMarkComponent_AS Input_Action Local Pawn IsDowned, Can't Mark!");
                return;
            }
        }
        
        FMarkValueConfig MarkValueCfg = MarkUtil::GetMarkValueConfig();
        LongPressTriggerTime = MarkValueCfg.LongPressTriggerTime;
        WaitDoubleClickTime = MarkValueCfg.WaitDoubleClickTime;
        //鼠标按下
        if(ActionValue.ToString() == "true")
        {
            // Log(f"Input_Action ActionValue ElapsedTime:{ElapsedTime} LongPressTriggerTime:{LongPressTriggerTime}");
            if(ElapsedTime < LongPressTriggerTime)
            {
                MouseDownCount++;
                if(MouseDownCount >=2)
                {
                    OnDoubleClickConfirm();
                    return;
                }
            }         
            
            //长按
            if(MouseButtonDownTime > 0)
            {
                if(MouseButtonDownTime + LongPressTriggerTime * 1000 > TaskUtil::GetServerMillTime())
                {
                    MouseDownCount = 0;
                    bIsPressed = false;
                    MouseButtonDownTime = 0;
                    CheckDoubleClickTime = 0;
                    OnLongPressClickConfirm();
                    return;
                }
            }
            
            bIsPressed = true;
            MouseButtonDownTime = TaskUtil::GetServerMillTime();
            //双击
            // Log(f"Input_Action ActionValue MouseDownCount:{MouseDownCount}");
            if(MouseDownCount >=2 && ElapsedTime < LongPressTriggerTime)
            {
                OnDoubleClickConfirm();
                return;
            }

            //单击
            if(!bIsWaitingForDoubleClick)
            {
                SetFirstPressHandle();
                bIsWaitingForDoubleClick = true;
                SingleClickTimerHandle = System::SetTimerByName(this, n"OnSingleClickConfirm", WaitDoubleClickTime, bLooping = false);
            }
            else
            {
                // 第二次按下：触发双击，取消单击
                _ClearSingleClickHandle();
            }
        }
        //鼠标抬起
        else if(ActionValue.ToString() == "false")
        {
            OnLongReleaseClickConfirm();
            if(CheckDoubleClickTime > 0)
            {
                if(CheckDoubleClickTime + LongPressTriggerTime * 1000 > TaskUtil::GetServerMillTime())
                {
                    MouseDownCount = 0;    
                    bIsPressed = false;
                    MouseButtonDownTime = 0;
                    CheckDoubleClickTime = 0;
                    return;
                }
            }

            if(bIsPressed)
            {
                bIsPressed = false;
                CheckDoubleClickTime = TaskUtil::GetServerMillTime();
            } 
        }
    }

    /**首次中键按下记录地点 */
    private void SetFirstPressHandle()
    {
        // Log(f"Input_Action SetFirstPress");
        UMarkMgr MarkMgr = UMarkMgr::Get();
        MarkMgr.SetModeLocation(1);
    }

    private void _ClearSingleClickHandle()
    {
        bIsWaitingForDoubleClick = false;
        System::ClearAndInvalidateTimerHandle(SingleClickTimerHandle);
    }

    /**长按按下 */
    void OnLongPressClickConfirm()
    {
        // Log(f"Input_Action ActionValue Long Pressed");
        MouseDownCount = 0;
        _ClearSingleClickHandle();
        UMarkMgr MarkMgr = UMarkMgr::Get();
        MarkMgr.HandleOpenItemMarkWheel();
    }

    /**长按抬起 */
    void OnLongReleaseClickConfirm()
    {
        // Log(f"Input_Action ActionValue Long Released");
        MarkUtil::HideCommonMarkDot();
        UMarkMgr MarkMgr = UMarkMgr::Get();
        MarkMgr.CloseItemMarkWheel();
    }

    /**双击 */
    void OnDoubleClickConfirm()
    {
        // Log(f"Input_Action ActionValue DoubleClick");
        MouseDownCount = 0;
        MarkUtil::HideCommonMarkDot();
        _ClearSingleClickHandle();
        UMarkMgr MarkMgr = UMarkMgr::Get();
        MarkMgr.HandleMark(EMarkInput::MMBDoubleClick);
        // // Log(f"Input_Action DoubleClick OffsetTime:{NowTime - _DoubleClickTimeStamp}");
        // if (NowTime - _DoubleClickTimeStamp >= 1000)
        // {
        //     UMarkMgr MarkMgr = UMarkMgr::Get();
        //     MarkMgr.HandleMark(EMarkInput::MMBDoubleClick);
        //     _DoubleClickTimeStamp = MarkUtil::GetServerMillTime();
        // }
        // else if (NowTime - _DoubleClickTimeStamp > 250  && NowTime - _DoubleClickTimeStamp < 1000)
        // {
        //     ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("MarkClickFrequently"));
        // }
    }

    /**单击 */
    UFUNCTION()
    void OnSingleClickConfirm()
    {
        // Log("Input_Action ActionValue Single Click");
        MouseDownCount = 0;
        MarkUtil::HideCommonMarkDot();
        bIsWaitingForDoubleClick = false;
        int64 NowTime = MarkUtil::GetServerMillTime();
        int32 ClickInterval =  MarkUtil::GetMarkValueConfig().ClickInterval;
        if (NowTime - _SingleClickTimeStamp >= ClickInterval)
        {
            UMarkMgr MarkMgr = UMarkMgr::Get();
            MarkMgr.HandleMark(EMarkInput::MMBClick);
        }
        else if (NowTime - _SingleClickTimeStamp > 250  && NowTime - _SingleClickTimeStamp < ClickInterval)
        {
            ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("MarkClickFrequently"));
        }
        _SingleClickTimeStamp = MarkUtil::GetServerMillTime();
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        
    }

    /**添加标记 */
    UFUNCTION(Server)
    void SendMark_Server(int64 InPlayerUID, FCrossHairHitActor InHitActorInfo, EMarkInput InputType, float InDistance, int32 SelectIndex = 0)
    {
        ShowMarkTip_NetMulticast(InPlayerUID, InHitActorInfo, InputType, InDistance, SelectIndex);
    }

    /**响应标记 */
    UFUNCTION(Server)
    void ResponMark_Server(int64 OwnedMarkPlayerUID, int64  ResonMarkPlayerUID, FString ActorName, int32 SelectIndex = 0)
    {
        ResponMark_NetMulticast(OwnedMarkPlayerUID, ResonMarkPlayerUID, ActorName, SelectIndex);
    }

    /**移除标记 */
    UFUNCTION(Server)
    void RemoveMark_Server(int64 OwnerPlayerUID, bool bAutoRemove = false)
    {
        RemoveMark_NetMulticast(OwnerPlayerUID, bAutoRemove);
    }

    /**添加标记通知 */
    UFUNCTION(NetMulticast)
    void ShowMarkTip_NetMulticast(int64 InPlayerUID, FCrossHairHitActor InHitActorInfo, EMarkInput InputType, float InDistance, int32 SelectIndex = 0)
    {
        if(!bIsClient) return;

        // Log("UGameMarkComponent_AS ShowMarkTip_NetMulticast");
        if(MarkUtil::IsLocalPlayer(InPlayerUID, GetWorld()))
        {
            // Log(f"UGameMarkComponent_AS ShowMarkTip_NetMulticast LocalPlayerUID:{InPlayerUID}");
        }

        UMarkMgr MarkMgr = UMarkMgr::Get();
        int64 Timestamp = TaskUtil::GetServerMillTime();
        //空点位名：EmptyActor_UIDXXX_TimeXXX
        FString ActorName = InHitActorInfo.ActorName + "_" + InPlayerUID + "_" + Timestamp;
        MarkMgr.AddMarkActor(InPlayerUID, ActorName, InHitActorInfo.Actor, InHitActorInfo.Location, InHitActorInfo.HitActorType, InputType, InDistance, SelectIndex);
    }

    /**响应标记通知 */
    UFUNCTION(NetMulticast)
    void ResponMark_NetMulticast(int64 OwnedMarkPlayerUID, int64  ResonMarkPlayerUID, FString ActorName, int32 bSelectIndex)
    {
        if(!bIsClient) return;

        Log(f"UGameMarkComponent_AS ResponMark_NetMulticast OwnedMarkPlayerUID:{OwnedMarkPlayerUID} ResonMarkPlayerUID:{ResonMarkPlayerUID} bSelectIndex:{bSelectIndex}");
        UMarkMgr MarkMgr = UMarkMgr::Get();
        MarkMgr.UpdateMarkActor(OwnedMarkPlayerUID, ResonMarkPlayerUID, ActorName, bSelectIndex);
    }

    /**移除标记通知 */
    UFUNCTION(NetMulticast)
    void RemoveMark_NetMulticast(int64 OwnerPlayerUID, bool bAutoRemove)
    {
        if(!bIsClient) return;

        Log(f"UGameMarkComponent_AS RemoveMark_NetMulticast PlayerUID:{OwnerPlayerUID} bAutoRemove:{bAutoRemove}");
        UMarkMgr MarkMgr = UMarkMgr::Get();
        MarkMgr.RemoveMarkActor(OwnerPlayerUID, bAutoRemove);
    }

//# region 创建WidgetComponent
    void CreateWidgetComponent()
    {
        // ALyraPlayerState SelfLyraPS = Cast<ALyraPlayerState>(GetOwner());
        // SelfLyraPS.GetLyraPlayerController();
        // OwningCharacter
        // // 创建控件组件
		// ItemWheelWidgetComp = OwningCharacter.GetOrCreateComponent(UWidgetComponent, n"ItemWheelWidgetComp");
		// if (IsValid(ItemWheelWidgetComp))
		// {
		// 	// 设置参数
		// 	ItemWheelWidgetComp.SetWidgetSpace(EWidgetSpace::Screen);

		// 	// 创建3D Widget
		// 	auto UserWidget = WidgetBlueprint::CreateWidget(WidgetClass, OwningCharacter.GetLyraPlayerController());
		// 	UserWidget.SetRenderScale(FVector2D(0.3f, 0.3f));
		// 	UserWidget.SetRenderTranslation(FVector2D(250.0f, 300.0f));

		// 	// 挂载到Mesh
		// 	ItemWheelWidgetComp.SetWidget(UserWidget);
		// 	ItemWheelWidgetComp.AttachToComponent(OwningCharacter.Mesh);
		// }
    }

//# endregion 创建WidgetComponent
}
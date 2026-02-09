struct FMarkWheelStyleData
{
    TArray<FMarkWheelItemData> ItemList;
}

class UItemMarkWheelPanel : UWndBase
{
    private UCanvasPanel FrameRingSelect;
    private UCommonTextBlock TxtTitle;
    private UUMGItemMarkWheelPanel UMGInstance;
    private UWidgetAnimation AnimStart;

    FVector2D FirstPosition = FVector2D::ZeroVector;
    TArray<UMarkWheelItem> ItemWidgetList;
    TArray<uint32> HandleList;
    TMap<EMarkItemWheel, FMarkWheelStyleData> MarkWheelStyleMap;
    EMarkItemWheel ItemWheelType;
    UMarkMgr MarkMgr;

    bool bStartTrigger = false;
    int32 SelectIndex = -1;
    float ToAngle = 0;
    private const FName _TickTag = n"_TickTag";

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        FMarkWheelStyleData QuickMsgStyleData;
        QuickMsgStyleData.ItemList.Add(FMarkWheelItemData("LeaveHere", "T_Mark_Leave"));//1避开这里
        QuickMsgStyleData.ItemList.Add(FMarkWheelItemData("ComeHere", "T_Mark_Mobile"));//2到这里来
        QuickMsgStyleData.ItemList.Add(FMarkWheelItemData("NeedBackup", "T_Mark_Help"));//3需要支援
        QuickMsgStyleData.ItemList.Add(FMarkWheelItemData("NeedSupply", "T_Mark_Materials"));//4需要物资
        QuickMsgStyleData.ItemList.Add(FMarkWheelItemData("AttackHere", "T_Mark_Aim"));//5攻击这里
        MarkWheelStyleMap.Add(EMarkItemWheel::QuickMsg, QuickMsgStyleData);

        FMarkWheelStyleData RespondStyleData;
        RespondStyleData.ItemList.Add(FMarkWheelItemData("Yes", "T_Mark_Confirm"));//1是
        RespondStyleData.ItemList.Add(FMarkWheelItemData("No", "T_Mark_Deny"));//2否
        MarkWheelStyleMap.Add(EMarkItemWheel::RespondTeamMate, RespondStyleData);

        FrameRingSelect = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FrameRingSelect"));
        TxtTitle = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtTitle"));
        AnimStart = UMGWidget.GetAnimationByName(n"AnimStart");

        UMGInstance =  Cast<UUMGItemMarkWheelPanel>(UMGWidget);
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        MarkMgr = UMarkMgr::Get();
        _SetItemUnSelect();
        
        auto ThisWndData = Cast<UItemMarkWheelWndData>(WndData);
        if(ThisWndData != nullptr)
        {
            SetData(ThisWndData.ItemWheelType);
        }

        auto TickMgr = GetOrCreateTickContainer();
        TickMgr.UnRegisterTick(_TickTag);
        TickMgr.RegisterTick(_TickTag, 0, FOnCommonTickFired(this, n"Tick"));   
        PlayUIAnimation(n"AnimStart", 1, EUMGSequencePlayMode::Forward, 0, 10.f);
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        ACharacter PlayerCharacter = Gameplay::GetPlayerCharacter(0);
        if(PlayerCharacter != nullptr)
        {
            ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(PlayerCharacter);
            if(LyraCharacter != nullptr)
            {

                ULyraInputComponent LyraInputComponent = ULyraInputComponent::Get(LyraCharacter);
                if(LyraInputComponent != nullptr)
                {
                    for(auto KeyValue : HandleList)
                    {
                        LyraInputComponent.RemoveBindingByHandle(KeyValue);
                    }
                }
            }
        }

        UEnhancedInputLocalPlayerSubsystem Subsystem = UEnhancedInputLocalPlayerSubsystem::Get(Gameplay::GetPlayerController(0));
        if(Subsystem != nullptr)
        {
            FModifyContextOptions Options;
            Subsystem.RemoveMappingContext(UMGInstance.WheelHudIMappingContext,Options);
        }
        bStartTrigger = false;
        MarkUtil::HideCommonMarkDot();

        SetSelectItemToUpdate();

        GetOrCreateTickContainer().UnRegisterTick(_TickTag);
    }

    UFUNCTION()
    void Tick(float32 InDeltaTime)
    {
        float CurAngle = FrameRingSelect.GetRenderTransformAngle();
        if(ToAngle > CurAngle)
        {
            if(ToAngle - CurAngle > 180)
            {
                CurAngle = CurAngle + 360;
            }
        }else
        {
            if(CurAngle - ToAngle > 180)
            {
                CurAngle = CurAngle - 360;
            }
        }
        float Dir =  ToAngle - CurAngle > 0 ? 1.0 : -1.0;

        float NewAngle = CurAngle + Dir * UMGInstance.PerFramLerpAngle;

        NewAngle = (NewAngle * Dir > ToAngle * Dir) ? ToAngle : NewAngle;
        FrameRingSelect.SetRenderTransformAngle(NewAngle);

        if(ItemWheelType == EMarkItemWheel::RespondTeamMate && !MarkMgr.CheckCrossHairIsInTeammateRange())
        {
            SetSelectItemToUpdate();
        }
    }

    /**处理选中的Item */
    void SetSelectItemToUpdate()
    {
        MarkMgr.HandleMark(EMarkInput::MMBLongPressed, SelectIndex);
    }

    /**更新数据 */
    void SetData(EMarkItemWheel InItemWheelType)
    {
        ItemWheelType = InItemWheelType;
        SelectIndex = -1;
        ToAngle = 0;

        _InitPanel();
    }

    private void _InitPanel()
    {   
        FirstPosition = FVector2D::ZeroVector;
        bStartTrigger = false;

        ItemWidgetList.Empty();
        for(int32 i= 0; i < UMGInstance.MaxItemNum; i++)
        {
            auto ItemWidget = Cast<UMarkWheelItem>(UMGInstance.FindChildWidget(FName(FString::Format("WBPMenuItem0{0}",i + 1))));
            if(ItemWidget != nullptr)
            {
                if(MarkWheelStyleMap.Contains(ItemWheelType))
                {
                    if(MarkWheelStyleMap[ItemWheelType].ItemList.IsValidIndex(i))
                    {
                        ViewUtil::SetActive(ItemWidget, true);
                        FName UIResID = FName(MarkWheelStyleMap[ItemWheelType].ItemList[i].UIResID);
                        ItemWidget.SetData(i, UIResID);
                    }
                    else
                    {
                        ViewUtil::SetActive(ItemWidget, false);
                    }
                }
                
                ItemWidgetList.Add(ItemWidget);
            }
        }

        _BindAction();
    }

    private void _BindAction() 
    {
        ACharacter PlayerCharacter = Gameplay::GetPlayerCharacter(0);
        if(PlayerCharacter != nullptr)
        {
            ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(PlayerCharacter);
            if(LyraCharacter != nullptr)
            {
                UEnhancedInputLocalPlayerSubsystem Subsystem = UEnhancedInputLocalPlayerSubsystem::Get(Gameplay::GetPlayerController(0));
                if(Subsystem != nullptr && UMGInstance.WheelHudIMappingContext !=nullptr)
                {
                    FModifyContextOptions Options;
                    Subsystem.AddMappingContext(UMGInstance.WheelHudIMappingContext, UMGInstance.InputMapPriority,Options);
                }
                ULyraInputComponent LyraInputComponent = ULyraInputComponent::Get(LyraCharacter);
                if(LyraInputComponent != nullptr)
                {
                    FEnhancedInputActionEventBinding& ActionEventBinding = LyraInputComponent.BindAction(UMGInstance.MouseAction, ETriggerEvent::Triggered, FEnhancedInputActionHandlerDynamicSignature(this, n"_Input_Action"));
                    HandleList.Add(ActionEventBinding.GetHandle());
                }
            }
            
        }
    }

    UFUNCTION()
    private void _Input_Action(FInputActionValue ActionValue, float32 ElapsedTime, float32 TriggeredTime, UInputAction SourceAction)
    {
        //显示鼠标位置
        MarkUtil::ShowCommonMarkDot();
        FVector2D ScreenPos = MarkMgr.GetScreenCenterPosition();
        FVector2D CurPosition = MarkUtil::GetMousePosition();
        if(FirstPosition == FVector2D::ZeroVector)
        {
            APlayerController PC = Gameplay::GetPlayerController(0);
            if(IsValid(PC))
            {
                PC.SetMouseLocation(int(ScreenPos.X),int(ScreenPos.Y));
                CurPosition = ScreenPos;
            }
            FirstPosition = ScreenPos;
        }

        bStartTrigger = false;
        if(!bStartTrigger)
        {
            float Len = CurPosition.Distance(ScreenPos);
            if(Len >= UMGInstance.MouseMinTriggerValue)
            {
                bStartTrigger = true;
            }
        }
        
        if(bStartTrigger)
        {
            FVector2D Newdif = CurPosition - FirstPosition;
            Newdif.Y = - Newdif.Y;
            Newdif.Normalize();
            FVector2D StartDir = FVector2D(0 , 1);
            float Dot = StartDir.DotProduct(Newdif);
            Dot = Math::Clamp(Dot,-1.0f,1.0f);
            float Ahd = Math::Acos(Dot);
            float CP = Newdif.CrossProduct(StartDir);
            if (CP < 0)
            {
                Ahd = - Ahd + 2 * PI;
            }
            ToAngle = Math::RadiansToDegrees(Ahd);
            int32 Index = Math::FloorToInt(ToAngle / UMGInstance.ItemAngle);
            ToAngle = _NormalizeAngle(ToAngle);
            ToAngle =  Index * UMGInstance.ItemAngle; 
            if(MarkWheelStyleMap[ItemWheelType].ItemList.IsValidIndex(Index))
            {
                _SetItemSelect(Index);
            }
            else
            {
                _SetItemUnSelect();
            }
        }
        else
        {
            _SetItemUnSelect();
        }
    }

    private void _SetItemSelect(int32 Index)
    {
        ViewUtil::SetActive(FrameRingSelect, true);
        if(Index != SelectIndex)
        {
            SelectIndex = Index;
            
            //播放选择音效
            MarkMgr.PlaySound(UMGInstance.AudioEvent);
            for(auto ItemWidget : ItemWidgetList)
            {
                int32 TmpIndex = ItemWidget.GetIndex();
                ItemWidget.SetSelectState(SelectIndex == TmpIndex);
            }
        }

        if(MarkWheelStyleMap.Contains(ItemWheelType))
        {
            if(MarkWheelStyleMap[ItemWheelType].ItemList.IsValidIndex(SelectIndex))
            {
                FString Msg = MarkWheelStyleMap[ItemWheelType].ItemList[SelectIndex].Msg;
                TxtTitle.SetText(NeonL10N::GetCodeText(Msg));
            }
        }
    }

    private void _SetItemUnSelect()
    {
        SelectIndex = -1;
        for(auto ItemWidget : ItemWidgetList)
        {
            ItemWidget.SetSelectState(false);
        }
        TxtTitle.SetText(NeonL10N::GetCodeText("Cancel"));
        ViewUtil::SetActive(FrameRingSelect, false);
    }

    private float _NormalizeAngle(float Angle)
    {
        float BackData = Angle;
        if(Angle > 180)
        {
            BackData = Angle - 360;
        }
        return BackData;
    }
}
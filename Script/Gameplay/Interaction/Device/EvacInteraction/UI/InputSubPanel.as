struct FMissionKey_AS
{
    UPROPERTY()
    TArray<FGameplayTag> MissionKeys;
}

class UInputSubPanel : UInteractionSubPanelBase_AS
{
    UPROPERTY(BindWidget)
    UCommonActivatableWidgetSwitcher Switcher_Key1;
    UPROPERTY(BindWidget)
    UCommonActivatableWidgetSwitcher Switcher_Key2;
    UPROPERTY(BindWidget)
    UCommonActivatableWidgetSwitcher Switcher_Key3;
    UPROPERTY(BindWidget)
    UCommonActivatableWidgetSwitcher Switcher_Key4;
    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_EvacKey1_1;
    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_EvacKey1_2;
    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_EvacKey1_3;
    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_EvacKey1_4;
    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_EvacKey1_5;
    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_EvacKey2_1;
    UPROPERTY(BindWidget)		
    UCommonTextBlock Txt_EvacKey2_2;
    UPROPERTY(BindWidget)		
    UCommonTextBlock Txt_EvacKey2_3;
    UPROPERTY(BindWidget)		
    UCommonTextBlock Txt_EvacKey2_4;
    UPROPERTY(BindWidget)		
    UCommonTextBlock Txt_EvacKey2_5;
    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_EvacKey3_1;
    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_EvacKey3_2;
    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_EvacKey3_3;
    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_EvacKey3_4;
    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_EvacKey3_5;
    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_EvacKey4_1;
    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_EvacKey4_2;
    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_EvacKey4_3;
    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_EvacKey4_4;
    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_EvacKey4_5;

    UPROPERTY(Category = "Config")
    TMap<FGameplayTag, FText> TagToTextDic;
    UPROPERTY(Category = "Config")
    UAkAudioEvent RightSound;
    UPROPERTY(Category = "Config")
    UAkAudioEvent WrongSound;
    UPROPERTY(Category = "Config")
    TArray<UAkAudioEvent> StartSounds;
    UPROPERTY(Category = "Config")
    TArray<UAkAudioEvent> CompleteSounds;
    UPROPERTY(Category = "Config")
    float ResetTime = 0.5f;

    UPROPERTY(EditAnywhere)
    UDataTable DataTable;

    TArray<FGameplayTag> ExpectedSequence;
    TArray<UCommonTextBlock> EvacKey1Txts;
    TArray<UCommonTextBlock> EvacKey2Txts;
    TArray<UCommonTextBlock> EvacKey3Txts;
    TArray<UCommonTextBlock> EvacKey4Txts;
    TArray<UCommonActivatableWidgetSwitcher> KeysSwitcherArr;
    int32 CurrentKey = -1;
    FTimerHandle ResetTH;
    bool bIsFinished = false;

    void Start() override
    {
        Super::Start();
        
        bIsFinished = false;
        InitExpectedSequence();
        InitKeyTextArray();
        SetKeyText();
        InitKeysSwitcherArr();

        if(IsValid(InteractDevice))
        {
            for(auto& Tmp : StartSounds)
                AkGameplay::PostEvent(Tmp, InteractDevice, 0);
        }
    }

    void End() override
    {
        if(bIsFinished)
            return;
        bIsFinished = true;

        Super::End();

        //任务上报
        //TODO: ZLY
        if(true)
        {
            //StateTree     发送交互第一步交互结束
            if(IsValid(InteractDevice))
                InteractDevice.DeactiveDevice(true);
            ResetKeyState();
            InitExpectedSequence();
            InitKeyTextArray();
            SetKeyText();
            InitKeysSwitcherArr();

            
            // 临时使用雷达灯塔
            AEvacInteraction_AS EvacDevice = Cast<AEvacInteraction_AS>(InteractDevice);
            if(IsValid(EvacDevice) && EvacDevice.RadarRadius > 0.f)
            {
                AGameStateBase GameState = Gameplay::GetGameState();
                if(IsValid(GameState))
                {
                    TArray<UScriptNeonMapComponent> MapComponents = LyraSystem::FindComponentsByClass(GameState,UScriptNeonMapComponent,true);
                    if(MapComponents.Num() > 0)
                    {
                        UScriptNeonMapComponent MapComponent = MapComponents[0];
                        MapComponent.HighlightPOIWithinTheRange(EvacDevice.GetActorLocation(),EvacDevice.RadarRadius);
                    }
                }
            }

        }

        if(IsValid(InteractDevice))
        {
            for(auto& Tmp : CompleteSounds)
                AkGameplay::PostEvent(Tmp, InteractDevice, 0);
        }

        if(!IsValid(InteractDevice) && IsValid(Panel))
        {
            Panel.NotifySubPanelFinished(true);
        }
    }


    void ReceiveMessage(FName InMessage) override
    {
        Super::ReceiveMessage(InMessage);
        
        if(InMessage == InteractDeviceMessage::RestoreAllInteractionMsg)
        {
            CurrentKey = -1;
            bIsFinished = false;
            ResetKeyState();
        }
    }

    void InitExpectedSequence()
    {
        UEvacInteractionPanel EvacUIPanel = Cast<UEvacInteractionPanel>(Panel);
        ExpectedSequence.Empty();
        // UObject TempTableObject = nullptr;//LoadObject(this, "/Game/Gameplay/Interaction/InteractDevice/Data/DT_MissionKeysConfig_AS.DT_MissionKeysConfig_AS");
        // UDataTable DataTable = Cast<UDataTable>(TempTableObject);
        if(!IsValid(DataTable))
        {
            Log("DataTable Is InValid");
            return;
        }

        TArray<FName> RowNames;
        TArray<FMissionKey_AS> Rows; 
        DataTable.GetAllRows(Rows);
        DataTable.GetRowNames(RowNames);
        for(int32 i = 0; i < RowNames.Num(); i++)
        {
            if(!EvacUIPanel.EvacRowName.IsNone() && RowNames[i] == EvacUIPanel.EvacRowName)
            {
                ExpectedSequence = Rows[i].MissionKeys;
            }
        }
    }

    void InitKeyTextArray()
    {
        EvacKey1Txts.Empty();
        EvacKey2Txts.Empty();
        EvacKey3Txts.Empty();
        EvacKey4Txts.Empty();
        EvacKey1Txts.Add(Txt_EvacKey1_1);
        EvacKey1Txts.Add(Txt_EvacKey1_2);
        EvacKey1Txts.Add(Txt_EvacKey1_3);
        EvacKey1Txts.Add(Txt_EvacKey1_4);
        EvacKey1Txts.Add(Txt_EvacKey1_5);
        EvacKey2Txts.Add(Txt_EvacKey2_1);
        EvacKey2Txts.Add(Txt_EvacKey2_2);
        EvacKey2Txts.Add(Txt_EvacKey2_3);
        EvacKey2Txts.Add(Txt_EvacKey2_4);
        EvacKey2Txts.Add(Txt_EvacKey2_5);
        EvacKey3Txts.Add(Txt_EvacKey3_1);
        EvacKey3Txts.Add(Txt_EvacKey3_2);
        EvacKey3Txts.Add(Txt_EvacKey3_3);
        EvacKey3Txts.Add(Txt_EvacKey3_4);
        EvacKey3Txts.Add(Txt_EvacKey3_5);
        EvacKey4Txts.Add(Txt_EvacKey4_1);
        EvacKey4Txts.Add(Txt_EvacKey4_2);
        EvacKey4Txts.Add(Txt_EvacKey4_3);
        EvacKey4Txts.Add(Txt_EvacKey4_4);
        EvacKey4Txts.Add(Txt_EvacKey4_5);
    }

    void SetKeyText()
    {
        FGameplayTag KeyName;
        for(int32 i = 0; i < ExpectedSequence.Num(); i++)
        {
            KeyName = ExpectedSequence[i];
            TArray<UCommonTextBlock> Txts;
            if(i == 0)
                Txts = EvacKey1Txts;
            else if(i == 1)
                Txts = EvacKey2Txts;
            else if(i == 2)
                Txts = EvacKey3Txts;
            else if(i == 3)
                Txts = EvacKey4Txts;
                
            for(auto& Tmp : Txts)
            {
                if(TagToTextDic.Contains(KeyName))
                    Tmp.SetText(TagToTextDic[KeyName]);
            }
        }
    }

    void InitKeysSwitcherArr()
    {
        KeysSwitcherArr.Add(Switcher_Key1);
        KeysSwitcherArr.Add(Switcher_Key2);
        KeysSwitcherArr.Add(Switcher_Key3);
        KeysSwitcherArr.Add(Switcher_Key4);
    }

    void Input_InteractPressed(FInputActionInstance InputActionInstance, FGameplayTag InputTag) override
    {
        Super::Input_InteractPressed(InputActionInstance, InputTag);
        if(bIsFinished)
            return;

        int32 TmpIndex = CurrentKey + 1;
        if(!ExpectedSequence.IsValidIndex(TmpIndex))
            return;

        if(InputTag == ExpectedSequence[TmpIndex])
        {
            AkGameplay::PostEvent(RightSound, InteractDevice, 0);
            UpdateKeyState(TmpIndex, true);
        }
        else
        {
            AkGameplay::PostEvent(WrongSound, InteractDevice, 0);
            UpdateKeyState(TmpIndex, false);
        }
    }

    void UpdateKeyState(int32 InIndex, bool InState)
    {
        UCommonActivatableWidgetSwitcher CurSwitcher = nullptr;
        for(int32 i = 0; i < KeysSwitcherArr.Num(); i++)
        {
            if(InIndex == i)
            {
                CurSwitcher = KeysSwitcherArr[i];
                break;
            }
        }

        if(InState)
        {
            if(IsValid(CurSwitcher))
                CurSwitcher.SetActiveWidgetIndex(0);
            CurrentKey++;
            if(CurrentKey == ExpectedSequence.Num() - 1)
            {
                //TODO: ZLY
                if(IsValid(InteractDevice))
                    Log(f"UInputSubPanelST::UpdateKeyState Neon::InteractionToASEvent ActorId={InteractDevice.ActorId}");
                End();
                // else
                // {
                //     if(!IsValid(InteractDevice) || !IsValid(InteractDevice.TaskData))
                //         return;
                //     UTaskNodeBase CurNode = InteractDevice.TaskData.GetCurNode();
                //     if(IsValid(CurNode))
                //     {
                //         Log(f"UInputSubPanel::UpdateKeyState Neon::InteractionToASEvent ActorId={InteractDevice.ActorId} DoneEvent={CurNode.NodePram.DoneEvent}");
                //         Neon::InteractionToASEvent(InteractDevice,InteractDevice.ActorId,CurNode.NodePram.DoneEvent);
                //     }
                //     End();
                // }
            }
        }
        else
        {
            SetFalseState();
            ResetTH = System::SetTimerByName(this, n"ResetKeyState", ResetTime, false);
        }
    }

    void SetFalseState()
    {
        for(auto& Tmp : KeysSwitcherArr)
        {
            Tmp.SetActiveWidgetIndex(2);
        }
    }

    UFUNCTION()
    void ResetKeyState()
    {
        for(auto& Tmp : KeysSwitcherArr)
        {
            Tmp.SetActiveWidgetIndex(1);
        }

        CurrentKey = -1;
        if(System::IsTimerActiveHandle(ResetTH))
        {
            System::ClearTimer(this, "ResetKeyState");
        }
    }
}

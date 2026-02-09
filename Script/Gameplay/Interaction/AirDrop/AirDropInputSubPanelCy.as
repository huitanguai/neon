// struct FMissionKey_AS
// {
//     UPROPERTY()
//     TArray<FGameplayTag> MissionKeys;
// }

class UAirDropInputSubPanelCy : ULyraActivatableWidget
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
    UInputMappingContext AirDropInputMapping;

    UPROPERTY(EditAnywhere)
    UDataTable DataTable;

    UPROPERTY()
    UGameplayAbility FromAbility;

    UPROPERTY(EditAnywhere)
    int32 BoxConfigID = 10000;
    UPROPERTY(EditAnywhere)
    int32 ExpectedRowID = 0;

    TArray<FGameplayTag> ExpectedSequence;
    TArray<UCommonTextBlock> EvacKey1Txts;
    TArray<UCommonTextBlock> EvacKey2Txts;
    TArray<UCommonTextBlock> EvacKey3Txts;
    TArray<UCommonTextBlock> EvacKey4Txts;
    TArray<UCommonActivatableWidgetSwitcher> KeysSwitcherArr;
    int32 CurrentKey = -1;
    FTimerHandle ResetTH;

    float32 DelayCreateBoxTime = 0.5f;
    FTimerHandle CreateBoxTimers;
    
    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        ExpectedRowID = ExpectedRowID - 1;
        if(KeysSwitcherArr.IsValidIndex(0))
        {
            DelayCreateBoxTime = KeysSwitcherArr[0].TransitionDuration;
        }
    }

    UFUNCTION(BlueprintCallable)
    void Start(UGameplayAbility InAbility)
    {
        SetRenderOpacity(1.f);
        FromAbility = InAbility;
        InitExpectedSequence();
        InitKeyTextArray();
        SetKeyText();
        InitKeysSwitcherArr();

        LoadInteractInput(true);
        if(IsValid( GetOwningPlayerPawn())){
            for(auto& Tmp : StartSounds)
                AkGameplay::PostEvent(Tmp, GetOwningPlayerPawn(), 0);
        }
    }

    UFUNCTION(BlueprintCallable)
    void End()
    {
        
        //任务上报
        //TODO: ZLY
        if(true)
        {
            //StateTree     发送交互第一步交互结束
            ResetKeyState();
            InitExpectedSequence();
            InitKeyTextArray();
            SetKeyText();
            InitKeysSwitcherArr();


            LoadInteractInput(false);
            SetRenderOpacity(0.f);
        }

        if(IsValid( GetOwningPlayerPawn())){

        for(auto& Tmp : CompleteSounds)
            AkGameplay::PostEvent(Tmp, GetOwningPlayerPawn(), 0);
        }
    }
    


    private void LoadInteractInput(bool bIsApply)
    {


        if(!IsValid(AirDropInputMapping))
        {
            Error("InteractDeviceBase_AS::LoadInteractInput: AirDropInputMapping is null");
            return;
        }

        ALyraPlayerController LyraPC = InteractDeviceUtil::GetLocalPlayerController(GetWorld());
        if(!IsValid(LyraPC))
        {
            Error("InteractDeviceBase_AS::LoadInteractInput: LyraPlayerController is not valid");
            return;
        }
        
        UEnhancedInputLocalPlayerSubsystem Subsystem = UEnhancedInputLocalPlayerSubsystem::Get(LyraPC);
        if(!IsValid(Subsystem))
        {
            Log("AInteractDeviceBase_AS::LoadInteractInput Subsystem Is InValid");
            return;
        }

        if(bIsApply)
        {
            LyraPC.OnInteractDeviceInputDelegate.AddUFunction(this, n"OnInteractDeviceInput");
            int32 HightestPriority = 10;
            FModifyContextOptions Options;
            //Subsystem.RemoveMappingContext(AirDropInputMapping, Options);
            Subsystem.AddMappingContext(AirDropInputMapping, HightestPriority, Options);
        }
        else
        {
            LyraPC.OnInteractDeviceInputDelegate.Unbind(this, n"OnInteractDeviceInput");
            FModifyContextOptions Options;
            Subsystem.RemoveMappingContext(AirDropInputMapping, Options);
        }
    }

    UFUNCTION()
    private void OnInteractDeviceInput(ETriggerEvent TriggerType, const FInputActionInstance&in InputActionInstance, FGameplayTag InputTag)
    {
        if(TriggerType == ETriggerEvent::Started)
        {
            Input_InteractPressed(InputTag);
        }
        if(TriggerType == ETriggerEvent::Completed){
            Log("OKOK");
        }
    }


    void InitExpectedSequence()
    {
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
        if( RowNames.IsValidIndex(ExpectedRowID))
        {
            ExpectedSequence = Rows[ExpectedRowID].MissionKeys;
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

    void Input_InteractPressed(FGameplayTag InputTag)
    {

        int32 TmpIndex = CurrentKey + 1;
        if(!ExpectedSequence.IsValidIndex(TmpIndex))
            return;

        if(InputTag == ExpectedSequence[TmpIndex])
        {
            if(IsValid( GetOwningPlayerPawn())){
                AkGameplay::PostEvent(RightSound, GetOwningPlayerPawn(), 0);
                UpdateKeyState(TmpIndex, true);
            }
        }
        else
        {
            if(IsValid( GetOwningPlayerPawn())){
                AkGameplay::PostEvent(WrongSound, GetOwningPlayerPawn(), 0);
                UpdateKeyState(TmpIndex, false);
            }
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
                
                //Neon::CreateoxContainByID(FromAbility.GetAvatarActorFromActorInfo(),BoxConfigID,FromAbility.GetAvatarActorFromActorInfo().GetActorTransform());
                CreateBoxTimers = System::SetTimerByName(this, n"CreateAirDrop", DelayCreateBoxTime, false);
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
    void CreateAirDrop()
    {
        End();
        ALyraPlayerController PlayerController = TaskUtil::GetPlayerController();
                if (PlayerController != nullptr)
                {
                    ULyraAbilitySystemComponent LyraAbilitySystemComponent =  PlayerController.GetLyraAbilitySystemComponent();
                    if (LyraAbilitySystemComponent != nullptr)
                    {
                        LyraAbilitySystemComponent.SendGameplayEvent(GameplayTags::InputTag_Ability_AirDropArrive, FGameplayEventData());
                    }
                }
            FromAbility.EndAbility();

        if(System::IsTimerActiveHandle(CreateBoxTimers))
        {
            System::ClearTimer(this, "CreateAirDrop");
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
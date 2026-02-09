// struct FMissionKey_AS
// {
//     UPROPERTY()
//     TArray<FGameplayTag> MissionKeys;
// }

class UAirDropInputSubPanel : ULyraActivatableWidget
{
    UPROPERTY(BindWidget)
    UDynamicEntryBox List_QuickTimeEvent;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation DisplayQTE;
    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimRefresh;
    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation HideQTE;


    UPROPERTY(BindWidget)
    UCommonActivatableWidgetSwitcher Switcher_Remain;

    UPROPERTY(BindWidget)
    UProgressBar Bar_CoolDown;

    UPROPERTY(EditAnywhere)
    UNeonAirDropDataAsset NeonAirDropDataAsset;

    UPROPERTY(Category = "Config")
    TArray<UUMGExtUserWidget> ListEntryies;
    UPROPERTY(Category = "Config")
    TMap<FGameplayTag, int32> TagToInt32;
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

    UPROPERTY()
    UGameplayAbility FromAbility;

    TArray<FGameplayTag> ExpectedSequence;

    int32 CurrentKey = -1;
    FTimerHandle ResetTH;

    float32 DelayCreateBoxTime = 0.5f;
    FTimerHandle CreateBoxTimers;

    //cooldown
    bool bIsCooldown = false; 

    UPROPERTY()
    float CooldownDuration = 5.f;

    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_Remain;

    // 开始时间戳
    float StartTimestamp = 0.0;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        if(!IsValid(NeonAirDropDataAsset)){
            return;
        }
        CooldownDuration = NeonAirDropDataAsset.AirDropCooldownDuration;

        InitExpectedSequence();
        InitKeyTextArray();
        SetCooldownState(false);

    }

    UFUNCTION(BlueprintCallable)
    void Start(UGameplayAbility InAbility)
    {
        FromAbility = InAbility;
        if(bIsCooldown){
            return;
        }
        PlayAnimation(DisplayQTE);
        StopAnimation(HideQTE);


        if(ExpectedSequence.IsEmpty()){
            CreateBoxTimers = System::SetTimerByName(this, n"CreateAirDrop", DelayCreateBoxTime, false);
        }

        LoadInteractInput(true);
        if(IsValid( GetOwningPlayerPawn())){
            for(auto& Tmp : StartSounds)
                AkGameplay::PostEvent(Tmp, GetOwningPlayerPawn(), 0);
        }

    }
    UFUNCTION(BlueprintOverride)
    void Tick(FGeometry MyGeometry, float InDeltaTime)
    {
        if(bIsCooldown){
            float DiffTime = GetWorld().GetTimeSeconds() - StartTimestamp;
            float fPercent = DiffTime/CooldownDuration;
            Bar_CoolDown.SetPercent(fPercent);
            Txt_Remain.SetText(ConvertSecondsToTimeFormat(Math::CeilToInt(CooldownDuration - DiffTime)));
            if (fPercent >= 1.0f)
            {
                SetCooldownState(false);
            }
        }
    }

    UFUNCTION(BlueprintCallable)
    void End()
    {

        ResetKeyState();
        LoadInteractInput(false);


        if(IsValid( GetOwningPlayerPawn())){

        for(auto& Tmp : CompleteSounds)
            AkGameplay::PostEvent(Tmp, GetOwningPlayerPawn(), 0);
        }
    }

    UFUNCTION(BlueprintCallable)
    void SetCooldownState(bool bStart)
    {
        if (bStart)
        {
            //Bar_CoolDown.SetVisibility(ESlateVisibility::HitTestInvisible);
            //Switcher_Remain.SetActiveWidgetIndex(0);
            PlayAnimationReverse(AnimRefresh);
        }
        else
        {
            //Bar_CoolDown.SetVisibility(ESlateVisibility::Hidden);
            //Switcher_Remain.SetActiveWidgetIndex(1);
            PlayAnimation(AnimRefresh);
        }

        bIsCooldown = bStart;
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

        ExpectedSequence =NeonAirDropDataAsset.InputKeyTags;
        
    }

    //初始化UI
    void InitKeyTextArray()
    {
        for(auto Tag:ExpectedSequence){


            UUMGExtUserWidget Entry = Cast<UUMGExtUserWidget>(List_QuickTimeEvent.CreateEntry());
            if(!IsValid(Entry)){
                break;
            }
            UCommonActivatableWidgetSwitcher Switcher_Key = Cast<UCommonActivatableWidgetSwitcher>(Entry.FindChildWidget(n"Switcher_Key"));
            if(!IsValid(Switcher_Key)){
                break;
            }
            ListEntryies.Add(Entry);
            if(!TagToInt32.Contains(Tag)){
                continue;
            }
            Switcher_Key.SetActiveWidgetIndex(TagToInt32[Tag]);
        }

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


        if(InState)
        {
            if(!ListEntryies.IsValidIndex(InIndex)){
                return;
            }
            UWidgetAnimation ButtonScaleAnim = ListEntryies[InIndex].GetAnimationByName(n"HighLight");
            if(!IsValid(ButtonScaleAnim)){
                return;
            }
            ListEntryies[InIndex].PlayAnimation(ButtonScaleAnim);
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
            ResetKeyState();
            //ResetTH = System::SetTimerByName(this, n"ResetKeyState", ResetTime, false);
        }
    }

    void SetFalseState()
    {

    }

    FText ConvertSecondsToTimeFormat(int32 TotalSeconds)
{
    // 处理负数：限制为非负（避免" -1:55"等错误格式）
    int32 TotalSecond = Math::Max(TotalSeconds, 0);

    // 计算分钟（整数除法）和秒（取余）
    const int32 Minutes = Math::IntegerDivisionTrunc(TotalSecond, 60);
    const int32 Seconds = TotalSecond % 60;

    // 格式化字符串：%02d表示秒数不足两位时补零（如5→"05"）
    return FText::FromString(f"{Minutes}"+ f":" + f"{Seconds}");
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
                        SetCooldownState(true);
                        StartTimestamp = GetWorld().GetTimeSeconds();
                        Bar_CoolDown.SetPercent(0);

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
        PlayAnimation(HideQTE);
        StopAnimation(DisplayQTE);
            for(int32 InIndex = 0; InIndex < CurrentKey + 1; InIndex++){
                UWidgetAnimation ButtonScaleAnim = ListEntryies[InIndex].GetAnimationByName(n"HighLight");

            ListEntryies[InIndex].PlayAnimationReverse(ButtonScaleAnim);
        }
        CurrentKey = -1;
        // if(System::IsTimerActiveHandle(ResetTH))
        // {
        //     System::ClearTimer(this, "ResetKeyState");
        // }
    }
}
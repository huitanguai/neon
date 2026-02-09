class UTeammateHud_as : UUserWidget
{

    UPROPERTY()
	APawn PawnAs = nullptr;

    UPROPERTY()
    bool IsHideOwnerName = true;

    UPROPERTY()
    bool IsLowWarningAs = true;

    UPROPERTY()
    float LowHPPercentAs = 0.6;

    UPROPERTY()
	UIndicatorDescriptor IndicatorAs;

    UPROPERTY(BindWidget)
	UCommonTextBlock TextNmb;

    UPROPERTY(BindWidget)
	UImage T_Icon_Teammate;

    UPROPERTY(BindWidget)
	UProgressBar ProgressBar;

    UPROPERTY(BindWidget)
    UOverlay FrameOffline;

    UPROPERTY(BindWidget)
    UCommonActivatableWidgetSwitcher CommonActivatableWidgetSwitcher_State;

    UPROPERTY(BindWidget)
    UCanvasPanel CanvasImplementRescue;

    UPROPERTY(BindWidget)
    UFallDownHUDCard_AS WBP_Status_FallDown_CountDownCard;

    UPROPERTY(BindWidget)
    UImage ImgImplementProgress;

    private float MaxDownedHP;

    float Bar02Min = 0.154f;

    float Bar03Min = 0.154f;

    float Bar02Max = 0.846f;

    float Bar03Max = 0.846f;

    float TickGap = 1.f;
    float CurGap = 0.f;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
         System::SetTimer(this,"DelayInitializeNameplate", 3 ,false);
    }

    UFUNCTION()
    void DelayInitializeNameplate()
    {
        if(!IsValid(PawnAs))  return;
        PawnReady();
    }

    UFUNCTION()
    void PawnReady()
    {
        if(!IsValid(PawnAs.PlayerState)) return;
        FString name = PawnAs.PlayerState.GetPlayerName();
        InitializeNameplate(PawnAs, name);
    }

    void InitializeNameplate(APawn pawn, FString name)
    {
        IndicatorAs.SetDesiredVisibility(true);
        SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        TextNmb.SetText(FText::FromString(name));
        ULyraHealthComponent HealthComponent = ULyraHealthComponent::FindHealthComponent(PawnAs);
        if(!IsValid(HealthComponent)) return;
        HealthComponent.OnHealthChanged.AddUFunction(this,  n"OnHealthChanged");
        HealthComponent.OnDeathStarted.AddUFunction(this, n"OnDeathStarted");
        HealthComponent.OnRescueRequested.AddUFunction(this, n"OnRescueRequested");
        SetHPProgressBar(HealthComponent.GetHealthNormalized());
        SetNameColors();
        SetPlayerIcon();
        UpdateVisibility();
        SetPlayerOffline(false);
        MaxDownedHP = HealthComponent.GetMaxDownedHealth();
    }

    UFUNCTION(BlueprintOverride)
    void Tick(FGeometry MyGeometry, float InDeltaTime)
    {   
        UpdateDownedStateSwitcher();
        UpdateMainProgressVisibility();
        UpdateRescueCanvas();
        UpdateRescueBars();
        UpdateRescueBarsColors();
        UpdateRescueImplementProgress();
        UpdateDownedCountdownText();
        UpdateDownedActive();

        if(CurGap >= TickGap)
        {
            CheckPlayerOffline();
            CurGap = 0;
        }
        else
        {
            CurGap += InDeltaTime;
        }
    }

    void UpdateDownedStateSwitcher()
    {
        ULyraHealthComponent HealthComponent = ULyraHealthComponent::FindHealthComponent(PawnAs);
        if(!IsValid(HealthComponent)) return;
        bool bDowned = HealthComponent.IsDowned();
        if(IsValid(CommonActivatableWidgetSwitcher_State))
        {
            CommonActivatableWidgetSwitcher_State.SetActiveWidgetIndex(bDowned ? 1 : 0);
        }
    }

    void UpdateMainProgressVisibility()
    {
        ULyraHealthComponent HealthComponent = ULyraHealthComponent::FindHealthComponent(PawnAs);
        if(!IsValid(HealthComponent)) return;
        bool bDowned = HealthComponent.IsDowned();
        if(IsValid(ProgressBar))
        {
            ViewUtil::SetActive(ProgressBar, !bDowned);
        }
    }

    void UpdateRescueCanvas()
    {
        ULyraHealthComponent TeammateHC = ULyraHealthComponent::FindHealthComponent(PawnAs);
        if(!IsValid(TeammateHC)) return;

        APlayerController PC = Gameplay::GetPlayerController(0);
        APawn LocalPawn = IsValid(PC) ? PC.GetControlledPawn() : nullptr;
        ULyraHealthComponent LocalHC = IsValid(LocalPawn) ? ULyraHealthComponent::FindHealthComponent(LocalPawn) : nullptr;

        bool bShow = false;
        if(IsValid(LocalHC) && TeammateHC.IsDowned())
        {
            ULyraHealthComponent TargetHC = LocalHC.GetLocalRescueTarget();
            bShow = IsValid(TargetHC) && TargetHC == TeammateHC;
        }

        if(IsValid(CanvasImplementRescue))
        {
            ViewUtil::SetActive(CanvasImplementRescue, bShow);
        }
    }

    void UpdateRescueBars()
    {
        ULyraHealthComponent HealthComponent = ULyraHealthComponent::FindHealthComponent(PawnAs);
        if(!IsValid(HealthComponent)) return;

        bool bRescuing = HealthComponent.GetIsBeingRescue();
        float RescueP = bRescuing ? Math::Clamp(HealthComponent.GetRescuePercent(), 0.f, 1.f) : 0.f;

        if(IsValid(WBP_Status_FallDown_CountDownCard))
        {
            if(IsValid(WBP_Status_FallDown_CountDownCard.Bar01))
            {
                WBP_Status_FallDown_CountDownCard.Bar01.SetPercent(RescueP);
            }
            float Mapped = bRescuing ? 0.154f + (0.846f - 0.154f) * RescueP : 0.154f;
            if(IsValid(WBP_Status_FallDown_CountDownCard.Bar02))
            {
                WBP_Status_FallDown_CountDownCard.Bar02.SetPercent(Mapped);
            }
            if(IsValid(WBP_Status_FallDown_CountDownCard.Bar03))
            {
                WBP_Status_FallDown_CountDownCard.Bar03.SetPercent(Mapped);
            }
        }
    }

    void UpdateRescueBarsColors()
    {
        ALyraPlayerState LPlayerState = Cast<ALyraPlayerState>(PawnAs.PlayerState);
        if(!IsValid(LPlayerState)) return;
        FLinearColor PlayerNameColor = LPlayerState.GetPlayerNameColor();
        if(IsValid(WBP_Status_FallDown_CountDownCard))
        {
            if(IsValid(WBP_Status_FallDown_CountDownCard.BorderColor))
            {
                WBP_Status_FallDown_CountDownCard.BorderColor.SetContentColorAndOpacity(PlayerNameColor);
            }
        }
    }

    void UpdateRescueImplementProgress()
    {
        ULyraHealthComponent TeammateHC = ULyraHealthComponent::FindHealthComponent(PawnAs);
        if(!IsValid(TeammateHC)) return;
        float RescueP = 0.f;
        if(TeammateHC.IsDowned())
        {
            RescueP = Math::Clamp(TeammateHC.GetRescuePercent(), 0.f, 1.f);
        }

        if(IsValid(ImgImplementProgress))
        {
            UMaterialInstanceDynamic DynMat = ImgImplementProgress.GetDynamicMaterial();
            if(!IsValid(DynMat)) return;
            DynMat.SetScalarParameterValue(n"ProgressValue", RescueP);
            if(RescueP > 0.01)
            {
                ImgImplementProgress.SetVisibility(ESlateVisibility::Visible);
            }
            else
            {
                ImgImplementProgress.SetVisibility(ESlateVisibility::Collapsed);
            }
        }
    }

    void UpdateDownedCountdownText()
    {
        ULyraHealthComponent HealthComponent = ULyraHealthComponent::FindHealthComponent(PawnAs);
        if(!IsValid(HealthComponent)) return;

        bool bDowned = HealthComponent.IsDowned();
        bool bRescuing = HealthComponent.GetIsBeingRescue();

        if(!IsValid(WBP_Status_FallDown_CountDownCard) || !IsValid(WBP_Status_FallDown_CountDownCard.TextNmb))
            return;

        if(!bDowned || bRescuing)
        {
            WBP_Status_FallDown_CountDownCard.TextNmb.SetText(FText::FromString(""));
            return;
        }

        float DownedHP = HealthComponent.GetDownedHealth();
        float DecayPerSecond = HealthComponent.GetDownedDecayRate();
        if(DecayPerSecond <= 0.f)
        {
            DecayPerSecond = 1.f;
        }
        float RemainSecondsFloat = DownedHP / DecayPerSecond;
        int32 RemainSeconds = Math::CeilToInt(Math::Max(0.f, RemainSecondsFloat));
        WBP_Status_FallDown_CountDownCard.TextNmb.SetText(FText::FromString(f"{RemainSeconds}s"));
    }

    void UpdateDownedActive()
    {
        if(MaxDownedHP <= KINDA_SMALL_NUMBER) return;
        ULyraHealthComponent HealthComponent = ULyraHealthComponent::FindHealthComponent(PawnAs);
        if(!HealthComponent.IsDowned()) return;
        if(!IsValid(HealthComponent)) return;
        bool bRescuing = HealthComponent.GetIsBeingRescue();
        float DownedHP = HealthComponent.GetDownedHealth();
        if(!bRescuing && IsValid(WBP_Status_FallDown_CountDownCard))
        {
            float DonwHPPercent = Math::Clamp(DownedHP / MaxDownedHP, 0.f, 1.f);
            if(IsValid(WBP_Status_FallDown_CountDownCard.Bar01))
            {
                WBP_Status_FallDown_CountDownCard.Bar01.SetPercent(DonwHPPercent);
            }
            float Mapped = Bar02Min + (Bar02Max - Bar02Min) * DonwHPPercent;
            if(IsValid(WBP_Status_FallDown_CountDownCard.Bar02))
            {
                WBP_Status_FallDown_CountDownCard.Bar02.SetPercent(Mapped);
            }
            Mapped = Bar03Min + (Bar03Max - Bar03Min) * DonwHPPercent;
            if(IsValid(WBP_Status_FallDown_CountDownCard.Bar03))
            {
                WBP_Status_FallDown_CountDownCard.Bar03.SetPercent(Mapped);
            }
        }
    }

    UFUNCTION()
    void OnDeathStarted(AActor OwningActor)
    {

    }


    UFUNCTION()
    void OnHealthChanged(ULyraHealthComponent HealthComponent, float32 OldValue, float32 NewValue, AActor Instigator)
    {
        SetHPProgressBar(HealthComponent.GetHealthNormalized());
    }

    UFUNCTION()
    void OnRescueRequested()
    {
        if(IsValid(WBP_Status_FallDown_CountDownCard))
        {
            UUMGExtUserWidget Card = Cast<UUMGExtUserWidget>(WBP_Status_FallDown_CountDownCard);
            if(IsValid(Card))
            {
                UWidgetAnimation Anim = Card.GetAnimationByName(n"AnimHelp");
                if(IsValid(Anim))
                {
                    Card.PlayAnimationForward(Anim);
                }
            }
        }
    }

    UFUNCTION()
    void UpdateVisibility()
    {
        if(IsHideOwnerName && PawnAs.GetController() == GetOwningPlayer())
        {
            SetVisibility(ESlateVisibility::Collapsed);
        }
    }

    UFUNCTION()
    void ClearEvent()
    {
        ULyraHealthComponent HealthComponent = ULyraHealthComponent::FindHealthComponent(PawnAs);
        if(!IsValid(HealthComponent)) return;
        HealthComponent.OnHealthChanged.Unbind(this,  n"OnHealthChanged");
        HealthComponent.OnDeathStarted.Unbind(this, n"OnDeathStarted");
        HealthComponent.OnRescueRequested.Unbind(this, n"OnRescueRequested");
    }

    void SetPlayerIcon()
    {
        auto PS = Cast<ALyraPlayerState>(PawnAs.PlayerState);
        FSlateBrush Brush = FSlateBrush(); // 临时：生成一个和名称颜色一致的颜色块作为玩家头像。
        Brush.TintColor = FSlateColor(PS.GetPlayerNameColor());
        T_Icon_Teammate.SetBrush(Brush);
    }


    void SetHPProgressBar(float32 Percent)
    {
        ProgressBar.SetPercent(Percent);
        if(IsLowWarningAs == (LowHPPercentAs >= Percent)) return;
        IsLowWarningAs = LowHPPercentAs >= Percent;
        if(IsLowWarningAs)
        {
            ProgressBar.SetFillColorAndOpacity(FLinearColor(1.f, 0.f, 0.f, 1.f));
        }
        else
        {
             ProgressBar.SetFillColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 1.f));
        }
    }


    void SetNameColors()
    {
        ALyraPlayerState LPlayerState = Cast<ALyraPlayerState>(PawnAs.PlayerState);
        if(!IsValid(LPlayerState)) return;
        FLinearColor color = LPlayerState.GetPlayerNameColor();
        //TextNmb.SetColorAndOpacity(color);
        T_Icon_Teammate.SetColorAndOpacity(color);
    }

    void SetPlayerOffline(bool bShow)
    {
        ViewUtil::SetActive(FrameOffline, bShow);
    }

    /**TODO 感知队友离线 */
    UFUNCTION()
    void CheckPlayerOffline()
    {
        ALyraPlayerState LPlayerState = Cast<ALyraPlayerState>(PawnAs.PlayerState);
        if(!IsValid(LPlayerState)) return;
        
        ALyraGameState GS = Cast<ALyraGameState>(Gameplay::GetGameState());
        if(!IsValid(GS))
        {
            return;
        }
        int64 PlayerUID = LPlayerState.GetPlayerUID();
        FWholeGameCountData CurPlayerWholeGameData= GS.GetPlayerCountData(PlayerUID);
        SetPlayerOffline(CurPlayerWholeGameData.bOffline);
        // UE_LOG(n"LogTemp", ELogVerbosity::Log, f"SetPlayerOffline:{bOffline}");
    }
};

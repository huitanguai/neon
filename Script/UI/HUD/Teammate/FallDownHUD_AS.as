class UFallDownHUDWnd : UWndBase
{
    private const FName _TickTag = n"_OnTick2UpdateFallDownStatus";

    private UFallDownHUDCard_AS WBP_Status_FallDown_CountDownCard;

    private UImage ImgGiveUpProgress;

    private ULyraHealthComponent CachedHealthComponent;

    private float MaxDownedHP;

    float Bar02Min = 0.154f;

    float Bar03Min = 0.154f;

    float Bar02Max = 0.846f;

    float Bar03Max = 0.846f;

    UFUNCTION(BlueprintOverride)
    private void OnCreated()
    {
        WBP_Status_FallDown_CountDownCard = Cast<UFallDownHUDCard_AS>(UMGWidget.FindChildWidget(n"WBP_Status_FallDown_CountDownCard"));
        ImgGiveUpProgress = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgGiveUpProgress"));  
    }

    UFUNCTION(BlueprintOverride)
    private void OnShow()
    {
        BindDelegates();
        auto TickContainer = GetOrCreateTickContainer();
        TickContainer.UnRegisterTick(_TickTag);
        TickContainer.RegisterTick(_TickTag, 0, FOnCommonTickFired(this, n"_OnTick"));
    }

    UFUNCTION(BlueprintOverride)
    private void OnHide()
    {
        UnbindDelegates();
        GetOrCreateTickContainer().UnRegisterTick(_TickTag);
    }

    UFUNCTION()
    private void _OnTick(float32 InDeltaTime)
    {
        if(!IsValid(CachedHealthComponent))
            return;

        bool bDowned = CachedHealthComponent.IsDowned();
        bool bRescuing = CachedHealthComponent.GetIsBeingRescue();

        if(!bDowned)
        {
            return;
        }

        if(bRescuing)
        {
            UpdateRescuing();
            return;
        }

        UpdateDownedActive();
    }

    private void BindDelegates()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        APawn Pawn = IsValid(PC) ? PC.GetControlledPawn() : nullptr;
        CachedHealthComponent = IsValid(Pawn) ? ULyraHealthComponent::FindHealthComponent(Pawn) : nullptr;
        MaxDownedHP = CachedHealthComponent.GetMaxDownedHealth();

        if(IsValid(PC))
        {
            PC.OnPossessedPawnChanged.AddUFunction(this, n"OnPossessedPawnChangedEvent");
        }

        if(IsValid(CachedHealthComponent))
        {
            CachedHealthComponent.OnDownedStarted.AddUFunction(this, n"OnDownedStarted");
            CachedHealthComponent.OnDownedEnded.AddUFunction(this, n"OnDownedEnded");
            CachedHealthComponent.OnRescueRequested.AddUFunction(this, n"OnRescueRequested");

            if(CachedHealthComponent.IsDowned())
            {
                OnDownedStarted(CachedHealthComponent);
            }
            else
            {
                OnDownedEnded(CachedHealthComponent);
            }
        }
    }

    private void UnbindDelegates()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(IsValid(PC))
        {
            PC.OnPossessedPawnChanged.Unbind(this, n"OnPossessedPawnChangedEvent");
        }

        if(IsValid(CachedHealthComponent))
        {
            CachedHealthComponent.OnDownedStarted.Unbind(this, n"OnDownedStarted");
            CachedHealthComponent.OnDownedEnded.Unbind(this, n"OnDownedEnded");
            CachedHealthComponent.OnRescueRequested.Unbind(this, n"OnRescueRequested");
        }
        CachedHealthComponent = nullptr;
    }

    private void UpdateNotDowned()
    {
        ImgGiveUpProgress.GetDynamicMaterial().SetScalarParameterValue(n"ProgressValue", 0.f);
        ImgGiveUpProgress.SetVisibility(ESlateVisibility::Collapsed);
        if(IsValid(WBP_Status_FallDown_CountDownCard))
        {
            if(IsValid(WBP_Status_FallDown_CountDownCard.TextNmb))
            {
                WBP_Status_FallDown_CountDownCard.TextNmb.SetText(FText::FromString(""));
            }
            if(IsValid(WBP_Status_FallDown_CountDownCard.Bar01))
            {
                WBP_Status_FallDown_CountDownCard.Bar01.SetPercent(0.f);
            }
            if(IsValid(WBP_Status_FallDown_CountDownCard.Bar02))
            {
                WBP_Status_FallDown_CountDownCard.Bar02.SetPercent(0.154f);
            }
            if(IsValid(WBP_Status_FallDown_CountDownCard.Bar03))
            {
                WBP_Status_FallDown_CountDownCard.Bar03.SetPercent(0.154f);
            }
        }
    }

    private void UpdateRescuing()
    {
        if(IsValid(WBP_Status_FallDown_CountDownCard))
        {
            float RescueP = Math::Clamp(CachedHealthComponent.GetRescuePercent(), 0.f, 1.f);
            if(IsValid(WBP_Status_FallDown_CountDownCard.Bar01))
            {
                WBP_Status_FallDown_CountDownCard.Bar01.SetPercent(RescueP);
            }
            float Mapped = 0.154f + (0.846f - 0.154f) * RescueP;
            if(IsValid(WBP_Status_FallDown_CountDownCard.Bar02))
            {
                WBP_Status_FallDown_CountDownCard.Bar02.SetPercent(Mapped);
            }
            if(IsValid(WBP_Status_FallDown_CountDownCard.Bar03))
            {
                WBP_Status_FallDown_CountDownCard.Bar03.SetPercent(Mapped);
            }
            if(IsValid(WBP_Status_FallDown_CountDownCard.TextNmb))
            {
                WBP_Status_FallDown_CountDownCard.TextNmb.SetText(FText::FromString(""));
            }
        }
    }

    private void UpdateDownedActive()
    {
        float EnergyMax = CachedHealthComponent.GiveUpDownedEnergyMax;
        ACharacter Char = Cast<ACharacter>(CachedHealthComponent.GetOwner());
        if(EnergyMax <= 0.f && IsValid(Char) && Char.IsLocallyControlled())
            return;

        if(!Char.IsLocallyControlled())
        {
            Log(f"NeonAIAbility_KillSelf::ActivateAbilityFromE");
        }
        float EnergyCur = CachedHealthComponent.GiveUpDownedEnergy;
        float ConsumedFrac = Math::Clamp((EnergyMax - EnergyCur) / EnergyMax, 0.f, 1.f);
        ImgGiveUpProgress.GetDynamicMaterial().SetScalarParameterValue(n"ProgressValue", ConsumedFrac);
        if(ConsumedFrac > 0.01)
        {
            ImgGiveUpProgress.SetVisibility(ESlateVisibility::Visible);
        }
        else
        {
            ImgGiveUpProgress.SetVisibility(ESlateVisibility::Collapsed);
        }
        float DownedHP = CachedHealthComponent.GetDownedHealth();
        if(IsValid(WBP_Status_FallDown_CountDownCard))
        {
            if(MaxDownedHP <= KINDA_SMALL_NUMBER) return;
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

        float DecayPerSecond = CachedHealthComponent.GetDownedDecayRate();
        if(DecayPerSecond <= 0.f)
        {
            DecayPerSecond = 1.f;
        }
        float RemainSecondsFloat = DownedHP / DecayPerSecond;
        int32 RemainSeconds = Math::CeilToInt(Math::Max(0.f, RemainSecondsFloat));
        if(IsValid(WBP_Status_FallDown_CountDownCard) && IsValid(WBP_Status_FallDown_CountDownCard.TextNmb))
        {
            WBP_Status_FallDown_CountDownCard.TextNmb.SetText(FText::FromString(f"{RemainSeconds}s"));
        }
    }

    UFUNCTION()
    private void OnRescueRequested()
    {
        PlayUIAnimation(n"AnimClick");
    }

    UFUNCTION()
    private void OnDownedStarted(ULyraHealthComponent HealthComponent)
    {
        UpdateDownedActive();
    }

    UFUNCTION()
    private void OnDownedEnded(ULyraHealthComponent HealthComponent)
    {
        UpdateNotDowned();
    }

    UFUNCTION()
    private void OnPossessedPawnChangedEvent(APawn OldPawn, APawn NewPawn)
    {
        UnbindDelegates();
        BindDelegates();
    }
};

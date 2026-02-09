UCLASS()
class UMiasmaTopBarHUDWnd : UWndBase
{
    UMiasmaTopBarHUD_as BarWidget;
    bool bIsBlink = false;
    bool bIsMax = true;
    bool bIsNor = false;
    bool bIsMid = false;
    bool bIsLow = false;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        BarWidget = Cast<UMiasmaTopBarHUD_as>(UMGWidget);
        BarWidget.ChangeMiasmaDBarColor(BarWidget.TestProgressBarPercent);

        BarWidget.ProgressBar01.SetFillColorAndOpacity(BarWidget.NormalColor);
        BarWidget.ProgressBar02.SetFillColorAndOpacity(BarWidget.NormalColor);
        APlayerController PC = Cast<APlayerController>(BarWidget.GetOwningPlayer());
        if(IsValid(PC))
        {
            PC.OnPossessedPawnChanged.AddUFunction(this, n"OnPossessedPawnChanged");
            OnPossessedPawnChanged(nullptr, PC.GetControlledPawn());
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        ViewUtil::SetActive(BarWidget.ContentPanel, false);
    }

    void PercentChangeAnim(float Percent)
    {
        if(Percent < 1.0f && bIsMax)
        {
            bIsMax = false;
            ShowContentPanel();
        }
        else if(Percent > 0.015f && bIsBlink)
        {
            StopBlinkRed();
        }
        else if(Percent == 1.0f && !bIsMax)
        {
            bIsMax = true;
            HideContentPanel();
        }
        MiasmaDStateChange(Percent);
    }

    void ShowContentPanel()
    {
        ViewUtil::SetActive(BarWidget.ContentPanel, true);
        BarWidget.PlayAnimation(BarWidget.ContentPanelIn, 0.0f);
    }

    void HideContentPanel()
    {
        BarWidget.PlayAnimation(BarWidget.ContentPanelOut, 0.0f);
    }

    void BlinkRed()
    {
        bIsBlink = true;
       BarWidget.PlayAnimation(BarWidget.AnimRed, 0.0f,0);
    }

    void StopBlinkRed()
    {
        bIsBlink = false;
        BarWidget.StopAnimation(BarWidget.AnimRed);
        BarWidget.PlayAnimationForward(BarWidget.AnimNormal);
    }
    
    UFUNCTION()
    void OnPossessedPawnChanged(APawn OldPawn, APawn NewPawn)
    {
        if(IsValid(OldPawn))
        {
            ALyraCharacter LC = Cast<ALyraCharacter>(OldPawn);
		    if (!IsValid(LC)) return;
		    ULyraHealthComponent LHComp = LC.GetHealthComponent();
		    if (IsValid(LHComp))
		    {
			    LHComp.OnMiasmaDefenceChanged.UnbindObject(this);
		    }
        }
        if(IsValid(NewPawn))
        {
            ALyraCharacter LC = Cast<ALyraCharacter>(NewPawn);
		    if (!IsValid(LC)) return;
		    ULyraHealthComponent LHComp = LC.GetHealthComponent();
		    if (IsValid(LHComp))
		    {
			    LHComp.OnMiasmaDefenceChanged.AddUFunction(this, n"HandleMiasmaDChanged");
                ProcessPercent(1.0f);
		    }
        }
    }

    UFUNCTION()
    void HandleMiasmaDChanged(ULyraHealthComponent HealthComponent, float32 OldValue, float32 NewValue, AActor Instigator)
    {
        //Log(n"MiasmaPoisonFog", "HandleMiasmaDChanged  " + NewValue + "  " + GetOwningPlayerPawn().GetName() );
        float MaxMiasmaD = HealthComponent.GetMaxMiasmaDefence();
        if(MaxMiasmaD <= 0) return;
        float p = NewValue / MaxMiasmaD;
        if(IsValid(BarWidget.ProgressBar01) && IsValid(BarWidget.ProgressBar02))
        {
            ProcessPercent(p);
        }
    }

    void MiasmaDStateChange(float Percent)
    {
        if(Percent >= BarWidget.MidPercent)
        {
            BarWidget.SetMiasmaDState(EMiasmaDefenceLevel::Normal);
        }
        else if(Percent >= BarWidget.LowPercent)
        {
            BarWidget.SetMiasmaDState(EMiasmaDefenceLevel::Mid);
        }
        else if(Percent > 0.01f)
        {
            BarWidget.SetMiasmaDState(EMiasmaDefenceLevel::Low);
        }
        else
        {
            BarWidget.SetMiasmaDState(EMiasmaDefenceLevel::Empty);
            bIsBlink = true;
        }
    }

    UFUNCTION()
    void ProcessPercent(float p)
    {
        BarWidget.ProgressBar01.SetPercent(p);
        BarWidget.ProgressBar02.SetPercent(p);
        BarWidget.ChangeMiasmaDBarColor(p);
        PercentChangeAnim(p);
    }

}
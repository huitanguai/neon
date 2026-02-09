class UCommandCenterFxComponent : UActorComponent
{
    UPROPERTY()
    ANeonCommandCenterAS CommandCenter;

    UPROPERTY()
    USkeletalMeshComponent CommandCenterMesh;

    UPROPERTY()
    UNiagaraComponent ScanEffectComponent;
    UPROPERTY()
    UNiagaraComponent PreviewEffectComponent;
    UPROPERTY()
    UNiagaraComponent HeadEffectComponent;

    FTimerHandle FrontBackToggleTimerHandle;
    float PreviewGrowElapsed = 0.f;
    bool bPreviewGrowing = false;
    float LastFlightSpeed = 0.f;
    ECommandCenterState CommandCenterState = ECommandCenterState::CCInactive;
    int32 FlyLoopAudioID = -1;
    int32 LineLoopAudioID = -1;
    int32 NiagaraLoopAudioID = -1;

    UFUNCTION()
    void Initialize(ANeonCommandCenterAS InCommandCenter)
    {
        CommandCenter = InCommandCenter;
        if (!IsValid(CommandCenter))
        {
            return;
        }

        CommandCenterMesh = Cast<USkeletalMeshComponent>(CommandCenter.GetComponentByClass(USkeletalMeshComponent));

        CommandCenter.OnCommandCenterStateChanged.AddUFunction(this, n"OnCommandCenterStateChanged");
        CommandCenter.OnStackChanged.AddUFunction(this, n"OnStackChanged");
        CommandCenter.OnPreviewParamsChanged.AddUFunction(this, n"OnPreviewParamsChanged");
        CommandCenter.OnCommandCenterTick.AddUFunction(this, n"OnCommandCenterTick");
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        System::ClearAndInvalidateTimerHandle(FrontBackToggleTimerHandle);
    }

    void PreSpawnDirectionalEffects()
    {
        if (!ShouldRunClientVisuals() || !CommandCenter.DirectionalSpeedEffect.IsValid_())
        {
            return;
        }

        if (!IsValid(CommandCenterMesh))
        {
            CommandCenterMesh = Cast<USkeletalMeshComponent>(CommandCenter.GetComponentByClass(USkeletalMeshComponent));
        }

        if (!IsValid(CommandCenterMesh))
        {
            return;
        }

        for (auto& Slot : CommandCenter.DirectionalFxSlots)
        {
            if (Slot.SocketName == NAME_None || Slot.Component.IsValid_())
            {
                continue;
            }

            Slot.Component = Niagara::SpawnSystemAttached(CommandCenter.DirectionalSpeedEffect, CommandCenterMesh, Slot.SocketName, FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, false);
            if (Slot.Component.IsValid_())
            {
                Slot.Component.Deactivate();
                Slot.bActive = false;
            }
        }
    }

    void StartPreviewEffect(FVector Location)
    {
        FRotator Rotation = CommandCenter.GetActorRotation();
        Rotation.Pitch = 0.f;
        Rotation.Roll = 0.f;
        PreviewEffectComponent = GetNiagara(CommandCenter.PreviewEffect, PreviewEffectComponent, Location, Rotation);
        SetNiagaraVisible(PreviewEffectComponent, true);
        ResetPreviewEffectScale();
        SetPreviewEffectParams(CommandCenter.DefaultPreviewParams);

        NiagaraLoopAudioID = AkGameplay::PostEvent(CommandCenter.NiagaraLoopAudio, CommandCenter, 0);
    }

    void SetHeadEffectActive(bool bActive)
    {
        if (!HeadEffectComponent.IsValid_())
        {
            return;
        }

        HeadEffectComponent.SetVisibility(bActive);
        if (bActive)
        {
            HeadEffectComponent.Activate(true);
        }
        else
        {
            HeadEffectComponent.Deactivate();
        }
    }

    void SetPreviewEffectParams(const FPreviewEffectParams& Params)
    {
        if (!PreviewEffectComponent.IsValid_())
        {
            return;
        }

        TMap<FName, float> FloatParams;
        FloatParams.Add(n"UP_Z", Params.UP_Z);
        FloatParams.Add(n"UP_speed", Params.UP_Speed);
        FloatParams.Add(n"EQ_Switch", Params.EQ_Switch);

        TMap<FName, FLinearColor> ColorParams;
        ColorParams.Add(n"Color", Params.Color);
        ColorParams.Add(n"ZSHZ_Color", Params.ZSHZ_Color);

        ApplyNiagaraParams(PreviewEffectComponent, FloatParams, ColorParams);
    }

    void ApplyDefaultPreviewEffect()
    {
        if (!ShouldRunClientVisuals())
        {
            return;
        }

        CommandCenter.OnPreviewParamsChanged.Broadcast(CommandCenter.DefaultPreviewParams);
        Neon::StopSoundEvent(LineLoopAudioID);
        LineLoopAudioID = AkGameplay::PostEventAtLocation(CommandCenter.LineWhiteLoopAudio, CommandCenter.GetActorLocation(), FRotator::ZeroRotator);
    }

    void ApplyBombardCommandCenterPreviewEffect()
    {
        if (!ShouldRunClientVisuals())
        {
            return;
        }

        CommandCenter.OnPreviewParamsChanged.Broadcast(CommandCenter.Q1PreviewParams);
        AkGameplay::PostEvent(CommandCenter.LineTransitionAudio, CommandCenter, 0);
        Neon::StopSoundEvent(LineLoopAudioID);
        LineLoopAudioID = AkGameplay::PostEventAtLocation(CommandCenter.LineRedLoopAudio, CommandCenter.GetActorLocation(), FRotator::ZeroRotator);
    }

    void StopPreviewEffect()
    {
        if (!PreviewEffectComponent.IsValid_())
        {
            return;
        }

        ResetPreviewEffectScale();
        SetNiagaraVisible(PreviewEffectComponent, false);
    }

    void SetScanEffectActive(bool bActive)
    {
        if (CommandCenter.HasAuthority())
        {
            return;
        }

        FVector ScanLocation = CommandCenter.GetActorLocation() + CommandCenter.ScanEffectOffset;
        ScanEffectComponent = GetNiagara(CommandCenter.ScanEffect, ScanEffectComponent, ScanLocation, CommandCenter.GetActorRotation());

        SetNiagaraVisible(ScanEffectComponent, bActive);
        if (bActive && ScanEffectComponent.IsValid_())
        {
            TMap<FName, float> FloatParams;
            FloatParams.Add(n"Speed", 1.f);
            ApplyNiagaraParams(ScanEffectComponent, FloatParams, TMap<FName, FLinearColor>());
        }
    }

    void UpdateDirectionalFlightEffects(float CurrentSpeed, float DeltaTime)
    {
        if (!ShouldRunClientVisuals())
        {
            return;
        }

        if (DeltaTime <= 0.f)
        {
            return;
        }

        float SpeedDelta = (CurrentSpeed - LastFlightSpeed) / DeltaTime;
        LastFlightSpeed = CurrentSpeed;

        if (SpeedDelta > CommandCenter.SpeedDeltaEpsilon)
        {
            SetDirectionalSlotsByGroup(false, true, true);
            return;
        }

        if (SpeedDelta < -CommandCenter.SpeedDeltaEpsilon)
        {
            SetDirectionalSlotsByGroup(true, false, true);
            return;
        }

        SetDirectionalSlotsByGroup(false, false, true);
    }

    UFUNCTION()
    void OnCommandCenterTick(float DeltaSeconds)
    {
        TickPreviewEffect(DeltaSeconds);
        TickMeshScale(DeltaSeconds);
    }

    UFUNCTION()
    void OnCommandCenterStateChanged(ECommandCenterState NewState, FVector Destination)
    {
        switch (NewState)
        {
            case ECommandCenterState::CCInactive:
                CommandCenterMesh.SetWorldScale3D(FVector::OneVector);

                SetScanEffectActive(false);
                StopPreviewEffect();
                SetAllDirectionalSlotsActive(false);
                StopFrontBackToggle();
                Neon::StopSoundEvent(LineLoopAudioID);
                AkGameplay::PostEvent(CommandCenter.NiagaraStopAudio, CommandCenter, 0);
                if (IsValid(HeadEffectComponent))
                {
                    SetHeadEffectActive(false);
                }
                break;
            case ECommandCenterState::CCFlying:
                StartPreviewEffect(Destination);
                if (ShouldRunClientVisuals())
                {
                    ACharacter Character = CommandCenter.GetOwningCharacter();
                    if (IsValid(CommandCenter.HeadEffect) && !IsValid(HeadEffectComponent) && IsValid(Character) && IsValid(Character.Mesh))
                    {
                        HeadEffectComponent = Niagara::SpawnSystemAttached(CommandCenter.HeadEffect, Character.Mesh, CommandCenter.HeadSocketName, CommandCenter.HeadLoc, FRotator(0, -90, 0), EAttachLocation::KeepRelativeOffset, true);
                    }

                    if (IsValid(HeadEffectComponent))
                    {
                        SetHeadEffectActive(true);
                    }

                    AkGameplay::PostEvent(CommandCenter.FlyStartAudio, CommandCenter, 0);
                    if (IsValid(Gameplay::GetPlayerCharacter(0)))
                    {
                        AkGameplay::PostEvent(CommandCenter.CCReleaseVoice, Gameplay::GetPlayerCharacter(0), 0);
                    }

                    LineLoopAudioID = AkGameplay::PostEventAtLocation(CommandCenter.LineWhiteLoopAudio, Destination, FRotator::ZeroRotator);
                    FlyLoopAudioID = AkGameplay::PostEvent(CommandCenter.FlyLoopAudio, CommandCenter, 0);
                }
                SetDirectionalSlotsByGroup(false, false, true);
                break;
            case ECommandCenterState::CCReturning:
                SetScanEffectActive(false);
                StopPreviewEffect();
                SetAllDirectionalSlotsActive(false);
                StopFrontBackToggle();
                Neon::StopSoundEvent(LineLoopAudioID);
                Neon::StopSoundEvent(FlyLoopAudioID);
                AkGameplay::PostEvent(CommandCenter.NiagaraStopAudio, CommandCenter, 0);
                SetDirectionalSlotsByGroup(false, false, true);
                break;
            case ECommandCenterState::CCGrounded:
                SetNiagaraVisible(PreviewEffectComponent, false);
                SetScanEffectActive(true);

                if (ShouldRunClientVisuals())
                {
                    SetAllDirectionalSlotsActive(true);
                    StartFrontBackToggle();
                }
                LastFlightSpeed = 0.f;
                BeginPreviewGrow();
                Neon::StopSoundEvent(FlyLoopAudioID);
                AkGameplay::PostEvent(CommandCenter.FlyEndAudio, CommandCenter, 0);
                break;
            default:
                break;
        }
        // after check
        CommandCenterState = NewState;
    }

    UFUNCTION()
    void OnStackChanged(int32 NewStackCount)
    {
        FScanEffectParams EffectParams;
        if (ScanEffectComponent.IsValid_() && CommandCenter.StackEffectSpeedMap.Find(NewStackCount, EffectParams))
        {
            TMap<FName, float> FloatParams;
            FloatParams.Add(n"Speed", EffectParams.Speed);
            FloatParams.Add(n"Lifetime", EffectParams.Lifetime);
            FloatParams.Add(n"SpawnRate", EffectParams.SpawnRate);
            FloatParams.Add(n"Scale", EffectParams.Scale);

            TMap<FName, FLinearColor> ColorParams;
            ColorParams.Add(n"Color", EffectParams.Color);

            ApplyNiagaraParams(ScanEffectComponent, FloatParams, ColorParams);
        }
    }

    UFUNCTION()
    void OnPreviewParamsChanged(const FPreviewEffectParams& Params)
    {
        SetPreviewEffectParams(Params);
    }

    private void StartFrontBackToggle()
    {
        if (!ShouldRunClientVisuals())
        {
            return;
        }

        System::ClearAndInvalidateTimerHandle(FrontBackToggleTimerHandle);
        ApplyRandomDirectionalFlicker();
        ScheduleNextFrontBackToggle();
    }

    private void StopFrontBackToggle()
    {
        System::ClearAndInvalidateTimerHandle(FrontBackToggleTimerHandle);
    }

    private void ScheduleNextFrontBackToggle()
    {
        float Interval = Math::RandRange(CommandCenter.FrontBackToggleMinInterval, CommandCenter.FrontBackToggleMaxInterval);
        FrontBackToggleTimerHandle = System::SetTimerByName(this, n"OnFrontBackToggleTimer", Interval, false);
    }

    private void ApplyRandomDirectionalFlicker()
    {
        EFlightFxGroup Group = (Math::RandRange(0, 1) == 0) ? EFlightFxGroup::Front : EFlightFxGroup::Back;
        ApplyDirectionalFlickerForGroup(Group);
    }

    private void ApplyDirectionalFlickerForGroup(EFlightFxGroup Group)
    {
        if (!ShouldRunClientVisuals())
        {
            return;
        }

        SetDirectionalSlotsByGroup(false, false, true);

        TArray<int32> SlotIndices;
        for (int32 i = 0; i < CommandCenter.DirectionalFxSlots.Num(); ++i)
        {
            if (CommandCenter.DirectionalFxSlots[i].FlightGroup == Group)
            {
                SlotIndices.Add(i);
            }
        }

        if (SlotIndices.Num() == 0)
        {
            return;
        }

        CommandCenter.MaxActiveSlot = Math::Clamp(CommandCenter.MaxActiveSlot, 0, SlotIndices.Num());
        int32 NumToActivate = Math::RandRange(0, CommandCenter.MaxActiveSlot);

        for (int32 i = SlotIndices.Num() - 1; i > 0; --i)
        {
            int32 SwapIndex = Math::RandRange(0, i);
            SlotIndices.Swap(i, SwapIndex);
        }

        for (int32 i = 0; i < SlotIndices.Num(); ++i)
        {
            SetDirectionalSlotActive(CommandCenter.DirectionalFxSlots[SlotIndices[i]], i < NumToActivate);
        }
    }

    UFUNCTION()
    private void OnFrontBackToggleTimer()
    {
        if (!ShouldRunClientVisuals() || CommandCenterState != ECommandCenterState::CCGrounded)
        {
            return;
        }

        ApplyRandomDirectionalFlicker();
        ScheduleNextFrontBackToggle();
    }

    private void SetDirectionalSlotActive(FDirectionalFxSlot& Slot, bool bActive)
    {
        if (!ShouldRunClientVisuals() || !Slot.Component.IsValid_())
        {
            return;
        }

        if (Slot.bActive == bActive)
        {
            return;
        }

        Slot.bActive = bActive;
        if (bActive)
        {
            Slot.Component.SetVisibility(true);
            Slot.Component.Activate(true);
        }
        else
        {
            Slot.Component.Deactivate();
        }
    }

    private void SetDirectionalSlotsByGroup(bool bFrontActive, bool bBackActive, bool bAlwaysOnActive)
    {
        for (auto& Slot : CommandCenter.DirectionalFxSlots)
        {
            switch (Slot.FlightGroup)
            {
                case EFlightFxGroup::Front:
                    SetDirectionalSlotActive(Slot, bFrontActive);
                    break;
                case EFlightFxGroup::Back:
                    SetDirectionalSlotActive(Slot, bBackActive);
                    break;
                default:
                    SetDirectionalSlotActive(Slot, bAlwaysOnActive);
                    break;
            }
        }
    }

    private void SetAllDirectionalSlotsActive(bool bActive)
    {
        SetDirectionalSlotsByGroup(bActive, bActive, bActive);
    }

    private void ResetPreviewEffectScale()
    {
        bPreviewGrowing = false;
        PreviewGrowElapsed = 0.f;

        if (!PreviewEffectComponent.IsValid_())
        {
            return;
        }

        PreviewEffectComponent.SetFloatParameter(n"Head_scale", CommandCenter.PreviewBaseScale);
    }

    private void BeginPreviewGrow()
    {
        if (!PreviewEffectComponent.IsValid_())
        {
            return;
        }

        PreviewGrowElapsed = 0.f;
        bPreviewGrowing = true;
        PreviewEffectComponent.SetFloatParameter(n"Head_scale", CommandCenter.PreviewBaseScale);
        PreviewEffectComponent.SetVisibility(true);

        if (CommandCenter.PreviewGrowDuration <= 0.f)
        {
            Neon::StopSoundEvent(NiagaraLoopAudioID);
            PreviewEffectComponent.SetFloatParameter(n"Head_scale", CommandCenter.PreviewTargetScale);
            bPreviewGrowing = false;
        }
    }

    private void TickPreviewEffect(float DeltaSeconds)
    {
        if (!bPreviewGrowing || !PreviewEffectComponent.IsValid_())
        {
            return;
        }

        PreviewGrowElapsed += DeltaSeconds;
        float Alpha = Math::Clamp(PreviewGrowElapsed / CommandCenter.PreviewGrowDuration, 0.f, 1.f);
        float NewScale = Math::Lerp(CommandCenter.PreviewBaseScale, CommandCenter.PreviewTargetScale, Alpha);
        PreviewEffectComponent.SetFloatParameter(n"Head_scale", NewScale);

        if (Alpha >= 1.f)
        {
            Neon::StopSoundEvent(NiagaraLoopAudioID);
            bPreviewGrowing = false;
        }
    }

    private void TickMeshScale(float DeltaSeconds)
    {
        if (!IsValid(CommandCenterMesh))
        {
            return;
        }

        FVector CurrentScale = CommandCenterMesh.GetWorldScale();


        if (CommandCenterState == ECommandCenterState::CCFlying || CommandCenterState == ECommandCenterState::CCGrounded)
        {
            if (CurrentScale.Equals(CommandCenter.MeshTargetScale)) return;
            
            FVector NewScale = Math::VInterpTo(CurrentScale, CommandCenter.MeshTargetScale, DeltaSeconds, CommandCenter.MeshScaleInterpSpeed);
            CommandCenterMesh.SetWorldScale3D(NewScale);
        }
        if (CommandCenterState == ECommandCenterState::CCReturning)
        {
            if (CurrentScale.Equals(FVector::OneVector)) return;
            
            FVector NewScale = Math::VInterpTo(CurrentScale, FVector::OneVector, DeltaSeconds, CommandCenter.MeshScaleInterpSpeed);
            CommandCenterMesh.SetWorldScale3D(NewScale);
        }
    }

    private UNiagaraComponent GetNiagara(UNiagaraSystem EffectAsset, UNiagaraComponent ComponentRef, const FVector& SpawnLocation, const FRotator& SpawnRotation)
    {
        auto World = CommandCenter.GetWorld();
        if (!EffectAsset.IsValid_() || !IsValid(World) || World.GetNetMode() == ENetMode::NM_DedicatedServer)
        {
            return nullptr;
        }

        if (ComponentRef.IsValid_())
        {
            ComponentRef.SetWorldLocation(SpawnLocation);
            ComponentRef.SetWorldRotation(SpawnRotation);
            return ComponentRef;
        }

        UNiagaraComponent NewComponent = Niagara::SpawnSystemAtLocation(EffectAsset, SpawnLocation, SpawnRotation);
        if (NewComponent.IsValid_())
        {
            NewComponent.Activate(true);
            NewComponent.SetRenderCustomDepth(true);
            NewComponent.SetVisibility(false);
        }

        return NewComponent;
    }

    private void SetNiagaraVisible(UNiagaraComponent ComponentRef, bool bVisible)
    {
        if (!ComponentRef.IsValid_())
        {
            return;
        }

        ComponentRef.SetVisibility(bVisible);
    }

    private void ApplyNiagaraParams(UNiagaraComponent ComponentRef, const TMap<FName, float>& FloatParams, const TMap<FName, FLinearColor>& ColorParams)
    {
        if (!ComponentRef.IsValid_())
        {
            return;
        }

        for (auto Pair : FloatParams)
        {
            ComponentRef.SetFloatParameter(Pair.GetKey(), Pair.GetValue());
        }

        for (auto Pair : ColorParams)
        {
            ComponentRef.SetColorParameter(Pair.GetKey(), Pair.GetValue());
        }
    }

    private bool ShouldRunClientVisuals() const
    {
        return IsValid(CommandCenter) && Neon::IsClientOrStandalone(CommandCenter);
    }
};

class UGA_CommandCenterAS : UNeonGameplayAbility_CCCore
{
    UPROPERTY(EditDefaultsOnly)
    TSubclassOf<ANeonCommandCenterAS> CommandCenterClass;

    UPROPERTY(EditDefaultsOnly)
    float WaitTime = 1.f;

    ANeonCommandCenterAS CC;

    UPROPERTY(EditDefaultsOnly)
    UNiagaraSystem AimPreviewEffect;

    UPROPERTY(EditDefaultsOnly)
    UAbilityConfig1004 AbilityConfig1004;

    int32 LoopAudioID = -1;
    // TODO Temporary
    bool bHasRepleased = false;

    UPROPERTY(EditDefaultsOnly)
    float DelayTime = 0.2f;

    UPROPERTY(EditDefaultsOnly)
    UAkAudioEvent AimLoopAudio;

    UPROPERTY(EditDefaultsOnly)
    UAkAudioEvent AimFinishedAudio;

    UPROPERTY(EditDefaultsOnly)
    UAkAudioEvent BombardReleaseAudio;

    UPROPERTY(EditDefaultsOnly)
    UAkAudioEvent NiagaraStartAudio;

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        if (!bWasCancelled)
        {
            CommitAbility();
            CommitAbilityCooldown();
        }
        if (IsLocallyControlled())
        {
            Neon::StopSoundEvent(LoopAudioID);
        }
    }

    void PreloadAudioEvent(TSoftObjectPtr<UAkAudioEvent> AkEvent)
    {
        if (!AkEvent.IsNull() && AkEvent.IsPending())
        {
            AkEvent.LoadAsync(FOnSoftObjectLoaded());
        }
    }

    void PreloadAudio()
    {
        if (!IsValid(AbilityConfig1004))
        {
            return;
        }

        PreloadAudioEvent(AbilityConfig1004.AimLoopAudio);
        PreloadAudioEvent(AbilityConfig1004.AimFinishedAudio);
        PreloadAudioEvent(AbilityConfig1004.BombardReleaseAudio);
        PreloadAudioEvent(AbilityConfig1004.NiagaraStartAudio);
    }

    // Create CC, no need to recycle
    UFUNCTION(BlueprintOverride)
    void OnAbilityAdded()
    {
        
        if (IsValid(GetWorld()) && GetWorld().GetNetMode() == ENetMode::NM_DedicatedServer && IsValid(CommandCenterClass))
        {
            auto Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
            auto CC1 = UNeonCommandCenterSubsystem::Get().AcquireCommandCenter(Character.PlayerState, CommandCenterClass);
            CC = Cast<ANeonCommandCenterAS>(CC1);
            if (CC.CCState.State != ECommandCenterState::CCGrounded)
            {
                CC.SetGenericTeamId(NeonAbilitySystem::GetTeamIDFromActor(GetAvatarActorFromActorInfo()));
            }
        }

        if (IsValid(GetWorld()) && GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
        {
            PreloadAudio();
        }
    }

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        bHasRepleased = false;

        // 播放预瞄Loop音频, 释放技能之后触发，预瞄结束停止。
        if (GetWorld().GetNetMode() == ENetMode::NM_Client && IsValid(AbilityConfig1004))
        {
            LoopAudioID = AkGameplay::PostEvent(AbilityConfig1004.AimLoopAudio, GetAvatarActorFromActorInfo(), 0, FOnAkPostEventCallback());
        }
    }

    UFUNCTION(BlueprintOverride)
    void ServerHandleAimHit(FVector AimLocation)
    {
        if (IsValid(CC))
        {
            auto Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
            if (!IsValid(Character))
            {
                EndAbility();
                return;
            }

            CC.ServerStartFlyTo(AimLocation);
            EndAbility();
        }
    }


    UFUNCTION(BlueprintOverride)
    void ExecuteInputRelease()
    {
        if (DelayTime <= 0.f)
        {
            DelayCallback();
            return;
        }
        System::SetTimer(this, "DelayCallback", DelayTime, false);
    }

    UFUNCTION()
    void DelayCallback()
    {
        if (!bHasRepleased)
        {
            bHasRepleased = true;
            if (IsLocallyControlled())
            {
                SendAimHitLocationToServer(); // TODO Yanke 只是初始化了，不再发射了。
            }
            // 预瞄结束停止
            Neon::StopSoundEvent(LoopAudioID);
            AkGameplay::PostEvent(AbilityConfig1004.NiagaraStartAudio, GetAvatarActorFromActorInfo(), 0);

            if (GetWorld().GetNetMode() == ENetMode::NM_Client && IsValid(AbilityConfig1004))
            {
                AkGameplay::PostEvent(AbilityConfig1004.AimFinishedAudio, GetAvatarActorFromActorInfo(), 0, FOnAkPostEventCallback());
            }

            if (IsValid(PreviewEffectComponent))
            {
                PreviewEffectComponent.CleanupPreview();
            }
            PlayEndMontage();
        }
    }

    UFUNCTION(BlueprintOverride)
    void ExecuteConditionalRelease()
    {
        if (!bHasRepleased)
        {
            bHasRepleased = true;

            if (IsLocallyControlled())
            {
                SendAimHitLocationToServer(); // TODO Yanke 只是初始化了，不再发射了。
            }
        }
        
        if (IsValid(PreviewEffectComponent))
        {
            PreviewEffectComponent.CleanupPreview();
        }
        PlayEndMontage();
    }
};

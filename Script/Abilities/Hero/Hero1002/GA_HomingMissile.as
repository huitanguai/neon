class UGA_HomingMissile : UGA_Scan
{
    int32 EventID = -1;


    UFUNCTION(BlueprintOverride, Meta = (NoSuperCall))
    void ActivateAbility()
    {
        if (IsValid(AbilityConfig.HomingConfig.ScanLoopSound))
        {
            EventID = AkGameplay::PostEvent(AbilityConfig.HomingConfig.ScanLoopSound, GetAvatarActorFromActorInfo(), 0);
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        Neon::StopSoundEvent(EventID);
        // Cancel时清除所有Widget
        if (bWasCancelled && IsLocallyControlled() && IsValid(ScanWidgetComponent))
        {
            ScanWidgetComponent.CleanAllWidgets();
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnAbilityCDReady()
    {
        if (IsValid(AbilityConfig.Voice_HomingReady))
        {
            AkGameplay::PostEvent(AbilityConfig.Voice_HomingReady, GetAvatarActorFromActorInfo(), 0);
        }

        
        if (IsValid(ScanComponent) && IsLocallyControlled())
        {
            auto Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
            ScanComponent.UnHideBones(Character, AbilityConfig.HomingConfig.CommonConfig.LaunchSockets);
        }
    }

    UFUNCTION(BlueprintOverride, Meta = (NoSuperCall))
    void OnAbilityAnimationEnded(const FGameplayTag EventTag = FGameplayTag(), const FGameplayEventData EventData = FGameplayEventData())
    {
        
    }
}
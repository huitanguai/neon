class UGA_Scan : UNeonGameplayAbility_Scan
{
    UScanComponent_AS ScanComponent;
    UScanWidgetManagerComponent_AS ScanWidgetComponent;
    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        ReleaseState.bInputReceived = true;
        bPreserveAbilityModeOnEnd = true;
    }

    UFUNCTION(BlueprintPure)
    UScanComponent_AS FindScanComponent()
    {
        if (!IsValid(ScanComponent))
        {
            ScanComponent = Cast<UScanComponent_AS>(NeonScan::GetScanComponent(GetAvatarActorFromActorInfo()));
        }
        return ScanComponent;
    }

    UFUNCTION(BlueprintPure)
    UScanWidgetManagerComponent_AS FindScanWidgetComponent()
    {
        if (!IsValid(ScanWidgetComponent))
        {
            auto Components = LyraSystem::FindComponentsByClass(GetAvatarActorFromActorInfo(), UScanWidgetManagerComponent_AS);
            if (Components.Num() > 0)
            {
                ScanWidgetComponent = Components[0];
            }
        }
        return ScanWidgetComponent;
    }

    UFUNCTION()
    void UpdateWidgets(TSet<AActor> TargetToAdd, TSet<AActor> TargetToRemove, EScanType ScanType)
    {
        auto WidgetComponent = FindScanWidgetComponent();
        if (IsValid(WidgetComponent))
        {
            WidgetComponent.AddTargets(TargetToAdd, ScanType);
            WidgetComponent.RemoveTargets(TargetToRemove, ScanType);

            // Sound
            if (TargetToAdd.Num() > 0 && ScanType == EScanType::HomingMissile && IsValid(AbilityConfig.HomingConfig.LockingConfirmSound))
            {
                AkGameplay::PostEvent(AbilityConfig.HomingConfig.LockingConfirmSound, GetAvatarActorFromActorInfo(), 0);
            }
        }
    }

    // AbilityConfig Defined in CPP
    UFUNCTION(BlueprintPure)
    FNeonScanConfig GetScanConfig()
    {
        if (IsValid(AbilityConfig))
        {
            return AbilityConfig.ScanConfig;
        }
        return FNeonScanConfig();
    }

    // Defined in CPP
    UFUNCTION(BlueprintPure)
    FNeonHomingScanConfig GetHomingConfig()
    {
        if (IsValid(AbilityConfig))
        {
            return AbilityConfig.HomingConfig;
        }
        return FNeonHomingScanConfig();
    }

    UFUNCTION()
    void ApplyFernelMaterialToMissles()
    {
        auto Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
        //Character.Mesh.SetMaterialByName("Fernel_Material", 1);
        // Character.Mesh.SetOverlayMaterial()
    }

    UFUNCTION()
    void AttachWeakScanWidgetComponent(USceneComponent Comp)
    {
        auto Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
        if (!IsValid(Character)) return;
        Comp.AttachToComponent(Character.Mesh, n"Socket_Q1Widget", EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, EAttachmentRule::KeepWorld, false);
        Comp.SetWorldScale3D(AbilityConfig.ScanConfig.ScanAnimWidgetScale);
    }

    UFUNCTION(BlueprintOverride)
    void OnAbilityAnimationEnded(const FGameplayTag EventTag = FGameplayTag(), const FGameplayEventData EventData = FGameplayEventData())
    {
        ReequipWeapon(false);
    }
};

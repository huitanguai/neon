class UGA_Connecting_AS : UNeonGameplayAbility_Connect
{
    FNeonConductConfig ConductConfig;

    UFUNCTION(BlueprintOverride)
    void OnAbilityAdded()
    {
        if (IsValid(AbilityConfig))
        {
            ConductConfig = AbilityConfig.ConductConfig;
            // Configure preview params from conduct config before base activation.
            // PreviewParams.VisualFlags = EPreviewVisualFlags::None;
            // if (IsValid(ConductConfig.AimPreviewEffect))
            // {
            //     PreviewParams.VisualFlags = EPreviewVisualFlags(int(EPreviewVisualFlags::EndpointNiagara));
            //     PreviewParams.EndpointNiagara.Effect = ConductConfig.AimPreviewEffect;
            //     PreviewParams.EndpointNiagara.Scale = FVector(ConductConfig.AimPreviewScale, ConductConfig.AimPreviewScale, ConductConfig.AimPreviewScale);
            //     PreviewParams.EndpointNiagara.ZOffset = ConductConfig.AimPreviewZOffset;
            //     PreviewParams.EndpointNiagara.bFaceOwner = true;
            // }
            // PreviewParams.PreviewSound = AbilityConfig.ConductConfig.AimPreviewSound;
        }
    }

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        bPreserveAbilityModeOnEnd = false;
        if (IsValid(ScanComponent))
        {
            ScanComponent.ActivateConnect(ConductConfig.ProjectileMessageTag);

        }
    }

    UFUNCTION(BlueprintOverride)
    void ExecuteConditionalRelease()
    {
        // TODO 服务器发射，双端发射
        // SendAimHitLocationToServer(); // TODO Yanke 只是初始化了，不再发射了。
        // 不可以在服务器EndAbility，不然会导致客户端的技能被提前结束
        if (IsLocallyControlled())
        {
            FHitResult AimHit;
            // TODO Bug TK
            // if (!Preview::GetPreviewAimHitResult(GetAvatarActorFromActorInfo(), 5000.f, AimHit))
            // {
            //     return;
            // }
            auto Targets = ScanComponent.InitTargetEnemies(AimHit.ImpactPoint);
            if (Targets.Num() > 0)
            {
                bPreserveAbilityModeOnEnd = true;
                LaunchProjectiles(AbilityConfig.ConductConfig.ConductTriggerTag, ScanComponent.InitTargetEnemies(AimHit.ImpactPoint));
            }
            PlayEndMontage();
            EndAbility();
        }
    }
};

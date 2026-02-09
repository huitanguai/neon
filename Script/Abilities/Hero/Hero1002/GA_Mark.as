class UGameplayAbility_Mark : UGameplayAbility_Range_AS
{
    default CooldownPolicy = EAbilityCooldownPolicy::StartCooldownWhenInputRelease;

    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig")
	UXiaoYuAbilityConfig AbilityConfig;

    FGameplayMessageListenerHandle ProjectileMessageHandle;

    UAnimMontage MontageToPlay;

    UPreviewEffectComponent PreviewEffectComponent;
    UPROPERTY(EditDefaultsOnly, Category = "Preview")
    FNeonAbilityPreviewParams PreviewParams;
    FNeonAbilityPreviewConfig PreviewPlacementConfig;



    UFUNCTION(BlueprintOverride)
    void OnAbilityAdded()
    {
        if (!IsValid(AbilityConfig))
        {
            return;
        }

        auto Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());

        if (IsValid(Character))
        {
            PreviewParams.PreviewStartSocket = AbilityConfig.MarkConfig.LaunchSocket;
        }

        auto LogicHelperComponent = ScriptAbilityLogicHelperControllerComponent::FindScriptAbilityLogicHelperControllerComponent(GetAvatarActorFromActorInfo());
        if (IsValid(LogicHelperComponent))
        {
            LogicHelperComponent.InitializeMarkAbility(AbilityConfig, GetAbilityTags());
        }
    }
    
    UFUNCTION(BlueprintOverride)
    void OnAbilityRemoved()
    {
        auto LogicHelperComponent = ScriptAbilityLogicHelperControllerComponent::FindScriptAbilityLogicHelperControllerComponent(GetAvatarActorFromActorInfo());
        if (IsValid(LogicHelperComponent))
        {
            LogicHelperComponent.UninitializeMarkAbility();
        }

        if (IsValid(PreviewEffectComponent))
        {
            PreviewEffectComponent.CleanupPreview();
        }
    }

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        ViewUtil::ShowWnd(GameMainWndName::WBP_HUD_Mark);
        // NeonAbilitySystem::SetTargetedRotationMode(GetAvatarActorFromActorInfo());
        PlayStartMontage();

        if (IsLocallyControlled())
        {
            PreviewEffectComponent = Preview::StartConditionalPreview(GetAvatarActorFromActorInfo(), PreviewParams);

            // if (PreviewParams.VisualFlags != EPreviewVisualFlags::None)
            // {
            //     // FPreviewAimLocationDelegate PreviewDelegate;
            //     // PreviewDelegate.BindUFunction(this, n"HandlePreviewAimLocation");
            // }
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        ViewUtil::HideWnd(GameMainWndName::WBP_HUD_Mark);

        if (IsValid(PreviewEffectComponent))
        {
            PreviewEffectComponent.CleanupPreview();
        }
    }

    UFUNCTION(BlueprintOverride)
	void WaitInputReleaseCallBack(float TimeHeld)
	{
        LaunchMarkProjectile();
        PlayEndMontage();
        EndAbility();

        if (IsValid(PreviewEffectComponent))
        {
            PreviewEffectComponent.CleanupPreview();
        }
    }

    UFUNCTION()
    void LaunchMarkProjectile()
    {
        if (IsLocallyControlled())
        {
            auto PC = Gameplay::GetPlayerController(0);
            if (IsValid(PC))
            {
                int32 ViewportX = 0, ViewportY = 0;
                PC.GetViewportSize(ViewportX, ViewportY);

                FVector2D CrosshairScreenPosition(ViewportX / 2.f, ViewportY / 2.f);
                FVector WorldLocation;
                FVector WorldDirection;
                if (PC.DeprojectScreenPositionToWorld(CrosshairScreenPosition.X, CrosshairScreenPosition.Y, WorldLocation, WorldDirection))
                {
                    FProjectileLaunchParams SharedParams;
                    SharedParams.RegistryId = ProjectileID;

                    FTransform SpawnTransform;
                    SpawnTransform.SetRotation(WorldDirection.Rotation());

                    AActor Avatar = GetAvatarActorFromActorInfo();
                    auto Character = Cast<ANeonCharacterBase>(Avatar);

                    FName LaunchSocket = AbilityConfig.MarkConfig.LaunchSocket;
                    // auto debug = Character.Mesh.GetBoneIndex(LaunchSocket);

                    if (IsValid(Character) && LaunchSocket != NAME_None && (Character.Mesh.DoesSocketExist(LaunchSocket) || Character.Mesh.GetBoneIndex(LaunchSocket) != -1))
                    {
                        SpawnTransform.SetLocation(Character.Mesh.GetSocketLocation(LaunchSocket));
                    }
                    else
                    {
                        FVector SpawnLocation = GetAvatarActorFromActorInfo().GetActorLocation() + GetAvatarActorFromActorInfo().GetActorForwardVector() * 100.f;
                        SpawnTransform.SetLocation(SpawnLocation);
                    }
                    SharedParams.SpawnTransform = SpawnTransform;
                    
                    TArray<FProjectileLaunchDiffParams> DiffParams;
                    DiffParams.SetNum(1);

                    LaunchProjectilesBatch(SharedParams, DiffParams);

                }
            }
        } 
    }

    UFUNCTION()
    bool HandlePreviewAimLocation(FVector& OutAimLocation)
    {
        // TODO Debug
        // return Preview::GetRemoteAimLocationForPreview(GetAvatarActorFromActorInfo(), AbilityConfig.MarkConfig.LaunchSocket, PreviewParams.MaxDistance, OutAimLocation);
        return true;
    }

    UFUNCTION(BlueprintOverride)
    void OnAbilityCDReady()
    {
        if (IsValid(AbilityConfig.Voice_MarkReady) && IsLocallyControlled())
        {
            AkGameplay::PostEvent(AbilityConfig.Voice_MarkReady, GetAvatarActorFromActorInfo(), 0);
        }
    }

    UFUNCTION(BlueprintEvent)
	void PlayStartMontage() {}

    UFUNCTION(BlueprintEvent)
	void PlayEndMontage() {}

}

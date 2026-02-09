// Server Only GA
class UGameplayAbility_ConnectProjectile : UGameplayAbility_MultiBatchProjectile
{
    default NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig")
	UXiaoYuAbilityConfig AbilityConfig;

    // 发射完毕后恢复Pivotal模式
    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        NeonAbilitySystem::SetPivotalRotationMode(GetAvatarActorFromActorInfo());
        // 退栈
        if (IsLocallyControlled())
        {
            ULyraEquipmentManagerComponent::FindEquipmentManagerComp(GetAvatarActorFromActorInfo()).RemoveActiveWeaponInst();
        }
        Super::OnEndAbility(bWasCancelled);
    }

    UFUNCTION(BlueprintOverride)
	void ActivateAbilityFromEvent(FGameplayEventData EventData)
	{
        // TODO yanke 这里服务器端也要做一些校验
        if (!IsLocallyControlled()) 
        {
            EndAbility();
            return;
        }

        if (!IsValid(AbilityConfig))
        {
            EndAbility();
            return;
        }

        TArray<AActor> TargetActors = AbilitySystem::GetAllActorsFromTargetData(EventData.TargetData);

        MaxProjectiles = TargetActors.Num();
        if (MaxProjectiles <= 0)
        {
            EndAbility();
            return;
        }

        float Value = float(MaxProjectiles) / AbilityConfig.ConductConfig.ProjectileNumPerRound;
        int32 NumBatches = Math::CeilToInt(Value);

        TArray<FProjectileLaunchDiffParams> DiffParams;
        DistributeProjectiles(TargetActors, MaxProjectiles, DiffParams);

        FProjectileLaunchParams SharedParams;
        SharedParams.RegistryId = ProjectileID;

        StartMultiBatchLaunch(
            SharedParams,
            DiffParams,
            NumBatches,
            AbilityConfig.ConductConfig.LaunchInterval,
            AbilityConfig.ConductConfig.LaunchSockets
        );

	}

    void DistributeProjectiles(const TArray<AActor>& Targets, int32 TotalProjectiles, TArray<FProjectileLaunchDiffParams>& OutDiffParams) override
    {
        // 连接弹道不需要 HomingLocation
        OutDiffParams.Reset();
        if (Targets.Num() == 0 || TotalProjectiles <= 0)
        {
            return;
        }

        TArray<AActor> SortedTargets = Targets;
        Neon::SortActorsByAngleToActor(GetAvatarActorFromActorInfo(), SortedTargets);

        // 2. 生成 DiffParams
        for (int32 i = 0; i < TotalProjectiles && i < SortedTargets.Num(); ++i)
        {
            FProjectileLaunchDiffParams Param;
            Param.TargetActor = SortedTargets[i];
            OutDiffParams.Add(Param);
        }
    }

    void OnBeforeBatchFire(TArray<FName> BoneNames) override
    {
        auto ScanComponent = Cast<UScanComponent_AS>(NeonScan::GetScanComponent(GetAvatarActorFromActorInfo()));
        
        if (IsValid(ScanComponent))
        {
            auto Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
            ScanComponent.BeforeLaunch(Character, BoneNames, AbilityConfig.ConductConfig.CommonConfig.MuzzleEffect, AbilityConfig.ConductConfig.CommonConfig.MuzzleSound, AbilityConfig.HomingConfig.CommonConfig.EffectOffset);
        }
    }

}
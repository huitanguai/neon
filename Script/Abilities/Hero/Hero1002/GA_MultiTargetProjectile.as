// For hero 1002
class UGameplayAbility_MultiTargetProjectile : UGameplayAbility_MultiBatchProjectile
{
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig")
	UXiaoYuAbilityConfig AbilityConfig;

    bool bIsEmptyHandBefore;

    // 发射完毕后恢复Pivotal模式
    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        NeonAbilitySystem::SetPivotalRotationMode(GetAvatarActorFromActorInfo());
        // 退栈
        if (IsLocallyControlled() && !bIsEmptyHandBefore)
        {
            ULyraEquipmentManagerComponent::FindEquipmentManagerComp(GetAvatarActorFromActorInfo()).RemoveActiveWeaponInst();
        }
        Super::OnEndAbility(bWasCancelled);
    }

	UFUNCTION(BlueprintOverride)
	void ActivateAbilityFromEvent(FGameplayEventData EventData)
	{
        if (!IsValid(AbilityConfig))
        {
            EndAbility();
            return;
        }

        // ExecuteGameplayCueWithParams(
        // FGameplayTag::RequestGameplayTag(FName("GameplayCue.HideBones")),
        // FGameplayCueParameters()
        // );
            
        TArray<AActor> TargetActors = AbilitySystem::GetAllActorsFromTargetData(EventData.TargetData);
        MaxProjectiles = AbilityConfig.HomingConfig.NumProjectiles;

        if (EventData.EventMagnitude == 0)
        {
            bIsEmptyHandBefore = false;
        }
        else
        {
            bIsEmptyHandBefore = true;
        }

        if (MaxProjectiles <= 0)
        {
            EndAbility();
            return;
        }

        if (IsLocallyControlled()) 
        {
            // 此时WeakScan激活，瞄准弱点发射
            if (HasMatchingGameplayTag_AS(AbilityConfig.ScanConfig.AbilityTag))
            {
                LaunchHomingProjectiles(TargetActors, AbilityConfig.WeaknessSocket);
                return;
            }
            
            // 否则锁中心Socket，可能不存在就锁中心
            LaunchHomingProjectiles(TargetActors, AbilityConfig.HomingConfig.CenterOverrideSocket);
        }
        // else
        // {
        //     Print("Not Locally Controlled, cannot launch projectiles");
        // }
	}

    // 需验证TODO
    void LaunchHomingProjectiles(const TArray<AActor>& TargetActors, FName TargetSocket = NAME_None)
    {
        // Note: SpawnTransform will be dynamically calculated before each batch fire in base class.
        FProjectileLaunchParams SharedParams;
        SharedParams.RegistryId = ProjectileID;
        SharedParams.WeaknessSocket = TargetSocket; // TODO: 这里还需要给DiffParams赋值吗？

        TArray<FProjectileLaunchDiffParams> DiffParams;
        DistributeProjectiles(TargetActors, MaxProjectiles, DiffParams);

        // 往前射，此时TargetActor为空，得锁定目标准心前方100米的位置发射
        if (TargetActors.Num() == 0)
        {
            FVector HomingLocation = GlobalFunctionLibrary::FindCrossHairHit(AbilityConfig.HomingConfig.ScanRange);
            SharedParams.HomingLocation = HomingLocation;
        } 
        // 有目标就要选择发射的目标！
        StartMultiBatchLaunch(SharedParams, DiffParams, AbilityConfig.HomingConfig.CommonConfig.LaunchNum, AbilityConfig.HomingConfig.CommonConfig.LaunchInterval, AbilityConfig.HomingConfig.CommonConfig.LaunchSockets);
    }

    // 暂时还没用到。准备不用GC了，用Server RPC + Multicast把。
    void ServerSimulation()
    {
        TArray<AActor> TargetActors;
        FProjectileLaunchParams SharedParams;

        TArray<FProjectileLaunchDiffParams> DiffParams;
        DistributeProjectiles(TargetActors, MaxProjectiles, DiffParams);
        // 有目标就要选择发射的目标！
        ServerStartSimulation(SharedParams, DiffParams, AbilityConfig.HomingConfig.CommonConfig.LaunchNum, AbilityConfig.HomingConfig.CommonConfig.LaunchInterval, AbilityConfig.HomingConfig.CommonConfig.LaunchSockets);
    }

    void OnBeforeBatchFire(TArray<FName> BoneNames) override
    {
        if (!IsValid(AbilityConfig.HomingConfig.CommonConfig.CameraShakeClass))
        return;

        auto PC = Gameplay::GetPlayerController(0);
        if (!IsValid(PC))
            return;
                
        PC.PlayerCameraManager.StartCameraShake(
            AbilityConfig.HomingConfig.CommonConfig.CameraShakeClass,
            1.f,
            ECameraShakePlaySpace::CameraLocal,
            FRotator::ZeroRotator
            );

        auto ScanComponent = Cast<UScanComponent_AS>(NeonScan::GetScanComponent(GetAvatarActorFromActorInfo()));
        
        if (IsValid(ScanComponent))
        {
            auto Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
            ScanComponent.BeforeLaunch(Character, BoneNames, AbilityConfig.HomingConfig.CommonConfig.MuzzleEffect, AbilityConfig.HomingConfig.CommonConfig.MuzzleSound, AbilityConfig.HomingConfig.CommonConfig.EffectOffset, true);
        }
    }


 };
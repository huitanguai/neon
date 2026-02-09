UCLASS(Abstract)
class ULaunchPolicy_Nuke_Script : UNeonUltimateLaunchPolicyBase
{
    access Internal = private;
    default bIsReplicate = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nuke|Config")
    UNeonSkillNukeConfig NukeSkillConfig;

    // 核弹蓝图类
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nuke|Config")
	TSubclassOf<AActor> NukeBPClass;

	// 信标蓝图类, 用于设置导航转向点
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nuke|Config")
	TSubclassOf<AActor> NukeBeacon;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nuke|Config")
    FDataRegistryId NukeGrenadeID;

    access:Internal
    FVector TargetPoint;

    UFUNCTION(BlueprintOverride)
    void OnReadyToLaunch()
    {
        if(!HasAuthority()) return;

        FTransform StartTransform = GetLaunchTransform(0);
        FRotator StartRotation = StartTransform.GetRotation().Rotator();
        // Spawn Beacon
        AActor BeaconInst = SpawnActor(NukeBeacon, StartTransform.GetLocation(),StartRotation,NAME_None,true);
        Neon::SetActorInstigator(BeaconInst,GetCurrentUserCharacter());
        FinishSpawningActor(BeaconInst);

        // Spawn the Missile
        ANeonStageMissileBase NukeInstance = Cast<ANeonStageMissileBase>(SpawnActor(NukeBPClass, StartTransform.GetLocation(),StartRotation,NAME_None,true));
        if(IsValid(NukeInstance))
        {
            Neon::SetActorInstigator(NukeInstance, GetCurrentUserCharacter());
            NukeInstance.SetOwner(GetTrainBase());
            FinishSpawningActor(NukeInstance);

            TargetPoint = GetLaunchTargetPoint()[0];
            NukeInstance.InitInstanceData(GetPolicyInstanceHandle(), 0);
            NukeInstance.LaunchMissile(BeaconInst, TargetPoint);
            CacheLaunchInstance(NukeInstance, 0);
            NukeInstance.OnUltimateInstanceComplete.AddUFunction(this, n"OnLaunchComplete");
            PushNewPolicyState(EUltimateLaunchPolicyStateType::OnLaunch);
        }
    }

    UFUNCTION()
    void OnLaunchComplete(AActor Instance)
    {
        // 销毁核弹实例
        Instance.DestroyActor();
        CallEndPolicy();
    }

    UFUNCTION(BlueprintOverride)
    void OnPolicyEnd()
    {
        // 核弹爆炸逻辑, 仅在Server生成
        if (HasAuthority())
        {
            FProjectileLaunchParams LaunchParams;
            TArray<FProjectileLaunchDiffParams> ThisBatch;
            LaunchParams.SpawnTransform.SetLocation(TargetPoint);
            LaunchParams.SpawnTransform.SetRotation(FRotator::ZeroRotator);
            LaunchParams.RegistryId = NukeGrenadeID;

            ALyraCharacter ProjectileOwner = GetCurrentUserCharacter();
            RangeFunctionLibrary::LaunchProjectilesBatch(
                ProjectileOwner,
                LaunchParams,
                ThisBatch
            );
        }
    }
}
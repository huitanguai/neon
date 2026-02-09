class UGameplayAbility_PassiveProjectile : UGameplayAbility_Range_AS
{
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig")
	UXiaoYuAbilityConfig AbilityConfig;

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        DebugLaunch();
    }

    UFUNCTION(BlueprintOverride)
	void ActivateAbilityFromEvent(FGameplayEventData EventData)
	{
        if (!ensure(IsValid(AbilityConfig), "Ability config not valid in " + GetName()))
        {
            EndAbility();
        }

        FHitResult HitResult = AbilitySystem::GetHitResultFromTargetData(EventData.TargetData, 0);
        FVector TargetLocation = HitResult.Location;

        FName SocketName = AbilityConfig.PassiveLaunchSocket;

        auto Character = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());

        if (IsValid(Character) && IsValid(Character.Mesh))
        {
            // TODO
            FVector SpawnLocation;

            if (Character.Mesh.DoesSocketExist(SocketName))
            {
                SpawnLocation = Character.Mesh.GetSocketLocation(SocketName);
            }
            else
            {
                SpawnLocation = GetAvatarActorFromActorInfo().GetActorLocation() + GetAvatarActorFromActorInfo().GetActorForwardVector() * 100.f;
            }

            // FTransform debug = Character.Mesh.GetWorldTransform();
            // auto Debug1 = Character.GetRootComponent().GetWorldTransform();

            // 服务器射射，因为触发条件从服务器来的
            if (HasAuthority()) 
            {
                FProjectileLaunchParams LaunchParams = FProjectileLaunchParams();
                FTransform SpawnTransform = FTransform();
                // TODO find an angel
                SpawnTransform.SetRotation(GetAvatarActorFromActorInfo().GetActorForwardVector().Rotation());
                SpawnTransform.SetLocation(SpawnLocation);
                LaunchParams.SpawnTransform = SpawnTransform;
                LaunchParams.RegistryId = ProjectileID;
                LaunchParams.TargetActor = HitResult.GetActor();
                // TODO Bug
                if (HasMatchingGameplayTag_AS(UNeonGameplayGlobalGameSetting::GetAbilityWeakScanOwned()))
                {
                    LaunchParams.WeaknessSocket = AbilityConfig.WeaknessSocket;
                }
                else
                {
                    AActor HitActor = HitResult.GetActor();
                    auto HitCharacter = Cast<ACharacter>(HitActor);
                    // 参考组件的世界空间 Transform
                    FTransform RefTransform = HitCharacter.Mesh.GetSocketTransform(HitResult.BoneName);

                    // 计算相对于这个组件的局部偏移
                    FVector AimLocalOffset = RefTransform.InverseTransformPosition(TargetLocation);
                    LaunchParams.WeaknessSocket = HitResult.BoneName;
                    LaunchParams.LocalAimOffset = AimLocalOffset;
                }
                LaunchProjectilesWithParams(LaunchParams, MaxProjectiles);
            }
        }

        // CommitAbility();
        
        EndAbility();
	}

    void DebugLaunch()
    {
        FVector Location = GetAvatarActorFromActorInfo().GetActorLocation() + GetAvatarActorFromActorInfo().GetActorForwardVector() * 100.f;
        FVector Direction = GetAvatarActorFromActorInfo().GetActorForwardVector();
        // 服务器射射，因为触发条件从服务器来的
        if (HasAuthority()) 
        {
            LaunchProjectiles(Location, Direction, ProjectileID, 100.f);
        }

        EndAbility();
    }
}
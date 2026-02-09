// 逐渐移动C++到AS中！
class UGameplayAbility_Range_AS : UNeonGameplayAbility_Range
{
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|Projectile")
	FDataRegistryId ProjectileID;

    // 每次可发射导弹的数量
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Projectile", meta = (ClampMin = "1"))
	protected int32 MaxProjectiles = 1;

	// 发射时锥形偏差角度的一半， 上下，设为0禁用该方向偏移
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Projectile")
	protected float PitchDeviationAngle = 0.0f;
	
	// 发射时锥形偏差角度的一半, 左右，设为0禁用该方向偏移
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Projectile")
	protected float YawDeviationAngle = 0.0f;

	// 连续发射导弹时
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Projectile")
	protected float SpawnInterval = 1.0f;

    
	// 发射俯仰角抬高度数
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Projectile")
	protected float PitchElevationAngle = 0.0f;
	
	protected FVector CurrentAimingDirection;

    FTimerHandle BatchLaunchTimer;

    // InGravity should not be negative, a helper function to fire projectile
    UFUNCTION()
    void LaunchProjectiles(FVector Location, FVector Direction, FDataRegistryId InProjectileID, float DeltaVelocity = 0.f, 
    float InGravity = -1.f, AActor TargetActor = nullptr, UNeonShootWeaponInstance InWeaponInstance = nullptr, FVector HomingLocation = FVector::ZeroVector) 
    {
        FProjectileLaunchParams LaunchParams = FProjectileLaunchParams();

        FTransform SpawnTransform = FTransform();
        SpawnTransform.SetLocation(Location);
        SpawnTransform.SetRotation(Direction.Rotation());

        LaunchParams.SpawnTransform = SpawnTransform;
        LaunchParams.LaunchVelocity = DeltaVelocity;
        LaunchParams.RegistryId = InProjectileID;

        if (InGravity >= 0.f) 
        {
            LaunchParams.LaunchGravityOverride = InGravity;
        }

        if (IsValid(TargetActor))
        {
            LaunchParams.TargetActor = TargetActor;
        }

        if (IsValid(InWeaponInstance))
        {
            LaunchParams.WeaponInstance = InWeaponInstance;
        }
        
        if (!HomingLocation.IsNearlyZero())
        {
            LaunchParams.HomingLocation = HomingLocation;
        }

        RangeFunctionLibrary::LaunchProjectiles(LaunchParams, GetAvatarActorFromActorInfo(), PitchElevationAngle, PitchDeviationAngle, YawDeviationAngle, MaxProjectiles);
    }

    // SharedParams 包含了初始发射角度, 发射位置。这里DiffParams会根据随机偏移改变
    // 
    UFUNCTION()
    TArray<ANeonProjectileBase> LaunchProjectilesBatch(const FProjectileLaunchParams& SharedParams, TArray<FProjectileLaunchDiffParams>& DiffParams)
    {
       return RangeFunctionLibrary::LaunchProjectilesBatch(GetAvatarActorFromActorInfo(), SharedParams, DiffParams, PitchElevationAngle, PitchDeviationAngle, YawDeviationAngle);
    }

    // InGravity should not be negative, a helper function to fire projectile with fire numbers
    UFUNCTION()
    void LaunchProjectilesWithParams(FProjectileLaunchParams& LaunchParams, int32 NumProjectiles = 1) 
    {
       RangeFunctionLibrary::LaunchProjectiles(LaunchParams, GetAvatarActorFromActorInfo(), PitchElevationAngle, PitchDeviationAngle, YawDeviationAngle, NumProjectiles);
    }


    UFUNCTION()
    UNeonProjectileComponent GetProjectileComponent() 
    {
        return RangeFunctionLibrary::GetProjectileComponent(GetAvatarActorFromActorInfo());
    }

    FRotator ApplyPitchElevation(const FVector& BaseDirection) const
    {
        return RangeFunctionLibrary::ApplyPitchElevation(BaseDirection, PitchElevationAngle);
    }
};
class UNeonGameplayAbility_Range_MB002 : UGameplayAbility_Range_AS
{
    /** Constraint with MB002 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config|Constraint")
	FProjectileCalculationParams CalculationParams = FProjectileCalculationParams();

    FVector TargetCachedLocation;

    FProjectileSolution CachedProjectileSolution;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config")
    FGameplayTag FireTag;
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config")
    FGameplayTag LockTag;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config")
    FGameplayTag GameplayCueTag;

    UPROPERTY(BlueprintReadWrite, Category = "Config")
    UNeonAbilityTask_TickFunction AsyncTask;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
    float RotateSpeed = 60.f;

    // AI 特殊逻辑：玩家死亡将朝原来的位置发射
    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        CachedProjectileSolution = FProjectileSolution();

        AddGameplayCue(GameplayCueTag, FGameplayEffectContextHandle());

        auto Target = NeonAI::GetTargetActor(GetAvatarActorFromActorInfo());
        if (IsValid(Target))
        {
            TargetCachedLocation = Target.GetActorLocation();
        }
        else 
        {
            Log("MB002 range ability end because target is not valid");
            EndAbility();
        }
    }

    UFUNCTION()
    void ListenToMontageEventTag(FGameplayTag EventTag)
    {
        if (EventTag == LockTag)
        {
            CacheProjectileSolution();
            if (IsValid(AsyncTask))
            {
                AsyncTask.EndTask();
            }
        }
        if (EventTag == FireTag)
        {
            LaunchCachedProjectile();
            RemoveGameplayCue(GameplayCueTag);
        }
    }

    // Spawn projectile based on the parameters given, and target actor. Then launch it with calculated velocity and 
    UFUNCTION(BlueprintAuthorityOnly)
    void CalculateAndLaunchProjectile()
    {
           
        auto Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());

        FVector StartLocation = Character.Mesh.GetSocketLocation(SpawnSocket);
            
        auto Target = NeonAI::GetTargetActor(GetAvatarActorFromActorInfo());

        FVector EndLocation;
        if (IsValid(Target)) 
        {
            EndLocation = Target.GetActorLocation();
            auto TargetCharacter = Cast<ACharacter>(Target);
            // 角色要命中脚底
            if (IsValid(TargetCharacter))
            {
                EndLocation.Z -= TargetCharacter.CapsuleComponent.GetScaledCapsuleHalfHeight();
            }
        }
        else 
        {
            EndLocation = TargetCachedLocation;
        }
    

        if (!StartLocation.IsNearlyZero() && !EndLocation.IsNearlyZero())
        {
            FProjectileSolution ProjectileSolution;
            CalculateProjectileSolution(CalculationParams, ProjectileSolution, StartLocation, EndLocation);
            if (ProjectileSolution.bIsValid)
            {
               
                LaunchProjectiles(StartLocation, ProjectileSolution.InitialVelocity, ProjectileID, ProjectileSolution.InitialVelocity.Size(), ProjectileSolution.Gravity);
            } 
        }
    }

    UFUNCTION(BlueprintAuthorityOnly)
    void LaunchCachedProjectile()
    {
        if (!CachedProjectileSolution.bIsValid)
        {
            EndAbility(); // 或者提前 return
            return;
        }

        auto Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
        FVector StartLocation = Character.Mesh.GetSocketLocation(SpawnSocket);
        
        LaunchProjectiles(
            StartLocation,
            CachedProjectileSolution.InitialVelocity,
            ProjectileID,
            CachedProjectileSolution.InitialVelocity.Size(),
            CachedProjectileSolution.Gravity
        );
    }

    // Calculate Projectile Solution
    UFUNCTION(BlueprintAuthorityOnly)
    bool CacheProjectileSolution()
    {
        auto Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());

        FVector StartLocation = Character.Mesh.GetSocketLocation(SpawnSocket);
            
        auto Target = NeonAI::GetTargetActor(GetAvatarActorFromActorInfo());

        FVector EndLocation;
        if (IsValid(Target)) 
        {
            EndLocation = Target.GetActorLocation();
            auto TargetCharacter = Cast<ACharacter>(Target);
            // 角色要命中脚底
            if (IsValid(TargetCharacter))
            {
                EndLocation.Z -= TargetCharacter.CapsuleComponent.GetScaledCapsuleHalfHeight();
            }
        }
        else 
        {
            EndLocation = TargetCachedLocation;
        }
    

        if (!StartLocation.IsNearlyZero() && !EndLocation.IsNearlyZero())
        {
            CalculateProjectileSolution(CalculationParams, CachedProjectileSolution, StartLocation, EndLocation);
        }

        return CachedProjectileSolution.bIsValid;
    }

    UFUNCTION()
    void RotateToTarget(float DeltaTime)
    {
        auto AI = Cast<ANeonAICharacter>(GetAvatarActorFromActorInfo());
        auto Target = NeonAI::GetTargetActor(AI);
        if (IsValid(Target))
        {
            FVector Direction = Target.GetActorLocation() - GetAvatarActorFromActorInfo().GetActorLocation();
            FRotator CurrentRot = AI.GetActorRotation();
            float TargetRotYaw = Direction.Rotation().Yaw;
            
            float NewYaw = FixedTurn(CurrentRot.Yaw, TargetRotYaw, DeltaTime * RotateSpeed);
            // Print("Current yaw: " + CurrentRot.Yaw + ", TargetYaw: " + TargetRotYaw + ", DeltaYaw: " + DeltaTime * RotateSpeed + ", NewYaw" + NewYaw);
            VMM_SetCharacterRotation_AS(FRotator(CurrentRot.Pitch, NewYaw, CurrentRot.Roll));
            
            // float NewYaw = Math::FInterpConstantTo(CurrentRot.Yaw, TargetRotYaw, DeltaTime, RotateSpeed);
            // Print("Yaw" + NewYaw);
            // AI.SetActorRotation(FRotator(CurrentRot.Pitch, NewYaw, CurrentRot.Roll));
            // Print("CurrentRot" + AI.GetActorRotation());
        }
    }
};
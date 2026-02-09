// 自动更新朝向，根据锁定的目标，如果没有的就不会更新朝向
class UNeonGameplayAbility_RangeConsecutive : UGameplayAbility_Range_AS
{
    /** Constraint with Titan */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config|Constraint")
	FProjectileAimClampParams ClampParams = FProjectileAimClampParams();

    // Use same timer handle?
    FTimerHandle UpdateTimerHandle;

    UPROPERTY()
    AActor TargetActor;

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        // UpdateTimerHandle = System::SetTimerByName(this, n"UpdateEffectRotation", SpawnInterval, bLooping=true);
        // Initial aim direction
        TargetActor = NeonAI::GetTargetActor(GetAvatarActorFromActorInfo());
        FVector ToTarget = GetAvatarActorFromActorInfo().GetActorForwardVector();
        if (IsValid(TargetActor))
        {
            FVector TargetLocation = TargetActor.GetActorLocation();
            FVector InstigatorLocation = GetTransformFromSocket().GetLocation();
            ToTarget = (TargetLocation - InstigatorLocation).GetSafeNormal();
        }
        
        CurrentAimingDirection = NeonAI::ClampDirection(ToTarget, GetAvatarActorFromActorInfo().GetActorForwardVector(), ClampParams);

    }


    UFUNCTION()
    void ConsecutiveLaunch()
    {
        UpdateTimerHandle = System::SetTimerByName(this, n"UpdateAimAndLaunch", SpawnInterval, bLooping=true);
    }

    UFUNCTION()
    void StopLaunch()
    {
        if (System::TimerExistsHandle(UpdateTimerHandle))
        {
            System::ClearAndInvalidateTimerHandle(UpdateTimerHandle);
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        System::ClearAndInvalidateTimerHandle(UpdateTimerHandle);
    }

    // 更新AimingDirection, 并且发射projectile
    UFUNCTION()
    void UpdateAimAndLaunch()
    {
        TargetActor = NeonAI::GetTargetActor(GetAvatarActorFromActorInfo());
        auto Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
        FVector SpawnLocation = Character.Mesh.GetSocketLocation(SpawnSocket);
        if (IsValid(TargetActor))
        {
            FVector TargetLocation = TargetActor.GetActorLocation();
            FVector InstigatorLocation = GetTransformFromSocket().GetLocation();
            FVector ForwardDirection = Character.GetActorForwardVector();
            NeonAI::CalculateAimingDirection(CurrentAimingDirection, InstigatorLocation, TargetLocation, ForwardDirection, SpawnInterval, ClampParams);
        }

        LaunchProjectiles(SpawnLocation, CurrentAimingDirection, ProjectileID);

        // TODO: 应用给特效旋转或者Actor朝向等
        
        // FVector EndLocation = InstigatorLocation + CurrentAimingDirection * 5000.f;
        // System::DrawDebugLine(InstigatorLocation, EndLocation, FLinearColor::Blue, 0.4f);
    }

    

};
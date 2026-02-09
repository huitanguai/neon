
class UGA_EmergencyDescent_AS : UNeonGameplayAbility_Slash
{
    UPROPERTY(EditDefaultsOnly,Category = "config")
    TObjectPtr<USlowDescentDataAsset_AS> ConfigDataAsset;

    ALyraCharacter Owner;
    APlayerController OwnerController;

    //初始z轴速度
    float InitSpeed;
    //已经过的时间
    float ElapsedTime;
    //初始速度
    FVector InitVelocity;
    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        //Print("ActivateAbility");
        Owner = GetLyraCharacterFromActorInfo();
        UCharacterMovementComponent CMC = Cast<UCharacterMovementComponent>(Owner.GetMovementComponent());
        if(IsValid(CMC))
        {
            CMC.SetMovementMode(EMovementMode::MOVE_Custom, uint8(ENeonCustomMovementMode::CMOVE_Skill));
        }
        FGameplayCueParameters GameplayCueParameter;
        ExecuteGameplayCueWithParams(ConfigDataAsset.Get().JetFXTag,GameplayCueParameter);
        //挂载资产，播蒙太奇
        TObjectPtr<UAnimMontage> UsedMontage = Owner.GetCurrentPlayerIsEmptyHand() ? ConfigDataAsset.Get().JetMontage.Get() : ConfigDataAsset.Get().JetMontage_Gun.Get();
        if(UsedMontage.Get() != nullptr)
        {
            UNeonAbilityTask_PlayMontageAndWaitWithNotify ActivateMontageTask = CreatePlayMontageAndWaitWithNotify_AS(
                this,
                n"none",
                UsedMontage.Get()
                );
            ActivateMontageTask.OnInterrupted.AddUFunction(this,n"CancelMontage");
            ActivateMontageTask.ReadyForActivation();
        }
        InitSpeed = CMC.Velocity.Z;
        ElapsedTime = 0.f;
    }

    UFUNCTION()
    void CancelMontage(FName Info)
    {
        EndAbility();
    }

    UFUNCTION(BlueprintOverride)
    void OnTick(float DeltaTime)
    {
        ElapsedTime += DeltaTime;
        Owner = Cast<ALyraCharacter>(GetOwningActorFromActorInfo());
        if (Owner == nullptr)
        {
            EndAbility();
            return;
        }
        UCharacterMovementComponent CMC = Cast<UCharacterMovementComponent>(Owner.GetMovementComponent());
        if (CMC == nullptr)
        {
            EndAbility();
            return;
        }
        //插水平速度
        if(ConfigDataAsset.Get().bIsApplyHorizontalLerp)
        {
            InitVelocity = CMC.Velocity;
            FVector NewVelocity = Math::VInterpTo(
                InitVelocity,
                FVector::ZeroVector,
                DeltaTime,
                5.f
            );
            CMC.Velocity.X = NewVelocity.X;
            CMC.Velocity.Y = NewVelocity.Y;
        }
        //插垂直速度
        if(ElapsedTime <= ConfigDataAsset.Get().EmergencyDescentDuration)
        {
            CMC.Velocity.Z = InitSpeed * (1.f - (ElapsedTime / ConfigDataAsset.Get().EmergencyDescentDuration));
        }
        else
        {
            CMC.Velocity.Z = 0.f;
        }
        if ( Owner.GetMovementComponent().Velocity.Z >= ConfigDataAsset.Get().CancelEmergencyDescentLerpSpeed)
        {
            EndAbility();
        }

        //Print(f"{Owner.GetMovementComponent().Velocity.Z}");
    }
    
    

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        //Print("OnEndAbility");
        //挂载资产，播蒙太奇
        // TObjectPtr<UAnimMontage> UsedMontage = Owner.GetCurrentPlayerIsEmptyHand() ? ConfigDataAsset.Get().LandMontage.Get() : ConfigDataAsset.Get().LandMontage_Gun.Get();
        // if(UsedMontage.Get() != nullptr)
        // {
        //     UNeonAbilityTask_PlayMontageAndWaitWithNotify ActivateMontageTask = CreatePlayMontageAndWaitWithNotify_AS(
        //         this,
        //         n"none",
        //         UsedMontage.Get(),
        //         1.f,
        //         NAME_None,
        //         false
        //         );
        //     ActivateMontageTask.ReadyForActivation();
        // }

        ALyraCharacter Character = GetLyraCharacterFromActorInfo();
        if(Character != nullptr)
        {
            UCharacterMovementComponent CMC = Cast<UCharacterMovementComponent>(Character.GetMovementComponent());
            if(IsValid(CMC))
            {
                CMC.SetMovementMode(EMovementMode::MOVE_Falling);
            }
            FGameplayCueParameters GameplayCueParameter;
            ExecuteGameplayCueWithParams(ConfigDataAsset.Get().FogFXTag,GameplayCueParameter);
        } 
        if(ConfigDataAsset.Get().EmergencyDescentSound.Get() != nullptr)
        {
            AkGameplay::PostEventAtLocation(ConfigDataAsset.Get().EmergencyDescentSound.Get(), GetLyraCharacterFromActorInfo().GetActorLocation(), FRotator::ZeroRotator);
        }
    }
    
    

};
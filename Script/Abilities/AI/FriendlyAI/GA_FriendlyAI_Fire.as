UCLASS(Meta = (DisplayName = "队伍AI开火"))
class UGA_FriendlyAI_Fire_AS : UNeonAIAbilityBase
{   
    // 锁定目标位置插槽
    UPROPERTY(Category = "Config")
    FName TargetSocketName = n"Socket_CenterPoint";

    // default bChooseMontagePreActivation = false;
    // default bAutoPlayMontageWhenAbilityActivated  = false;
    // default bEndAbilityOnMontageFinishedNormally = false;
    // default bEndAbilityOnMontageFinishedAbnormally = false;
    // default bEndAbilityOnMontageFinishedBlendOut = false;

    UPROPERTY(NotVisible)
    TObjectPtr<UNeonAIHatredComponent> AIHatredComponent;

    UPROPERTY(NotVisible)
    TObjectPtr<UNeonAIWeaponStateComponent> AIWeaponStateComponent;

    UPROPERTY(NotVisible)
    TObjectPtr<UNeonAIFiringManagementComponent> FiringManagementComponent;

    // 判断开火逻辑是否已经结束
    bool bFireEnded = false;
    // 在等待下一轮开火中
    bool bAwaitingNextRoundOfFire = false;
    // 记录开火次数
    int32 FireCount = 0;
    // 当前使用的开火配置
    FNeonAIFiringConfig CurrentFiringConfig;

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        AIHatredComponent = GetControllerFromActorInfo().GetComponentByClass(UNeonAIHatredComponent);

        if (!IsValid(AIHatredComponent.Get()))
        {
            Warning(f"UGA_FriendlyAI_Fire_AS::ActivateAbility AIHatredComponent == nullptr invalid.");
            CancelAbility();
            return;
        }

        AIWeaponStateComponent = GetOwningActorFromActorInfo().GetComponentByClass(UNeonAIWeaponStateComponent);

        if (!IsValid(AIWeaponStateComponent.Get()))
        {
            Warning(f"UGA_FriendlyAI_Fire_AS::ActivateAbility AIWeaponStateComponent == nullptr invalid.");
            CancelAbility();
            return;
        }

        FiringManagementComponent = GetOwningActorFromActorInfo().GetComponentByClass(UNeonAIFiringManagementComponent);

        if (!IsValid(FiringManagementComponent.Get()))
        {
            Warning(f"UGA_FriendlyAI_Fire_AS::ActivateAbility FiringManagementComponent == nullptr invalid.");
            CancelAbility();
            return;
        }

        // 初始化
        bFireEnded = false;
        FireCount = 0;
        bAwaitingNextRoundOfFire = false;
        CurrentFiringConfig = FiringManagementComponent.Get().GetCurrentFiringConfig();

        FiringManagementComponent.Get().OnAIFiringStop.AddUFunction(this, n"OnAIFiringStop");
        Fire();
    }

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        MontageStop();
    }

    UFUNCTION()
    void OnAIFiringStop(ENeonAIFiringStopType StopType)
    {
        // 如果是等待这一轮循环结束停止开火，并且是在等待触发开火期间，结束本次开火
        if (StopType == ENeonAIFiringStopType::WaitLoop && bAwaitingNextRoundOfFire)
        {
            EndAbility();
        }
    }

    UFUNCTION()
    void Fire()
    {
        UNeonShootWeaponInstance WeaponInstance = Cast<UNeonShootWeaponInstance>(AIWeaponStateComponent.Get().GetActiveEquipItemInstance());

        if (!IsValid(WeaponInstance))
        {
            Warning(f"UGA_FriendlyAI_Fire_AS::Fire WeaponInstance == nullptr invalid.");
            CancelAbility();
            return;
        }

        FNeonAIResultTargetInfo ResultTargetInfo = AIHatredComponent.Get().GetHighestHatredScoreTarget();

        FVector TargetLocation = ResultTargetInfo.TargetLocation;
        if (IsValid(ResultTargetInfo.TargetActor))
        {
            // 获取锁定目标插槽上的位置
            ACharacter TargetCharacter = Cast<ACharacter>(ResultTargetInfo.TargetActor);
            if (IsValid(TargetCharacter) && TargetCharacter.Mesh.DoesSocketExist(TargetSocketName))
            {
                TargetLocation = TargetCharacter.Mesh.GetSocketLocation(TargetSocketName);
            }
        }

        // 处理非强制开火逻辑
        if (!CurrentFiringConfig.bForceFire)
        {
            bool bValidFiring = true;

            if (IsValid(ResultTargetInfo.TargetActor))
            {
                FHitResult HitResult;
                FVector Start = GetOwningActorFromActorInfo().GetActorLocation();
                FVector End = TargetLocation;

                TArray<EObjectTypeQuery> ObjectTypes;
                ObjectTypes.Add(EObjectTypeQuery::Pawn);
                ObjectTypes.Add(EObjectTypeQuery::WorldStatic);
                
                System::LineTraceSingleForObjects(
                    Start, 
                    End, 
                    ObjectTypes, 
                    false, 
                    TArray<AActor>(), 
                    EDrawDebugTrace::None, 
                    HitResult, 
                    true, 
                    FLinearColor::Green, 
                    FLinearColor::Red, 
                    5.f);

                // 如果射线检测的目标和锁定的目标不一致，不处理开火逻辑
                if (IsValid(HitResult.GetActor()))
                {
                    if (HitResult.GetActor() != ResultTargetInfo.TargetActor)
                    {
                        bValidFiring = false;
                    }
                }
            }
            else
            {
                bValidFiring = false;
            }

            // 处理无效开火逻辑
            if (!bValidFiring)
            {   
                // 如果是循环开枪并且出现无效目标情况，会在一轮开枪在次检测有效目标！
                if (CurrentFiringConfig.bEnableCycling)
                {
                    // 开启下一轮的循环开火逻辑
                    if (CurrentFiringConfig.FiringCycleInterval > 0.f)
                    {
                        System::SetTimerByName(this, n"Fire", CurrentFiringConfig.FiringCycleInterval, false);
                    }
                    else
                    {
                        Warning(f"UGA_FriendlyAI_Fire_AS::Fire CurrentFiringConfig.FiringCycleInterval Configuration error. FiringCycleInterval <= 0.f");
                    }
                }
                else
                {
                    // 非循环开枪，没有寻找的有效目标结束本次开火逻辑！
                    CancelAbility();
                }
                return;
            }
        }

        // if (IsValid(CurrentFiringConfig.FireMontage))
        // {
        //     PlayAbilityMontage(CurrentFiringConfig.FireMontage);                
        // }
        // else
        // {
        //     Warning(f"UGA_FriendlyAI_Fire_AS::Fire No firing montage configured.");
        // }
 
        FireCount++;
        FNeonAIShootTargetInfo TargetInfo;

        if (IsValid(ResultTargetInfo.TargetActor))
        {
            TargetInfo.ShootTarget = ResultTargetInfo.TargetActor;
            TargetInfo.ShootTargetLocation = TargetLocation;
        }
        else
        {
            // 如果没有寻找到目标向前开枪
            TargetInfo.ShootTargetLocation = (GetOwningActorFromActorInfo().GetActorLocation() + GetOwningActorFromActorInfo().GetActorForwardVector() * 3000.f);
        }

        WeaponInstance.ShootBulletOnce(TargetInfo);

        // 完成一次循环开火
        if (FireCount >= CurrentFiringConfig.NumberOfShots)
        {
            FireCount = 0;
            if (CurrentFiringConfig.bEnableCycling && !(FiringManagementComponent.Get().GetCurrentFiringStopType() == ENeonAIFiringStopType::WaitLoop))
            {
                // 开启下一轮的循环开火逻辑
                if (CurrentFiringConfig.FiringCycleInterval > 0.f)
                {
                    bAwaitingNextRoundOfFire = true;
                    System::SetTimerByName(this, n"OnNextRoundOfFire", CurrentFiringConfig.FiringCycleInterval, false);
                }
                else
                {
                    Warning(f"UGA_FriendlyAI_Fire_AS::Fire CurrentFiringConfig.FiringCycleInterval Configuration error. FiringCycleInterval <= 0.f");
                }
            }
            else
            {
                // 开火逻辑完成
                bFireEnded = true;
                EndAbility();
                return;
            }
        }
        else
        {
            // 设置下一次开火的时间
            if (CurrentFiringConfig.FiringInterval > 0.f)
            {
                System::SetTimerByName(this, n"Fire", CurrentFiringConfig.FiringInterval, false);
            }
            else
            {
                Warning(f"UGA_FriendlyAI_Fire_AS::Fire CurrentFiringConfig.FiringInterval Configuration error. FiringInterval <= 0.f");
            }
        }
    }

    // 处理下一轮开火逻辑
    UFUNCTION()
    void OnNextRoundOfFire()
    {
        bAwaitingNextRoundOfFire = false;
        Fire();
    }

    // UFUNCTION(BlueprintOverride)
    // void OnAnimMontageFinishedNormally()
    // {
    //     if (bFireEnded)
    //     {
    //         EndAbility();
    //     }
    // }
}
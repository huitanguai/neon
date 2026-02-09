
UCLASS(meta = (DisplayName = "MB008激光射击"))
class UScriptGameplayAbility_LaserShoot_AS : UNeonAIAbilityMontageBase
{
    // 禁用移动阻塞检测, 释放激光过程中可能需要移动
    default bDisableMoveBlockDetection = true;

    UPROPERTY(BlueprintReadWrite,Category = "Config", DisplayName = "水平偏转角度限制（半边角）")
    float HeadMaxHorizontalOffsetAngle = .0f;

    UPROPERTY(BlueprintReadWrite,Category = "Config", DisplayName = "垂直偏转角度限制（半边角）")
    float HeadMaxVerticalOffsetAngle = .0f;

    UPROPERTY(BlueprintReadWrite,Category = "Config", DisplayName = "头部偏转速度")
    float HeadOffsetSpeed = .0f;

    UPROPERTY(BlueprintReadWrite,Category = "Config", DisplayName = "偏转的骨骼点, 特效挂点")
    FName OffsetSocketName;

    UPROPERTY(BlueprintReadWrite,Category = "Config", DisplayName = "远程技能资源")
    TSubclassOf<AScriptNeonAISkill_LaserShoot_AS> RangeSkill;

    UPROPERTY(BlueprintReadWrite,Category = "Config", DisplayName = "收到开始蓄力Tag")
    FGameplayTagContainer StartChargeEventTag;

    UPROPERTY(BlueprintReadWrite,Category = "Config", DisplayName = "收到结束蓄力Tag")
    FGameplayTagContainer EndChargeEventTag;

    UPROPERTY(BlueprintReadWrite,Category = "Config", DisplayName = "收到发射激光Tag")
    FGameplayTagContainer StartLaserEventTag;

    UPROPERTY(BlueprintReadWrite,Category = "Config", DisplayName = "激光射线检查目标碰撞类型")
    ETraceTypeQuery TraceType;

    UPROPERTY(BlueprintReadWrite, Category="Config", DisplayName = "蓄力完毕时刻 当前头部打射线的Draw类型")
    EDrawDebugTrace DebugTrace;

    UPROPERTY()
    ANeonAICharacter Owner = nullptr;

    //远程技能的实体
    UPROPERTY()
    AScriptNeonAISkill_LaserShoot_AS RangeSkillEntity;

    //蓄力时头朝向
    FRotator StartChargeRotation;

    //当前骨骼的朝向
    FRotator CurHeadRotation;

    //蓄力结束Timer
    FTimerHandle ChargeEndTimerHandle;

    //当前的蒙太奇Section
    FName CurSectionName;

    FVector CachePoint;

    UScriptGameplayAbility_LaserShoot_AS()
    {
       
    }
    

    UFUNCTION(BlueprintOverride)
    void OnReceivedGameplayEvent(FGameplayTag EventTag, FGameplayEventData EventData)
    {
        if (StartChargeEventTag.HasTag(EventTag))
        {
            //开始蓄力
            StartChargeRotation = Owner.Mesh.GetSocketRotation(OffsetSocketName);
            CurHeadRotation = StartChargeRotation;

            StartTick();
        }

        if (EndChargeEventTag.HasTag(EventTag))
        {
            //结束蓄力

            //以当前CurHeadRotation方向 命中一个点
            FVector CurLocation = Owner.Mesh.GetSocketLocation(OffsetSocketName);
            FVector EndLocation = CurLocation + CurHeadRotation.Vector() * 20000;
            TArray<AActor> IgnoreTargets;
            FHitResult HitResult;
            IgnoreTargets.Add(Owner);
            bool bIsHit = System::LineTraceSingle(CurLocation, EndLocation, TraceType, false, IgnoreTargets, DebugTrace, HitResult, true);
            if (bIsHit)
            {
                CachePoint = HitResult.ImpactPoint;
            }
            else
            {
                CachePoint = EndLocation;
            }
        }
        if (StartLaserEventTag.HasTag(EventTag))
        {
            //进入喷射阶段
            EndTick();
            AAIController AiController = Cast<AAIController>(Owner.GetController());
            if (IsValid(AiController))
            {
                NeonAI::NeonClearFocus(AiController);
            }
            if (CachePoint.IsZero())
            {
                return;
            }
            RangeSkillEntity = SpawnActor(RangeSkill, FVector(), FRotator());

            if (!IsValid(RangeSkillEntity))
            {
                return;
            }
            RangeSkillEntity.AttachToComponent(Owner.Mesh, OffsetSocketName, EAttachmentRule::SnapToTarget);
            RangeSkillEntity.InitData(Owner, GetTargetActor(), CachePoint);
        }
    }

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        AActor AbilityActor = GetAvatarActorFromActorInfo();
        if (!IsValid(AbilityActor))
        {
            return;
        }

        ANeonAICharacter AbilityCharacter = Cast<ANeonAICharacter>(AbilityActor);

        if (!IsValid(AbilityCharacter))
        {
            return;
        }
        Owner = AbilityCharacter;
        EnableServerCharacterMeshRefreshBones();
        CachePoint = FVector::ZeroVector;
        AAIController AiController = Cast<AAIController>(Owner.GetController());
        NeonAI::NeonClearFocus(AiController);
    }

    UFUNCTION(BlueprintOverride)
    void OnTick(float DeltaTime)
    {
        if (!IsValid(Owner))
        {
            return;
        }
       
        if (!IsValid(GetTargetActor()))
        {
            return;
        }
        //蓄力阶段,按照配置速度 及最大转角 持续向目标偏移

        FVector LocakLocation = CachePoint;
        if (LocakLocation.IsZero())
        {
           LocakLocation = Neon::GetTargetFootLocation(GetTargetActor());
        }

        FVector CurLocation = Owner.Mesh.GetSocketLocation(OffsetSocketName);
        FVector DirVector = LocakLocation - CurLocation;
        FRotator TargetRotation = DirVector.ToOrientationRotator();

        FRotator NewRotator = Math::RInterpConstantTo(CurHeadRotation, TargetRotation, DeltaTime, HeadOffsetSpeed);

        //检测垂直 方向夹角范围
        NewRotator.Pitch = Math::ClampAngle(NewRotator.Pitch, StartChargeRotation.Pitch - HeadMaxVerticalOffsetAngle, StartChargeRotation.Pitch + HeadMaxVerticalOffsetAngle);
        
        //检测水平 方向夹角范围
        NewRotator.Yaw = Math::ClampAngle(NewRotator.Yaw, StartChargeRotation.Yaw - HeadMaxHorizontalOffsetAngle, StartChargeRotation.Yaw + HeadMaxHorizontalOffsetAngle);
        //设置头部Focus朝向
        AAIController AiController = Cast<AAIController>(Owner.GetController());
        if (IsValid(AiController))
        {
            FVector NewFocusPoint = CurLocation + NewRotator.Vector() * 10000;
            NeonAI::NeonSetFocalPoint(AiController, NewFocusPoint);
            CurHeadRotation = NewRotator;
        }
    }


    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        EndTick();
        DisableServerCharacterMeshRefreshBones();

        System::ClearAndInvalidateTimerHandle(ChargeEndTimerHandle);

        AAIController AiController = Cast<AAIController>(Owner.GetController());
        if (IsValid(AiController))
        {
            NeonAI::NeonClearFocus(AiController, ENeonAIFocusPriority::Gameplay);
        }
    }

};
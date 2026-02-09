UCLASS(Meta = (DisplayName = "Player Looking at Monster (玩家注视怪物)"))
class UAICE_PlayerLookingAtMonster_AS : UNeonAIConditionEventBase
{
    // 条件达成需要注视值
    UPROPERTY(Category = "Config")
    float RequiresGazeValue = 500.f;

    // 被注视时每秒增加的注视值
    UPROPERTY(Category = "Config")
    float IncreaseGazeValue = 15.f;

    // 没有玩家注视时每秒衰减的注视值
    UPROPERTY(Category = "Config")
    float DecreaseGazeValue = 20.f;

    // 注视值的距离映射比例
    UPROPERTY(Category = "Config")
    FRuntimeFloatCurve DistanceMappingRatioOfGazeValue;

    // 注视值的角度映射比例 [0-180] 度
    UPROPERTY(Category = "Config")
    FRuntimeFloatCurve AngleMappingRatioOfGazeValue;

#if EDITORONLY_DATA
    // 启用调试模式，可查看注视值
    UPROPERTY(Category = "Config")
    bool bEnableDebug = false;
#endif

    default bEnableTick = true;
    default TickRate = 0.2f;
    default DistanceMappingRatioOfGazeValue.AddDefaultKey(0.f, 5.f);
    default DistanceMappingRatioOfGazeValue.AddDefaultKey(5000.f, 0.f);
    default AngleMappingRatioOfGazeValue.AddDefaultKey(0.f, 2.f);
    default AngleMappingRatioOfGazeValue.AddDefaultKey(45.f, 0);

    UPROPERTY(NotVisible)
    TObjectPtr<UNeonAIHatredComponent> AIHatredComponent;

    // 当前注视值
    float CurrentGazeValue = 0.f;

    UFUNCTION(BlueprintOverride)
    void OnInitialize(AActor InOwner)
    {
        ACharacter OwnerCharacter = Cast<ACharacter>(InOwner);
        
        if (!IsValid(OwnerCharacter))
        {
            Warning(f"UAICE_CumulativeDamageRequirement_AS::OnInitialize OwnerName: {InOwner.GetActorNameOrLabel()} OwnerCharacter == nullptr ");
            return;
        }

        if (!IsValid(OwnerCharacter.GetController()))
        {
            Warning(f"UAICE_CumulativeDamageRequirement_AS::OnInitialize OwnerName: {InOwner.GetActorNameOrLabel()} OwnerCharacter.GetController() == nullptr ");
            return;
        }

        AIHatredComponent = OwnerCharacter.GetController().GetComponentByClass(UNeonAIHatredComponent);

        if (!IsValid(AIHatredComponent.Get()))
        {
            Warning(f"UAICE_CumulativeDamageRequirement_AS::OnInitialize OwnerName: {InOwner.GetActorNameOrLabel()} OwnerCharacter.GetController() == nullptr ");
            return;
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnTick(float DeltaTime)
    {
        if (!IsValid(AIHatredComponent.Get()))
        {
            return;
        }

        FVector OwnerActorLocation = OwnerActor.GetActorLocation();
        ACharacter TargetCharacter = Cast<ACharacter>(AIHatredComponent.Get().GetHighestHatredScoreTarget().TargetActor);

        float OutAngle = -1.f;
        float Distance = 0.f;
        float DistanceRate = 0.f;
        float AngleRate = 0.f;

        bool bInViewCone = false;
        if (IsValid(TargetCharacter))
        {            
            // 角色被玩家注视了
            if (IsPointInViewCone(TargetCharacter.PlayerState.GetPlayerController(), OwnerActorLocation, OutAngle))
            {
                // 错误角度
                if (OutAngle < 0.f)
                {
                    return;
                }

                Distance = (TargetCharacter.GetActorLocation() - OwnerActorLocation).Size();
                DistanceRate = DistanceMappingRatioOfGazeValue.GetFloatValue(Distance);
                AngleRate = AngleMappingRatioOfGazeValue.GetFloatValue(OutAngle);

                CurrentGazeValue += IncreaseGazeValue * DeltaTime * (DistanceRate + AngleRate);
                bInViewCone = true;
            }
        }

        if (!bInViewCone)
        {
            // 衰减注视值
            CurrentGazeValue -= DecreaseGazeValue * DeltaTime;
            CurrentGazeValue = Math::Max(CurrentGazeValue, 0.f);
        }

        if (CurrentGazeValue >= RequiresGazeValue)
        {
            CurrentGazeValue = 0.f;
            TryHandleEventSucceed();
        }

#if EDITOR
#if EDITORONLY_DATA
    if (bEnableDebug)
    {
        PrintToScreen(f"需要注视值：{RequiresGazeValue} \n当前注视值: {CurrentGazeValue} \n目标距离: {Distance} \n距离注视值倍率: {DistanceRate} \n角度: {OutAngle} \n角度注视值倍率: {AngleRate} \n总共注视值倍率: {DistanceRate + AngleRate}", DeltaTime);
    }
#endif
#endif
    }


    // 判断 WorldPoint 是否在某玩家视野内（无视遮挡）
    bool IsPointInViewCone(APlayerController PC, FVector WorldPoint, float& OutAngle)
    {
        OutAngle = -1.f;
        if (!IsValid(PC))
        {
            return false;
        } 

        APawn Pawn = PC.GetControlledPawn();

        if (!IsValid(Pawn))
        {
            return false;
        }
            
        float MaxDist = 10000.f;
        float HalfFOVDeg = PC.PlayerCameraManager.GetFOVAngle() / 2.f;

        FVector EyeLoc;
        FRotator EyeRot;
        Pawn.GetActorEyesViewPoint(EyeLoc, EyeRot);     // DS 上可用（取 Pawn 眼睛点/控制旋转）

        const FVector ToPoint = WorldPoint - EyeLoc;
        const float DistSq = ToPoint.SizeSquared();

        if (DistSq > Math::Square(MaxDist)) 
        {
            return false;
        }

        const FVector Dir = ToPoint.GetSafeNormal();
        const float CosAngle = EyeRot.Vector().DotProduct(Dir);
        const float CosHalfFOV = Math::Cos(Math::DegreesToRadians(HalfFOVDeg));

        // 返回角度值
        OutAngle = Math::RadiansToDegrees(Math::Acos(CosAngle));

        if (CosAngle >= CosHalfFOV)
        {
            FHitResult OutHit;
            FVector Start = EyeLoc;
            FVector End = WorldPoint;

            TArray<AActor> IgnoredActors;
            IgnoredActors.Add(Pawn);
            IgnoredActors.Add(OwnerActor);

            // 检测有没有视野阻挡
            System::LineTraceSingle(
                Start,
                End,
                ETraceTypeQuery::Visibility,
                false,
                IgnoredActors, 
                EDrawDebugTrace::None, 
                OutHit, 
                true, 
                FLinearColor(1.00, 0.00, 0.00, 0.83), 
                FLinearColor(0.28, 1.00, 0.00), 
                1.f);

            if (OutHit.GetbBlockingHit())
            {
                return false;
            }

            return true;
        }

        return false;
    }
}
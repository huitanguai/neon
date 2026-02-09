UENUM()
enum EArcMoveToType
{
    // Z字形方式计算移动
    ZMoveTo,
    // 曲线方式计算移动
    CurveMoveTo
}

// 模拟Vector曲线功能的Struct
struct FVectorCurveStruct
{
    FRuntimeFloatCurve FloatCurveX;
    FRuntimeFloatCurve FloatCurveY;
    FRuntimeFloatCurve FloatCurveZ;

    void Rest()
    {
        FRuntimeFloatCurve Default;
        FloatCurveX = Default;
        FloatCurveY = Default;
        FloatCurveZ = Default;
    }

    float AddArrayValue(const TArray<FVector>&in Values)
    {
        if (Values.IsEmpty())
        {
            return 0.f;
        }

        Rest();

        float Length = 0.f;
        FVector LastPoint = Values[0];

        for (int i = 0; i < Values.Num(); i++)
        {
            FVector CurPoint = Values[i];
            Length += (LastPoint - CurPoint).Size();

            AddValue(Length, CurPoint);
            LastPoint = CurPoint;
        }

        return Length;
    }

    void AddValue(float Tiem, FVector InValue)
    {
        FloatCurveX.AddDefaultKey(Tiem, InValue.X);
        FloatCurveY.AddDefaultKey(Tiem, InValue.Y);
        FloatCurveZ.AddDefaultKey(Tiem, InValue.Z);
    }

    FVector GetValue(float Time)
    {
        FVector OutValue;
        OutValue.X = FloatCurveX.GetFloatValue(Time);
        OutValue.Y = FloatCurveY.GetFloatValue(Time);
        OutValue.Z = FloatCurveZ.GetFloatValue(Time);
        return OutValue;
    }
}

UCLASS(meta = (DisplayName = "Arc Move To", Category = "NeonAI"))
class UNeonAIBTTask_ArcMoveTo : UNeonBTTask_BlueprintBase
{
    UNeonAIBTTask_ArcMoveTo()
    {
        FRuntimeFloatCurve FloatCurve1;
        FRuntimeFloatCurve FloatCurve2;

        FloatCurve1.AddDefaultKey(0.f, 0.f);
        FloatCurve1.AddDefaultKey(0.2f, 0.25);
        FloatCurve1.AddDefaultKey(0.8f, -0.6f);
        FloatCurve1.AddDefaultKey(1.f, 0.f);

        
        FloatCurve2.AddDefaultKey(0.f, 0.f);
        FloatCurve2.AddDefaultKey(0.1f, -0.125);
        FloatCurve2.AddDefaultKey(0.3f, 0.1f);
        FloatCurve2.AddDefaultKey(0.7, -0.425f);
        FloatCurve2.AddDefaultKey(1.f, 0.f);

        MoveCurveArray.Add(FloatCurve1);
        MoveCurveArray.Add(FloatCurve2);
    }

    // 移动方式
    UPROPERTY(Category = "Config")
    EArcMoveToType Type;

    // 移动到目标多少范围内算达成移动到目标
    UPROPERTY(Category = "Config")
	float AcceptableRadius = 150.f;
    
    // 与目标的距离在LinearMoveDistance内直接移动到目标
    UPROPERTY(Category = "Config")
    float LinearMoveDistance = 700.f;

    // 最后选点如果距离里目标比较近直接移动到目标，判断目标近距离为MergeDistanceOfLastPoint的值
    UPROPERTY(Category = "Config")
    float MergeDistanceOfLastPoint = 500.f;

    // 预备计算下个点位位置的距离，为了处理MveoTo速度降速问题
    UPROPERTY(Category = "Config")
    float PrepareDistanceToNextPoint = 250.f;

    // 限制左右两侧弧线的移动距离范围
    UPROPERTY(Meta = (EditCondition = "Type == EArcMoveToType::ZMoveTo"), Category = "Config")
    FVector2D LimitArcDistance = FVector2D(400.f, 700.f);

    // 目标前进方向选点距离范围
    UPROPERTY(Meta = (EditCondition = "Type == EArcMoveToType::ZMoveTo"), Category = "Config")
    FVector2D PointDistanceRangeOfTargetDirection = FVector2D(1000.f, 1500.f);

    // 用细分曲线移动路径的点位数量，点位越多性能销毁越高但路径越精细
    UPROPERTY(Meta = (EditCondition = "Type == EArcMoveToType::CurveMoveTo"), Category = "Config")
    int32 CurvePathPoints = 20;

    // 曲线移动的最小速度计算移动位置，如果角色的移动速度小于该速度则使用该最小速度
    UPROPERTY(Meta = (EditCondition = "Type == EArcMoveToType::CurveMoveTo"), Category = "Config")
    float CalPointMinSpeedOfCurveMove = 300.f;

    // 曲线路径的值缩放范围，对应左右两侧的位置偏移
    UPROPERTY(Meta = (EditCondition = "Type == EArcMoveToType::CurveMoveTo"), Category = "Config")
    FVector2D OffsetDistanceRangeOfCurveMove = FVector2D(1000.f, 1500.f);

    // 曲线移动的距离矫正值，用于修正移动路径
    UPROPERTY(Meta = (EditCondition = "Type == EArcMoveToType::CurveMoveTo"), Category = "Config")
    float DistanceCorrectionOfCurveMove = 2000.f;
 
    // 更新曲线移动路径的更新频率
    UPROPERTY(Meta = (EditCondition = "Type == EArcMoveToType::CurveMoveTo"), Category = "Config")
    float UpdatePathRateOfCurveMove = 0.25f;

    // 标记目标触发移动的移动距离，用于更新移动路径
    UPROPERTY(Meta = (EditCondition = "Type == EArcMoveToType::CurveMoveTo"), Category = "Config")
    float MarkMovingDistanceOfTarget = 100.f;

    // 计算曲线移动的曲线配置，会在曲线数组随机选择一个曲线
    UPROPERTY(Meta = (EditCondition = "Type == EArcMoveToType::CurveMoveTo"), Category = "Config")
    TArray<FRuntimeFloatCurve> MoveCurveArray;

    // 如果要移动路径点没有导航尝试在该范围内寻找移动点
    UPROPERTY(Category = "Config")
    FVector SearchPointQueryExtent = FVector(500.f, 500.f, 150.f);

    // 移动目标
    UPROPERTY(Category = "Config")
	FBlackboardKeySelector TargetBlackboard;

#if EDITORONLY_DATA
    // 启用调试功能
    UPROPERTY(Category = "Config")
    bool bEnableDebug = false;
    // 调试信息持续多久
    UPROPERTY(Category = "Config")
    float DebugDuration = 20.f;
#endif 

    UPROPERTY(NotVisible)
    TObjectPtr<AActor> TargetActor;

    UPROPERTY(NotVisible)
    TObjectPtr<ACharacter> SaveControlledCharacter;
    UPROPERTY(NotVisible)
    TObjectPtr<AAIController> SaveOwnerController;

    // 最后的移动点
    bool bFinalMovePoint = false;
    // 用选点方向是右方向吗
    bool bUseRightDirection = false;
    // 当前移动目标点
    FVector CurrentMoveToPoint = FVector::ZeroVector;

    // 上一次角色移动位置
    FVector LastCharacterLocation;
    // 上一次目标移动位置
    FVector LastTargeLocation;
    // 标记目标是否触发移动
    bool bMarkMovingOfTarget = false;
    // 目标累计移动距离
    float TargetAccumMovingDistance = 0.f;
    // 累计移动距离
    float CurrentAccumMovingDistance = 0.f;
    // 曲线移动的最大移动距离长度
    float MaxLengthOfCurveMoveTo = 0.f;
    // 记录移动点组件
    TArray<FVector> MoveToPointArray;
    // 移动到目标的Vector曲线
    FVectorCurveStruct MoveToVectorCurve;
    // 本次使用的移动曲线
    FRuntimeFloatCurve UseMoveCurve;
    // 更新曲线移动路径的定时器句柄
    FTimerHandle UpdateCurveMovePath_TimerHandle;

    UFUNCTION(BlueprintOverride)
    void ExecuteAI(AAIController OwnerController, APawn ControlledPawn)
    {
        SaveControlledCharacter = Cast<ACharacter>(ControlledPawn);
        SaveOwnerController = OwnerController;
        UBlackboardComponent BBcomponent = AIHelper::GetBlackboard(ControlledPawn);

        if (!IsValid(SaveControlledCharacter.Get()))
        {
            Warning(f"UNeonAIBTTask_ArcMoveTo::ExecuteAI {ControlledPawn.GetActorNameOrLabel()} SaveControlledCharacter == nullptr");
            FinishExecute(false);
            return;
        }

        if (!IsValid(BBcomponent))
        {
            Warning(f"UNeonAIBTTask_ArcMoveTo::ExecuteAI {ControlledPawn.GetActorNameOrLabel()} BBcomponent == nullptr");
            FinishExecute(false);
            return;
        }

        TargetActor = Cast<AActor>(BBcomponent.GetValueAsObject(TargetBlackboard.SelectedKeyName));

        if (!IsValid(TargetActor.Get()))
        {
            Warning(f"UNeonAIBTTask_ArcMoveTo::ExecuteAI {ControlledPawn.GetActorNameOrLabel()} TargetActor == nullptr");
            FinishExecute(false);
            return;
        }

        float TargetDistance = (TargetActor.Get().GetActorLocation() - SaveControlledCharacter.Get().GetActorLocation()).Size();

        // 直接移动目标
        if (TargetDistance <= LinearMoveDistance)
        {
            MoveToTarget();
            return;
        }
        
        if (Type == EArcMoveToType::ZMoveTo)
        {
            bUseRightDirection = Math::RandBool();
            MoveToPoint();
        }
        else if (Type == EArcMoveToType::CurveMoveTo)
        {
            if (MoveCurveArray.IsEmpty())
            {
                Warning(f"UNeonAIBTTask_ArcMoveTo::UpdateUseMoveCurve {SaveControlledCharacter.Get().GetActorNameOrLabel()} MoveCurveArray.IsEmpty() Missing configuration!");
                FinishExecute(false);
                return;
            }

            int32 Index = Math::RandRange(0, MoveCurveArray.Num() - 1); 
            UseMoveCurve = MoveCurveArray[Index];

            bMarkMovingOfTarget = true;
            LastTargeLocation = TargetActor.Get().GetActorLocation();
            LastCharacterLocation = SaveControlledCharacter.Get().GetActorLocation();

            UpdateCurveMovePath();
            UpdateCurveMovePath_TimerHandle = System::SetTimerByName(this, n"UpdateCurveMovePath", UpdatePathRateOfCurveMove, true);
        }
    }

    // TODO 待优化移动性能
    UFUNCTION(BlueprintOverride)
    void TickAI(AAIController OwnerController, APawn ControlledPawn, float DeltaSeconds)
    {
        if (!IsValid(TargetActor.Get()))
        {
            Warning(f"UNeonAIBTTask_ArcMoveTo::ExecuteAI {SaveOwnerController.Get().GetActorNameOrLabel()} TargetActor == nullptr");
            FinishExecute(false);
            return;
        }

        if (bFinalMovePoint)
        {
            return;
        }

        FVector TargetLocation = TargetActor.Get().GetActorLocation();
        FVector OwnerCharacterLocation = SaveControlledCharacter.Get().GetActorLocation();
        float TargetDistance = (TargetLocation - OwnerCharacterLocation).Size();

        if (Type == EArcMoveToType::ZMoveTo)
        {
            float TargetPointDistance = (CurrentMoveToPoint - TargetLocation).Size();

            // 符合配置的移动距离，直接移动到目标
            if (TargetDistance < MergeDistanceOfLastPoint || TargetPointDistance < MergeDistanceOfLastPoint)
            {
                MoveToTarget();
            }
            else
            {
                float PointDistance = (CurrentMoveToPoint - OwnerCharacterLocation).Size();
                // 提前计算移动到下一个目标点
                if (PointDistance < PrepareDistanceToNextPoint)
                {
                    MoveToPoint();
                }
            }
        }
        else if (Type == EArcMoveToType::CurveMoveTo)
        {
            // 符合配置的移动距离，直接移动到目标
            if (TargetDistance < MergeDistanceOfLastPoint)
            {
                MoveToTarget();
            }
            else
            {
                float DeltaSpeed = (LastCharacterLocation - OwnerCharacterLocation).Size();
                TargetAccumMovingDistance += (LastTargeLocation - TargetLocation).Size();

                // 标记目标触发移动了
                if (TargetAccumMovingDistance > MarkMovingDistanceOfTarget)
                {
                    bMarkMovingOfTarget = true;
                }

                // 计算移动距离
                if (DeltaSpeed > (CalPointMinSpeedOfCurveMove * DeltaSeconds))
                {
                    CurrentAccumMovingDistance += DeltaSpeed;
                }
                else
                {
                    CurrentAccumMovingDistance += CalPointMinSpeedOfCurveMove * DeltaSeconds;    
                }

                LastCharacterLocation = OwnerCharacterLocation;
                LastTargeLocation = TargetLocation;

                // TODO 每帧都执行性能待优化
                EPathFollowingRequestResult RequestResult = SaveOwnerController.Get().MoveToLocation(
                    GetMoveToPointByCurveMoveType(),
                    -1.f, 
                    true, 
                    true,
                    false,
                    false,
                    nullptr,
                    true);

                if (RequestResult != EPathFollowingRequestResult::RequestSuccessful && RequestResult != EPathFollowingRequestResult::AlreadyAtGoal)
                {
                    FinishExecute(false);
                    return;
                }
            }
        }
    }

    FVector GetMoveToPointByCurveMoveType()
    {
        return MoveToVectorCurve.GetValue(CurrentAccumMovingDistance);
    }

    UFUNCTION(BlueprintOverride)
    void FinishedAI(AAIController OwnerController, APawn ControlledPawn)
    {
        Clear();
    }

    UFUNCTION(BlueprintOverride)
    void AbortAI(AAIController OwnerController, APawn ControlledPawn)
    {
        SaveOwnerController.Get().StopMovement();
        Clear();
        FinishAbort();
    }

    void Clear()
    {
        bFinalMovePoint = false;
        bUseRightDirection = false;
        CurrentMoveToPoint = FVector::ZeroVector;
        LastCharacterLocation = FVector::ZeroVector;
        LastTargeLocation = FVector::ZeroVector;
        bMarkMovingOfTarget = false;
        TargetAccumMovingDistance = 0.f;
        CurrentAccumMovingDistance = 0.f;
        MaxLengthOfCurveMoveTo = 0.f;
        MoveToVectorCurve.Rest();
        MoveToPointArray.Empty();
        SaveOwnerController.Get().ReceiveMoveCompleted.UnbindObject(this);
        System::ClearAndInvalidateTimerHandle(UpdateCurveMovePath_TimerHandle);
    }
    
    // 更新曲线运动距离
    UFUNCTION()
    void UpdateCurveMovePath()
    {
        // 如果没有触发移动，则不更新移动路径
        if (!bMarkMovingOfTarget)
        {
            return;
        }

        bMarkMovingOfTarget = false;
        TargetAccumMovingDistance = 0.f;
        CalCurveMovePointArray();

        CurrentAccumMovingDistance = PrepareDistanceToNextPoint;
        MaxLengthOfCurveMoveTo = MoveToVectorCurve.AddArrayValue(MoveToPointArray);

#if EDITOR
#if EDITORONLY_DATA
        if (CurvePathPoints > 0)
        {
            float Delta = 1.f / CurvePathPoints;
            for (int32 i = 0; i <= CurvePathPoints; i++)
            {
                if(bEnableDebug)
                {
                    System::DrawDebugSphere(MoveToVectorCurve.GetValue(i * Delta * MaxLengthOfCurveMoveTo), 20.f ,12, FLinearColor::Black, DebugDuration, 1.f);
                }
            }
        }
#endif
#endif
    }

    // 直接移动到目标
    void MoveToTarget()
    {
        EPathFollowingRequestResult RequestResult = SaveOwnerController.Get().MoveToActor(
            TargetActor.Get(), 
            AcceptableRadius, 
            true, 
            true, 
            false, 
            nullptr, 
            true);

        bFinalMovePoint = true;

        // Log(f"UNeonAIBTTask_ArcMoveTo::MoveToTarget {SaveControlledCharacter.Get().GetActorNameOrLabel()} move to RequestResult: {RequestResult} ");

        if (RequestResult == EPathFollowingRequestResult::AlreadyAtGoal)
        {
            FinishExecute(true);
        }
        else if (RequestResult == EPathFollowingRequestResult::Failed)
        {
            FinishExecute(false);
        }
        else if (RequestResult == EPathFollowingRequestResult::RequestSuccessful)
        {
            SaveOwnerController.Get().ReceiveMoveCompleted.UnbindObject(this);
            SaveOwnerController.Get().ReceiveMoveCompleted.AddUFunction(this, n"OnReceiveMoveCompleted");
        }
    }

    // 移动到目标点
    void MoveToPoint()
    {   
        if (!CalZMovePoint(CurrentMoveToPoint))
        {
            Warning(f"UNeonAIBTTask_ArcMoveTo::MoveToPoint {SaveControlledCharacter.Get().GetActorNameOrLabel()} Calculation of movement points failed.");
            FinishExecute(false);
            return;
        }

        EPathFollowingRequestResult RequestResult = SaveOwnerController.Get().MoveToLocation(
             CurrentMoveToPoint,
             50.f, 
             true, 
             true,
             false,
             false,
             nullptr,
             true);

        // Log(f"UNeonAIBTTask_ArcMoveTo::MoveToPoint {SaveControlledCharacter.Get().GetActorNameOrLabel()} move to RequestResult: {RequestResult} ");

        if (RequestResult == EPathFollowingRequestResult::AlreadyAtGoal)
        {
            FinishExecute(true);
        }
        else if (RequestResult == EPathFollowingRequestResult::Failed)
        {
            FinishExecute(false);
        }
        else if (RequestResult == EPathFollowingRequestResult::RequestSuccessful)
        {
            SaveOwnerController.Get().ReceiveMoveCompleted.UnbindObject(this);
            SaveOwnerController.Get().ReceiveMoveCompleted.AddUFunction(this, n"OnReceiveMoveCompleted");
        }

        return;
    }

    // 当移动完成了
    UFUNCTION()
    private void OnReceiveMoveCompleted(FAIRequestID RequestID, EPathFollowingResult Result)
    {
        Log(f"UNeonAIBTTask_ArcMoveTo::OnReceiveMoveCompleted {SaveControlledCharacter.Get().GetActorNameOrLabel()} MoveCompletedResult: {Result} bFinalMovePoint: {bFinalMovePoint}");

        if (bFinalMovePoint)
        {
            FinishExecute(true);
            return; 
        }

        if (Result != EPathFollowingResult::Success && Result != EPathFollowingResult::Aborted)
        {
            FinishExecute(false);
            return;
        }
    }

    // 计算Z移动方式的移动点位置
    bool CalZMovePoint(FVector& OutPoint)
    {
        OutPoint = FVector::ZeroVector;
        if (!IsValid(TargetActor.Get()))
        {
            Warning(f"UNeonAIBTTask_ArcMoveTo::CalMovePoint {SaveControlledCharacter.Get().GetActorNameOrLabel()} TargetActor == nullptr");
            FinishExecute(false);
            return false;
        }

        FVector TargetLocation = TargetActor.Get().GetActorLocation();
        FVector OwnerPawnLocation = SaveControlledCharacter.Get().GetActorLocation();

        FVector TargetDirection = (TargetLocation - OwnerPawnLocation).GetSafeNormal();
        // 计算右方向（叉积顺序：上 × 前 = 右）
        FVector RightVector = FVector::UpVector.CrossProduct(TargetDirection).GetSafeNormal();

        float ForwardDistance = Math::RandRange(PointDistanceRangeOfTargetDirection.X, PointDistanceRangeOfTargetDirection.Y);

        if (bUseRightDirection)
        {
            float RnadomArcDistance = Math::RandRange(LimitArcDistance.X, LimitArcDistance.Y) * 1.f;

            // 计算移动目标点位置
            OutPoint = OwnerPawnLocation + (TargetDirection * ForwardDistance);
            OutPoint = OutPoint + (RightVector * RnadomArcDistance);
        }
        else
        {
            float RnadomArcDistance = Math::RandRange(LimitArcDistance.X, LimitArcDistance.Y) * -1.f;

            // 计算移动目标点位置
            OutPoint = OwnerPawnLocation + (TargetDirection * ForwardDistance);
            OutPoint = OutPoint + (RightVector * RnadomArcDistance);
        }

        OutPoint.Z = OutPoint.Z - SaveControlledCharacter.Get().CapsuleComponent.CapsuleHalfHeight;
        // 每次左右方向选点后取上一次左右的反方向
        bUseRightDirection = bUseRightDirection ? false : true;

#if EDITOR
#if EDITORONLY_DATA
        if(bEnableDebug)
        {
            System::DrawDebugSphere(OutPoint, 50.f, 12, FLinearColor::Red, DebugDuration, 1.f);
        }
#endif
#endif
        if (!UNavigationSystemV1::ProjectPointToNavigation(OutPoint, OutPoint, nullptr, nullptr, SearchPointQueryExtent))
        {
            Warning(f"UNeonAIBTTask_ArcMoveTo::CalMovePoint {SaveControlledCharacter.Get().GetActorNameOrLabel()} No navigation found.");
            return false;
        }

#if EDITOR
#if EDITORONLY_DATA
        if(bEnableDebug)
        {
            System::DrawDebugSphere(OutPoint, 50.f, 12, FLinearColor::Green, DebugDuration, 1.f);
        }
#endif
#endif
        return true;
    }

    
    // 计算曲线移动点数组
    void CalCurveMovePointArray()
    {
#if EDITOR
#if EDITORONLY_DATA
        if(bEnableDebug)
        {
            System::FlushPersistentDebugLines();
        }
#endif
#endif
        if (!IsValid(TargetActor.Get()))
        {
            Warning(f"UNeonAIBTTask_ArcMoveTo::CalMovePointArray {SaveControlledCharacter.Get().GetActorNameOrLabel()} TargetActor == nullptr");
            FinishExecute(false);
            return;
        }

        FVector StartLocation =  SaveControlledCharacter.Get().GetActorLocation();
        FVector EndLocation = TargetActor.Get().GetActorLocation();
        FVector Direction = (EndLocation - StartLocation).GetSafeNormal();
        float TargetDistance = (StartLocation - EndLocation).Size();


        float RateDelta = 1.f / CurvePathPoints;
        float DistanceDelta = TargetDistance / CurvePathPoints;

        MoveToPointArray.Empty();
        MoveToPointArray.Add(StartLocation);

        float Percentage = 0.f;

        // if (CurrentAccumMovingDistance > 0.f && MaxLengthOfCurveMoveTo > 0.f)
        // {
        //     Percentage = (CurrentAccumMovingDistance) / MaxLengthOfCurveMoveTo;
        // }
 
        // TODO越近使用的比例越低，越远使用的比例越高
        if (TargetDistance > DistanceCorrectionOfCurveMove)
        {
            Percentage = 0;
        }
        else
        {
            Percentage = (1.f - TargetDistance / DistanceCorrectionOfCurveMove);
        }

        Percentage = Math::Clamp(Percentage, 0.f, 1.f);

        int32 Number = Math::Max(Math::FloorToInt(Percentage * CurvePathPoints), 1);
        
        float OffsetDistance = Math::RandRange(OffsetDistanceRangeOfCurveMove.X, OffsetDistanceRangeOfCurveMove.Y);
        for (int32 i = Number; i <= CurvePathPoints; i++)
        {
            float Time = i * RateDelta;
            FVector OffsetLocation = Direction.Rotation().RotateVector(FVector(0.f, UseMoveCurve.GetFloatValue(Time), 0.f) * OffsetDistance);
            FVector Point = StartLocation + OffsetLocation + (Direction * DistanceDelta * i);

            Point.Z = Point.Z - SaveControlledCharacter.Get().CapsuleComponent.CapsuleHalfHeight;

#if EDITOR
#if EDITORONLY_DATA
            if(bEnableDebug)
            {
                System::DrawDebugSphere(Point, 30.f ,12, FLinearColor::Red, DebugDuration, 1.f);
            }
#endif
#endif
            if (UNavigationSystemV1::ProjectPointToNavigation(Point, Point, nullptr, nullptr, SearchPointQueryExtent))
            {
                MoveToPointArray.Add(Point);
#if EDITOR
#if EDITORONLY_DATA
                if(bEnableDebug)
                {
                    System::DrawDebugSphere(Point, 30.f ,12, FLinearColor::Green, DebugDuration, 1.f);
                }
#endif
#endif
            }
            else
            {
                Warning(f"UNeonAIBTTask_ArcMoveTo::CalMovePointArray {SaveControlledCharacter.Get().GetActorNameOrLabel()} No navigation found.");
                continue;
            }

        }
    }
}
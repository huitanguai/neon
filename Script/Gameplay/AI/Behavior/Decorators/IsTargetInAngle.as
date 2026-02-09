// 装饰器-目标在角度范围内的类型
enum ENeonBTD_TargetInAngleType
{
    // 前方
    Front,
    // 后方
    Back,
    // 左边
    Left,
    // 右边
    Right
}

// 装饰器-目标在角度内的配置
struct FNeonAIBTDecorator_TargetInAngleConfig
{
    // 判断目标在角度内的方式
    UPROPERTY(Category = "Config")
    ENeonBTD_TargetInAngleType Type;
    // 角度配置
    UPROPERTY(Category = "Config")
    float Angle;
}

// AI装饰器（判断目标是否在角度范围内）
UCLASS(meta = (DisplayName = "IsTargetInAngle", Category = "NeonAI"))
class UNeonAIBTDecorator_IsTargetInAngle : UNeonBTDecorator_BlueprintBase
{
    // 判断角度目标Actor
    UPROPERTY(Category = "Config")
    FBlackboardKeySelector TargetActor;
    // 角度配置
    UPROPERTY(Category = "Config")
    TArray<FNeonAIBTDecorator_TargetInAngleConfig> AngleConfigs;

#if EDITORONLY_DATA
    UPROPERTY(Category = "Config")
    bool bEnableDebug = false;
#endif

	UFUNCTION(BlueprintOverride)
	bool PerformConditionCheckAI(AAIController OwnerController, APawn ControlledPawn)
	{
        if (!IsValid(OwnerController.Blackboard))
        {
            return false;
        }

        AActor TargetActorTemp = Cast<AActor>(OwnerController.Blackboard.GetValueAsObject(TargetActor.SelectedKeyName));

        if (!IsValid(TargetActorTemp))
        {
            Warning(f"UNeonAIBTDecorator_IsTargetInAngle::PerformConditionCheckAI as TargetActor is invalid.");
            return false;
        }

        
#if EDITOR
#if EDITORONLY_DATA
        if (bEnableDebug)
        {
            for (FNeonAIBTDecorator_TargetInAngleConfig TempAngleConfig : AngleConfigs)
            {
                FVector TempDirection = FVector::ZeroVector;

                switch(TempAngleConfig.Type)
                {
                    case ENeonBTD_TargetInAngleType::Front:
                        TempDirection = ControlledPawn.GetActorForwardVector();
                        break;
                    case ENeonBTD_TargetInAngleType::Back:
                        TempDirection = ControlledPawn.GetActorForwardVector() * -1.f;
                        break;
                    case ENeonBTD_TargetInAngleType::Left:
                        TempDirection = ControlledPawn.GetActorRightVector() * -1.f;
                        break;
                    case ENeonBTD_TargetInAngleType::Right:
                        TempDirection = ControlledPawn.GetActorRightVector();
                        break;
                    default:
                        break;
                }
                
                TempDirection = TempDirection.GetSafeNormal2D();

                System::DrawDebugConeInDegrees(
                    ControlledPawn.GetActorLocation(), 
                    TempDirection, 
                    3000.f, 
                    (TempAngleConfig.Angle), 
                    0.f, 
                    30, 
                    FLinearColor(1.00, 0.00, 0.00), 
                    20.f, 
                    1.f);
            }
        }
#endif
#endif
        bool bSucceed = false; 
        for (FNeonAIBTDecorator_TargetInAngleConfig TempAngleConfig : AngleConfigs)
        {
            FVector TempDirection = FVector::ZeroVector;

            switch(TempAngleConfig.Type)
            {
                case ENeonBTD_TargetInAngleType::Front:
                    TempDirection = ControlledPawn.GetActorForwardVector();
                    break;
                case ENeonBTD_TargetInAngleType::Back:
                    TempDirection = ControlledPawn.GetActorForwardVector() * -1.f;
                    break;
                case ENeonBTD_TargetInAngleType::Left:
                    TempDirection = ControlledPawn.GetActorRightVector() * -1.f;
                    break;
                case ENeonBTD_TargetInAngleType::Right:
                    TempDirection = ControlledPawn.GetActorRightVector();
                    break;
                default:
                    break;
            }

            TempDirection = TempDirection.GetSafeNormal2D();
            if (IsTargetInAngel(ControlledPawn.GetActorLocation(), TargetActorTemp.GetActorLocation(), TempDirection, TempAngleConfig.Angle))
            {
#if EDITOR
#if EDITORONLY_DATA
                if (bEnableDebug)
                {
                    System::DrawDebugConeInDegrees(
                        ControlledPawn.GetActorLocation() + FVector(0.f, 0.f, 5.f), 
                        TempDirection, 
                        3000.f, 
                        (TempAngleConfig.Angle), 
                        0.f, 
                        30, 
                        FLinearColor(0.17, 1.00, 0.00), 
                        2.f, 
                        1.f);
                }
#endif
#endif
                bSucceed = true;
                break;
            }
        }

        return bSucceed;
    }   

    // 判断点位是否在夹角中
    bool IsTargetInAngel(FVector ObserverLocation, FVector TargetLocation, FVector ForawedDirection, float HalfAngleDegrees)
    {
        if (HalfAngleDegrees < 0.0f || HalfAngleDegrees > 180.0f)
        {
            return false;
        }

        // 1. 计算指向目标位置的向量并归一化
        FVector ToTarget = (TargetLocation - ObserverLocation).GetSafeNormal2D();

        // 2. 计算点积并得到夹角
        float DotProduct = ForawedDirection.DotProduct(ToTarget);
        float AngleRad = Math::Acos(DotProduct); // 夹角(弧度)
        float AngleDeg = Math::RadiansToDegrees(AngleRad); // 夹角(角度)

        // 3. 首先判断夹角是否在锥形范围内
        if (AngleDeg <= HalfAngleDegrees)
        {
            return true;
        }

        return false;
    }

    // bool IsTargetInDirectionalCone(AActor Observer, FVector TargetLocation, float HalfAngleDegrees, ENeonBTD_TargetInAngleType Direction)
    // {
    //     if (HalfAngleDegrees < 0.0f || HalfAngleDegrees > 180.0f)
    //     {
    //         return false;
    //     }

    //     // 1. 获取观察者的向前向量
    //     FVector ObserverForward = Observer.GetActorForwardVector();
    //     // 2. 计算指向目标位置的向量并归一化
    //     FVector ToTarget = (TargetLocation - Observer.GetActorLocation()).GetSafeNormal();

    //     // 3. 计算点积并得到夹角
    //     float DotProduct = ObserverForward.DotProduct(ToTarget);
    //     float AngleRad = Math::Acos(DotProduct); // 夹角(弧度)
    //     float AngleDeg = Math::RadiansToDegrees(AngleRad); // 夹角(角度)

    //     // 4. 首先判断夹角是否在锥形范围内
    //     if (AngleDeg <= HalfAngleDegrees)
    //     {
    //         // 5. 如果夹角在范围内，再根据指定的方向进行精细判断
    //         switch (Direction)
    //         {
    //             case ENeonBTD_TargetInAngleType::Front:
    //                 // 前方：点积为正或零 (夹角 <= 90度)
    //                 return DotProduct >= 0.0f; 
    //             case ENeonBTD_TargetInAngleType::Back:
    //                 // 后方：点积为负 (夹角 > 90度)
    //                 return DotProduct < 0.0f; 
    //             case ENeonBTD_TargetInAngleType::Left:
    //             case ENeonBTD_TargetInAngleType::Right:
    //             {
    //                 // 左右方：使用叉积判断
    //                 FVector CrossProduct = ObserverForward.CrossProduct(ToTarget);
    //                 // 在左手坐标系中，叉积的Z分量大于0为左侧，小于0为右侧[citation:1]
    //                 if (Direction == ENeonBTD_TargetInAngleType::Left)
    //                 {
    //                     return CrossProduct.Z > 0.0f;
    //                 }
    //                 else if (Direction == ENeonBTD_TargetInAngleType::Right)
    //                 {
    //                     return CrossProduct.Z < 0.0f;
    //                 }

    //                 return false;
    //             }
    //                 default:
    //                     break;
    //         }
    //     }
        
    //     // 6. 如果夹角不在锥形范围内，直接返回false
    //     return false;
    // }

}
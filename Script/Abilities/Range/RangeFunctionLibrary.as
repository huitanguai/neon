namespace RangeFunctionLibrary
{
    void LaunchProjectiles(FProjectileLaunchParams& LaunchParams, AActor Actor, float PitchElevationAngle, float PitchDeviationAngle, float YawDeviationAngle, int32 NumProjectiles) 
    {
        auto ProjectileComponent = GetProjectileComponent(Actor);
        if (!IsValid(ProjectileComponent))
        {
            return;
        }

        auto& SpawnTransform = LaunchParams.SpawnTransform;
        FVector Direction = SpawnTransform.GetRotation().Vector();
        for (int32 i = 0; i < NumProjectiles; ++i)
        {
            Direction = ApplyPitchElevation(Direction, PitchElevationAngle).Vector();
            // 这里方向先加俯仰抬高 + 随机锥偏差
            Direction = RandomDeviationInCone(Direction, PitchDeviationAngle, YawDeviationAngle);

            SpawnTransform.SetRotation(Direction.Rotation());

            ProjectileComponent.PredictLaunchGrenade(LaunchParams);
        }
    }

    UFUNCTION()
    TArray<ANeonProjectileBase> LaunchProjectilesBatch(AActor Actor, const FProjectileLaunchParams& SharedParams, TArray<FProjectileLaunchDiffParams>& DiffParams, float PitchElevationAngle = 0, float PitchDeviationAngle = 0, float YawDeviationAngle = 0)
    {
        auto ProjectileComponent = GetProjectileComponent(Actor);
        if (!IsValid(ProjectileComponent))
        {
            return TArray<ANeonProjectileBase>();
        }

        for (auto& DiffParam : DiffParams)
        {
            FTransform SpawnTransform;
            if (!DiffParam.SpawnTransform.Equals(FTransform::Identity))
            {
                SpawnTransform = DiffParam.SpawnTransform;
            }
            else
            {
                SpawnTransform = SharedParams.SpawnTransform;
            }
            
            FVector Direction = SpawnTransform.GetRotation().Vector();
            Direction = RangeFunctionLibrary::ApplyPitchElevation(Direction, PitchElevationAngle).Vector();
            
            // 这里方向先加俯仰抬高 + 随机锥偏差
            Direction = RangeFunctionLibrary::RandomDeviationInCone(Direction, PitchDeviationAngle, YawDeviationAngle);
            

            SpawnTransform.SetRotation(Direction.Rotation());
            DiffParam.SpawnTransform = SpawnTransform;
        }
        
        return ProjectileComponent.PredictLaunchProjectilesBatch(SharedParams, DiffParams);
    }
    
    UFUNCTION()
    UNeonProjectileComponent GetProjectileComponent(AActor Actor)
    {
        auto ProjectileComponent = Actor.GetComponentByClass(UNeonProjectileComponent);
        // Output log
        if (ensure(IsValid(ProjectileComponent), Actor.GetName() + " without Projectile Component"))
        {
            
        }
        return ProjectileComponent;
    }

    FRotator ApplyPitchElevation(const FVector& BaseDirection, const float PitchElevationAngle)
    {
        // 先把方向转换成 Rotator
        FRotator Rot = BaseDirection.Rotation();
        // 在 Pitch 上加一个抬高值
        Rot.Pitch += PitchElevationAngle;
        return Rot;
    }

    FVector RandomDeviationInCone(const FVector& Direction, const float PitchDeviationAngle, const float YawDeviationAngle)
    {
        bool bHasPitch = !Math::IsNearlyZero(PitchDeviationAngle);
        bool bHasYaw   = !Math::IsNearlyZero(YawDeviationAngle);

        // 模式 1: 无偏移
        if (!bHasPitch && !bHasYaw)
        {
            return Direction;
        }

        FRotator Rot = Direction.Rotation();

        // 模式 2: 仅 Pitch
        if (bHasPitch)
        {
            Rot.Pitch += Math::RandRange(-PitchDeviationAngle, PitchDeviationAngle);
        }

        // 模式 3: 仅 Yaw
        if (bHasYaw)
        {
            Rot.Yaw += Math::RandRange(-YawDeviationAngle, YawDeviationAngle);
        }

        // 模式 4: 全随机 → 调用双参数 VRandCone
        // auto NewDirection = Math::VRandCone(Direction, Math::DegreesToRadians(YawDeviationAngle), Math::DegreesToRadians(PitchDeviationAngle));
        return Rot.Vector();
    }
}

// 抛射物预测计算类
namespace NeonProjectilePredictorFunction
{
    const float AcceptableError = 50.0f; // 可接受的高度误差

    // 计算抛射物轨迹参数
    bool CalculateProjectileParams(
        const FVector& StartLocation,
        const FVector& TargetLocation,
        float GravityZ,
        float MinSpeed,
        float MaxSpeed,
        float MinAngleDegrees,
        float MaxAngleDegrees,
        FVector& OutVelocity,
        float& OutAngle
    )
    {
        FVector Direction = TargetLocation - StartLocation;
        float HorizontalDistance = FVector(Direction.X, Direction.Y, 0).Size();
        float HeightDifference = Direction.Z;
        
        // 尝试在限定范围内寻找解
        bool bFoundValidSolution = false;
        float BestSpeed = 0;
        float BestAngle = 0;
        float MinError = MAX_dbl;
        
        // 遍历可能的参数组合
        for (float TestAngle = MinAngleDegrees; TestAngle <= MaxAngleDegrees; TestAngle += 1.0f)
        {
            float AngleRad = Math::DegreesToRadians(TestAngle);
            
            for (float TestSpeed = MinSpeed; TestSpeed <= MaxSpeed; TestSpeed += 10.0f)
            {
                // 使用抛射物运动方程
                // 水平距离 = (v² * sin(2θ)) / g
                // 需要解方程找到合适的v和θ
                float TimeOfFlight = CalculateTimeOfFlight(HorizontalDistance, TestSpeed, AngleRad, GravityZ);
                
                if (TimeOfFlight > 0)
                {
                    // 计算实际到达高度
                    float CalculatedHeight = TestSpeed * Math::Sin(AngleRad) * TimeOfFlight - 
                                            0.5f * Math::Abs(GravityZ) * TimeOfFlight * TimeOfFlight;
                    
                    float HeightError = Math::Abs(CalculatedHeight - HeightDifference);
                    
                    if (HeightError < MinError)
                    {
                        MinError = HeightError;
                        BestSpeed = TestSpeed;
                        BestAngle = TestAngle;
                        bFoundValidSolution = true;
                    }
                }
            }
        }
        
        // 如果找到有效解
        if (bFoundValidSolution && MinError < AcceptableError)
        {
            OutAngle = BestAngle;
            float AngleRad = Math::DegreesToRadians(BestAngle);
            
            // 计算水平方向
            FVector HorizontalDirection = Direction;
            HorizontalDirection.Z = 0;
            HorizontalDirection.Normalize();
            
            // 组合速度向量
            OutVelocity = HorizontalDirection * (BestSpeed * Math::Cos(AngleRad));
            OutVelocity.Z = BestSpeed * Math::Sin(AngleRad);
            
            return true;
        }
        
        // 如果没有找到有效解，使用无限制的解决方案
        return CalculateUnconstrainedSolution(StartLocation, TargetLocation, GravityZ, OutVelocity, OutAngle);
    }
    

    float CalculateTimeOfFlight(float HorizontalDistance, float Speed, float AngleRad, float GravityZ)
    {
        float HorizontalSpeed = Speed * Math::Cos(AngleRad);
        if (Math::IsNearlyZero(HorizontalSpeed)) return -1.0f;
        
        return HorizontalDistance / HorizontalSpeed;
    }
    
    bool CalculateUnconstrainedSolution(
        const FVector& StartLocation,
        const FVector& TargetLocation,
        float GravityZ,
        FVector& OutVelocity,
        float& OutAngle
    )
    {
        FVector Direction = TargetLocation - StartLocation;
        float HorizontalDistance = FVector(Direction.X, Direction.Y, 0).Size();
        float HeightDifference = Direction.Z;
        
        // 计算最优发射角度
        // 使用公式: θ = atan((v² ± sqrt(v⁴ - g(gx² + 2yv²))) / (gx))
        // 简化处理：使用45度角作为初始尝试
        float OptimalAngle = 45.0f;
        
        // 计算所需速度
        // 使用抛射物运动方程求解速度
        float RequiredSpeed = CalculateRequiredSpeed(HorizontalDistance, HeightDifference, 
                                                    Math::DegreesToRadians(OptimalAngle), GravityZ);
        
        if (RequiredSpeed > 0)
        {
            float AngleRad = Math::DegreesToRadians(OptimalAngle);
            FVector HorizontalDirection = Direction;
            HorizontalDirection.Z = 0;
            HorizontalDirection.Normalize();
            
            OutVelocity = HorizontalDirection * (RequiredSpeed * Math::Cos(AngleRad));
            OutVelocity.Z = RequiredSpeed * Math::Sin(AngleRad);
            OutAngle = OptimalAngle;
            
            return true;
        }
        
        return false;
    }
    
    float CalculateRequiredSpeed(
        float HorizontalDistance,
        float HeightDifference, 
        float AngleRad,
        float GravityZ)
    {
        // 解抛射物运动方程求速度
        float cosAngle = Math::Cos(AngleRad);
        float sinAngle = Math::Sin(AngleRad);
        
        if (Math::IsNearlyZero(cosAngle)) return -1.0f;
        
        float denominator = 2 * cosAngle * cosAngle;
        float term = HorizontalDistance * Math::Tan(AngleRad) - HeightDifference;
        
        if (Math::IsNearlyZero(term)) return -1.0f;
        
        float speedSquared = (Math::Abs(GravityZ) * HorizontalDistance * HorizontalDistance) / 
                            (denominator * term);
        
        if (speedSquared < 0) return -1.0f;
        
        return Math::Sqrt(speedSquared);
    }
    
};
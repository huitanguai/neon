class UScanInfoFrame : UUserWidget
{
    // 平滑速度，越小越平滑
    UPROPERTY(ExposeOnSpawn)
    float SmoothingSpeed = 2.f;

    // 发生跳跃的距离，单位为像素/秒，此时忽略平滑速度
    UPROPERTY(ExposeOnSpawn)
    float JumpDistance = 200.0f;

    FVector2D TargetPosition;

    // Calculate all the pixel location
    UFUNCTION(BlueprintOverride)
    void Tick(FGeometry MyGeometry, float InDeltaTime)
    {
        // Temporary TODO
        if (TargetPosition == FVector2D::ZeroVector)
        {
            return;
        }
        FVector2D PixelLocation;
        FVector2D ViewportLocation;
        Slate::LocalToViewport(MyGeometry, FVector2D::ZeroVector, PixelLocation, ViewportLocation);

        float Distance = PixelLocation.Distance(TargetPosition);

        // 距离过远直接跳转
        if (Distance > JumpDistance)
        {
            SetPositionInViewport(TargetPosition);
            return;
        }
        
        // 自适应平滑速度
        float AdaptiveSpeed = Math::GetMappedRangeValueClamped(
            FVector2D(0, JumpDistance),
            FVector2D(SmoothingSpeed * 0.5f, SmoothingSpeed * 10.0f),
            Distance
        );
        
        FVector2D CurrentPosition = Math::Vector2DInterpTo(
            PixelLocation,
            TargetPosition,
            InDeltaTime,
            AdaptiveSpeed
        );
        
        SetPositionInViewport(CurrentPosition);

    }

    
    // Should be set in parent's tick
    UFUNCTION()
    void SetTargetPosition(FVector2D InTargetPixelPosition)
    {
        TargetPosition = InTargetPixelPosition;
    }  
};
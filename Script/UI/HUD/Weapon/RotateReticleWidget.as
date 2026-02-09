class URotateReticleWidget : UNeonWeaponStockpileReticleWidget
{

    UPROPERTY(BindWidget)
    UCircumferenceMarkerWidget ReticleCrossHair;

        UPROPERTY(BindWidget)
    UImage ReticleImage;

    float ReachMaxTimer = 0;           // 到达最大蓄力后的计时器（秒）
    // 蓄力结束后到停止的持续时间
    UPROPERTY()
    float SlowDownDuration = 0.8f;    
    // 蓄力时最小缩放
    UPROPERTY()
    float MinScale = 0.4f;             
    // 初始缩放
    UPROPERTY()
    float StartScale = 1.0f;           
     // 最大旋转速度
    UPROPERTY()
    float NormalSpeed = 3.0f;         
    // 这一帧是否刚到达最大蓄力
    bool  bAtMaxThisFrame = false;     

    float lastPrecentValue = 0.f;

UFUNCTION(BlueprintOverride)
void UpateStockpileProgressBar(float DeltaTime)
{
    if (!WeaponInstance.IsValid()) return;
    UNeonShootStockpileWeaponInstance StockpileWeaponInstance = Cast<UNeonShootStockpileWeaponInstance>(WeaponInstance.Get());
    if (!IsValid(StockpileWeaponInstance)) return;

    UNeonShootWeaponDataAsset ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(StockpileWeaponInstance.GetWeaponData());
    if (!IsValid(ShootWeaponDataAsset)) return;
    if (!IsValid(ReticleCrossHair)) return;

    float CurrentValue = StockpileWeaponInstance.GetCurrentStockpileValue();
    float MaxValue = ShootWeaponDataAsset.StockpileMaxValue;
    if (MaxValue <= 0) return;

    // 当前比例
    float Progress01 = Math::Clamp(CurrentValue / MaxValue, 0.0f, 1.0f);

    // --- 1. 计算是否刚好到达最大
    bAtMaxThisFrame = false;
    if (lastPrecentValue>0 && CurrentValue <=0)
    {
        if (ReachMaxTimer <= 0)
        {
            bAtMaxThisFrame = true;          // 本帧首次到达最大
            ReachMaxTimer = SlowDownDuration;
        }
    }
    // --- 2. 计算缩放 Scale
    float Scale = StartScale;
    if (CurrentValue < MaxValue && CurrentValue > 0)

    {
        // 蓄力过程缩小（从1.0线性缩至 MinScale）
        Scale = Math::Lerp(StartScale, MinScale, Progress01);
    }

    float RotationSpeed = 0;
    if (ReachMaxTimer > 0)
    {
        // 转速从Normal逐渐降到0
        float Elapsed = SlowDownDuration - ReachMaxTimer;               // 已经过了多少
        float SlowAlpha = Math::Clamp(Elapsed / SlowDownDuration, 0.f, 1.f);
        RotationSpeed = Math::Lerp(NormalSpeed, 0, SlowAlpha);

        ReachMaxTimer -= DeltaTime;
        if (ReachMaxTimer < 0) ReachMaxTimer = 0;
    }
    if(CurrentValue>0 && CurrentValue <= MaxValue)
    {
        RotationSpeed = Math::Lerp(RotationSpeed, NormalSpeed, Progress01);
    }

    float RotationAngle = ReticleCrossHair.GetRenderTransformAngle();
    RotationAngle += DeltaTime * 180.f * RotationSpeed;
    if (RotationAngle > 180.f) 
    {   
        RotationAngle -= 360.f;
    }
    
    ReticleCrossHair.SetRenderScale(FVector2D(Scale, Scale));
    ReticleCrossHair.SetRenderTransformAngle(RotationAngle);

    lastPrecentValue = CurrentValue;
}
};
// 子领地圆范围的配置
UCLASS(Meta = (DisplayName = "Sub Territory Config Circle (子领地圆范围的配置)"))
class UNeonAISubTerritoryConfigInstance_Circle_AS : UNeonAISubTerritoryConfigInstance
{
#if EDITORONLY_DATA
    // 领地描述
    UPROPERTY()
    FName Description;
#endif
    // 圆的半径大小
    UPROPERTY()
    float Radius = 300.f;
    // 圆牵引的半径大小
    UPROPERTY()
    float LeashRadius = 500.f;
    // 圆的位置偏移
    UPROPERTY()
    FVector LocationOffset;

#if EDITORONLY_DATA
    // 仅绘制2D平面Debug
    UPROPERTY()
    bool bOnlyDraw2D = true;
    // 在运行时启用Debug
    UPROPERTY()
    bool bEnableRuntimeDebug = false;
    // 绘制Debug的片段，数量越高画的圆越圆
    UPROPERTY()
    int32 NumSegments = 30;
    // 绘制圆的粗细
    UPROPERTY()
    float Thickness = 2.f;
    // 绘制圆的颜色
    UPROPERTY()
    FLinearColor DebugColor = FLinearColor(0.00, 0.38, 0.53);
    // 绘制牵引圆的颜色
    UPROPERTY()
    FLinearColor LeashDebugColor = FLinearColor(0.00, 0.17, 0.24);
#endif

    UFUNCTION(BlueprintOverride)
    bool K2_InSubTerritory(const ANeonAITerritoryActor TerritoryActor, AActor TargetActor) const
    {
        if (!IsValid(TerritoryActor))
        {
            return false;
        }

        if (!IsValid(TargetActor))
        {
            return false;
        }

        FVector Center = GetTerritoryOriginLocation(TerritoryActor);
        float Distance = Center.Distance(TargetActor.GetActorLocation());
        return Distance <= Radius;
    }

    UFUNCTION(BlueprintOverride)
    bool K2_InLeashSubTerritory(const ANeonAITerritoryActor TerritoryActor, AActor TargetActor) const
    {
        if (!IsValid(TerritoryActor))
        {
            return false;
        }

        if (!IsValid(TargetActor))
        {
            return false;
        }

        FVector Center = GetTerritoryOriginLocation(TerritoryActor);
        float Distance = Center.Distance(TargetActor.GetActorLocation());
        return Distance <= LeashRadius;
    }

    UFUNCTION(BlueprintOverride)
    FVector GetTerritoryOriginLocation(const ANeonAITerritoryActor TerritoryActor) const
    {
        return TerritoryActor.GetActorLocation() + TerritoryActor.GetActorRotation().RotateVector(LocationOffset);
    }

    UFUNCTION(BlueprintOverride)
    float GetTerritoryRange() const
    {
        return Radius;
    }

    UFUNCTION(BlueprintOverride)
    float GetTerritoryLeashRange() const
    {
        return LeashRadius;
    }

#if EDITOR
#if EDITORONLY_DATA

    bool CanDebug(ANeonAITerritoryActor TerritoryActor) const
    {
        bool bSucceed = false;
        if (bEnableRuntimeDebug && TerritoryActor.GetWorld().WorldType == EWorldType::PIE)
        {
            bSucceed = true;
        }
        else if (TerritoryActor.IsSelectedInEditor())
        {
            bSucceed = true;
        }

        return bSucceed;
    }

    UFUNCTION(BlueprintOverride)
    void K2_CallDebug(ANeonAITerritoryActor TerritoryActor, float DeltaTime)
    {
        if (!CanDebug(TerritoryActor))
        {
            return;
        }
        
        FVector Center = GetTerritoryOriginLocation(TerritoryActor);

        if (bOnlyDraw2D)
        {
            System::DrawDebugCircle(
                Center, 
                Radius,
                NumSegments, 
                DebugColor, 
                0.f, 
                Thickness,
                FVector(1.f, 0.f, 0.f,), 
                FVector(0.f, 1.f, 0.f), 
                true);

            System::DrawDebugCircle(
                Center, 
                LeashRadius,
                NumSegments, 
                LeashDebugColor, 
                0.f, 
                Thickness,
                FVector(1.f, 0.f, 0.f,), 
                FVector(0.f, 1.f, 0.f), 
                true);
        }
        else
        {
            System::DrawDebugSphere(Center, Radius, NumSegments, DebugColor, 0.f, Thickness);
            System::DrawDebugSphere(Center, LeashRadius, NumSegments, LeashDebugColor, 0.f, Thickness);
        }
    }
#endif
#endif
}
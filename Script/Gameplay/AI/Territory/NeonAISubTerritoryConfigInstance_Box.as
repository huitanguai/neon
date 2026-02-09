// 子领地盒子范围的配置
UCLASS(Meta = (DisplayName = "Sub Territory Config Box (子领地盒子范围的配置)"))
class UNeonAISubTerritoryConfigInstance_Box_AS : UNeonAISubTerritoryConfigInstance
{
#if EDITORONLY_DATA
    // 领地描述
    UPROPERTY()
    FName Description;
#endif

    // 盒子的大小
    UPROPERTY()
    FVector BoxExten = FVector(300.f, 300.f, 300.f);
    // 牵引盒子的大小
    UPROPERTY()
    FVector LeashBoxExten = FVector(500.f, 500.f, 500.f);
    // 盒子的位置偏移
    UPROPERTY()
    FVector BoxLocationOffset;
    // 盒子的旋转
    UPROPERTY()
    float BoxRotationYaw;

#if EDITORONLY_DATA
    // 仅绘制2D平面Debug
    UPROPERTY()
    bool bOnlyDraw2D = true;
    // 在运行时启用Debug
    UPROPERTY()
    bool bEnableRuntimeDebug = false;
    // 绘制盒子的粗细
    UPROPERTY()
    float Thickness = 2.f;
    // 绘制盒子的颜色
    UPROPERTY()
    FLinearColor DebugColor = FLinearColor(1.00, 0.00, 0.00);
    // 绘制牵引盒子的颜色
    UPROPERTY()
    FLinearColor LeashDebugColor = FLinearColor(0.58, 0.00, 0.00);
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

        FTransform BoxTransform;
        BoxTransform.SetLocation(GetTerritoryOriginLocation(TerritoryActor));
        BoxTransform.SetRotation(FRotator(0.f, BoxRotationYaw, 0.f));
        return Math::IsPointInBoxWithTransform(TargetActor.GetActorLocation(), BoxTransform, BoxExten);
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

        FTransform BoxTransform;
        BoxTransform.SetLocation(GetTerritoryOriginLocation(TerritoryActor));
        BoxTransform.SetRotation(FRotator(0.f, BoxRotationYaw, 0.f));
        return Math::IsPointInBoxWithTransform(TargetActor.GetActorLocation(), BoxTransform, LeashBoxExten);
    }

    UFUNCTION(BlueprintOverride)
    FVector GetTerritoryOriginLocation(const ANeonAITerritoryActor TerritoryActor) const
    {
        return TerritoryActor.GetActorLocation() + TerritoryActor.GetActorRotation().RotateVector(BoxLocationOffset);
    }

    UFUNCTION(BlueprintOverride)
    float GetTerritoryRange() const
    {
        return BoxExten.X;
    }

    UFUNCTION(BlueprintOverride)
    float GetTerritoryLeashRange() const
    {
        return LeashBoxExten.X;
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

        FVector FinalBoxExten = bOnlyDraw2D ? FVector(BoxExten.X, BoxExten.Y, 0.f) : BoxExten;
        FVector FinalLeashBoxExten = bOnlyDraw2D ? FVector(LeashBoxExten.X, LeashBoxExten.Y, 0.f) : LeashBoxExten;
        FVector Center = TerritoryActor.GetActorLocation() + TerritoryActor.GetActorRotation().RotateVector(BoxLocationOffset);
        System::DrawDebugBox(Center, FinalBoxExten, DebugColor, FRotator(0.f, BoxRotationYaw, 0.f), 0.f, Thickness);
        System::DrawDebugBox(Center, FinalLeashBoxExten, LeashDebugColor, FRotator(0.f, BoxRotationYaw, 0.f), 0.f, Thickness);
    }
#endif
#endif
}
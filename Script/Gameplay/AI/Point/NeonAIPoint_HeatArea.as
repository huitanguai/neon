UCLASS(meta = (DisplayName = "热力区域"))
class ANeonAIPoint_HeatArea : ANeonAIPointBase
{
    UPROPERTY(DefaultComponent, Attach = Root)
    USphereComponent AreaRange;

    default AreaRange.bHiddenInGame = true;

    // Exclusion radius (editor visualization only)
    UPROPERTY(EditAnywhere, Category = "Config", Meta = (ClampMin = "0.0", UIMin = "0.0"))
    float AreaRadius = 1000.f;

    UPROPERTY(EditAnywhere, Category = "Config", DisplayName = "热区乘数")
    float HeatMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, Category = "Config", DisplayName = "热区默认状态")
    bool bState = true;

    UPROPERTY(EditAnywhere, Category = "Config", DisplayName = "热区Tag")
    FGameplayTag HeatAreaTag;

    UFUNCTION(BlueprintOverride)
    void ConstructionScript()
    {
        if (IsValid(AreaRange))
        {
            AreaRange.SetSphereRadius(Math::Max(0.f, AreaRadius));
            AreaRange.SetCollisionEnabled(ECollisionEnabled::NoCollision);
            AreaRange.SetHiddenInGame(true);
        }
    }

    bool CanRegisterToPointSubsystem() const override
    {
        return Super::CanRegisterToPointSubsystem() && AreaRadius > 0.f;
    }


    float GetAreaRadius() const
    {
        return Math::Max(0.f, AreaRadius);
    }

    float GetHeatMultiplier() const
    {
        return HeatMultiplier;
    }

    void SetNewState(bool InState)
    {
        bState = InState;
        Log(f"{HeatAreaTag.ToString()} 热区状态改变为 {bState}");
    }

    bool IsHeatAreaValid() const
    {
        return bState;
    }

    FGameplayTag GetHeatAreaTag() const
    {
        return HeatAreaTag;
    }

}

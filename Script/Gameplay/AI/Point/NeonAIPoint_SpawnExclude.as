UCLASS(meta = (DisplayName = "Neon AI Spawn Exclude Point"))
class ANeonAIPoint_SpawnExclude : ANeonAIPointBase
{
    UPROPERTY(DefaultComponent, Attach = Root)
    USphereComponent ExcludeRange;

    default ExcludeRange.bHiddenInGame = true;

    // Spawn types affected by this exclusion point (empty = no effect)
    UPROPERTY(EditAnywhere, Category = "SpawnExclude")
    TSet<ENeonAISpawnType> ExcludeSpawnTypes;

    // Exclusion radius (editor visualization only)
    UPROPERTY(EditAnywhere, Category = "SpawnExclude", Meta = (ClampMin = "0.0", UIMin = "0.0"))
    float ExcludeRadius = 1000.f;

    UFUNCTION(BlueprintOverride)
    void ConstructionScript()
    {
        if (IsValid(ExcludeRange))
        {
            ExcludeRange.SetSphereRadius(Math::Max(0.f, ExcludeRadius));
            ExcludeRange.SetCollisionEnabled(ECollisionEnabled::NoCollision);
            ExcludeRange.SetHiddenInGame(true);
        }
    }

    bool CanRegisterToPointSubsystem() const override
    {
        return Super::CanRegisterToPointSubsystem() && !ExcludeSpawnTypes.IsEmpty() && ExcludeRadius > 0.f;
    }

    bool IsSpawnTypeExcluded(ENeonAISpawnType SpawnType) const
    {
        if (ExcludeSpawnTypes.IsEmpty())
        {
            return false;
        }
        return ExcludeSpawnTypes.Contains(SpawnType);
    }

    float GetExcludeRadius() const
    {
        return Math::Max(0.f, ExcludeRadius);
    }
}

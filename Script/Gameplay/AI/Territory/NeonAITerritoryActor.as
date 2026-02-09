class ANeonAITerritoryActor_AS : ANeonAITerritoryActor
{
#if EDITOR
#if EDITORONLY_DATA
    UPROPERTY(DefaultComponent)
    UNeonAITerritoryDebugComponent DebugComponent;

    UPROPERTY(DefaultComponent)
    UBillboardComponent BillboardComponent;
#endif
#endif

	// 目标在领地范围内吗
    UFUNCTION(BlueprintOverride)
    bool K2_InTerritory(AActor TargetActor) const
    {
        for (UNeonAISubTerritoryConfigInstance ConfigInstance : TerritoryConfig.SubTerritoryConfigInstances)
        {
            if (!IsValid(ConfigInstance))
            {
                continue;
            }

            if (ConfigInstance.InSubTerritory(this, TargetActor))
            {
                return true;
            }
        }

        return false;
    }

	// 目标在领地牵引范围内吗
    UFUNCTION(BlueprintOverride)
    bool K2_InLeashTerritory(AActor TargetActor) const
    {
        for (UNeonAISubTerritoryConfigInstance ConfigInstance : TerritoryConfig.SubTerritoryConfigInstances)
        {
            if (!IsValid(ConfigInstance))
            {
                continue;
            }

            if (ConfigInstance.InLeashSubTerritory(this, TargetActor))
            {
                return true;
            }
        }

        return false;
    }


    UFUNCTION(BlueprintOverride)
    void OnConstruction()
    {
        
#if EDITOR
#if EDITORONLY_DATA
        for (UNeonAISubTerritoryConfigInstance ConfigInstance :TerritoryConfig.SubTerritoryConfigInstances)
        {
            if (!IsValid(ConfigInstance))
            {
                continue;
            }

            ConfigInstance.CallDebug(this, 0.f);
        }
#endif
#endif

    }
}
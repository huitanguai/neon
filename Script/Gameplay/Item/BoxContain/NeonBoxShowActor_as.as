class ANeonBoxShowActor_as : ANeonBoxShowActor
{
    UPROPERTY(DefaultComponent, Attach = DefaultSceneRoot)
    UStaticMeshComponent EdgeHighLighting;

    UPROPERTY(Category = "Config")
    TObjectPtr<UMaterialInterface> StencilOutLine;

    bool HasMaterial = false;

    UFUNCTION(BlueprintOverride)
    void ShowEdgeHighLigh(bool bShow)
    {
        if(bShow)
        {
            int32 b = 26;
        }
        EdgeHighLighting.SetVisibility(bShow, true);
        if(bShow && !HasMaterial)
        {
           // StencilOutLine.Get()
            UMaterialInstanceDynamic DynamicStencilOutLine = Material::CreateDynamicMaterialInstance(StencilOutLine);
            HasMaterial = true;
            EdgeHighLighting.SetMaterial(0, DynamicStencilOutLine);
        }
    }
};
class ANeonLargeMap_MeshOnly : AActor
{
    private UScriptNeonMapComponent MapComponent;
    private bool bInit = false;

    UFUNCTION()
    void FindMapComponent()
    {
        AGameStateBase GameState = Gameplay::GetGameState();
        if(IsValid(GameState))
        {
           TArray<UScriptNeonMapComponent> MapComponents = LyraSystem::FindComponentsByClass(GameState,UScriptNeonMapComponent,true);
            if(MapComponents.Num() > 0)
            {
                MapComponent = MapComponents[0];
            }
        }
    }

    //单纯用作大地图显示的静态网格体，临时使用
    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if (bInit) return;

        if (!IsValid(MapComponent))
        {
            FindMapComponent();
        }

        if (IsValid(MapComponent) && IsValid(MapComponent.SourceTexture))
        {
            SetFOWTexture(n"SM_FogOfWar");
            SetFOWTexture(n"SM_Map");
            SetFOWTexture(n"SM_Rock");
            bInit = true;
        }
    }

    void SetFOWTexture(FName MeshName)
    {
        UStaticMeshComponent MeshComponent = GetComponent(UStaticMeshComponent, MeshName);
        if(IsValid(MeshComponent))
        {
            auto MaterialInstance = Cast<UMaterialInstanceDynamic>(MeshComponent.GetMaterial(0));
            if(!IsValid(MaterialInstance))
            {
                MaterialInstance = MeshComponent.CreateDynamicMaterialInstance(0);
            }

            MaterialInstance.SetTextureParameterValue(n"FOW", MapComponent.SourceTexture);
        }
    }
}
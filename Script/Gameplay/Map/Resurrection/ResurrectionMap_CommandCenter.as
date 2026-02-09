class AResurrectionMap_CommandCenter : AActor
{
    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent RootSceneComponent;

    // // Simple visuals for the command center marker; designers can swap meshes/widgets as needed.
    // UPROPERTY(DefaultComponent, Attach = RootSceneComponent)
    // UStaticMeshComponent MarkerMesh;

    // UPROPERTY(DefaultComponent, Attach = RootSceneComponent)
    // UWidgetComponent Widget;

    private TWeakObjectPtr<ANeonCommandCenterAS> TrackedCommandCenter;

    void SetSelected(bool bSelected)
    {
        if (bSelected)
        {
            Select();
        }
        else
        {
            DeSelect();
        }
    }

    UFUNCTION(BlueprintEvent)
    void Select() {}

    UFUNCTION(BlueprintEvent)
    void DeSelect() {}
}

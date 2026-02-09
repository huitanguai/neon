class ATaskItemDisplay : AActor
{
    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent SceneRoot;
    UPROPERTY(DefaultComponent, Attach = SceneRoot)
    UStaticMeshComponent ShowMesh;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        ShowMesh.SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }

    UFUNCTION(BlueprintCallable)
    void SetTaskItemDisplay(UStaticMesh Mesh, FVector Offset = FVector::ZeroVector)
    {
        ShowMesh.SetStaticMesh(Mesh);
        ShowMesh.SetRelativeLocation(Offset);
    }
};
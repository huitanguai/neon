class AResurrectionMap : AActor
{
    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent ResurrectionRootComponent;

    UPROPERTY(DefaultComponent,Attach = ResurrectionRootComponent)
    USceneCaptureComponent2D SceneCapture;

}

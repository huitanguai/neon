namespace Boss001BunkerLocationActor
{
    const FName ActorTag = n"Boss001BunkerLocationActor";
}

// Boss001标注障碍物位置Actor
UCLASS()
class ABoss001BunkerLocationActor_AS : AActor
{
    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent SceneComponent;
    
#if EDITOR
#if EDITORONLY_DATA
    UPROPERTY(DefaultComponent, AttachSocket = SceneComponent)
    UBillboardComponent BillboardComponent;

    UPROPERTY(DefaultComponent, AttachSocket = SceneComponent)
    UArrowComponent ArrowComponent;
#endif
#endif

    default Tags.Add(Boss001BunkerLocationActor::ActorTag);
}
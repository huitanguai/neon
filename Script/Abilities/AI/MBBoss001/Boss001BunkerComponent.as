// 处理生成障碍物生成的数据
struct FBoss001BunkerActorSpawnData
{
    // 标注障碍物位置的Actor
    UPROPERTY()
    TObjectPtr<ABoss001BunkerLocationActor_AS> BunkerLocationActor;
    // 生成的障碍物Actor
    UPROPERTY()
    TObjectPtr<ABoss001BunkerActor_AS> SpawnBunkerActor;
}

// Boss001处理障碍物生成销毁的组件
UCLASS()
class UBoss001BunkerComponent_AS : UActorComponent
{
    // 要生成障碍物的Actor类
    UPROPERTY()
    TSoftClassPtr<ABoss001BunkerActor_AS> BunkerActorClass;

    // 处理生成障碍物生成的数据
    UPROPERTY(NotEditable)
    TArray<FBoss001BunkerActorSpawnData> ActorSpawnDatas;

    UBoss001BunkerComponent_AS()
    {
        BunkerActorClass = ABoss001BunkerActor_AS;
    }

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        TArray<AActor> OutActors;
        Gameplay::GetAllActorsOfClassWithTag(ABoss001BunkerLocationActor_AS, Boss001BunkerLocationActor::ActorTag, OutActors);

        // 获取标注障碍物位置Actor
        for (AActor TempActor : OutActors)
        {
            FBoss001BunkerActorSpawnData SpawnData;
            SpawnData.BunkerLocationActor = Cast<ABoss001BunkerLocationActor_AS>(TempActor);

            if (!IsValid(SpawnData.BunkerLocationActor.Get()))
            {
                Warning(f"UBoss001BunkerComponent_AS::BeginPlay SpawnData.BunkerLocationActor Invalid!");
                continue;
            }
            
            ActorSpawnDatas.Add(SpawnData);
        }
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {

    }

    // 检查并生成障碍物Actor
    UFUNCTION(BlueprintCallable)
    void CheckAndSpawnBunkers()
    {
        for (FBoss001BunkerActorSpawnData& SpawnData : ActorSpawnDatas)
        {
            if (!IsValid(SpawnData.BunkerLocationActor.Get()))
            {
                Warning(f"UBoss001BunkerComponent_AS::CheckAndSpawnBunkers SpawnData.BunkerLocationActor Invalid!");
                continue;
            }

            // 所在标点的障碍物Actor还有效无需生成
            if (IsValid(SpawnData.SpawnBunkerActor.Get()))
            {
                continue;
            }

            TSubclassOf<ABoss001BunkerActor_AS> SpawnActorClass = System::LoadClassAsset_Blocking(BunkerActorClass);

            if (!SpawnActorClass.IsValid())
            {
                Warning(f"UBoss001BunkerComponent_AS::CheckAndSpawnBunkers SpawnActorClass Invalid! Spawn failed.");
                continue;
            }

            SpawnData.SpawnBunkerActor = SpawnActor(SpawnActorClass, SpawnData.BunkerLocationActor.Get().GetActorLocation(), SpawnData.BunkerLocationActor.Get().GetActorRotation());
        }
    }
}
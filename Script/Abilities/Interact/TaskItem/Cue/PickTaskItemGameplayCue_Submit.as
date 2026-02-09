class APickTaskItemGameplayCue_Submit : AGameplayCueNotify_Looping
{
    UPROPERTY(Category = "Neon")
    float SnapSpeed = 15;
    UPROPERTY(NotVisible)
    TWeakObjectPtr<USkeletalMeshComponent> PlayerMesh;
    UPROPERTY(NotVisible)
    TObjectPtr<ATaskItemDisplay> ItemActor;
    UStaticMesh ActorMesh;
    UTaskItemDefinition ItemData;
    FVector CurrentLocation;
    FRotator CurrentRotation;

    UFUNCTION(BlueprintOverride)
    void OnApplication(AActor Target, FGameplayCueParameters Parameters,
                       FGameplayCueNotify_SpawnResult SpawnResults)
    {
        //获取角色骨骼
        if(!IsValid(Cast<ALyraCharacter>(Target)))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Warning, f"{this.GetName()} :Player Not ALyraCharacter Net:{GetWorld().GetNetMode()}");
            return;
        }
        PlayerMesh = Cast<ALyraCharacter>(Target).Mesh;
        //获取展示物体
        if(!IsValid(Cast<UTaskItemDefinition>(Parameters.SourceObject.Get())))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Warning, f"{this.GetName()} :UTaskItemDefinition Net:{GetWorld().GetNetMode()}");
            return;
        }
        ItemData = Cast<UTaskItemDefinition>(Parameters.SourceObject.Get());
        if(!IsValid(ItemData.ItemMesh))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Warning, f"{this.GetName()} :ItemData.ItemMesh Net:{GetWorld().GetNetMode()}");
            return;
        }
        ActorMesh = ItemData.ItemMesh;

        TArray<AActor> AttachedActors;
        Target.GetAttachedActors(AttachedActors);
        for (AActor Child : AttachedActors)
        {
            if (Child.GetAttachParentSocketName() == ItemData.HoldSocketName && IsValid(Cast<ATaskItemDisplay>(Child)))
            {
                // 只要是挂在这个槽位上的视觉模型，一律清除
                Child.DestroyActor();
            }
        } 

        //创建物体
        FTransform TargetTransform = PlayerMesh.Get().GetSocketTransform(ItemData.HandSocketName);
        ItemActor = SpawnActor(ATaskItemDisplay,TargetTransform.GetLocation(), TargetTransform.Rotator());
        ItemActor.Get().SetTaskItemDisplay(ActorMesh, Parameters.Location);
        //附着到插槽
        ItemActor.Get().AttachToComponent(PlayerMesh.Get(), ItemData.HandSocketName);
    }

    UFUNCTION(BlueprintOverride)
    void OnRemoval(AActor Target, FGameplayCueParameters Parameters,
                   FGameplayCueNotify_SpawnResult SpawnResults)
    {
        if(IsValid(ItemActor.Get()))
        {
            ItemActor.Get().DestroyActor();
        }
    }
};
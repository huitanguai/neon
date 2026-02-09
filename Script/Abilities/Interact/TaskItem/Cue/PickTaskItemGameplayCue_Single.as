class APickTaskItemGameplayCue_Single : AGameplayCueNotify_Looping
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
        if(!IsValid(Cast<ALyraCharacter>(Target))) return;
        PlayerMesh = Cast<ALyraCharacter>(Target).Mesh;
        //获取展示物体
        if(!IsValid(Cast<UTaskItemDefinition>(Parameters.SourceObject.Get()))) return;
        ItemData = Cast<UTaskItemDefinition>(Parameters.SourceObject.Get());
        if(!IsValid(ItemData.ItemMesh)) return;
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
        

        if(Parameters.GameplayEffectLevel > 10)
        {
            //创建物体
            ItemActor = SpawnActor(ATaskItemDisplay);
            ItemActor.Get().SetTaskItemDisplay(ActorMesh, Parameters.Location);
            //附着到插槽
            ItemActor.Get().AttachToComponent(PlayerMesh.Get(), ItemData.HandSocketName);
        }
        else
        {
            //创建物体
            FTransform TargetTransform = Parameters.Instigator.Get().GetActorTransform();
            ItemActor = SpawnActor(ATaskItemDisplay,TargetTransform.GetLocation(), TargetTransform.Rotator());
            ItemActor.Get().SetTaskItemDisplay(ActorMesh, Parameters.Location);
            //附着到插槽
            EAttachmentRule AttachRule = EAttachmentRule::KeepWorld;
            ItemActor.Get().AttachToComponent(PlayerMesh.Get(), ItemData.HandSocketName, AttachRule);
            SetActorTickEnabled(true);
        }
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        //物品视觉吸附
        CurrentLocation = ItemActor.Get().RootComponent.RelativeLocation;
        CurrentLocation = Math::VInterpTo(CurrentLocation, FVector::ZeroVector, DeltaSeconds, SnapSpeed);
        ItemActor.Get().RootComponent.SetRelativeLocation(CurrentLocation);

        CurrentRotation = ItemActor.Get().RootComponent.RelativeRotation;
        CurrentRotation = Math::RInterpShortestPathTo(CurrentRotation, FRotator::ZeroRotator, DeltaSeconds, SnapSpeed);
        ItemActor.Get().RootComponent.SetRelativeRotation(CurrentRotation);

        if(CurrentLocation.Distance(FVector::ZeroVector) <= 1.f)
        {
            SetActorTickEnabled(false);
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnRemoval(AActor Target, FGameplayCueParameters Parameters,
                   FGameplayCueNotify_SpawnResult SpawnResults)
    {
        SetActorTickEnabled(false);
        if(IsValid(ItemActor.Get()))
        {
            ItemActor.Get().DestroyActor();
        }
    }
};
class ABoxContainSpawnPointByID_as : ANeonBoxContainSpawnPoint
{   
    // 生成容器配置ID
    UPROPERTY(Category = "config", meta = (Tooltip = "参考表:/Game/Gameplay/DataTable/Item/DT_BoxContainData"))
	int32 ConfigID = -1;

    // 激活容器的ID
    UPROPERTY(Category = "config",  DisplayName = "ActorId")
	int32 ActivationID = -1;

    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent DefaultRoot;

    UPROPERTY(DefaultComponent, Attach=DefaultRoot, NotVisible)
    UChildActorComponent MeshComponent;

    int32 OldConfigID = -1;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        if(!HasAuthority()) return;
        SpawnItemInteract();
    }   
    
    void SpawnItemInteract()
    {
        MeshComponent.SetChildActorClass(nullptr);
        SetActorHiddenInGame(true);
        ANeonBoxContain BoxContain = Neon::CreateBoxContainByID(this, ConfigID, GetActorTransform(), this);
        ANeonBoxContain_as BoxContainAs = Cast<ANeonBoxContain_as>(BoxContain);
        if(IsValid(BoxContainAs))
        {
            BoxContainAs.SetActivationID(ActivationID);
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnConstructionAs(const FTransform& Transform)
    {
#if EDITOR
        if(ConfigID == OldConfigID)  return;
        OldConfigID = ConfigID;
        if(ConfigID <= 0) 
        {
            MeshComponent.SetChildActorClass(nullptr);
            return;
        }
        ConstructionCustomComponents();
#endif EDITOR
        
    }


    void ConstructionCustomComponents()
    {
        FBoxContainData BoxContainData = FBoxContainData();
        bool HasGet = Neon::GetFBoxContainDataByID( ConfigID, BoxContainData);
        if(!HasGet)
        {
            MeshComponent.SetChildActorClass(nullptr);
            return;
        }
        MeshComponent.SetChildActorClass(BoxContainData.MeshBlueprint);
        MeshComponent.AttachToComponent(RootComponent, NAME_None, EAttachmentRule::KeepRelative);
        MeshComponent.SetRelativeLocation(BoxContainData.MeshOffset);
        MeshComponent.SetRelativeScale3D(BoxContainData.MeshScale);
        MeshComponent.SetHiddenInGame(true);
        SetActorHiddenInGame(true);
    }

};
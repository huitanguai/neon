class APickupItemSpawnPointByID_as : APickupItemSpawnPoint
{   
    // 道具ID
    UPROPERTY(Category = "config")
	int32 ItemID = -1;

    // 动态给与的行为ID
    UPROPERTY(Category = "config",  DisplayName = "ActionID",  meta = (Tooltip = "参考表:/Game/Gameplay/Item/Action/ID_InteractAction'"))
	int32 ActionID = -1;

    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent DefaultRoot;

    UPROPERTY(DefaultComponent, Attach=DefaultRoot, NotVisible)
    UStaticMeshComponent MeshComponent;

    int32 OldConfigID = -1;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        if(!HasAuthority()) return;
        SpawnItemInteract();
    }   
    
    void SpawnItemInteract()
    {
        MeshComponent.SetStaticMesh(nullptr);
        SetActorHiddenInGame(true);
        ANeonItemInteract ItemInteract = Neon::CreateItemInteractByID(this, ItemID, GetActorTransform());
        if(ActionID > 0)
        {
            ItemInteract.SetDynamicInteractActionID(ActionID);
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnConstructionAs(const FTransform& Transform)
    {
#if EDITOR
        if(ItemID == OldConfigID)  return;
        OldConfigID = ItemID;
        if(ItemID <= 0) 
        {
            MeshComponent.SetStaticMesh(nullptr);
            return;
        }
        ConstructionCustomComponents();
#endif EDITOR
        
    }


    void ConstructionCustomComponents()
    {
        FItemData ItemData = FItemData();
        bool HasGet = Neon::GetFItemDataByItemID(ItemID, ItemData);
        if(!HasGet)
        {
            MeshComponent.SetStaticMesh(nullptr);
            return;
        }
        UStaticMesh MeshAsset = System::LoadAsset_Blocking(ItemData.DisplayMesh);
        if(nullptr == MeshAsset)
        {
            return;
        }
        UStaticMesh Mesh = Cast<UStaticMesh>(MeshAsset);
        MeshComponent.SetStaticMesh(Mesh);
        MeshComponent.SetRelativeLocation(ItemData.ItemMeshOffset);
        MeshComponent.SetRelativeScale3D(ItemData.ItemMeshScale);
        MeshComponent.SetHiddenInGame(true);
        SetActorHiddenInGame(true);
    }

};
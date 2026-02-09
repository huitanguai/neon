UCLASS(meta = (DisplayName = "设置收集品数据"))
class UInteractAction_SetCollectItemData_as : UInteractActionBase
{   
    UPROPERTY()
    TSoftObjectPtr<UStaticMesh> ItemStaticMesh = nullptr;

    UPROPERTY()
    FTransform ItemStaticTransform;

    UPROPERTY()
    int32 RenderCustomDepthValue = 10;

    UPROPERTY()
    TSoftClassPtr<UUserWidget> WidgetClass = nullptr;

    UPROPERTY()
    TSoftObjectPtr<UMaterialInterface> WidgetMaterial = nullptr;

    UPROPERTY()
    FTransform WidgetTransform;

    UPROPERTY()
    EWidgetSpace WidgetSpace = EWidgetSpace::Screen;

    UPROPERTY()
    FVector2D RenderScale = FVector2D(1, 1);

    UPROPERTY()
    FVector2D Translation = FVector2D(0, 0);

    UPROPERTY()
    TSoftObjectPtr<UStaticMesh> EdgeHighLightingMesh = nullptr;

    UPROPERTY()
    TSoftObjectPtr<UMaterialInterface> EdgeHighLightingMaterial = nullptr;

    UFUNCTION(BlueprintOverride)
    void InitAs(ANeonItemInteractBase ItemInteract)
    {
        if(nullptr == ItemInteract) return;
        ENetMode NetMode = ItemInteract.GetWorld().GetNetMode();
        ANeonItemInteract_CollectGeneral_as CollectItem = Cast<ANeonItemInteract_CollectGeneral_as>(ItemInteract);
        if(nullptr == CollectItem) return;
        if(NetMode != ENetMode::NM_DedicatedServer)
        {
            DotarDoNoDSInitData(CollectItem);
        }
        DoSetInitData(CollectItem);
    }

    private void DotarDoNoDSInitData(ANeonItemInteract_CollectGeneral_as CollectItem)
    {
        TSubclassOf<UUserWidget> WClass = System::LoadClassAsset_Blocking(WidgetClass);
        if (!WClass.IsValid())
        {
            Log(f"UInteractAbilityAction_CreateWidgetCompForInteractItem::DoSetNoDsInitData WidgetClass Invalid! Spawn failed.");
            return;
        }
        UMaterialInterface WidgetMaterialAsset = System::LoadAsset_Blocking(WidgetMaterial);
        if(nullptr == WidgetMaterialAsset)
        {
            Log(f"UInteractAbilityAction_CreateWidgetCompForInteractItem::DoSetNoClientInitData WidgetMaterial Invalid! Spawn failed.");
            return;
        }
        auto _World = FAngelscriptGameThreadScopeWorldContext(CollectItem.GetWorld());
        ALyraPlayerController PlayerController = TaskUtil::GetPlayerController();
        if(nullptr == PlayerController) return;
        auto UserWidget = WidgetBlueprint::CreateWidget(WClass, PlayerController);
        if(nullptr == UserWidget) return;
        UserWidget.SetRenderScale(RenderScale);
        UserWidget.SetRenderTranslation(Translation);
        CollectItem.SetCollectGeneralWidgetComp(UserWidget, WidgetSpace, WidgetMaterialAsset, WidgetTransform);
    }

    private void DoSetInitData(ANeonItemInteract_CollectGeneral_as CollectItem)
    {
        UStaticMesh ItemStaticMeshAsset = System::LoadAsset_Blocking(ItemStaticMesh);
        if(nullptr == ItemStaticMeshAsset)
        {
            Log(f"UInteractAbilityAction_CreateWidgetCompForInteractItem::DoSetNoClientInitData ItemStaticMesh Invalid! Spawn failed.");
            return;
        }
        CollectItem.SetCollectGeneralItemStaticMeshComp(ItemStaticMeshAsset, RenderCustomDepthValue, ItemStaticTransform);

        UStaticMesh EdgeHighLightingMeshAsset = System::LoadAsset_Blocking(EdgeHighLightingMesh);
        if(nullptr == EdgeHighLightingMeshAsset)
        {
            Log(f"UInteractAbilityAction_CreateWidgetCompForInteractItem::DoSetNoClientInitData EdgeHighLightingMesh Invalid! Spawn failed.");
            return;
        }
        UMaterialInterface EdgeHighLightingMaterialAsset = System::LoadAsset_Blocking(EdgeHighLightingMaterial);
        if(nullptr == EdgeHighLightingMaterialAsset)
        {
            Log(f"UInteractAbilityAction_CreateWidgetCompForInteractItem::DoSetNoClientInitData EdgeHighLightingMaterial Invalid! Spawn failed.");
            return;
        }
        CollectItem.SetCollectGeneraldgeHighLightingComp(EdgeHighLightingMeshAsset, EdgeHighLightingMaterialAsset, ItemStaticTransform);

    }
};
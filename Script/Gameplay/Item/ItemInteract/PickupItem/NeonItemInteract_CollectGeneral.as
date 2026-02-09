class ANeonItemInteract_CollectGeneral_as : ANeonItemInteract_as
{


	FTimerHandle CheckWidgetCompHandle;
    
    UPROPERTY(DefaultComponent, Attach = DefaultRoot)
    UStaticMeshComponent StaticItem;
    
    // UPROPERTY(DefaultComponent, Attach = StaticItem)
    // UStaticMeshComponent LightBloom;

    UPROPERTY(DefaultComponent, Attach = StaticItem)
    UWidgetComponent ItemUI;

    UPROPERTY(DefaultComponent, Attach = DefaultRoot)
    UStaticMeshComponent EdgeHighLighting;

    UPROPERTY(Category = "Config")
    TObjectPtr<UMaterialInterface> StencilOutLine;

    UPROPERTY(NotVisible)
    TObjectPtr<UMaterialInterface> CacheStencilOutLine;

	float LightBeamRadius = 1000.f;
    
    float LightBeamRadiusSquare = 1000000.f;

    bool bInLightBeamRadius = false;

    bool HasMaterial = false;
    

	UFUNCTION(BlueprintOverride)
	void OnRep_CustomIDAs(const int32& OldValue)
    {
        SetLightBeamVisible(false);
    }

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
        ACharacter Character = Gameplay::GetPlayerCharacter(0);
        if (!IsValid(Character)) return;
        float Dist = (Character.GetActorLocation() - GetActorLocation()).SizeSquared2D();
        if(!bInLightBeamRadius && Dist <= LightBeamRadiusSquare)
        {
            ShowLightBeam();
            bInLightBeamRadius = true;
        }
        if(bInLightBeamRadius && Dist > LightBeamRadiusSquare)
        {
            HideLightNeam();
            bInLightBeamRadius = false;
        }
	}

    void SetCollectGeneralWidgetComp(UUserWidget Widget, EWidgetSpace WidgetSpace, UMaterialInterface WidgetMaterial, FTransform WidgetTransform)
    {
        ItemUI.SetCollisionEnabled(ECollisionEnabled::NoCollision);
        ItemUI.SetWidgetSpace(WidgetSpace);
        ItemUI.SetWidget(Widget);
        ItemUI.SetRelativeTransform(WidgetTransform);
        ItemUI.SetMaterial(0, WidgetMaterial);
        UItemPickupTips pickupTips = Cast<UItemPickupTips>(Widget);
        if(IsValid(pickupTips))
        {
            pickupTips.ChangeIconAndBackground(GetID());
        }
    }

    void SetCollectGeneralItemStaticMeshComp( UStaticMesh ItemStaticMeshAsset, int32 RenderCustomDepthValue, FTransform ItemStaticTransform)
    {
        StaticItem.SetStaticMesh(ItemStaticMeshAsset);
        //StaticItem.SetRenderInDepthPass(true);
        StaticItem.SetRenderCustomDepth(true);
        StaticItem.SetCustomDepthStencilValue(RenderCustomDepthValue);
        StaticItem.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        StaticItem.SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility,ECollisionResponse::ECR_Block);
        StaticItem.SetRelativeTransform(ItemStaticTransform);
    }

    void SetCollectGeneraldgeHighLightingComp( UStaticMesh EdgeHighLightingMesh, UMaterialInterface EdgeHighLightingMaterial, FTransform ItemStaticTransform)
    {
        CacheStencilOutLine = EdgeHighLightingMaterial;
        EdgeHighLighting.SetStaticMesh(EdgeHighLightingMesh);
        EdgeHighLighting.SetCollisionEnabled(ECollisionEnabled::NoCollision);
        FBoxSphereBounds BoxSphereBound = StaticItem.GetBounds();
        FBoxSphereBounds EdgeBoxSphereBound = EdgeHighLighting.GetBounds();
        FVector Scale = FVector(1, 1, 1);
        Scale.X = EdgeBoxSphereBound.BoxExtent.X > 0 ? BoxSphereBound.BoxExtent.X / EdgeBoxSphereBound.BoxExtent.X : 1;
        Scale.Y = EdgeBoxSphereBound.BoxExtent.Y > 0 ? BoxSphereBound.BoxExtent.Y / EdgeBoxSphereBound.BoxExtent.Y : 1;
        Scale.Z = EdgeBoxSphereBound.BoxExtent.Z > 0 ? BoxSphereBound.BoxExtent.Z / EdgeBoxSphereBound.BoxExtent.Z : 1;
        Scale *= 1.1;
        EdgeHighLighting.SetRelativeTransform(ItemStaticTransform);
        EdgeHighLighting.SetRelativeScale3D(Scale);
        EdgeHighLighting.SetVisibility(false, true);
    }

    void SetLightBeamVisible(bool bValue)
    {
        //StaticItem.SetVisibility(bValue);
        // LightBloom.SetVisibility(bValue);
        ItemUI.SetVisibility(bValue);
    }

    void ShowLightBeam()
    {
        SetLightBeamVisible(true);
        if(!IndicatorWidget.IsValid()) return;
        UItemInteractHudNew_as ItemInteractUI = Cast<UItemInteractHudNew_as>(IndicatorWidget.Get());
        if(!IsValid(ItemInteractUI)) return;
        ItemInteractUI.SetVisibility(ESlateVisibility::Collapsed);
    }

    void HideLightNeam()
    {
        SetLightBeamVisible(false);
        if(!IndicatorWidget.IsValid()) return;
        UItemInteractHudNew_as ItemInteractUI = Cast<UItemInteractHudNew_as>(IndicatorWidget.Get());
        if(!IsValid(ItemInteractUI)) return;
        ItemInteractUI.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        ItemInteractUI.ShowFarIcon();
    }

    void ShowEdgeHighLighting(bool IsShow)
    {
        EdgeHighLighting.SetVisibility(IsShow, true);
        if(IsShow && !HasMaterial)
        {
           // StencilOutLine.Get()
            UMaterialInstanceDynamic DynamicStencilOutLine = Material::CreateDynamicMaterialInstance(CacheStencilOutLine);
            HasMaterial = true;
            EdgeHighLighting.SetMaterial(0, DynamicStencilOutLine);
        }
    }

    UFUNCTION(BlueprintOverride, Meta = (NoSuperCall))
    void ShowItemIcon()
    {
        ShowEdgeHighLighting(true);
        if(!Indicator.IsValid())
        {
            CreateIndicatorWidget();
        }
        else
        {
            if(!IndicatorWidget.IsValid()) return;
            UItemInteractHudNew_as ItemInteractUI = Cast<UItemInteractHudNew_as>(IndicatorWidget.Get());
            if(!IsValid(ItemInteractUI)) return;
            ItemInteractUI.SetUISourcePos(GetActorLocation());
            ItemInteractUI.SetIsChangeFarNear(false);
            ItemInteractUI.ShowFarIcon();
            LightBeamRadiusSquare = LightBeamRadius * LightBeamRadius;
            bInLightBeamRadius = false;
            SetActorTickEnabled(true);
            ItemInteractUI.ChangeIcon( GetID(), IsFull(Gameplay::GetPlayerCharacter(0)), this);
            UItemPickupTips pickupTips = Cast<UItemPickupTips>(ItemUI.GetWidget());
            if(IsValid(pickupTips))
            {
                pickupTips.Show();
            }
        }
    }

    UFUNCTION(BlueprintOverride, Meta = (NoSuperCall))
    void HideItemIcon()
    {
        ShowEdgeHighLighting(false);
        if(!IndicatorWidget.IsValid()) return;
        UItemInteractHudNew_as ItemInteractUI = Cast<UItemInteractHudNew_as>(IndicatorWidget.Get());
        if(!IsValid(ItemInteractUI)) return;
        ItemInteractUI.EndIcon();
        //ItemInteractUI.SetVisibility(ESlateVisibility::Collapsed);
        SetActorTickEnabled(false);
        SetLightBeamVisible(false);
        UItemPickupTips pickupTips = Cast<UItemPickupTips>(ItemUI.GetWidget());
        if(IsValid(pickupTips))
        {
            pickupTips.Hide();
        }
    }

    UFUNCTION(BlueprintOverride, Meta = (NoSuperCall))
    void ShowInteractUI()
    {
         SetLightBeamVisible(false);
        if(!Indicator.IsValid())
        {
            CreateIndicatorWidget();
        }
        else
        {
            if(!IndicatorWidget.IsValid()) return;
            UItemInteractHudNew_as ItemInteractUI = Cast<UItemInteractHudNew_as>(IndicatorWidget.Get());
            if(!IsValid(ItemInteractUI)) return;
            ItemInteractUI.SetUISourcePos(GetActorLocation());
            ItemInteractUI.ShowInteract();
            ItemInteractUI.ChangeIcon(GetID(), IsFull(Gameplay::GetPlayerCharacter(0)), this);

        }
    }

    UFUNCTION(BlueprintOverride, Meta = (NoSuperCall))
    void HideInteractUI()
    {
        if(!IndicatorWidget.IsValid()) return;
        UItemInteractHudNew_as ItemInteractUI = Cast<UItemInteractHudNew_as>(IndicatorWidget.Get());
        if(!IsValid(ItemInteractUI)) return;
        ItemInteractUI.HideInteract();
        ItemInteractUI.ShowFarIcon();
        ShowLightBeam();
    }
}
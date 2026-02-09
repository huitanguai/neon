class ANeonLargeMap_Player : AActor
{
    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent LargeMapRootComponent;

    UPROPERTY(DefaultComponent,Attach = LargeMapRootComponent)
    UStaticMeshComponent CoreCube;

    UPROPERTY(DefaultComponent,Attach = LargeMapRootComponent)
    UStaticMeshComponent SideCube_Left;

    UPROPERTY(DefaultComponent,Attach = LargeMapRootComponent)
    UStaticMeshComponent SideCube_Right;

    UPROPERTY(DefaultComponent,Attach = LargeMapRootComponent)
    UStaticMeshComponent TopFrustum;

    UPROPERTY(DefaultComponent,Attach = LargeMapRootComponent)
    UStaticMeshComponent BottomFrustum;

    UPROPERTY()
    FLinearColor IconColor = FLinearColor::White;

    UPROPERTY()
    UMaterial Cube_Material;

    UPROPERTY()
    UMaterial Frustum_Material;

    UPROPERTY()
    FLinearColor ShadowDarken;


    UFUNCTION()
    void UpdatePlayerIconInfo(FLinearColor NewIconColor)
    {
        IconColor = NewIconColor;

        UMaterialInstanceDynamic MID_Cube = CoreCube.CreateDynamicMaterialInstance(0, Cube_Material);
        SideCube_Left.SetMaterial(0,MID_Cube);
        SideCube_Right.SetMaterial(0,MID_Cube);
        MID_Cube.SetVectorParameterValue(n"Color", IconColor);

        UMaterialInstanceDynamic MID_FrustumTop = TopFrustum.CreateDynamicMaterialInstance(0, Frustum_Material);
        MID_FrustumTop.SetVectorParameterValue(n"Color", IconColor);

        UMaterialInstanceDynamic MID_FrustumBottom = BottomFrustum.CreateDynamicMaterialInstance(0, Frustum_Material);
        FLinearColor ShadowColor = IconColor * ShadowDarken;
        MID_FrustumBottom.SetVectorParameterValue(n"Color", ShadowColor);
    }

}
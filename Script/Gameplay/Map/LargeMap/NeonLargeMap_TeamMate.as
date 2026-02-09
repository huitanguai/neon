class ANeonLargeMap_TeamMate : AActor
{

    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent LargeMapRootComponent;

    UPROPERTY(DefaultComponent,Attach = LargeMapRootComponent)
    UStaticMeshComponent CoreCube;

    UPROPERTY(DefaultComponent,Attach = LargeMapRootComponent)
    UStaticMeshComponent Axis;

    UPROPERTY()
    UMaterial Icon_Material;


    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        
    }

    UFUNCTION()
    void UpdateTeamMateIconInfo(FLinearColor NewIconColor)
    {
        UMaterialInstanceDynamic MID_Icon = CoreCube.CreateDynamicMaterialInstance(0, Icon_Material,n"Base");
        Axis.SetMaterial(0,MID_Icon);
        MID_Icon.SetVectorParameterValue(n"Color", NewIconColor);
    }
}
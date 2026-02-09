class AExcavatorLine : AActor
{
    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent DefaultSceneRoot;

    UPROPERTY(DefaultComponent, Attach = DefaultSceneRoot)
    USplineComponent SplineComponent;

    UPROPERTY(Category = "任务", DisplayName = "线mesh")
    UStaticMesh StaticMesh;

    UPROPERTY(Category = "任务", DisplayName = "线Material")
    UMaterialInstance LineMaterial;

    UPROPERTY(Category = "任务", DisplayName = "线缩放")
    float Scale = 1;
    TArray<USplineMeshComponent> SplineMeshList;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        //RefreshLine();
    }
    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        ClearLine();
    }

    UFUNCTION(BlueprintOverride)
    void ConstructionScript()
    {
        RefreshLine();
    }

    void RefreshLine()
    {
        ClearLine();
        int32 Num = SplineComponent.GetNumberOfSplinePoints() -1;
        for (int i= 0 ; i< Num; i++)
        {
            USplineMeshComponent NewComponent = GetSplineMeshComponent(i);

            FVector CurPoint = SplineComponent.GetLocationAtSplinePoint(i,ESplineCoordinateSpace::Local);
            FVector CurTangent =  FVector(180,0,0);//SplineComponent.GetTangentAtSplinePoint(i,ESplineCoordinateSpace::Local);

            FVector NextPoint = SplineComponent.GetLocationAtSplinePoint(i + 1,ESplineCoordinateSpace::Local);
            FVector NextTangent =  FVector(180,0,0);//SplineComponent.GetTangentAtSplinePoint(i + 1,ESplineCoordinateSpace::Local);
            NewComponent.SetStartAndEnd(CurPoint,CurTangent,NextPoint,NextTangent,true); 
            SplineMeshList.Add(NewComponent);
        }
        
    }

    USplineMeshComponent GetSplineMeshComponent(int32 Index)
    {
        USplineMeshComponent NewComponent;
        //USplineMeshComponent NewComponent = NewObject(this,USplineMeshComponent);
        //NewComponent.AttachToComponent(DefaultSceneRoot,NAME_None,EAttachmentRule :: SnapToTarget,EAttachmentRule ::KeepRelative);
        NewComponent = USplineMeshComponent::Create(this);
        NewComponent.SetMobility(EComponentMobility::Movable);
        NewComponent.AttachToComponent(DefaultSceneRoot);
        NewComponent.SetStaticMesh(StaticMesh);

        NewComponent.SetForwardAxis(ESplineMeshAxis::Z,true);
        NewComponent.SetMaterial(0,LineMaterial);
        NewComponent.SetEndScale(FVector2D ( Scale , Scale ),true);
        NewComponent.SetStartScale(FVector2D ( Scale , Scale ),true);
        return NewComponent;
    }

    void SetPointWorldLocation(int PointIndex,FVector Point)
    {
        SplineComponent.SetLocationAtSplinePoint(PointIndex,Point,ESplineCoordinateSpace::World,true);
        RefreshLine();
    }

    void ClearLine()
    {
        for(auto Value : SplineMeshList)
        {
            Value.DestroyComponent(Value);
        }
        SplineMeshList.Empty();
    }


}
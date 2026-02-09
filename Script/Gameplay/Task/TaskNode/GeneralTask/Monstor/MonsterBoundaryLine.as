class AMonsterBoundaryLine : ANeonTaskBoundaryBase
{
    TArray<FVector2D> PointList;

    UPROPERTY()
    APostProcessVolume PVolumeActor;

    UPROPERTY(EditAnywhere)
    int32 ActorID;

    int32 CurIndex = 0;
    bool bIsInClient = false;
    int32 TaskTickIndex = 0;

    
    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        BuildBoundaryFromSpline();

        // 调试绘制
        // DrawDebugBoundary(); 
    }

    // --- 核心功能 1: 从样条线构建点集 ---
    void BuildBoundaryFromSpline()
    {
        //如果没有点则返回Empty
        PointList.Empty();
        if (SplineComponent == nullptr) return;

        //获取数组内至少有多少个点
        int32 NumPoints = SplineComponent.GetNumberOfSplinePoints();
        for (int32 i = 0; i < NumPoints; i++)
        {
            // 获取世界坐标
            FVector WorldPos = SplineComponent.GetLocationAtSplinePoint(i, ESplineCoordinateSpace::World);
            // 我们只需要水平面坐标 (X, Y)
            PointList.Add(FVector2D(WorldPos.X, WorldPos.Y));
        }
    }


    // --- 核心功能 2: 判断点是否在区域内 (PNPOLY 算法) ---
    // 输入: CheckPos (通常是玩家或怪物的世界坐标)
    // 输出: true 在内部, false 在外部
    bool IsPointInPolygon(FVector CheckPos)
    {
        // 如果点少于3个，无法构成多边形
        if (PointList.Num() < 3) return false;

        FVector2D P(CheckPos.X, CheckPos.Y);
        bool bInside = false;
        int32 Count = PointList.Num();

        // 射线法：从该点向任意方向发射射线，计算与多边形边的交点个数
        // 奇数个交点 = 在内部，偶数个交点 = 在外部
        int32 j = Count - 1; // j 是上一个顶点
        for (int32 i = 0; i < Count; i++)
        {
            // 检查点是否在由顶点 i 和 j 构成的线段的 Y 范围之间
            if (((PointList[i].Y > P.Y) != (PointList[j].Y > P.Y)) &&
                // 计算交点的 X 坐标是否在点的右侧
                (P.X < (PointList[j].X - PointList[i].X) * (P.Y - PointList[i].Y) / (PointList[j].Y - PointList[i].Y) + PointList[i].X))
            {
                bInside = !bInside;
            }
            j = i; // 保存当前点作为下一次循环的“上一个点”
        }

        return bInside;
    }

    bool IsPointInPolygon(FVector2D CheckPoint)
    {
        bool bInside = false;
        int32 Count = PointList.Num();

        // 射线法：从该点向任意方向发射射线，计算与多边形边的交点个数
        // 奇数个交点 = 在内部，偶数个交点 = 在外部
        int32 j = Count - 1; // j 是上一个顶点
        for (int32 i = 0; i < Count; i++)
        {
            // 检查点是否在由顶点 i 和 j 构成的线段的 Y 范围之间
            if (((PointList[i].Y > CheckPoint.Y) != (PointList[j].Y > CheckPoint.Y)) &&
                // 计算交点的 X 坐标是否在点的右侧
                (CheckPoint.X < (PointList[j].X - PointList[i].X) * (CheckPoint.Y - PointList[i].Y) / (PointList[j].Y - PointList[i].Y) + PointList[i].X))
            {
                bInside = !bInside;
            }
            j = i; // 保存当前点作为下一次循环的“上一个点”
        }

        return bInside;
    }


    // --- 辅助功能: 调试绘制 ---
    void DrawDebugBoundary()
    {
        for (int32 i = 0; i < PointList.Num(); i++)
        {
            FVector2D Start = PointList[i];
            FVector2D End = PointList[(i + 1) % PointList.Num()]; // 闭环连接到第一个点
            
            System::DrawDebugLine(
                FVector(Start.X, Start.Y, GetActorLocation().Z),
                FVector(End.X, End.Y, GetActorLocation().Z),
                FLinearColor::Red, 
                10.0f, // 持续时间
                5.0f   // 线条厚度
            );
        }
    }
    
    
    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        // 假设我们检查玩家位置
        APawn PlayerPawn = Gameplay::GetPlayerPawn(0);
        if (PlayerPawn != nullptr)
        {
            bool bIsInside = IsPointInPolygon(PlayerPawn.GetActorLocation());

            if (bIsInside)
            {
                // 在区域内：例如开启后处理
                if (PVolumeActor != nullptr) PVolumeActor.bEnabled = true;
                // Print("Player is INSIDE", 0.0f);
            }
            else
            {
                // 在区域外
                if (PVolumeActor != nullptr) PVolumeActor.bEnabled = false;
            }
        }
    }

    bool IsAnyActorInBoundary(const TArray<AActor>& ActorToCheck)
    {
        if(PointList.Num() < 3) return false;

        for(AActor Actor : ActorToCheck)
        {
            if(Actor == nullptr) continue;

            //获取Actor位置
            FVector Loc = Actor.GetActorLocation();
            FVector2D CheckPoint = FVector2D(Loc.X,Loc.Y);

            if(IsPointInPolygon(CheckPoint))
            {
                return true;
            }
        }
        return false;
    }
}
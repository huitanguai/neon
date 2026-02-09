struct FNeonAIPointEntry
{
    ANeonAIPointBase PointActor;
    int32 ID = -1;
}

struct FNeonAIPointSet
{
    TSubclassOf<ANeonAIPointBase> PointClass;
    TArray<FNeonAIPointEntry> Points;
}

mixin TArray<ANeonAIPointBase> ToPointActorArray(FNeonAIPointSet PointSet)
{
    TArray<ANeonAIPointBase> PointActors;
    for (const auto& PointEntry : PointSet.Points)
    {
        if (IsValid(PointEntry.PointActor))
        {
            PointActors.Add(PointEntry.PointActor);
        }
    }
    return PointActors;
}

class UNeonAIPointSubsystem : UScriptWorldSubsystem
{
    UFUNCTION(BlueprintOverride)
    bool ShouldCreateSubsystem(UObject Outer) const
    {
        return true;
    }

    UFUNCTION(BlueprintOverride)
    void Initialize()
    {
        Log("NeonAI Point Subsystem Initialize");
    }

    UFUNCTION(BlueprintOverride)
    void Deinitialize()
    {
        Log("NeonAI Point Subsystem Deinitialize");
        for (const auto& PointSet : PointSets)
        {
            for (const auto& PointEntry : PointSet.Points)
            {
                UnregisterPointWithID(PointEntry.ID);
            }
        }
        IDGenerator = -1;
        PointClassToIndex.Reset();
        PointSets.Reset();
    }

    UFUNCTION(BlueprintOverride)
    void OnWorldBeginPlay()
    {

    }

    bool RegisterPoint(ANeonAIPointBase Point)
    {
        if (IsValid(Point))
        {
            const bool bAuthority = GetWorld().GetNetMode() != ENetMode::NM_Client;
            if (Point.GetID() >= 0 && bAuthority)
            {
                Log(f"{Point.GetName() : _<40} already registerd to point subsystem, id: {Point.GetID()}");
                return false;
            }
            Point.PreRegister();
            if (bAuthority)
            {
                Point.SetID(GetNextPointID());
            }
            else
            {
                if (Point.GetID() < 0)
                {
                    Log(f"{Point.GetName() : _<40} registerd to point subsystem failed, id: {Point.GetID()}");
                    return false;
                }
            }
            FVector PointLocation = Point.GetActorLocation();
            Log(f"{Point.GetName() : _<40} registerd to point subsystem, id: {Point.GetID()}, location: {PointLocation}");

            TSubclassOf<ANeonAIPointBase> PointClass = Point.GetClass();
            int32 PointSetIndex = -1;
            if (PointClassToIndex.Contains(PointClass))
            {
                PointSetIndex = PointClassToIndex[PointClass];
            }
            else
            {
                FNeonAIPointSet NewPointSet;
                NewPointSet.PointClass = PointClass;
                PointSets.Add(NewPointSet);
                PointSetIndex = PointSets.Num() - 1;
                PointClassToIndex.Add(PointClass, PointSetIndex);
            }
            
            FNeonAIPointEntry NewEntry;
            NewEntry.PointActor = Point;
            NewEntry.ID = Point.GetID();
            PointSets[PointSetIndex].Points.Add(NewEntry);
            NeonGrid::AddObjectToGrid(Grid, Point, Point.GetID());

            Point.PostRegister();
            return true;
        }
        return false;
    }

    bool UnregisterPoint(ANeonAIPointBase Point)
    {
        if (!IsValid(Point) || Point.GetID() < 0)
        {
            return false;
        }

        bool bSuccess = UnregisterPointWithID(Point.GetID());
        
        if (!bSuccess)
        {
            Log(f"{Point.GetName() : _<40} was not found in point subsystem for unregistering");
        }
        return bSuccess;
    }

    bool UnregisterPointWithID(int32 ID)
    {
        if (ID < 0)
        {
            return false;
        }

        for (int i = 0; i < PointSets.Num(); ++i)
        {
            FNeonAIPointSet& PointSet = PointSets[i];
            for (int j = 0; j < PointSet.Points.Num(); ++j)
            {
                if (PointSet.Points[j].ID == ID)
                {
                    ANeonAIPointBase PointActor = PointSet.Points[j].PointActor;
                    if (IsValid(PointActor))
                    {
                        PointActor.PreUnregister();
                    }
                    Log(f"Point with id {ID} unregistered from point subsystem");
                    PointSet.Points.RemoveAt(j);
                    NeonGrid::RemoveObjectFromGrid(Grid, ID);
                    if(IsValid(PointActor))
                    {
                        PointActor.SetID(-1);
                        PointActor.PostUnregister();
                    }
                    return true;
                }
            }
        }
        
        Log(f"Point with id {ID} was not found in point subsystem for unregistering");
        return false;
    }

    bool UpdatePoint(ANeonAIPointBase Point)
    {
        if (!IsValid(Point) || Point.GetID() < 0)
        {
            return false;
        }
        return NeonGrid::UpdateObjectInGrid(Grid, Point, Point.GetID());
    }

    TArray<ANeonAIPointBase> FindPoints(FVector Location, float Range, TSubclassOf<ANeonAIPointBase> PointClass)
    {
        // 距离小于0默认查找所有点
        if (Range < 0.f)
        {
            if (PointClass.IsValid())
            {
                return GetAllPointsByClass(PointClass);
            }
            else
            {
                return GetAllPoints();
            }
        }

        TArray<AActor> FoundActors;
        NeonGrid::FindNearbyObjectsInGrid(Grid, FVector2D(Location.X, Location.Y), Range, FoundActors);
        TArray<ANeonAIPointBase> FoundPoints;
        for (auto& FoundActor : FoundActors)
        {
            ANeonAIPointBase Point = Cast<ANeonAIPointBase>(FoundActor);
            if (IsValid(Point) && (PointClass == nullptr || Point.GetClass().IsChildOf(PointClass)))
            {
                FoundPoints.Add(Point);
            }
        }
        return FoundPoints;
    }

    TArray<ANeonAIPointBase> GetAllPointsByClass(TSubclassOf<ANeonAIPointBase> PointClass, bool bIncludeChildClasses = true)
    {
        if (!IsValid(PointClass))
        {
            return TArray<ANeonAIPointBase>();
        }

        if (bIncludeChildClasses)
        {
            TArray<ANeonAIPointBase> Result;
            for (const auto& PointSet : PointSets)
            {
                if (IsValid(PointSet.PointClass.Get()) && PointSet.PointClass.Get().IsChildOf(PointClass))
                {
                    Result.Append(PointSet.ToPointActorArray());
                }
            }
            return Result;
        }

        if (PointClassToIndex.Contains(PointClass))
        {
            int32 PointSetIndex = PointClassToIndex[PointClass];
            return PointSets[PointSetIndex].ToPointActorArray();
        }
        else
        {
            //Log(f"Point class {PointClass.Get().GetName()} was not found in point subsystem for finding");
        }
        return TArray<ANeonAIPointBase>();
    }

    TArray<ANeonAIPointBase> GetAllPoints()
    {
        TArray<ANeonAIPointBase> AllPoints;
        for (const auto& PointSet : PointSets)
        {
            AllPoints.Append(PointSet.ToPointActorArray());
        }
        return AllPoints;
    }
    
    int32 GetNextPointID()
    {
        IDGenerator++;
        return IDGenerator;
    }

    TArray<FNeonAIPointSet> PointSets;
    TMap<TSubclassOf<ANeonAIPointBase>, int32> PointClassToIndex;
    FNeonHierarchicalGrid2D Grid;

    private int32 IDGenerator = -1;
}

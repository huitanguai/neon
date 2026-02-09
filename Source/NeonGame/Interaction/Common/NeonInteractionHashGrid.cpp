
#include "NeonInteractionHashGrid.h"
#include "Interaction/Component/NeonInteractionComponent.h"


void FNeonInteractionHashGrid::Insert(UNeonInteractionComponent* InteractionComp)
{
    if (!InteractionComp)
    {
        return;
    }

    const FVector Location = InteractionComp->GetOwnerInteractLocation();
    FIntPoint CellPoint = WorldToGrid(Location);

    // 1. 添加到对应的桶里
    GridBuckets.FindOrAdd(CellPoint).Add(InteractionComp);

    // 2. 记录组件当前所在的格子
    ComponentToCellMap.Add(InteractionComp, CellPoint);
}

void FNeonInteractionHashGrid::Remove(UNeonInteractionComponent* InteractionComp)
{
    if (!InteractionComp)
    {
        return;
    }

    // 1. 查找组件所在的格子
    FIntPoint* FoundCell = ComponentToCellMap.Find(InteractionComp);
    if (FoundCell)
    {
        // 2. 从格子的数组中移除(使用 RemoveSwap 性能更好，因为顺序不重要)
        if (TArray<TWeakObjectPtr<UNeonInteractionComponent>>* Bucket = GridBuckets.Find(*FoundCell))
        {
            Bucket->RemoveSwap(InteractionComp);
            
            // 若格子为空, 清理, 掉以节省内存
            if (Bucket->Num() == 0)
            {
                GridBuckets.Remove(*FoundCell);
            }
        }

        // 3. 从追踪Map中移除
        ComponentToCellMap.Remove(InteractionComp);
    }
}

void FNeonInteractionHashGrid::Update(UNeonInteractionComponent* InteractionComp)
{
    if (!InteractionComp)
    {
        return;
    }

    const FVector NewLocation = InteractionComp->GetOwnerInteractLocation();
    FIntPoint NewCell = WorldToGrid(NewLocation);
    FIntPoint* OldCell = ComponentToCellMap.Find(InteractionComp);

    // 只有当格子发生变化时, 才执行重插操作
    if (!OldCell || *OldCell != NewCell)
    {
        Remove(InteractionComp);
        Insert(InteractionComp);
    }
}

void FNeonInteractionHashGrid::QueryRadius(const FVector& QueryLocation, float Radius, TArray<UNeonInteractionComponent*>& OutResults)
{
    // 1. 确定搜索的格子范围
    FIntPoint MinCell = WorldToGrid(QueryLocation-FVector(Radius));
    FIntPoint MaxCell = WorldToGrid(QueryLocation+FVector(Radius));

    float RadiusSq = Radius * Radius;

    // 2. 遍历覆盖到的所有格子
    for (int32 x = MinCell.X; x <= MaxCell.X; ++x)
    {
        for (int32 y = MinCell.Y; y <= MaxCell.Y; ++y)
        {
            if (auto* Bucket = GridBuckets.Find(FIntPoint(x, y)))
            {
                for (auto& WeakPtr : *Bucket)
                {
                    // 3. 检查有效性及精确距离
                    if (UNeonInteractionComponent* InteractionComp = WeakPtr.Get())
                    {
                        float DistSq = FVector::DistSquared(QueryLocation, InteractionComp->GetOwnerInteractLocation());
                        if (DistSq <= RadiusSq)
                        {
                            OutResults.AddUnique(InteractionComp);
                        }
                    }
                }
            }
        }
    }
}

void FNeonInteractionHashGrid::QueryRect(const FVector& QueryLocation, float Extent, TArray<UNeonInteractionComponent*>& OutResults)
{
    FIntPoint MinCell = WorldToGrid(QueryLocation - FVector(Extent));
    FIntPoint MaxCell = WorldToGrid(QueryLocation + FVector(Extent));

    for (int32 x = MinCell.X; x <= MaxCell.X; ++x)
    {
        for (int32 y = MinCell.Y; y <= MaxCell.Y; ++y)
        {
            if (auto* Bucket = GridBuckets.Find(FIntPoint(x, y)))
            {
                for (auto& WeakPtr : *Bucket)
                {
                    if (UNeonInteractionComponent* InteractionComp = WeakPtr.Get())
                    {
                        OutResults.AddUnique(InteractionComp);
                    }
                }
            }
        }
    }
}

void FNeonInteractionHashGrid::Clear()
{
    GridBuckets.Empty();
    ComponentToCellMap.Empty();
}
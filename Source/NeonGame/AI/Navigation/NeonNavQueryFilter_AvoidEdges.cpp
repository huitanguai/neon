// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/Navigation/NeonNavQueryFilter_AvoidEdges.h"
#include "AI/Navigation/NeonNavigationCommon.h"
#include "Detour/DetourNavMesh.h"
#include "NavMesh/RecastQueryFilter.h"

dtReal FEdgeAwareQueryFilter::getCost(const dtReal* pa, const dtReal* pb,
	const dtPolyRef prevRef, const dtMeshTile* prevTile, const dtPoly* prevPoly,
	const dtPolyRef curRef, const dtMeshTile* curTile, const dtPoly* curPoly,
	const dtPolyRef nextRef, const dtMeshTile* nextTile, const dtPoly* nextPoly) const
{
	//先获取基础 Cost
	dtReal baseCost = dtQueryFilter::getCost(pa, pb, prevRef, prevTile, prevPoly, curRef, curTile, curPoly, nextRef, nextTile, nextPoly);
	float multiplier = 1.0f;
	// 只考虑地面多边形和标记了边缘的Poly, 节省寻路开销
	if (curPoly && (curPoly->getType() == DT_POLYTYPE_GROUND) && (curPoly->flags & POLYFLAGS_EDGE_EXTRA_COST))
	{
		dtReal minEdgeDistSqr = AvoidRadiusDistSqr + 1.0f;
		// 遍历当前 Poly 的所有边
		for (int i = 0, j = (int)curPoly->vertCount - 1; i < (int)curPoly->vertCount; j = i++)
		{
			// 如果这一条边是边界 (没有邻居)
			if (curPoly->neis[j] == 0)
			{
				// 获取线段的两个顶点坐标
				const dtReal* va = &curTile->verts[curPoly->verts[j] * 3];
				const dtReal* vb = &curTile->verts[curPoly->verts[i] * 3];

				// 计算采样点到该边界线段的距离
				dtReal dSqr = NeonNavigationCommon::dtRealDistancePtSegSqr(pa, va, vb);
				if (dSqr < minEdgeDistSqr)
				{
					minEdgeDistSqr = dSqr;
				}
			}
		}
		// 如果距离小于阈值，计算渐进式惩罚
		if (minEdgeDistSqr < AvoidRadiusDistSqr)
		{
			// 线性插值：极近处惩罚为AvoidMultiplier+1倍，阈值边缘恢复为1倍
			float influence = 1.0f - (minEdgeDistSqr / AvoidRadiusDistSqr);
			multiplier = 1.0f + (influence * (AvoidMultiplier - 1));
		}
	}
	return baseCost * multiplier;
}

INavigationQueryFilterInterface* FEdgeAwareQueryFilter::CreateCopy() const
{
	return new FEdgeAwareQueryFilter(AvoidRadius, AvoidMultiplier);
}

void UNeonNavQueryFilter_AvoidEdges::InitializeFilter(const ANavigationData& NavData, const UObject* Querier, FNavigationQueryFilter& Filter) const
{
	// 调用父类完成 AreaCost 等基础设置
	Super::InitializeFilter(NavData, Querier, Filter);

	// 创建我们的自定义底层实现，并将当前蓝图类的变量（AvoidRadius, MaxEdgeMultiplier）传入
#if WITH_RECAST
	TSharedPtr<FEdgeAwareQueryFilter> CustomFilter = MakeShareable(new FEdgeAwareQueryFilter(AvoidRadius, MaxEdgeMultiplier));
	// 转换为基类接口指针
   // 如果这里报错，尝试使用 StaticCastSharedPtr
	TSharedPtr<INavigationQueryFilterInterface, ESPMode::ThreadSafe> InterfacePtr = StaticCastSharedPtr<INavigationQueryFilterInterface>(CustomFilter);
	Filter.SetFilterImplementation(InterfacePtr.Get());
	//Filter.SetFilterImplementation(CustomFilter);
#endif // WITH_RECAST
}


#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"


class UNeonInteractionComponent;

/** 极简2D空间哈希格网, 用于快速查找可交互物件 */
class FNeonInteractionHashGrid
{
public:
	// 网格单元尺寸应为最大交互半径的1-1.5倍
	FNeonInteractionHashGrid(float InCellSize = 800.f)
		: CellSize(InCellSize)
	{
	}

	/** 将组件插入网格 */
	void Insert(UNeonInteractionComponent* InteractionComp);

	/** 从网格中移除组件 */
	void Remove(UNeonInteractionComponent* InteractionComp);

	/** 更新组件位置(组件可移动) */
	void Update(UNeonInteractionComponent* InteractionComp);

	/** 矩形范围搜索 */
	void QueryRect(const FVector& QueryLocation, float Extent, TArray<UNeonInteractionComponent*>& OutResults);

	/** 圆形范围搜索(更精确, 适用于交互) */
	void QueryRadius(const FVector& QueryLocation, float Radius, TArray<UNeonInteractionComponent*>& OutResults);

	/** 清空所有数据 */
	void Clear();

private:
	// 将世界坐标转换为格网坐标
	FORCEINLINE FIntPoint WorldToGrid(const FVector& Loc) const
	{
		return FIntPoint(
			FMath::FloorToInt(Loc.X / CellSize),
			FMath::FloorToInt(Loc.Y / CellSize)
		);
	}
	
	// 网格单元尺寸
	float CellSize;

	// 存储单元: Key格网坐标(X,Y)  Value是该格子内的组件列表
	TMap<FIntPoint, TArray<TWeakObjectPtr<UNeonInteractionComponent>>> GridBuckets;

	// 辅助Map: 记录每个组件当前所在的格子，方便快速Remove和Update
	TMap<TWeakObjectPtr<UNeonInteractionComponent>, FIntPoint> ComponentToCellMap;
	
	// ToDo: 将TMap升级为RTree, 需要引入Boost相关依赖
	// typedef boost::geometry::model::point<double, 2, boost::geometry::cs::cartesian> point;
	// typedef boost::geometry::model::box<point> box;
	// class boost::geometry::index::rtree<value, boost::geometry::index::quadratic<16>> SearchTree;
	// SearchTree.query(boost::geometry::index::intersects(query_box), std::back_inserter(result));
};
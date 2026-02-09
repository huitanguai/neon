// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NavFilters/NavigationQueryFilter.h"
#include "Detour/DetourNavMeshQuery.h"
#include "NavMesh/RecastQueryFilter.h"
#include "NeonNavQueryFilter_AvoidEdges.generated.h"


class FEdgeAwareQueryFilter : public FRecastQueryFilter
{
protected:
	float AvoidRadius = 100.0f; // 靠近导航边界达到多少阈值的时候可以施加惩罚
	float AvoidMultiplier = 5.0f; // 完全贴边时对应的惩罚倍数
	float AvoidRadiusDistSqr = 10000.0f;

public:
	// 构造函数接收可配置参数
	FEdgeAwareQueryFilter(float InRadius, float InMultiplier)
		: FRecastQueryFilter()
		, AvoidRadius(InRadius)
		, AvoidMultiplier(InMultiplier)
	{
		AvoidRadiusDistSqr = AvoidRadius* AvoidRadius;
	}

	/// Returns cost to move from the beginning to the end of a line segment
	/// that is fully contained within a polygon.
	///  @param[in]		pa			The start position on the edge of the previous and current polygon. [(x, y, z)]
	///  @param[in]		pb			The end position on the edge of the current and next polygon. [(x, y, z)]
	///  @param[in]		prevRef		The reference id of the previous polygon. [opt]
	///  @param[in]		prevTile	The tile containing the previous polygon. [opt]
	///  @param[in]		prevPoly	The previous polygon. [opt]
	///  @param[in]		curRef		The reference id of the current polygon.
	///  @param[in]		curTile		The tile containing the current polygon.
	///  @param[in]		curPoly		The current polygon.
	///  @param[in]		nextRef		The reference id of the next polygon. [opt]
	///  @param[in]		nextTile	The tile containing the next polygon. [opt]
	///  @param[in]		nextPoly	The next polygon. [opt]
	virtual dtReal getCost(const dtReal* pa, const dtReal* pb,
		const dtPolyRef prevRef, const dtMeshTile* prevTile, const dtPoly* prevPoly,
		const dtPolyRef curRef, const dtMeshTile* curTile, const dtPoly* curPoly,
		const dtPolyRef nextRef, const dtMeshTile* nextTile, const dtPoly* nextPoly) const override;

	virtual INavigationQueryFilterInterface* CreateCopy() const override;
};


/**
 * 导航边缘过滤器
 */
UCLASS(Blueprintable)
class NEONGAME_API UNeonNavQueryFilter_AvoidEdges : public UNavigationQueryFilter
{
	GENERATED_BODY()
	
public:
	// 惩罚半径阈值（单位：厘米）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Avoidance")
	float AvoidRadius = 200.0f;

	// 边缘惩罚最大倍率（离墙最近时的倍率）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Avoidance", meta = (ClampMin = "1", UIMin = "1", ClampMax = "100", UIMax = "100"))
	float MaxEdgeMultiplier = 5.0f;

	// 重写初始化函数，将变量传给底层
	virtual void InitializeFilter(const ANavigationData& NavData, const UObject* Querier, FNavigationQueryFilter& Filter) const override;
};

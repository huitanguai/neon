#pragma once

#include "CoreMinimal.h"
#include "NeonAIDeliveryTypes.h"
#include "Engine/EngineTypes.h"
#include "NeonAIDeliveryTransformGenerator_ClusterNavigablePoint.generated.h"

class ANavigationData;

USTRUCT()
struct FNeonAIDeliveryClusterNavigablePointTransformPayLoad : public FNeonAIDeliveryTransformPayloadBase
{
	GENERATED_BODY()

	// 所属的中心点索引
	UPROPERTY()
	int32 ClusterIndex = -1;

	// 中心点位置
	UPROPERTY()
	FVector ClusterCenter = FAISystem::InvalidLocation;
};

UCLASS(DisplayName="Cluster Navigable Point")
class UNeonAIDeliveryTransformGenerator_ClusterNavigablePoint : public UNeonAIDeliveryTransformGenerator
{
	GENERATED_BODY()

public:

	// 中心点生成配置，该配置项可能会被Spawner配置覆盖
	UPROPERTY(EditAnywhere, Category="Cluster Generation|Legacy Sampling", meta=(ClampMin="1", UIMin="1", ClampMax="20", UIMax="20"))
	int32 MaxCenterPointAttempts = 10;

	// 中心点占据的空间大小
	UPROPERTY(EditAnywhere, Category="Cluster Generation", meta=(ClampMin="50.0", UIMin="50.0"))
	float MinCenterPointSpacing = 300.0f;

	// 中心点周围的圆形区域半径
	UPROPERTY(EditAnywhere, Category="Cluster Generation", meta=(ClampMin="50.0", UIMin="50.0"))
	float ClusterRadius = 1000.0f;

	// 是否使用自定义的中心点在导航网格上的投影扩展大小
	UPROPERTY(EditAnywhere, Category="Cluster Generation|Legacy Sampling", meta=(ClampMin="50.0", UIMin="50.0"))
	bool bUseCustomClusterCenterProjectNavExtent = false;

	// 自定义的中心点在导航网格上的投影扩展大小
	UPROPERTY(EditAnywhere, Category="Cluster Generation|Legacy Sampling", meta=(ClampMin="50.0", UIMin="50.0", EditCondition="bUseCustomClusterCenterProjectNavExtent", EditConditionHides))
	FVector ClusterCenterProjectNavExtent = FVector(50.f, 50.f, 250.f);

	// 每个中心点周围生成的点数量，该配置项可能会被Spawner配置覆盖
	// UPROPERTY(EditAnywhere, Category="Cluster Generation", meta=(ClampMin="1", UIMin="1", ClampMax="50", UIMax="50"))
	// int32 PointsPerCluster = 8;

	// 中心点内每个导航点的空间占据值（最小间距）
	UPROPERTY(EditAnywhere, Category="Cluster Generation", meta=(ClampMin="10.0", UIMin="10.0"))
	float PointSpacing = 100.0f;

	// 每个点的生成尝试次数（Legacy Sampling）
	UPROPERTY(EditAnywhere, Category="Cluster Generation|Legacy Sampling", meta=(ClampMin="5", UIMin="5", ClampMax="50", UIMax="50"))
	int32 MaxPointGenerationAttempts = 20;

	// 是否启用基于 Poly 的批量采样路径
	UPROPERTY(EditAnywhere, Category="Cluster Generation|Poly Sampling")
	bool bUseBatchPolySampling = true;

	// 批量采样最大候选 Poly 数量
	UPROPERTY(EditAnywhere, Category="Cluster Generation|Poly Sampling", meta=(ClampMin="16", UIMin="16", ClampMax="4096", UIMax="4096", EditCondition="bUseBatchPolySampling", EditConditionHides))
	int32 BatchMaxPolyCandidateCount = 256;

	// 批量采样最大尝试次数，<=0 时按 Poly 采样请求数自动估算（不依赖 Legacy 配置）
	UPROPERTY(EditAnywhere, Category="Cluster Generation|Poly Sampling", meta=(ClampMin="0", UIMin="0", ClampMax="10000", UIMax="10000", EditCondition="bUseBatchPolySampling", EditConditionHides))
	int32 BatchMaxSampleAttempts = 256;

	// 射线检测配置
	UPROPERTY(EditAnywhere, Category="Ground Detection")
	bool bEnableGroundMaterialFiltering = false;

	UPROPERTY(EditAnywhere, Category="Ground Detection", meta=(EditCondition="bEnableGroundMaterialFiltering"))
	TArray<TObjectPtr<UPhysicalMaterial>> AllowedGroundMaterials;

	UPROPERTY(EditAnywhere, Category="Ground Detection", meta=(EditCondition="bEnableGroundMaterialFiltering"))
	float GroundTraceDistance = 500.0f;

	UPROPERTY(EditAnywhere, Category="Ground Detection", meta=(EditCondition="bEnableGroundMaterialFiltering"))
	TEnumAsByte<ECollisionChannel> GroundTraceChannel = ECC_WorldStatic;

	// 导航连通性检查
	UPROPERTY(EditAnywhere, Category="Navigation Connectivity")
	bool bCheckNavigationConnectivity = false;

	UPROPERTY(EditAnywhere, Category="Navigation Connectivity", meta=(EditCondition="bCheckNavigationConnectivity"))
	float MaxNavigationPathLength = 5000.0f;

	UPROPERTY(EditAnywhere, Category="Navigation Connectivity", meta=(EditCondition="bCheckNavigationConnectivity"))
	bool bRequireConnectivityToCenter = true;

	// 是否过滤非主导航面
	UPROPERTY(EditAnywhere, Category="Region Filter")
	bool bFilterByMainRegion = true;

	// 是否允许临时导航面
	UPROPERTY(EditAnywhere, Category="Region Filter", meta=(EditCondition="bFilterByMainRegion", EditConditionHides))
	bool bAllowTempRegion = false;

	// 当主导航面查找失败时，是否在最后一次尝试回退到引擎原生投射逻辑
	UPROPERTY(EditAnywhere, Category="Region Filter", meta=(EditCondition="!bUseBatchPolySampling && bFilterByMainRegion", EditConditionHides))
	bool bFallbackToDefaultProjectionOnLastAttempt = false;

	// 生成失败后处理
	UPROPERTY(EditAnywhere, Category="FallBack")
	uint8 bAddCenterPointToClusterWhenPointGenerateFail : 1 = false;

	// Debug配置
	UPROPERTY(EditAnywhere, Category="Debug")
	bool bEnableDebugDraw = false;

	UPROPERTY(EditAnywhere, Category="Debug", meta=(EditCondition="bEnableDebugDraw"))
	float DebugDrawDuration = 30.0f;

	UPROPERTY(EditAnywhere, Category="Debug", meta=(EditCondition="bEnableDebugDraw"))
	bool bDrawCenterPointCandidates = true;

	UPROPERTY(EditAnywhere, Category="Debug", meta=(EditCondition="bEnableDebugDraw"))
	bool bDrawSuccessfulCenterPoints = true;

	UPROPERTY(EditAnywhere, Category="Debug", meta=(EditCondition="bEnableDebugDraw"))
	bool bDrawClusterPointCandidates = false;

	UPROPERTY(EditAnywhere, Category="Debug", meta=(EditCondition="bEnableDebugDraw"))
	bool bDrawSuccessfulClusterPoints = true;

	UPROPERTY(EditAnywhere, Category="Debug", meta=(EditCondition="bEnableDebugDraw"))
	bool bDrawGroundTraces = false;

	UPROPERTY(EditAnywhere, Category="Debug", meta=(EditCondition="bEnableDebugDraw"))
	bool bDrawConnectivityTests = false;

	UPROPERTY(EditAnywhere, Category="Debug", meta=(EditCondition="bEnableDebugDraw"))
	bool bDrawRingBoundaries = true;

	UPROPERTY(EditAnywhere, Category="Debug", meta=(EditCondition="bEnableDebugDraw"))
	bool bDrawClusterBoundaries = true;

	// Visual Log配置
	UPROPERTY(EditAnywhere, Category="Visual Log")
	bool bEnableVisualLog = false;

	UPROPERTY(EditAnywhere, Category="Visual Log", meta=(EditCondition="bEnableVisualLog"))
	bool bVLogCenterPoints = true;

	UPROPERTY(EditAnywhere, Category="Visual Log", meta=(EditCondition="bEnableVisualLog"))
	bool bVLogClusterPoints = true;

	UPROPERTY(EditAnywhere, Category="Visual Log", meta=(EditCondition="bEnableVisualLog"))
	bool bVLogFailedAttempts = false;

	UPROPERTY(EditAnywhere, Category="Visual Log", meta=(EditCondition="bEnableVisualLog"))
	bool bVLogConnectivityTests = false;

	UFUNCTION(BlueprintCallable)
	const TArray<FVector>& GetCenterPoints() const { return CachedClusterCenters; }

protected:
	virtual UStruct* GetPayloadType() const override { return FNeonAIDeliveryClusterNavigablePointTransformPayLoad::StaticStruct(); }
	virtual void GenerateTransform(UWorld* World, const FNeonAITransformGeneratorParam& Param, const FNeonAIDeliveryTransformPayloadProcessDelegate& ResultFunc) const override;
	virtual void Reset() override;

private:
	// 生成中心点
	bool GenerateClusterCenters(UWorld* World, const FNeonAITransformGeneratorParam& Param,
	                            ANavigationData* NavData, const FVector& NavExtent, TArray<FVector>& OutCenterPoints) const;

	// 围绕中心点生成导航点
	bool GeneratePointsAroundCenter(UWorld* World,
		const FNeonAITransformGeneratorParam& Param, ANavigationData* DefaultNavData, const FVector& DefaultNavExtent,
		const FVector& CenterPoint, int32 ClusterIndex, const FNeonAIDeliveryTransformPayloadProcessDelegate& ResultFunc) const;

	static bool GetNextAgentTypeAndAdvance(const FNeonAITransformGeneratorParam& Param, 
	                                       int32& InOutAgentIndex, int32& InOutAgentGenerated, 
	                                       FGameplayTag& OutType);

	void HandleGenerationFallback(const FVector& CenterPoint, int32 ClusterIndex, 
							  const FNeonAITransformGeneratorParam& Param,
							  int32& AgentIndex, int32& AgentAlreadyGenerated,
							  const FNeonAIDeliveryTransformPayloadProcessDelegate& ResultFunc);

	// 检查地面物理材质
	bool IsGroundMaterialValid(const UWorld* World, const FVector& Location) const;

	// 检查导航连通性
	bool IsNavigationConnected(UWorld* World, ANavigationData* NavData,
	                           const FVector& StartLocation, const FVector& TargetLocation) const;

	// Debug绘制函数
	void DrawDebugRingBoundaries(const UWorld* World, const FVector& Center, const float MinRadius, const float MaxRadius) const;
	void DrawDebugClusterBoundary(const UWorld* World, const FVector& ClusterCenter) const;
	void DrawDebugCenterPointCandidate(const UWorld* World, const FVector& Location, bool bSuccessful) const;
	void DrawDebugClusterPointCandidate(const UWorld* World, const FVector& Location, bool bSuccessful, int32 ClusterIndex) const;
	void DrawDebugGroundTrace(const UWorld* World, const FVector& StartLocation, const FVector& EndLocation, bool bHit, const FVector& HitLocation) const;
	void DrawDebugConnectivityTest(const UWorld* World, const FVector& StartLocation, const FVector& EndLocation, bool bConnected) const;

	mutable TArray<FVector> CachedClusterCenters;
}; 

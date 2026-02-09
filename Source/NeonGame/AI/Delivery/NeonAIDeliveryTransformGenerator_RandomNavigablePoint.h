#pragma once

#include "CoreMinimal.h"
#include "NeonAIDeliveryTypes.h"
#include "NeonAIDeliveryTransformGenerator_RandomNavigablePoint.generated.h"

class ANavigationData;

USTRUCT()
struct FNeonAIDeliveryRandomNavigablePointTransformPayLoad : public FNeonAIDeliveryTransformPayloadBase
{
	GENERATED_BODY()
};

UCLASS(DisplayName="Random Navigable Point")
class UNeonAIDeliveryTransformGenerator_RandomNavigablePoint : public UNeonAIDeliveryTransformGenerator
{
	GENERATED_BODY()

public:
	// 是否启用基于 Poly 的批量采样路径（开启后隐藏 Legacy Sampling 配置）
	UPROPERTY(EditAnywhere, Category="Generation|Poly Sampling")
	bool bUseBatchPolySampling = true;

	// Poly 采样最小点间距
	UPROPERTY(EditAnywhere, Category="Generation|Poly Sampling", meta=(ClampMin="10.0", UIMin="10.0", EditCondition="bUseBatchPolySampling && bCheckPointSpace", EditConditionHides))
	float BatchMinPointSpacing = 200.0f;

	// 批量采样最大候选 Poly 数量
	UPROPERTY(EditAnywhere, Category="Generation|Poly Sampling", meta=(ClampMin="16", UIMin="16", ClampMax="4096", UIMax="4096", EditCondition="bUseBatchPolySampling", EditConditionHides))
	int32 BatchMaxPolyCandidateCount = 256;

	// 批量采样最大尝试次数，<=0 时按 Poly 采样请求数自动估算（不依赖 Legacy 配置）
	UPROPERTY(EditAnywhere, Category="Generation|Poly Sampling", meta=(ClampMin="0", UIMin="0", ClampMax="10000", UIMax="10000", EditCondition="bUseBatchPolySampling", EditConditionHides))
	int32 BatchMaxSampleAttempts = 256;

	// 是否使用手动采样选点（Legacy Sampling）
	UPROPERTY(EditAnywhere, Category="Generation|Legacy Sampling")
	uint8 bUseManualSample : 1 = false;

	// Legacy Sampling 是否检查选点可达性
	UPROPERTY(EditAnywhere, Category="Generation|Legacy Sampling")
	uint8 bCheckPointReachability : 1 = true;

	// Legacy Sampling 是否检查与其他选点间距
	UPROPERTY(EditAnywhere, Category="Generation|Legacy Sampling")
	uint8 bCheckPointSpace : 1 = false;

	// Legacy Sampling 单次最大尝试采样次数
	UPROPERTY(EditAnywhere, Category="Generation|Legacy Sampling", meta=(ClampMin="1", UIMin="1", ClampMax="100", UIMax="100"))
	int32 MaxGenerationAttempts = 8;

	// 点间距，手动采样时生效
	UPROPERTY(EditAnywhere, Category="Generation|Legacy Sampling", meta=(ClampMin="10.0", UIMin="10.0", EditCondition = "bCheckPointSpace", EditConditionHides))
	float MinPointSpacing = 200.0f;

	// 径向采样次数，手动采样时生效
	UPROPERTY(EditAnywhere, Category="Generation|Legacy Sampling", meta=(ClampMin="1", UIMin="1", ClampMax="360", UIMax="360", EditCondition = "bUseManualSample", EditConditionHides))
	int32 RadialSampleCount = 8;

	// 是否过滤非主导航面
	UPROPERTY(EditAnywhere, Category="Region Filter")
	bool bFilterByMainRegion = true;

	// 是否允许临时导航面
	UPROPERTY(EditAnywhere, Category="Region Filter", meta=(EditCondition="bFilterByMainRegion", EditConditionHides))
	bool bAllowTempRegion = false;

	// 当主导航面查找失败时，是否在最后一次尝试回退到引擎原生投射逻辑
	UPROPERTY(EditAnywhere, Category="Region Filter", meta=(EditCondition="!bUseBatchPolySampling && bFilterByMainRegion", EditConditionHides))
	bool bFallbackToDefaultProjectionOnLastAttempt = false;

protected:
	virtual UStruct* GetPayloadType() const override { return FNeonAIDeliveryRandomNavigablePointTransformPayLoad::StaticStruct(); }
	virtual void GenerateTransform(UWorld* World, const FNeonAITransformGeneratorParam& Param, const FNeonAIDeliveryTransformPayloadProcessDelegate& ResultFunc) const override;
	virtual void Reset() override;
};

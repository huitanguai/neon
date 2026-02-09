#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeonTaskBoundaryBase.generated.h"

class USplineComponent;

UCLASS(BlueprintType)
class NEONGAME_API ANeonTaskBoundaryBase : public AActor
{
	GENERATED_BODY()

public:
	ANeonTaskBoundaryBase();

	/** 样条线组件 */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	TObjectPtr<USplineComponent> SplineComponent;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	/** 检查指定点是否在战斗区域内 */
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
	bool CheckPointInBoundary(const FVector& InPoint);

	/** 获取边界线以内的点, 分别传入最小随机距离与最大随机距离 */
	UFUNCTION(BlueprintCallable)
	FVector FindLocationInsideSplineBoundary(const FVector& InWorldLocation, float MinOffsetDistance=50.0f, float MaxOffsetDistance=200.0f);
};
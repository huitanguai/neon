#pragma once

#include "CoreMinimal.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "NeonMapBlueprintFunctionLibrary.generated.h"

UCLASS()
class NEONGAME_API UNeonMapBlueprintFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:
	
	UFUNCTION(BlueprintCallable)
	static FVector2D ProjectWorldToCaptureUI(USceneCaptureComponent2D* SceneCapture,const FVector& WorldLocation,const double MapScale,double MapSize,double& OutWorldToPixelScale);
	
	UFUNCTION(BlueprintCallable)
	static FVector ProjectWorldToMapLocal(const FVector& ActorLocation,const double& MapScale,const double& MapSize);
	
	UFUNCTION(BlueprintCallable)
	static bool ProjectCaptureUIToWorld(
		USceneCaptureComponent2D* SceneCapture,
		const FVector2D& WidgetLocalPos,  // 左上角为原点
		const FVector2D& WidgetSize,      // Widget 尺寸
		double MapScale,
		double MapSize,
		FVector& OutRealWorldLocation);
};

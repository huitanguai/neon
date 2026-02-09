#pragma once

#include "NeonAIDebugTypes.h"
#include "AI/NeonAISettings.h"
#include "NeonAIDebugSettings.generated.h"

class UUserWidget;

UCLASS()
class UNeonAIDebugSettings : public UNeonAIModuleSettings
{
	GENERATED_BODY()

public:
	static const UNeonAIDebugSettings* Get() { return GetDefault<UNeonAIDebugSettings>(); }
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug", config)
	TArray<FNeonAIDebugActorClassConfig> ActorClassDebuggerMap;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug", config)
	bool bEnableShippingCollectDSDataInfo = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug", config)
	TSoftClassPtr<UUserWidget> DebugIndicatorClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug", config)
	TSoftClassPtr<UUserWidget> AIAnomalyDetectionUserWidgetClass;
};

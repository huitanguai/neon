#pragma once

#include "CoreMinimal.h"
#include "AI/NeonAISettings.h"
#include "NeonAISpawnSettings.generated.h"

UCLASS(DisplayName="AISpawnSettings")
class UNeonAISpawnSettings : public UNeonAIModuleSettings
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	static const UNeonAISpawnSettings* Get()
	{
		return GetDefault<UNeonAISpawnSettings>();
	}

	// Mass生成阻挡的生成类型
	UPROPERTY(EditAnywhere, config)
	TSet<ENeonAISpawnType> MassBlockSpawnTypes;
};

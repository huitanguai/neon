#pragma once

#include "Engine/DeveloperSettings.h"
#include "NeonActorPoolSettings.generated.h"


struct FNeonActorPoolPreAllocationInfo;
UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Object Pool"))
class UNeonActorPoolSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere)
	TArray<FNeonActorPoolPreAllocationInfo> PreAllocationInfos;
};

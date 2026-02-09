#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "NeonBeaconManagerConfig.generated.h"


/** 信标管理器配置 */
UCLASS(BlueprintType, Blueprintable, Category = "BeaconManager")
class  UNeonBeaconManagerConfig : public UDataAsset
{
	GENERATED_BODY()

#pragma region Config
public:

	
	// 发射事件Tag
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	FGameplayTag EmitEventTag;

	// 标记事件Tag
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	FGameplayTag MarkerEventTag;

	// 预警标识实例
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	TSubclassOf<AActor> WarningSignClass;
#pragma endregion Config
};
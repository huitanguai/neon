#pragma once
#include "Engine/DataAsset.h"
#include "NeonAirDropDataAsset.generated.h"


struct FGameplayTag;

UCLASS(BlueprintType, Blueprintable)
class UNeonAirDropDataAsset : public UDataAsset
{
	GENERATED_BODY()
public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector DropLocationOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 BoxContainConfigID = 10000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float AirDropCooldownDuration = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FGameplayTag> InputKeyTags;
};

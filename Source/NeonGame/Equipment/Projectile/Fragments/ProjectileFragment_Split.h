#pragma once

#include "CoreMinimal.h"
#include "ProjectileFragment.h"
#include "DataRegistryId.h" // Required for FDataRegistryId
#include "ProjectileFragment_Split.generated.h"

class ANeonProjectileBase;
class UNeonProjectileComponent;

/**
 * Grenade Fragment for splitting a rocket into multiple sub-munitions.
 */
UCLASS(Blueprintable, BlueprintType)
class NEONGAME_API UProjectileFragment_Split : public UProjectileFragment
{
	GENERATED_BODY()

public:
	//~ Begin UProjectileFragment Interface
	virtual void OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location, const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const override;
	//~ End UProjectileFragment Interface

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bDrawDebug = false;
	
	// **空中分裂参数**
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SplitParams|AirBurst")
	FDataRegistryId AirBurst_SubGrenadeID;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SplitParams|AirBurst")
	int32 AirBurst_SplitCount = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SplitParams|AirBurst", meta = (ClampMin = "0.0"))
	float AirBurst_SpawnRadius = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SplitParams|AirBurst", meta = (ClampMin = "0.0"))
	float AirBurst_RocketSpeed = 1500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SplitParams|AirBurst", meta = (ClampMin = "0.0"))
	float AirBurst_PitchDeviation = 7.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SplitParams|AirBurst", meta = (ClampMin = "0.0"))
	float AirBurst_YawDeviation = 7.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SplitParams|AirBurst", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float AirBurst_ConeAngle = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SplitParams|AirBurst", meta = (ClampMin = "0.0"))
	float AirBurst_RocketInitialDelay = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SplitParams|AirBurst", meta = (ClampMin = "0.0"))
	float AirBurst_RocketDelayStep = 0.04f;

	// **碰撞分裂参数**
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SplitParams|Impact")
	FDataRegistryId Impact_SubGrenadeID;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SplitParams|Impact")
	int32 Impact_SplitCount = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SplitParams|Impact", meta = (ClampMin = "0.0"))
	float Impact_SpawnRadius = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SplitParams|Impact", meta = (ClampMin = "0.0"))
	float Impact_RocketSpeed = 2000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SplitParams|Impact", meta = (ClampMin = "0.0"))
	float Impact_PitchDeviation = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SplitParams|Impact", meta = (ClampMin = "0.0"))
	float Impact_YawDeviation = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SplitParams|Impact", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float Impact_ConeAngle = 15.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SplitParams|Impact", meta = (ClampMin = "0.0"))
	float Impact_RocketInitialDelay = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SplitParams|Impact", meta = (ClampMin = "0.0"))
	float Impact_RocketDelayStep = 0.02f;

};
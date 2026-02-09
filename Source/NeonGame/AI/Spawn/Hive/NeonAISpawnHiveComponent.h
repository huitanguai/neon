// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "AI/Navigation/NavigationTypes.h"
#include "NeonAISpawnHiveComponent.generated.h"

//enum class EGrenadeDetonationType;
//class ANeonGrenadeBase;
//struct FProjectileLaunchParams;

UCLASS(BlueprintType, ClassGroup = AI)
class NEONGAME_API UNeonAISpawnHiveComponent : public UBoxComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	uint8				bIsBoxSpawn : 1 = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	float				CheckReachablePointRadius = 300;

	// 是否过滤非主导航面
	UPROPERTY(EditAnywhere, Category = "Region Filter")
	bool bFilterByMainRegion = true;

	// 是否允许临时导航面
	UPROPERTY(EditAnywhere, Category = "Region Filter", meta = (EditCondition = "bFilterByMainRegion", EditConditionHides))
	bool bAllowTempRegion = false;

protected:
	TMap<FNavAgentProperties, TArray<FBox>> CacheAreaValidPoints;

private:
	UPROPERTY()
	int32 LastValidPointsIndex = INDEX_NONE;

public:	
	// Sets default values for this component's properties
	UNeonAISpawnHiveComponent();

	virtual FString InfoToString();

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	virtual void NeonGrenadeDetonate(ANeonProjectileBase* Grenade, EGrenadeDetonationType DetonationType, FHitResult HitResult);

	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "Spawn")
	void OnGrenadeLaunched(ANeonProjectileBase* Grenade, const FProjectileLaunchParams& LaunchParams);

	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "Spawn")
	void OnGrenadeExploded(ANeonProjectileBase* Grenade);

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	virtual void OnRegister() override;

	virtual void OnUnregister() override;

	virtual void InitAreaValidPoints(const FNavAgentProperties& AgentProperties = FNavAgentProperties::DefaultProperties);

	void TryAutoSetBornToIdleFromAnimation();

	virtual void PostLoad() override;
	virtual void PostInitProperties() override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
public:
	virtual bool GetAreaValidRandomPoints(FVector& OutValidPoints, const FNavAgentProperties& AgentProperties = FNavAgentProperties::DefaultProperties);

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	bool K2_GetAreaValidRandomPoints(FVector& OutValidPoints, const FNavAgentProperties& AgentProperties);

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	bool CheckPointIsVaild(const FVector& TestTilePoint, const FNavAgentProperties& AgentProperties);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Spawn")
	FBox GetBounds();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Spawn")
	bool EncompassesPoint(FVector Point, float SphereRadius = 0);
	
};

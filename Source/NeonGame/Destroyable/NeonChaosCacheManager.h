// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Chaos/CacheManagerActor.h"
#include "NeonChaosCacheManager.generated.h"

class UGeometryCollectionComponent;
/**
 * 
 */
UCLASS()
class NEONGAME_API ANeonChaosCacheManager : public AChaosCacheManager
{
	GENERATED_BODY()
public:
	ANeonChaosCacheManager();
	
protected:
	// Default Simulating = true
	UFUNCTION(BlueprintCallable)
	void AddObservedComponent(UPrimitiveComponent* Component, const FName& InCacheName = TEXT(""), bool InbIsSimulating = true);

	// 测试
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	TObjectPtr<UGeometryCollectionComponent> GeometryCollectionComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FName CacheName;

	/*UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	bool bIsSimulating;*/

	virtual void BeginPlay() override;
	
};

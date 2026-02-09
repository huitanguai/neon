// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "NeonAISubTerritoryConfigInstance.generated.h"

class ANeonAITerritoryActor;

/**
 * AI的子领地配置
 */
UCLASS(DefaultToInstanced, Blueprintable, EditInlineNew, Abstract)
class NEONGAME_API UNeonAISubTerritoryConfigInstance : public UObject
{
	GENERATED_BODY()

public:
	UNeonAISubTerritoryConfigInstance();
	
	/** 在子领地范围中吗 */
	UFUNCTION(BlueprintCallable)
	virtual bool InSubTerritory(const ANeonAITerritoryActor* TerritoryActor, AActor* TargetActor) const;

	/** 在子领地范围中吗 */
	UFUNCTION(BlueprintImplementableEvent)
	bool K2_InSubTerritory(const ANeonAITerritoryActor* TerritoryActor, AActor* TargetActor) const;

	/** 在子领地的牵引范围内吗 */
	UFUNCTION(BlueprintCallable)
	virtual bool InLeashSubTerritory(const ANeonAITerritoryActor* TerritoryActor, AActor* TargetActor) const;

	/** 在子领地的牵引范围内吗 */
	UFUNCTION(BlueprintImplementableEvent)
	bool K2_InLeashSubTerritory(const ANeonAITerritoryActor* TerritoryActor, AActor* TargetActor) const;
	
	/** 获取领地原点位置 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	FVector GetTerritoryOriginLocation(const ANeonAITerritoryActor* TerritoryActor) const;

	/** 获取领地范围 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	float GetTerritoryRange() const;
	
	/** 获取领地牵引范围 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	float GetTerritoryLeashRange() const;
	
#if WITH_EDITOR
	/** 处理子领地的调式信息 */
	UFUNCTION(BlueprintCallable)
	virtual void CallDebug(ANeonAITerritoryActor* TerritoryActor, float DeltaTime);

	UFUNCTION(BlueprintImplementableEvent)
	void K2_CallDebug(ANeonAITerritoryActor* TerritoryActor, float DeltaTime);
#endif

private:
	uint8 bHasK2_InSubTerritory : 1;
	uint8 bHasK2_InLeashSubTerritory : 1;
};

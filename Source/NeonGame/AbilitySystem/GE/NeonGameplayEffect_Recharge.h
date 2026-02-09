// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "NeonGameplayEffect_Recharge.generated.h"

class UAssetTagsGameplayEffectComponent;
/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonGameplayEffect_Recharge : public UGameplayEffect
{
	GENERATED_BODY()
	
public:
	UNeonGameplayEffect_Recharge();

	virtual void PostInitProperties() override;

private:
	UPROPERTY()
	TObjectPtr<UAssetTagsGameplayEffectComponent> AssetTagsGameplayEffectComponent;
};

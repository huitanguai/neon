// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "NeonGameplayEffect_Charge.generated.h"

class UAssetTagsGameplayEffectComponent;
class UTargetTagsGameplayEffectComponent;

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonGameplayEffect_Charge : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UNeonGameplayEffect_Charge();

	virtual void PostInitProperties() override;

private:
	UPROPERTY()
	TObjectPtr<UAssetTagsGameplayEffectComponent> AssetTagsGameplayEffectComponent;
};

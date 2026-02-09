// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "NeonGameplayEffect_Duration.generated.h"

class UAssetTagsGameplayEffectComponent;

/**
 * 
 */
UCLASS(Blueprintable)
class NEONGAME_API UNeonGameplayEffect_Duration : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UNeonGameplayEffect_Duration();

	virtual void PostInitProperties() override;

private:
	UPROPERTY()
	TObjectPtr<UAssetTagsGameplayEffectComponent> AssetTagsGameplayEffectComponent;
};

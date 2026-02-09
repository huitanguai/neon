// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayEffect_Duration.h"
#include "GameplayEffectComponents/AssetTagsGameplayEffectComponent.h"

UNeonGameplayEffect_Duration::UNeonGameplayEffect_Duration()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FScalableFloat(1.f);

	AssetTagsGameplayEffectComponent = CreateDefaultSubobject<UAssetTagsGameplayEffectComponent>("AssetTagsComponent");
}

void UNeonGameplayEffect_Duration::PostInitProperties()
{
	GEComponents.AddUnique(AssetTagsGameplayEffectComponent);
	Super::PostInitProperties();
}

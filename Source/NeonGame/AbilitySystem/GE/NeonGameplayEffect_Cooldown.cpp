// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayEffect_Cooldown.h"
#include "GameplayEffectComponents/AssetTagsGameplayEffectComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"

UNeonGameplayEffect_Cooldown::UNeonGameplayEffect_Cooldown()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FScalableFloat(1.f);

	AssetTagsGameplayEffectComponent = CreateDefaultSubobject<UAssetTagsGameplayEffectComponent>("AssetTagsComponent");
}

void UNeonGameplayEffect_Cooldown::PostInitProperties()
{
	const UNeonGameplayGlobalGameSetting* NeonGameplayGlobalGameSetting = GetDefault<UNeonGameplayGlobalGameSetting>(UNeonGameplayGlobalGameSetting::StaticClass());
	if (nullptr != NeonGameplayGlobalGameSetting)
	{
		FInheritedTagContainer InheritedTagContainer;
		InheritedTagContainer.Added.AddTag(NeonGameplayGlobalGameSetting->EffectTag_PersistOnDeath);
		InheritedTagContainer.Added.AddTag(NeonGameplayGlobalGameSetting->EffectTag_Cooldown);
		AssetTagsGameplayEffectComponent->SetAndApplyAssetTagChanges(InheritedTagContainer);
		GEComponents.AddUnique(AssetTagsGameplayEffectComponent);
	}
	
	Super::PostInitProperties();
}

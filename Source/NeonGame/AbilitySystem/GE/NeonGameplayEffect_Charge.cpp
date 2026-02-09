// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayEffect_Charge.h"

#include "GameplayEffectComponents/AssetTagsGameplayEffectComponent.h"
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"

UNeonGameplayEffect_Charge::UNeonGameplayEffect_Charge()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	AssetTagsGameplayEffectComponent = CreateDefaultSubobject<UAssetTagsGameplayEffectComponent>("AssetTagsComponent");
	StackingType = EGameplayEffectStackingType::AggregateBySource;
}

void UNeonGameplayEffect_Charge::PostInitProperties()
{
	const UNeonGameplayGlobalGameSetting* NeonGameplayGlobalGameSetting = GetDefault<UNeonGameplayGlobalGameSetting>(UNeonGameplayGlobalGameSetting::StaticClass());
	if (nullptr != NeonGameplayGlobalGameSetting)
	{
		FInheritedTagContainer AssetTagsInheritedTagContainer;
		AssetTagsInheritedTagContainer.Added.AddTag(NeonGameplayGlobalGameSetting->EffectTag_Charge);
		AssetTagsInheritedTagContainer.Added.AddTag(NeonGameplayGlobalGameSetting->EffectTag_PersistOnDeath);
		AssetTagsGameplayEffectComponent->SetAndApplyAssetTagChanges(AssetTagsInheritedTagContainer);

		GEComponents.AddUnique(AssetTagsGameplayEffectComponent);
	}
	
	Super::PostInitProperties();
}

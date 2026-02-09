// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAIOverloadCapabilityLibrary.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "NeonAIOverloadCapabilityDataAsset.h"
#include "NeonAIOverloadCapabilitySettings.h"
#include "AI/Character/NeonAICharacter.h"
#include "Kismet/KismetSystemLibrary.h"

const UNeonAIOverloadCapabilityInstance* UNeonAIOverloadCapabilityLibrary::GetOverloadCapability(AActor* InProcessAI)
{
	return GetCurrentOverloadCapabilityConfig(InProcessAI).OverloadCapabilityInstance;
}

bool UNeonAIOverloadCapabilityLibrary::CanUseOverloadCapability(AActor* InProcessAI, FGameplayTag InAffiliationTag)
{
	if (!InAffiliationTag.IsValid())
	{
		return false;
	}
	
	return GetCurrentOverloadCapabilityConfig(InProcessAI).AffiliationTag == InAffiliationTag;
}

FNeonAIOverloadCapabilityConfig UNeonAIOverloadCapabilityLibrary::GetCurrentOverloadCapabilityConfig(AActor* InProcessAI)
{
	FNeonAIOverloadCapabilityConfig CapabilityConfig;
	const UNeonAIOverloadCapabilitySettings* CapabilitySettings = UNeonAIOverloadCapabilitySettings::Get();
	
	if (InProcessAI == nullptr)
	{
		return CapabilityConfig;
	}
	
	const UNeonAIOverloadCapabilityDataAsset* InDataAsset = CapabilitySettings->OverloadCapabilityDataAsset.LoadSynchronous();
	
	if (InDataAsset == nullptr)
	{
		return CapabilityConfig;
	}
	
	if (InDataAsset->OverloadCapabilityConfigs.Num() == 0)
	{
		return CapabilityConfig;
	}
	
	ANeonAICharacter* AICharacter = nullptr;
	
	if (ANeonAICharacter* TempAICharacter = Cast<ANeonAICharacter>(InProcessAI))
	{
		AICharacter = TempAICharacter;
	}
	else if (AController* Controller = Cast<AController>(InProcessAI))
	{
		AICharacter = Cast<ANeonAICharacter>(Controller->GetPawn());
	}
	
	if (AICharacter == nullptr)
	{
		return CapabilityConfig;
	}
	
	if (!AICharacter->GetCurrentUseAffiliationTag().IsValid())
	{
		return CapabilityConfig;
	}
	
	// 获取AI可以拥有的重载能力
	for (const FNeonAIOverloadCapabilityConfig& OverloadCapability : InDataAsset->OverloadCapabilityConfigs)
	{
		if (OverloadCapability.AffiliationTag == AICharacter->GetCurrentUseAffiliationTag())
		{
			CapabilityConfig = OverloadCapability;
			break;
		}
	}
	
	return CapabilityConfig;
}

FNeonAIOverloadCapabilityConfig UNeonAIOverloadCapabilityLibrary::GetOverloadCapabilityConfigOfHighestPriority(AActor* InProcessAI)
{
	FNeonAIOverloadCapabilityConfig CapabilityConfig;
	const UNeonAIOverloadCapabilitySettings* CapabilitySettings = UNeonAIOverloadCapabilitySettings::Get();
	
	if (InProcessAI == nullptr)
	{
		return CapabilityConfig;
	}
	
	const UNeonAIOverloadCapabilityDataAsset* InDataAsset = CapabilitySettings->OverloadCapabilityDataAsset.LoadSynchronous();
	
	if (InDataAsset == nullptr)
	{
		return CapabilityConfig;
	}
	
	if (InDataAsset->OverloadCapabilityConfigs.Num() == 0)
	{
		return CapabilityConfig;
	}
	
	UAbilitySystemComponent* AbilitySystemComponent = nullptr;
	
	if (UAbilitySystemComponent* TempAbilitySystemComponent = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(InProcessAI))
	{
		AbilitySystemComponent = TempAbilitySystemComponent;
	}
	else if (AController* Controller = Cast<AController>(InProcessAI))
	{
		AbilitySystemComponent = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Controller->GetPawn());
	}
	
	TArray<FNeonAIOverloadCapabilityConfig> ConfigArray;
	
	// 获取AI可以拥有的重载能力
	for (const FNeonAIOverloadCapabilityConfig& OverloadCapability : InDataAsset->OverloadCapabilityConfigs)
	{
		if (OverloadCapability.AffiliationTag.IsValid() && AbilitySystemComponent->HasMatchingGameplayTag(OverloadCapability.AffiliationTag))
		{
			ConfigArray.Add(OverloadCapability);
		}
	}
	
	if (ConfigArray.Num() == 0)
	{
		return CapabilityConfig;
	}
	
	// 排序取最高优先级重载能力
	ConfigArray.Sort([](const FNeonAIOverloadCapabilityConfig& A, const FNeonAIOverloadCapabilityConfig& B)->bool
	{
		return A.Priority < B.Priority;
	});
	
	return ConfigArray[0];
}

// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonCameraData.h"

#include "AbilitySystemComponent.h"

FName UNeonCameraStateDataAsset::FindCameraModeForState(const UAbilitySystemComponent* AbilitySystem)
{
	if (!AbilitySystem)
	{
		return NAME_None;
	}

	const FCameraRigConfig* BestMatch = nullptr;
	int32 HighestPriority = -1;

	auto FindBestMatch = [AbilitySystem, &BestMatch, &HighestPriority](const TArray<FCameraRigConfig>& Configs)
	{
		for (const FCameraRigConfig& Config : Configs)
		{
			if (!Config.RequiredTags.IsEmpty())
			{
				FGameplayTag FirstTag = Config.RequiredTags.First();
				if (AbilitySystem->HasMatchingGameplayTag(FirstTag))
				{
					if (Config.Priority > HighestPriority)
					{
						BestMatch = &Config;
						HighestPriority = Config.Priority;
					}
				}
			}
		}
	};

	// Check SkillCamera
	FindBestMatch(SkillCamera);
	if (BestMatch)
	{
		return BestMatch->CameraID;
	}

	// Reset and check CameraConfigs
	HighestPriority = -1;
	BestMatch = nullptr;
	FindBestMatch(CameraConfigs);
	if (BestMatch)
	{
		return BestMatch->CameraID;
	}

	// Reset and check DefaultCamera
	HighestPriority = -1;
	BestMatch = nullptr;
	FindBestMatch(DefaultCamera);
	if (BestMatch)
	{
		return BestMatch->CameraID;
	}

	return DefaultCamera.IsEmpty() ? NAME_None : DefaultCamera[0].CameraID;
}
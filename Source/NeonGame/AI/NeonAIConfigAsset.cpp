#include "NeonAIConfigAsset.h"
#include "NeonAISettings.h"
#include "NeonAILog.h"
#include "NeonAISettings.h"
#include "AbilitySystem/LyraAbilitySet.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Character/NeonAICharacter.h"
#include "Misc/DataValidation.h"
#include "VisualLogger/VisualLogger.h"
#include "Tools/NeonLogSetting.h"

#if WITH_EDITOR
#include "Editor.h"
#endif

void FNeonAIConfig::GetCombinedConfigs(TArray<UNeonAIPrimaryDataAsset*>& OutCombinedConfigs) const
{
	TArray<const UObject*> Visited;
	OutCombinedConfigs.Reset();
	if (ConfigOwner)
	{
		Visited.Add(ConfigOwner);
	}
	else
	{
		// 提示调用方必须先设置 Owner，否则会直接返回空配置
		ensureAlwaysMsgf(false, TEXT("FNeonAIConfig::GetCombinedConfigs called without ConfigOwner set"));
		return;
	}
	GetCombinedConfigsInternal(OutCombinedConfigs, Visited);
}

bool FNeonAIConfig::ContainsConfigDataAsset(const TSubclassOf<UNeonAIPrimaryDataAsset>& ConfigClass) const
{
	return GetPrimaryDataAssetByClass(ConfigClass) != nullptr;
}

UNeonAIPrimaryDataAsset* FNeonAIConfig::GetPrimaryDataAssetByClass(
	const TSubclassOf<UNeonAIPrimaryDataAsset>& InPrimaryDataAssetClass) const
{
	if (IsValid(InPrimaryDataAssetClass))
	{
		TArray<const UObject*> Visited;
		return FindPrimaryDataAssetByClass(InPrimaryDataAssetClass, Visited);
	}
	else
	{
		return nullptr;
	}
}

bool FNeonAIConfig::AddConfigDataAsset(const TObjectPtr<UNeonAIPrimaryDataAsset> ConfigAsset, bool bEnable,
                                       bool bCanOverride)
{
	if (ConfigAsset)
	{
		if (!ContainsConfigDataAsset(ConfigAsset->GetClass()) || bCanOverride)
		{
			FNeonAIPrimaryDataAssetWrapper& NewWrapper = ConfigDataAssets.AddDefaulted_GetRef();
			NewWrapper.ConfigDataAsset = ConfigAsset;
			NewWrapper.bEnable = bEnable;
			return true;
		}
	}
	return false;
}

FString FNeonAIConfig::GetDebugString() const
{
	FString DebugString;
	DebugString += FString::Printf(TEXT("Parent: %s \n"), bEnableParentConfig ? *GetNameSafe(Parent) : TEXT("None"));
	for (const FNeonAIPrimaryDataAssetWrapper& ConfigDataAssetWrapper : ConfigDataAssets)
	{
		if (ConfigDataAssetWrapper.bEnable && ConfigDataAssetWrapper.ConfigDataAsset)
		{
			DebugString += FString::Printf(TEXT("Config: %s \n"), *GetNameSafe(ConfigDataAssetWrapper.ConfigDataAsset));
		}
	}
	DebugString += FString::Printf(TEXT("Owner: %s \n"), *GetNameSafe(ConfigOwner));
	return DebugString;
}

void FNeonAIConfig::GetCombinedConfigsInternal(TArray<UNeonAIPrimaryDataAsset*>& OutCombinedConfigs, TArray<const UObject*>& Visited) const
{
	if (bEnableParentConfig && Parent)
	{
		if (Visited.IndexOfByKey(Parent) != INDEX_NONE)
		{
			// Infinite loop detected.
			FString Path;
			for (const UObject* Object : Visited)
			{
				Path += Object->GetName();
				Path += TEXT("/");
			}
#if ENABLE_VISUAL_LOG
			if (ConfigOwner)
			{
				UE_VLOG(ConfigOwner, LogNeonAI, Error, TEXT("%s: Encountered %s as parent second time (Infinite loop). %s"), *GetNameSafe(ConfigOwner), *GetNameSafe(Parent), *Path);
			}
#endif
		}
		else
		{
			Visited.Add(Parent);
			if (bAICharacterConfig)
			{
				Parent->GetConfig().GetCombinedConfigsInternal(OutCombinedConfigs, Visited);
			}
			else
			{
				Parent->ControllerConfig.GetCombinedConfigsInternal(OutCombinedConfigs, Visited);
			}
		}
	}

	for (const FNeonAIPrimaryDataAssetWrapper& ConfigDataAssetWrapper : ConfigDataAssets)
	{
		if (!ConfigDataAssetWrapper.bEnable || !ConfigDataAssetWrapper.ConfigDataAsset)
		{
			continue;
		}
		
		UNeonAIPrimaryDataAsset* ConfigDataAsset = ConfigDataAssetWrapper.ConfigDataAsset;

		const int32 Index = OutCombinedConfigs.IndexOfByPredicate([ConfigDataAsset](const UNeonAIPrimaryDataAsset* ExistingFeature) -> bool { return ConfigDataAsset->GetClass() == ExistingFeature->GetClass(); });

		if (Index != INDEX_NONE)
		{
			OutCombinedConfigs[Index] = ConfigDataAsset;
		}
		else
		{
			OutCombinedConfigs.Add(ConfigDataAsset);
		}
	}
}

UNeonAIPrimaryDataAsset* FNeonAIConfig::FindPrimaryDataAssetByClass(
	const TSubclassOf<UNeonAIPrimaryDataAsset>& InPrimaryDataAssetClass, TArray<const UObject*>& Visited) const
{
	if (ConfigOwner)
	{
		Visited.Add(ConfigOwner);
	}
	else
	{
		return nullptr;
	}

	for (const FNeonAIPrimaryDataAssetWrapper& ConfigDataAssetWrapper : ConfigDataAssets)
	{
		if (ConfigDataAssetWrapper.bEnable &&
			IsValid(ConfigDataAssetWrapper.ConfigDataAsset) &&
			ConfigDataAssetWrapper.ConfigDataAsset->GetClass() == InPrimaryDataAssetClass)
		{
			return ConfigDataAssetWrapper.ConfigDataAsset;
		}
	}
	
	if (bEnableParentConfig && Parent)
	{
		if (Visited.IndexOfByKey(Parent) != INDEX_NONE)
		{
			// Infinite loop detected.
			FString Path;
			for (const UObject* Object : Visited)
			{
				Path += Object->GetName();
				Path += TEXT("/");
			}
#if ENABLE_VISUAL_LOG
			if (ConfigOwner)
			{
				UE_VLOG(ConfigOwner, LogNeonAI, Error, TEXT("%s: Encountered %s as parent second time (Infinite loop). %s"), *GetNameSafe(ConfigOwner), *GetNameSafe(Parent), *Path);
			}
#endif
		}
		else
		{
			Visited.Add(Parent);
			if (bAICharacterConfig)
			{
				return Parent->GetConfig().FindPrimaryDataAssetByClass(InPrimaryDataAssetClass, Visited);
			}
			else
			{
				return Parent->ControllerConfig.FindPrimaryDataAssetByClass(InPrimaryDataAssetClass, Visited);
			}
		}
	}
	return nullptr;
}

UNeonAIConfigAsset::UNeonAIConfigAsset()
{
	Config.bAICharacterConfig = true;
	Config.SetOwner(*this);
	ControllerConfig.bAICharacterConfig = false;
	ControllerConfig.SetOwner(*this);
}

void UNeonAIConfigAsset::PostLoad()
{
	Super::PostLoad();
	
#if WITH_EDITORONLY_DATA
	FString Msg = TEXT("Support Configs: \n");
	for (const TSubclassOf<UNeonAIPrimaryDataAsset> ConfigDataAsset : UNeonAISettings::Get().EditorCharacterSupportConfigClasses)
	{
		if (IsValid(ConfigDataAsset))
		{
			Msg += ConfigDataAsset->GetName() + TEXT("\n");
		}
	}
	Msg.RemoveFromEnd(TEXT("\n"));
	Config.Description = Msg;
	Msg = TEXT("Support Configs: \n");
	for (const TSubclassOf<UNeonAIPrimaryDataAsset> ConfigDataAsset : UNeonAISettings::Get().EditorControllerSupportConfigClasses)
	{
		if (IsValid(ConfigDataAsset))
		{
			Msg += ConfigDataAsset->GetName() + TEXT("\n");
		}
	}
	Msg.RemoveFromEnd(TEXT("\n"));
	ControllerConfig.Description = Msg;
#endif
}

#if WITH_EDITOR

void UNeonAIConfigAsset::ValidateAIConfig()
{
	// TODO: Implement
	if (UWorld* EditorWorld = GEditor->GetEditorWorldContext().World())
	{
		
	}
}

void UNeonAIConfigAsset::PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

#if WITH_EDITORONLY_DATA
	if (PropertyChangedEvent.Property->GetFName() == TEXT("ConfigDataAsset"))
	{
		TSet<TSubclassOf<UNeonAIPrimaryDataAsset>> Visited;
		for (auto It = Config.ConfigDataAssets.CreateIterator(); It; ++It)
		{
			if (IsValid(It->ConfigDataAsset))
			{
				bool bConfigValid = false;
				UClass* ConfigDataAssetClass = (It->ConfigDataAsset)->GetClass();
				for (const TSubclassOf<UNeonAIPrimaryDataAsset> ConfigDataAsset : UNeonAISettings::Get().EditorCharacterSupportConfigClasses)
				{
					if (ConfigDataAssetClass->IsChildOf(ConfigDataAsset) && !Visited.Contains(ConfigDataAsset))
					{
						bConfigValid = true;
						Visited.Add(ConfigDataAsset);
						break;
					}
				}
				if (!bConfigValid)
				{
					NEON_UE_LOG(this, LogNeonAIData, Error, TEXT("ConfigDataAsset %s is not valid for character support"), *GetNameSafe(It->ConfigDataAsset))
					It.RemoveCurrent();
				}
			}
		}

		Visited.Reset();

		for (auto It = ControllerConfig.ConfigDataAssets.CreateIterator(); It; ++It)
		{
			if (IsValid(It->ConfigDataAsset))
			{
				bool bConfigValid = false;
				UClass* ConfigDataAssetClass = (It->ConfigDataAsset)->GetClass();
				for (const TSubclassOf<UNeonAIPrimaryDataAsset> ConfigDataAsset : UNeonAISettings::Get().EditorControllerSupportConfigClasses)
				{
					if (ConfigDataAssetClass->IsChildOf(ConfigDataAsset) && !Visited.Contains(ConfigDataAsset))
					{
						bConfigValid = true;
						Visited.Add(ConfigDataAsset);
						break;
					}
				}
				if (!bConfigValid)
				{
					NEON_UE_LOG(this, LogNeonAIData, Error, TEXT("ConfigDataAsset %s is not valid for controller support"), *GetNameSafe(It->ConfigDataAsset))
					It.RemoveCurrent();
				}
			}
		}

		FName DefaultDescription = TEXT("Null Data Asset");
		for (auto& ConfigDataAssetWrapper : Config.ConfigDataAssets)
		{
			if (IsValid(ConfigDataAssetWrapper.ConfigDataAsset))
			{
				if (ConfigDataAssetWrapper.Description == DefaultDescription)
				{
					ConfigDataAssetWrapper.Description = FName(ConfigDataAssetWrapper.ConfigDataAsset->GetName());
				}
			}
			else
			{
				ConfigDataAssetWrapper.Description = DefaultDescription;
			}
		}
		for (auto& ConfigDataAssetWrapper : ControllerConfig.ConfigDataAssets)
		{
			if (IsValid(ConfigDataAssetWrapper.ConfigDataAsset))
			{
				if (ConfigDataAssetWrapper.Description == DefaultDescription)
				{
					ConfigDataAssetWrapper.Description = FName(ConfigDataAssetWrapper.ConfigDataAsset->GetName());
				}
			}
			else
			{
				ConfigDataAssetWrapper.Description = DefaultDescription;
			}
		}
	}
#endif
	
}

#endif

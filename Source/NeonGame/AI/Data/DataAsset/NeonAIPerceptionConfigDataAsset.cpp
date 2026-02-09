#include "NeonAIPerceptionConfigDataAsset.h"

#include "AI/Component/NeonAIPerceptionComponent.h"
#include "Misc/DataValidation.h"

void UNeonAIPerceptionConfigDataAsset::ApplyConfig(AActor* InActor)
{
	if (UNeonAIPerceptionComponent* AIPerceptionComponent = UE::NeonAI::GetPerceptionComponent(InActor))
	{
		AIPerceptionComponent->SetPerceptionConfig(this);
	}
}

void UNeonAIPerceptionConfigDataAsset::PostLoad()
{
	Super::PostLoad();
	//ComputeCachedValues();
}

#if WITH_EDITOR

void UNeonAIPerceptionConfigDataAsset::PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

EDataValidationResult UNeonAIPerceptionConfigDataAsset::IsDataValid(class FDataValidationContext& Context) const
{
	Super::IsDataValid(Context);

	bool bHasError = false;

	auto ValidateConfig = [&Context, &bHasError](const FNeonAIPerceptionSenseConfig& SenseConfig, const FString& ConfigName)
	{
		if (!SenseConfig.DominantSense)
		{
			Context.AddError(FText::FromString(FString::Printf(TEXT("%s dominant sense is null"), *ConfigName)));
			bHasError = true;
		}

		if (SenseConfig.SensesConfig.IsEmpty())
		{
			Context.AddWarning(FText::FromString(FString::Printf(TEXT("%s senses config is empty and will clear perception"), *ConfigName)));
		}

		for (int32 Index = 0; Index < SenseConfig.SensesConfig.Num(); ++Index)
		{
			if (!SenseConfig.SensesConfig[Index])
			{
				Context.AddError(FText::FromString(FString::Printf(TEXT("%s senses config at index %d is null"), *ConfigName, Index)));
				bHasError = true;
			}
		}
	};

	ValidateConfig(DefaultSenseConfig, TEXT("Default sense config"));

	for (const TPair<FGameplayTag, FNeonAIPerceptionSenseConfig>& Pair : BehaviorSenseConfigMap)
	{
		ValidateConfig(Pair.Value, FString::Printf(TEXT("Behavior sense config %s"), *Pair.Key.ToString()));
	}

	return bHasError ? EDataValidationResult::Invalid : EDataValidationResult::Valid;
}

#endif

bool UNeonAIPerceptionConfigDataAsset::HasSensesConfigForBehavior(const FGameplayTag& BehaviorTag) const
{
	return BehaviorSenseConfigMap.Contains(BehaviorTag);
}

FNeonAIPerceptionSenseConfig UNeonAIPerceptionConfigDataAsset::GetSensesConfigForBehavior(
	const FGameplayTag& BehaviorTag) const
{
	// Check if we have a config for this behavior
	if (const FNeonAIPerceptionSenseConfig* SenseConfig = BehaviorSenseConfigMap.Find(BehaviorTag))
	{
		return *SenseConfig;
	}

	// If not, return the default config
	return DefaultSenseConfig;
}

// void UNeonAIPerceptionConfigDataAsset::ComputeCachedValues()
// {
// }

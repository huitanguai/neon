#include "NeonAIInitialDeployConfigDataAsset.h"

#if WITH_EDITOR
void UNeonAIInitialDeployConfigDataAsset::PostEditChangeChainProperty(struct FPropertyChangedChainEvent& PropertyChangedEvent)
{
	Super::PostEditChangeChainProperty(PropertyChangedEvent);

#if WITH_EDITORONLY_DATA
	int32 DeployEntriesIndex = PropertyChangedEvent.GetArrayIndex(TEXT("DeployEntries"));
	int32 TemplateConfigsIndex = PropertyChangedEvent.GetArrayIndex(TEXT("TemplateConfigs"));

	if (DeployEntries.IsValidIndex(DeployEntriesIndex) && DeployEntries[DeployEntriesIndex].TemplateConfigs.IsValidIndex(TemplateConfigsIndex))
	{
		float TotalWidget = 0.f;
		for (const FNeonAIInitialDeployEntryTemplateItemConfig& ItemConfig : DeployEntries[DeployEntriesIndex].TemplateConfigs[TemplateConfigsIndex].TemplateItemConfigs)
		{
			TotalWidget += ItemConfig.Weight;
		}

		for (FNeonAIInitialDeployEntryTemplateItemConfig& ItemConfig : DeployEntries[DeployEntriesIndex].TemplateConfigs[TemplateConfigsIndex].TemplateItemConfigs)
		{
			if (ItemConfig.Weight > 0.f && TotalWidget > 0.f)
			{
				ItemConfig.EstimatedPercentage = (ItemConfig.Weight / TotalWidget) * 100.f;
			}
		}
	}
#endif
	
}
#endif

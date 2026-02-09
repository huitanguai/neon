#include "NeonAIPawnDataAsset.h"
#include "AI/NeonAILog.h"
#include "AI/Character/NeonAICharacter.h"
#include "Tools/NeonLogSetting.h"

void UNeonAIPawnData::ApplyConfig(AActor* InActor)
{
	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(InActor))
	{
		AICharacter->ApplyAIPawnData(this);
	}
	else
	{
		NEON_UE_LOG(this, LogNeonAIData, Error, TEXT("%s UNeonAIPawnData::ApplyConfig Invalid Actor"), *GetNameSafe(this));
	}
}

void UNeonAIPawnData::PostLoad()
{
	Super::PostLoad();
	for (auto& InjuredAnimTransition : InjuredAnimTransitions)
	{
		if (InjuredAnimTransition.TargetAnimState.StanceTag.IsValid() && InjuredAnimTransition.TargetAnimState.IsValid())
		{
			FName MovementPatternPresetName = FName(*FString::Printf(TEXT("%s.%s"),
				*InjuredAnimTransition.TargetAnimState.StanceTag.GetTagLeafName().ToString(), *InjuredAnimTransition.TargetAnimState.GaitTag.GetTagLeafName().ToString()));
			InjuredAnimTransition.TargetAnimState.AnimPattern = MovementPatternPresetName;
		}
	}
}

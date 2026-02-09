#include "NeonAIBehaviorStateDataAsset.h"

#include "AI/NeonAILog.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/StateManage/NeonAIStateManageComponent.h"

#if WITH_EDITOR
void UNeonAIBehaviorStateData::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif

void UNeonAIBehaviorStateData::PostInitProperties()
{
	Super::PostInitProperties();
}

void UNeonAIBehaviorStateData::ApplyConfig(AActor* InActor)
{
	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(InActor))
	{
		if (UNeonAIStateManageComponent* StateManageComponent = AICharacter->GetAIStateManageComponent())
		{
			StateManageComponent->ApplyBehaviorStateConfig(this);
		}
	}
}
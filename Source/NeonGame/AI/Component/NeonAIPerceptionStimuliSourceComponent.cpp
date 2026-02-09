#include "NeonAIPerceptionStimuliSourceComponent.h"

#include "Perception/AISense_Sight.h"

UNeonAIPerceptionStimuliSourceComponent::UNeonAIPerceptionStimuliSourceComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bAutoRegisterAsSource = true;
	RegisterAsSourceForSenses.AddUnique(UAISense_Sight::StaticClass());
}

void UNeonAIPerceptionStimuliSourceComponent::PrepareForGame(const ENeonPoolingRequestType PoolingRequestType)
{
	bool bAuthority = PoolingRequestType == ENeonPoolingRequestType::Authority;
	if ( bAuthority && bAutoRegisterAsSource)
	{
		RegisterWithPerceptionSystem();
	}
}

void UNeonAIPerceptionStimuliSourceComponent::PrepareForPooling(const ENeonPoolingRequestType PoolingRequestType)
{
	if ( bool bAuthority = PoolingRequestType == ENeonPoolingRequestType::Authority)
	{
		UnregisterFromPerceptionSystem();
	}
}

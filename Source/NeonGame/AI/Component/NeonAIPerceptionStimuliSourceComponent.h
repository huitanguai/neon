#pragma once

#include "CoreMinimal.h"
#include "Perception/AIPerceptionStimuliSourceComponent.h"
#include "ActorPooling/NeonActorPoolInterface.h"
#include "NeonAIPerceptionStimuliSourceComponent.generated.h"

UCLASS()
class UNeonAIPerceptionStimuliSourceComponent : public UAIPerceptionStimuliSourceComponent, public INeonObjectPoolInterface
{
	GENERATED_BODY()

protected:
	UNeonAIPerceptionStimuliSourceComponent(const FObjectInitializer& ObjectInitializer);
	
public:
	UFUNCTION(BlueprintCallable)
	bool ShouldAutoRegisterAsSource() const { return bAutoRegisterAsSource; }

protected:
	virtual void PrepareForGame(const ENeonPoolingRequestType PoolingRequestType = ENeonPoolingRequestType::Authority) override;

	virtual void PrepareForPooling(const ENeonPoolingRequestType PoolingRequestType = ENeonPoolingRequestType::Authority) override;
	
};

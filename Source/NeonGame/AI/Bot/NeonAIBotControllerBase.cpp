#include "NeonAIBotControllerBase.h"

#include "AI/Component/NeonAIPathFollowingComponent.h"
#include "GameFramework/PlayerState.h"

ANeonAIBotControllerBase::ANeonAIBotControllerBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer
	.SetDefaultSubobjectClass<UNeonAIPathFollowingComponent>(TEXT("PathFollowingComponent")))
{
	bWantsPlayerState = true;
}

void ANeonAIBotControllerBase::PostInitializeComponents()
{
	Super::PostInitializeComponents();
}

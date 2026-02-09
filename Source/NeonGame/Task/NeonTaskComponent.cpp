#include "NeonTaskComponent.h"

UNeonTaskComponent::UNeonTaskComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}
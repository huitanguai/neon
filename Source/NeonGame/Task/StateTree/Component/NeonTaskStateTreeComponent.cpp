#include "NeonTaskStateTreeComponent.h"
#include "Task/StateTree/Schema/NeonTaskComponentSchema.h"

UNeonTaskStateTreeComponent::UNeonTaskStateTreeComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	bStartLogicAutomatically = false;
}

TSubclassOf<UStateTreeSchema> UNeonTaskStateTreeComponent::GetSchema() const
{
	return UNeonTaskComponentSchema::StaticClass();
}


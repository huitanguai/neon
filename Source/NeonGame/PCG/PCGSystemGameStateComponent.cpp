#include "PCGSystemGameStateComponent.h"

UPCGSystemGameStateComponent::UPCGSystemGameStateComponent()
	: UGameStateComponent(FObjectInitializer::Get())
{
}

void UPCGSystemGameStateComponent::InitializeComponent()
{
	Super::InitializeComponent();
	if (!IsUnreachable())
	{
		BP_InitializeComponent();
	}
}

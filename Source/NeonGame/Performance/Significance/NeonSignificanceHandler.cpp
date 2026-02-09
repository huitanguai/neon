#include "NeonSignificanceHandler.h"

#include "Components/PrimitiveComponent.h"

void UNeonSignificanceDisableOverlapHandler::ApplyProfile()
{
	Super::ApplyProfile();

	for (auto& WeakActorComponent : TargetComponents)
	{
		if (WeakActorComponent.IsValid())
		{
			if (UPrimitiveComponent* PrimitiveComponent = Cast<UPrimitiveComponent>(WeakActorComponent.Get()))
			{
				PrimitiveComponent->SetGenerateOverlapEvents(false);
			}
		}
	}
}

void UNeonSignificanceDisableOverlapHandler::RevertProfile()
{
	for (auto& WeakActorComponent : TargetComponents)
	{
		if (WeakActorComponent.IsValid())
		{
			if (UPrimitiveComponent* PrimitiveComponent = Cast<UPrimitiveComponent>(WeakActorComponent.Get()))
			{
				PrimitiveComponent->SetGenerateOverlapEvents(true);
			}
		}
	}
	
	Super::RevertProfile();
}

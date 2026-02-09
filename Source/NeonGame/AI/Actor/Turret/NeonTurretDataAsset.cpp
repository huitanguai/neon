#include "NeonTurretDataAsset.h"

#include "NeonAITurretBase.h"

void UNeonTurretDataAsset::ApplyConfig(AActor* InActor)
{
	if (!InActor)
	{
		return;
	}
	if(ANeonAITurretBase* Turret = Cast<ANeonAITurretBase>(InActor))
	{
		Turret->ApplyDataAsset(this);
	}
	
}

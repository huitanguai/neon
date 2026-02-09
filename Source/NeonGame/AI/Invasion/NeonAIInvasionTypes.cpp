#include "NeonAIInvasionTypes.h"
#include "NeonAIInvasionSubsystem.h"

void UNeonAIInvasionScriptSpawnerBase::Initialize(UNeonAISpawnerSubsystemBase* SpawnerSubsystem)
{
	Super::Initialize(SpawnerSubsystem);
	if (IsValid(SpawnerSubsystem))
	{
		if (UWorld* World = SpawnerSubsystem->GetWorld())
		{
			CachedInvasionSubsystem = World->GetSubsystem<UNeonAIInvasionSubsystem>();
		}
	}
}

void UNeonAIInvasionScriptSpawnerBase::Reset()
{
	Super::Reset();
	CachedInvasionSubsystem = nullptr;
}

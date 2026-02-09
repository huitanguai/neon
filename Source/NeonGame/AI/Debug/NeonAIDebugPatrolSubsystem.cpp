


#include "NeonAIDebugPatrolSubsystem.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "UI/IndicatorSystem/IndicatorDescriptor.h"
#include "UI/IndicatorSystem/LyraIndicatorManagerComponent.h"
#include "NeonAIDebugSettings.h"

#include "AI/Character/NeonAICharacter.h"
#include "AI/Spawn/POI/NeonAIBasePOIActor.h"


#include "HAL/IConsoleManager.h"


namespace  UE::NeonAI::Debug
{
	//bool bEnablePatrolDebug = false;

	//FAutoConsoleVariableRef CVarNeonAIDebugEnablePatrolDebug(
	//	TEXT("neon.ai.debug.EnablePatrolDebug"),
	//	bEnablePatrolDebug,
	//	TEXT("Enable Patrol Debug"),
	//	ECVF_Default);


	void OnCommandInvokeDebugPatrol(UWorld* World)
	{
		if (IsValid(World))
		{
			//UScriptNeonAIDebugPatrolSubsystem* LocalSystem = World->GetSubsystem<UScriptNeonAIDebugPatrolSubsystem>();

			World->ForEachSubsystem<UScriptNeonAIDebugPatrolSubsystem>(
				[](UScriptNeonAIDebugPatrolSubsystem* LocalSystem)
				{
					if (IsValid(LocalSystem))
					{
						LocalSystem->OnDebugPatrol();
					}
				}
			);
		}
	}

	FAutoConsoleCommandWithWorld CFuncNeonDebugPatrol(
		TEXT("neon.ai.debug.ToggleDebugPatrol"),
		TEXT("Enable Patrol Debug"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&OnCommandInvokeDebugPatrol)
	);
}

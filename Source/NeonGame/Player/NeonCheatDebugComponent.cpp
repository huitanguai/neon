#include "Player/NeonCheatDebugComponent.h"

#include "DrawDebugHelpers.h"
#include "HAL/IConsoleManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonCheatDebugComponent)

UNeonCheatDebugComponent::UNeonCheatDebugComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	bAutoActivate = false;
	SetIsReplicatedByDefault(true);
}

void UNeonCheatDebugComponent::ClientDrawDebugSphere_Implementation(const FVector& Center, float Radius, int32 Segments, const FLinearColor& Color, float Duration, float Thickness)
{
#if ENABLE_DRAW_DEBUG	
	IConsoleVariable* CVarAllow = IConsoleManager::Get().FindConsoleVariable(TEXT("Neon.DebugDrawFromServer"));
	if (CVarAllow && CVarAllow->GetInt() == 0)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	DrawDebugSphere(World, Center, Radius, Segments, Color.ToFColor(true), false, Duration, 0, Thickness);
#endif
}
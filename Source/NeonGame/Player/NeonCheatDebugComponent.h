#pragma once

#include "CoreMinimal.h"

#include "Components/ActorComponent.h"

#include "NeonCheatDebugComponent.generated.h"

/**
 * Replicated helper component for DS->Client debug visualization (single client).
 * Component is attached to the owning PlayerController; server triggers Client RPCs to draw debug shapes.
 */
UCLASS()
class NEONGAME_API UNeonCheatDebugComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNeonCheatDebugComponent();

	UFUNCTION(Client, Unreliable)
	void ClientDrawDebugSphere(const FVector& Center, float Radius, int32 Segments, const FLinearColor& Color, float Duration, float Thickness);
};
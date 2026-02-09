// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "NeonAIMoveTargetInterface.generated.h"

class AActor;

/**
 * Design note:
 * - AI MoveTarget arrival checks assume a round target; for boxy/elongated actors we project the bounds
 *   onto the approach direction to get a direction-aware acceptance radius.
 * - We expose a helper to query by direction (for movement calculations) and one to query by actor
 *   (behavior trees can pass in the seeker actor directly).
 * - A destination helper returns an adjusted move-to point near the target along the approach direction
 *   to avoid unreachable endpoints on large/non-spherical targets.
 * - A toggle lets call sites or implementers opt out of direction-aware math if a plain radius is preferred.
 * - The anchor defaults to the actor location to avoid per-implementation boilerplate, but games can
 *   override it if the logical center differs from the transform origin.
 */
UINTERFACE(MinimalAPI, Blueprintable, Category = "AI|MoveTarget")
class UNeonAIMoveTargetInterface : public UInterface
{
	GENERATED_BODY()
};

class INeonAIMoveTargetInterface
{
	GENERATED_BODY()

public:
	// Whether to use direction-aware acceptance tests; disable to fall back to a generic radius.
	virtual bool IsDirectionalAcceptanceEnabled() const;

	// Anchor used as the target's logical center when computing approach direction.
	virtual FVector GetMoveTargetAnchorLocation() const;

	// Returns an acceptance radius that depends on the approach direction (target -> seeker direction).
	virtual float GetMoveTargetAcceptanceRadiusForDirection(const FVector& ApproachDirection) const;

	// Convenience query that derives the direction from the seeker actor's location.
	virtual float GetMoveTargetAcceptanceRadiusForActor(const AActor* MovingActor) const;

	// Returns an adjusted destination along the approach direction to avoid overshooting large/boxy targets.
	virtual FVector GetMoveTargetDestinationForActor(const AActor* MovingActor) const;

	// Whether hatred targeting should use the adjusted destination instead of raw actor location.
	virtual bool ShouldUseAdjustedDestinationForHatred() const;
};

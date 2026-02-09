#include "NeonAIMoveTargetInterface.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"

FVector INeonAIMoveTargetInterface::GetMoveTargetAnchorLocation() const
{
	const AActor* OwnerActor = Cast<const AActor>(this);
	return OwnerActor ? OwnerActor->GetActorLocation() : FVector::ZeroVector;
}

bool INeonAIMoveTargetInterface::IsDirectionalAcceptanceEnabled() const
{
	return true;
}

float INeonAIMoveTargetInterface::GetMoveTargetAcceptanceRadiusForDirection(const FVector& ApproachDirection) const
{
	const AActor* OwnerActor = Cast<const AActor>(this);
	if (!OwnerActor)
	{
		return 0.f;
	}

	FVector SafeDirection = ApproachDirection;
	if (!SafeDirection.Normalize())
	{
		return 0.f;
	}

	FVector BoundsOrigin = FVector::ZeroVector;
	FVector BoundsExtent = FVector::ZeroVector;
	OwnerActor->GetActorBounds(/*bOnlyCollidingComponents=*/true, BoundsOrigin, BoundsExtent);

	if (!IsDirectionalAcceptanceEnabled())
	{
		// Fallback to a simple spherical radius using the largest extent.
		return BoundsExtent.GetMax();
	}

	// Project an AABB onto the query direction to approximate a support radius for boxy/elongated targets.
	const float ProjectedExtent = FVector::DotProduct(SafeDirection.GetAbs(), BoundsExtent);
	return ProjectedExtent;
}

float INeonAIMoveTargetInterface::GetMoveTargetAcceptanceRadiusForActor(const AActor* MovingActor) const
{
	const AActor* OwnerActor = Cast<const AActor>(this);
	if (!OwnerActor || !MovingActor)
	{
		return 0.f;
	}

	const FVector Anchor = GetMoveTargetAnchorLocation();
	const AActor* MovementSource = MovingActor;
	if (const AController* Controller = Cast<AController>(MovingActor))
	{
		if (const APawn* Pawn = Controller->GetPawn())
		{
			MovementSource = Pawn;
		}
	}

	const FVector ApproachDirection = (MovementSource->GetActorLocation() - Anchor).GetSafeNormal();

	return GetMoveTargetAcceptanceRadiusForDirection(ApproachDirection);
}

FVector INeonAIMoveTargetInterface::GetMoveTargetDestinationForActor(const AActor* MovingActor) const
{
	const AActor* OwnerActor = Cast<const AActor>(this);
	if (!OwnerActor)
	{
		return FVector::ZeroVector;
	}

	// 如果没有启用方向接受，或者没有MovingActor，返回Anchor
	const FVector Anchor = GetMoveTargetAnchorLocation();
	if (!IsDirectionalAcceptanceEnabled() || !MovingActor)
	{
		return Anchor;
	}

	const AActor* MovementSource = MovingActor;
	if (const AController* Controller = Cast<AController>(MovingActor))
	{
		if (const APawn* Pawn = Controller->GetPawn())
		{
			MovementSource = Pawn;
		}
		// 没有Pawn的Controller位置大概率不对，返回Anchor
		else
		{
			return Anchor;
		}
	}

	const FVector ApproachDirection = (MovementSource->GetActorLocation() - Anchor).GetSafeNormal();
	if (!ApproachDirection.IsNearlyZero())
	{
		const float AcceptanceRadius = GetMoveTargetAcceptanceRadiusForDirection(ApproachDirection);
		return Anchor + ApproachDirection * AcceptanceRadius;
	}

	return Anchor;
}

bool INeonAIMoveTargetInterface::ShouldUseAdjustedDestinationForHatred() const
{
	return true;
}

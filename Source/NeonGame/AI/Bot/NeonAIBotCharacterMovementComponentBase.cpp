#include "NeonAIBotCharacterMovementComponentBase.h"

#include "AbilitySystemComponent.h"
#include "Base/Character/NeonCharacterBase.h"

bool UNeonAIBotCharacterMovementComponentBase::CanPerformRotation()
{
	check(CharacterOwner);

	// Check the cached state is valid
	if (bCanPerformRotation.IsSet())
	{
		// Cache the value
		const bool theValue = bCanPerformRotation.GetValue();

		// Reset the cached value
		bCanPerformRotation.Reset();

		// Return the result
		return theValue;
	}

	// Check the movement rotation mode is valid
	if (!(bOrientRotationToMovement || bUseControllerDesiredRotation))
	{
		return false;
	}

	// Check the movement rotation locked state
	if (IsUpdateRotationIgnored())
	{
		return false;
	}

	// Check the movement mode is valid
	if (MovementMode == MOVE_Custom)
	{
		return false;
	}

	// Check the character owner controlled state
	if (!CharacterOwner->IsLocallyControlled())
	{
		return false;
	}	
	
	// @TODO gameplay tag callback
	if (UAbilitySystemComponent* AbilityComponent = CharacterBase->GetAbilitySystemComponent())
	{
		if (AbilityComponent->HasAnyMatchingGameplayTags(BlockedRotationTags))
		{
			return false;
		}
	}

	// @TODO
	if (CharacterBase && (CharacterBase->IsBotControlled() || CharacterBase->IsPlayerControlled()) && CharacterBase->IsTargetedRotationMode4GameplayTag() && bCanPerformRotationAsTargeted)
	{
		return true;
	}

	// If haven't any movement input, we don't perform rotation
	if (!HasPlayerInput())
	{
		return false;
	}

	// Check the velocity size
	if (!IsHorizontalMoving())
	{
		return false;
	}

	// Success
	return true;
}

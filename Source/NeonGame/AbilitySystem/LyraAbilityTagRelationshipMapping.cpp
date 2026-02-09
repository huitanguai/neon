// Copyright Epic Games, Inc. All Rights Reserved.

#include "AbilitySystem/LyraAbilityTagRelationshipMapping.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraAbilityTagRelationshipMapping)

void ULyraAbilityTagRelationshipMapping::GetAbilityTagsToBlockAndCancel(const FGameplayTagContainer& AbilityTags, FGameplayTagContainer* OutTagsToBlock, FGameplayTagContainer* OutTagsToCancel) const
{
	// Simple iteration for now
	for (int32 i = 0; i < AbilityTagRelationships.Num(); i++)
	{
		const FLyraAbilityTagRelationship& Tags = AbilityTagRelationships[i];
		if (AbilityTags.HasTag(Tags.AbilityTag))
		{
			if (OutTagsToBlock)
			{
				OutTagsToBlock->AppendTags(Tags.AbilityTagsToBlock);
			}
			if (OutTagsToCancel)
			{
				OutTagsToCancel->AppendTags(Tags.AbilityTagsToCancel);
			}
		}
	}
}

void ULyraAbilityTagRelationshipMapping::GetRequiredAndBlockedActivationTags(const FGameplayTagContainer& AbilityTags, FGameplayTagContainer* OutActivationRequired, FGameplayTagContainer* OutActivationBlocked) const
{
	// Simple iteration for now
	for (int32 i = 0; i < AbilityTagRelationships.Num(); i++)
	{
		const FLyraAbilityTagRelationship& Tags = AbilityTagRelationships[i];
		if (AbilityTags.HasTag(Tags.AbilityTag))
		{
			if (OutActivationRequired)
			{
				OutActivationRequired->AppendTags(Tags.ActivationRequiredTags);
			}
			if (OutActivationBlocked)
			{
				OutActivationBlocked->AppendTags(Tags.ActivationBlockedTags);
			}
		}
	}
}

bool ULyraAbilityTagRelationshipMapping::IsAbilityCancelledByTag(const FGameplayTagContainer& AbilityTags, const FGameplayTag& ActionTag) const
{
	// Simple iteration for now
	for (int32 i = 0; i < AbilityTagRelationships.Num(); i++)
	{
		const FLyraAbilityTagRelationship& Tags = AbilityTagRelationships[i];

		if (Tags.AbilityTag == ActionTag && Tags.AbilityTagsToCancel.HasAny(AbilityTags))
		{
			return true;
		}
	}
	return false;
}

TArray<FLyraAbilityTagRelationship> ULyraAbilityTagRelationshipMapping::GetAllRelationships()
{
	return AbilityTagRelationships;
}

void ULyraAbilityTagRelationshipMapping::ModifyAbilityTagRelationshipsByType(const FGameplayTag& AbilityTag, const FLyraAbilityTagRelationshipModification& ModifyTags, const RelationshipType ChangeType)
{
	FLyraAbilityTagRelationship* ModifyRelationship = AbilityTagRelationships.FindByPredicate([AbilityTag] (const FLyraAbilityTagRelationship& Relationship)
	{
		return Relationship.AbilityTag == AbilityTag;
	});

	if (ModifyRelationship)
	{
		auto ProcessModification = [](FGameplayTagContainer& TargetContainer, const FLyraAbilityTagRelationshipModification& Modification)
		{
			if (!Modification.IsValid()) return;
        
			if (Modification.ModificationType == ETagModificationType::Add)
			{
				TargetContainer.AppendTags(Modification.TagsToModify);
			}
			else
			{
				TargetContainer.RemoveTags(Modification.TagsToModify);
			}
		};

		if (ChangeType == RelationshipType::ModifyBlock)
		{
					ProcessModification(ModifyRelationship->AbilityTagsToBlock, ModifyTags);
		}

		if (ChangeType == RelationshipType::ModifyCancel)
		{
			ProcessModification(ModifyRelationship->AbilityTagsToCancel, ModifyTags);
		}

		if (ChangeType == RelationshipType::ModifyActivationRequired)
		{
			ProcessModification(ModifyRelationship->ActivationRequiredTags, ModifyTags);
		}

		if (ChangeType == RelationshipType::ModifyActivationBlocked)
		{
			ProcessModification(ModifyRelationship->ActivationBlockedTags, ModifyTags);
		}
		
	}
}








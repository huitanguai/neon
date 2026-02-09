// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraAbilitySet.h"

#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "LyraAbilitySystemComponent.h"
#include "LyraLogChannels.h"
#include "Abilities/NeonSkillGameplayAbilityBase.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraAbilitySet)

void FLyraAbilitySet_GrantedHandles::AddAbilitySpecHandle(const FGameplayAbilitySpecHandle& Handle)
{
	if (Handle.IsValid())
	{
		AbilitySpecHandles.Add(Handle);
	}
}

void FLyraAbilitySet_GrantedHandles::AddGameplayEffectHandle(const FActiveGameplayEffectHandle& Handle)
{
	if (Handle.IsValid())
	{
		GameplayEffectHandles.Add(Handle);
	}
}

void FLyraAbilitySet_GrantedHandles::AddAttributeSet(UAttributeSet* Set)
{
	GrantedAttributeSets.Add(Set);
}

void FLyraAbilitySet_GrantedHandles::TakeFromAbilitySystem(ULyraAbilitySystemComponent* LyraASC)
{
	check(LyraASC);

	if (!LyraASC->IsOwnerActorAuthoritative())
	{
		// Must be authoritative to give or take ability sets.
		return;
	}

	for (const FGameplayAbilitySpecHandle& Handle : AbilitySpecHandles)
	{
		if (Handle.IsValid())
		{
			LyraASC->ClearAbility(Handle);
		}
	}

	for (const FActiveGameplayEffectHandle& Handle : GameplayEffectHandles)
	{
		if (Handle.IsValid())
		{
			LyraASC->RemoveActiveGameplayEffect(Handle);
		}
	}

	for (UAttributeSet* Set : GrantedAttributeSets)
	{
		LyraASC->RemoveSpawnedAttribute(Set);
	}

	AbilitySpecHandles.Reset();
	GameplayEffectHandles.Reset();
	GrantedAttributeSets.Reset();
}

ULyraAbilitySet::ULyraAbilitySet(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void ULyraAbilitySet::GiveToAbilitySystem(ULyraAbilitySystemComponent* LyraASC, FLyraAbilitySet_GrantedHandles* OutGrantedHandles, UObject* SourceObject) const
{
	check(LyraASC);

	if (!LyraASC->IsOwnerActorAuthoritative())
	{
		// Must be authoritative to give or take ability sets.
		return;
	}
	
	// Grant the attribute sets.
	for (int32 SetIndex = 0; SetIndex < GrantedAttributes.Num(); ++SetIndex)
	{
		const FLyraAbilitySet_AttributeSet& SetToGrant = GrantedAttributes[SetIndex];

		if (!IsValid(SetToGrant.AttributeSet))
		{
			NEON_UE_LOG(nullptr, LogLyraAbilitySystem, Error, TEXT("GrantedAttributes[%d] on ability set [%s] is not valid"), SetIndex, *GetNameSafe(this));
			continue;
		}

		UAttributeSet* NewSet = NewObject<UAttributeSet>(LyraASC->GetOwner(), SetToGrant.AttributeSet);
		LyraASC->AddAttributeSetSubobject(NewSet);

		if (OutGrantedHandles)
		{
			OutGrantedHandles->AddAttributeSet(NewSet);
		}
	}

	// Grant the gameplay abilities.
	for (int32 AbilityIndex = 0; AbilityIndex < GrantedGameplayAbilities.Num(); ++AbilityIndex)
	{
		const FLyraAbilitySet_GameplayAbility& AbilityToGrant = GrantedGameplayAbilities[AbilityIndex];

		if (!IsValid(AbilityToGrant.Ability))
		{
			NEON_UE_LOG(nullptr, LogLyraAbilitySystem, Error, TEXT("GrantedGameplayAbilities[%d] on ability set [%s] is not valid."), AbilityIndex, *GetNameSafe(this));
			continue;
		}

		if (FGameplayAbilitySpec* AbilitySpec = LyraASC->FindAbilitySpecFromClass(AbilityToGrant.Ability))
		{
			if (SourceObject && SourceObject==AbilitySpec->SourceObject)
			{
				NEON_UE_LOG(nullptr, LogLyraAbilitySystem, Error, TEXT("GrantedGameplayAbilities[%d] on ability set [%s] is already given."), AbilityIndex, *GetNameSafe(this));
				continue;
			}
		}

		ULyraGameplayAbility* AbilityCDO = AbilityToGrant.Ability->GetDefaultObject<ULyraGameplayAbility>();

		FGameplayAbilitySpec AbilitySpec(AbilityCDO, AbilityToGrant.AbilityLevel);
		AbilitySpec.SourceObject = SourceObject;
		AbilitySpec.Priority = AbilityToGrant.Priority;
		AbilitySpec.bExclusiveConsume = AbilityToGrant.bExclusiveConsume;

		AbilitySpec.GetDynamicSpecSourceTags().AddTag(AbilityToGrant.InputTag);

		const FGameplayAbilitySpecHandle AbilitySpecHandle = LyraASC->GiveAbility(AbilitySpec);

		if (OutGrantedHandles)
		{
			OutGrantedHandles->AddAbilitySpecHandle(AbilitySpecHandle);
		}
		if (AbilityToGrant.bAutoActive)
		{
			LyraASC->TryActivateAbility(AbilitySpecHandle);
		}
	}

	// Grant the gameplay effects.
	for (int32 EffectIndex = 0; EffectIndex < GrantedGameplayEffects.Num(); ++EffectIndex)
	{
		const FLyraAbilitySet_GameplayEffect& EffectToGrant = GrantedGameplayEffects[EffectIndex];

		if (!IsValid(EffectToGrant.GameplayEffect))
		{
			NEON_UE_LOG(nullptr, LogLyraAbilitySystem, Error, TEXT("GrantedGameplayEffects[%d] on ability set [%s] is not valid"), EffectIndex, *GetNameSafe(this));
			continue;
		}

		const UGameplayEffect* GameplayEffect = EffectToGrant.GameplayEffect->GetDefaultObject<UGameplayEffect>();
		const FActiveGameplayEffectHandle GameplayEffectHandle = LyraASC->ApplyGameplayEffectToSelf(GameplayEffect, EffectToGrant.EffectLevel, LyraASC->MakeEffectContext());

		if (OutGrantedHandles)
		{
			OutGrantedHandles->AddGameplayEffectHandle(GameplayEffectHandle);
		}
	}
}

void ULyraAbilitySet::RemoveFromAbilitySystem(ULyraAbilitySystemComponent* LyraASC, FLyraAbilitySet_GrantedHandles* OutGrantedHandles) const
{
	check(LyraASC);
	
	if (!LyraASC->IsOwnerActorAuthoritative())
	{
		return;
	}
	
	OutGrantedHandles->TakeFromAbilitySystem(LyraASC);
}

FGameplayTag ULyraAbilitySet::GetFirstInputTag() const
{
	if (!GrantedGameplayAbilities.IsEmpty())
	{
		FLyraAbilitySet_GameplayAbility GAItem = GrantedGameplayAbilities[0];
		return GAItem.InputTag;
	}
	return FGameplayTag::EmptyTag;
}

FGameplayTag ULyraAbilitySet::GetFirstAbilityTag() const
{
	if (!GrantedGameplayAbilities.IsEmpty())
	{
		if (const TSubclassOf<ULyraGameplayAbility> Ability = GrantedGameplayAbilities[0].Ability)
		{
			if (ULyraGameplayAbility* AbilityCDO = Ability->GetDefaultObject<ULyraGameplayAbility>())
			{
				if (const FGameplayTagContainer* TagContainer = AbilityCDO->GetCooldownTags())
				{
					return TagContainer->First();
				}	
			}
		}
	}
	return FGameplayTag::EmptyTag;
}

int32 ULyraAbilitySet::GetFirstAbilityChargeTimes() const
{
	if (!GrantedGameplayAbilities.IsEmpty())
	{
		if (const TSubclassOf<ULyraGameplayAbility> Ability = GrantedGameplayAbilities[0].Ability)
		{
			if (UNeonSkillGameplayAbilityBase* AbilityCDO = Cast<UNeonSkillGameplayAbilityBase>(Ability->GetDefaultObject()))
			{
				return AbilityCDO->GetMaxCharges();
			}
		}
	}
	return 0;
}

FGameplayTag ULyraAbilitySet::GetFirstAbilityCooldownDurationMessageTag() const
{
	if (!GrantedGameplayAbilities.IsEmpty())
	{
		if (const TSubclassOf<ULyraGameplayAbility> Ability = GrantedGameplayAbilities[0].Ability)
		{
			if (UNeonSkillGameplayAbilityBase* AbilityCDO = Cast<UNeonSkillGameplayAbilityBase>(Ability->GetDefaultObject()))
			{
				return AbilityCDO->DurationMessageTag;
			}
		}
	}
	return FGameplayTag::EmptyTag;
}

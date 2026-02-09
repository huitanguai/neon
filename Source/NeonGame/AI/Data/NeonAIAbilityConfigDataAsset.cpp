#include "NeonAIAbilityConfigDataAsset.h"

#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AI/NeonAILog.h"
#include "AI/Character/NeonAICharacter.h"
#include "Tools/NeonLogSetting.h"

void UNeonAIAbilityConfigAsset::ApplyConfig(AActor* InActor)
{
	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(InActor))
	{
		if (AICharacter->HasAuthority())
		{
			AICommonAbilityConfig = AICharacter->AICommonAbilityConfig;
			// 技能是在被控制器控制时添加的
			AICharacter->ApplyAIAbilityConfig(this);
		}
	}
	else
	{
		ensureAlwaysMsgf(false, TEXT("Config Target is not ANeonAICharacter"));
	}
}

void UNeonAIAbilityConfigAsset::GiveToAbilitySystem(ULyraAbilitySystemComponent* LyraASC,
	FLyraAbilitySet_GrantedHandles* OutGrantedHandles, UObject* SourceObject) const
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
			NEON_UE_LOG(this, LogNeonAIData, Error, TEXT("GrantedAttributes[%d] on ability set [%s] is not valid"), SetIndex, *GetNameSafe(this));
			continue;
		}

		UAttributeSet* NewSet = NewObject<UAttributeSet>(LyraASC->GetOwner(), SetToGrant.AttributeSet);
		LyraASC->AddAttributeSetSubobject(NewSet);

		if (OutGrantedHandles)
		{
			OutGrantedHandles->AddAttributeSet(NewSet);
		}
	}

	const TArray<FLyraAbilitySet_GameplayAbility> CombinedGameplayAbilities = GetCombinedGrantedGameplayAbilities();
	// Grant the gameplay abilities.
	for (int32 AbilityIndex = 0; AbilityIndex < CombinedGameplayAbilities.Num(); ++AbilityIndex)
	{
		const FLyraAbilitySet_GameplayAbility& AbilityToGrant = CombinedGameplayAbilities[AbilityIndex];

		if (!IsValid(AbilityToGrant.Ability))
		{
			NEON_UE_LOG(this, LogNeonAIData, Error, TEXT("GrantedGameplayAbilities[%d] on ability set [%s] is not valid."), AbilityIndex, *GetNameSafe(this));
			continue;
		}

		if (FGameplayAbilitySpec* AbilitySpec = LyraASC->FindAbilitySpecFromClass(AbilityToGrant.Ability))
		{
			if (SourceObject && SourceObject==AbilitySpec->SourceObject)
			{
				NEON_UE_LOG(this, LogNeonAIData, Error, TEXT("GrantedGameplayAbilities[%d] on ability set [%s] is already given."), AbilityIndex, *GetNameSafe(this));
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
			NEON_UE_LOG(this, LogNeonAIData, Error, TEXT("GrantedGameplayEffects[%d] on ability set [%s] is not valid"), EffectIndex, *GetNameSafe(this));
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

void UNeonAIAbilityConfigAsset::RemoveFromAbilitySystem(ULyraAbilitySystemComponent* LyraASC,
	FLyraAbilitySet_GrantedHandles* OutGrantedHandles) const
{
	check(LyraASC);
	
	if (!LyraASC->IsOwnerActorAuthoritative())
	{
		return;
	}

	if (!OutGrantedHandles)
	{
		return;
	}
	
	OutGrantedHandles->TakeFromAbilitySystem(LyraASC);
}

TArray<FLyraAbilitySet_GameplayAbility> UNeonAIAbilityConfigAsset::GetCombinedGrantedGameplayAbilities() const
{
	TArray<FLyraAbilitySet_GameplayAbility> Result = GrantedGameplayAbilities;

	if (AICommonAbilityConfig)
	{
		for (int32 i = 0; i < AICommonAbilityConfig->GrantedGameplayAbilities.Num(); ++i)
		{
			TSubclassOf<ULyraGameplayAbility> CommonAbility = AICommonAbilityConfig->GrantedGameplayAbilities[i].Ability;
			bool IsOverrideCommonAbility = false;
			for (int32 j = 0; j < GrantedGameplayAbilities.Num(); ++j)
			{
				TSubclassOf<ULyraGameplayAbility> SelfAbility = GrantedGameplayAbilities[j].Ability;
				if (SelfAbility.Get() &&
					CommonAbility.Get() && 
					SelfAbility.Get()->IsChildOf(CommonAbility.Get()))
				{
					IsOverrideCommonAbility = true;
					break;
				}
			}
			if (!IsOverrideCommonAbility)
			{
				Result.Add(AICommonAbilityConfig->GrantedGameplayAbilities[i]);
			}
		}
	}
	return Result;
}

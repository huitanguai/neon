#pragma once

#include "AbilitySystem/LyraAbilitySet.h"
#include "AI/NeonAIConfigAsset.h"
#include "NeonAIAbilityConfigDataAsset.generated.h"

UCLASS(Const)
class NEONGAME_API UNeonAIAbilityConfigAsset : public UNeonAIPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual void ApplyConfig(AActor* InActor) override;
	
	// Grants the ability set to the specified ability system component.
	// The returned handles can be used later to take away anything that was granted.
	void GiveToAbilitySystem(ULyraAbilitySystemComponent* LyraASC, FLyraAbilitySet_GrantedHandles* OutGrantedHandles, UObject* SourceObject = nullptr) const;

	/** 移除之前添加的AbilitySet */
	void RemoveFromAbilitySystem(ULyraAbilitySystemComponent* LyraASC, FLyraAbilitySet_GrantedHandles* OutGrantedHandles) const;

	TArray<FLyraAbilitySet_GameplayAbility> GetCombinedGrantedGameplayAbilities() const;

	
	// Gameplay abilities to grant when this ability set is granted.
	UPROPERTY(EditDefaultsOnly, Category = "Gameplay Abilities", meta=(TitleProperty=Ability))
	TArray<FLyraAbilitySet_GameplayAbility> GrantedGameplayAbilities;

	// Gameplay effects to grant when this ability set is granted.
	UPROPERTY(EditDefaultsOnly, Category = "Gameplay Effects", meta=(TitleProperty=GameplayEffect))
	TArray<FLyraAbilitySet_GameplayEffect>	GrantedGameplayEffects;

	// Attribute sets to grant when this ability set is granted.
	UPROPERTY(EditDefaultsOnly, Category = "Attribute Sets", meta=(TitleProperty=AttributeSet))
	TArray<FLyraAbilitySet_AttributeSet>	GrantedAttributes;
protected:
	TObjectPtr<const UNeonAIAbilityConfigAsset>				AICommonAbilityConfig;
};
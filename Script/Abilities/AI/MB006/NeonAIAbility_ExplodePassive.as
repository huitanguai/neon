//部位破坏后触发自爆GA
UCLASS(meta = (DisplayName = "ExplodePassive", Category = "NeonAI|Ability"))
class UNeonAIAbility_ExplodePassive : UNeonAIAbilityBase
{
	UPROPERTY(EditDefaultsOnly, Category = "Config", DisplayName = "部位的名字")
	TSet<FName> CheckPartName;

	UPROPERTY(EditDefaultsOnly, Category = "Config", DisplayName = "True为怪物死亡时触发自爆GA, false为以上任一部位被破坏触发自爆GA")
	bool bUseDeadExplode = false;

	UPROPERTY(EditDefaultsOnly, Category = "Config", DisplayName = "激活爆炸的GATag")
	FGameplayTagContainer ExplodeGATag;
	
	UPROPERTY(EditDefaultsOnly, Category = "Config", DisplayName = "阻止通用死亡表现流程Tag")
	FGameplayTag BlockGeneralDeadTag;

	UFUNCTION()
	void OnPartDestroy(const FName&in BodyPartName)
	{
		if (CheckPartName.Contains(BodyPartName))
		{
			GetLyraAbilitySystemComponentFromActorInfo().AddLooseGameplayTag(BlockGeneralDeadTag);
			GetAbilitySystemComponentFromActorInfo().TryActivateAbilitiesByTag(ExplodeGATag);
		}
	}

	UFUNCTION()
	void OnCharacterDead(ACharacter Character)
	{
		GetAbilitySystemComponentFromActorInfo().TryActivateAbilitiesByTag(ExplodeGATag);
	}

	UFUNCTION(BlueprintOverride)
	void ActivateAbility()
	{
		AActor AbilityActor = GetAvatarActorFromActorInfo();
		if (!IsValid(AbilityActor))
		{
			return;
		}
		ANeonAICharacter AbilityCharacter = Cast<ANeonAICharacter>(AbilityActor);

		if (!IsValid(AbilityCharacter))
		{
			return;
		}
		UHitReactionComponent HitReactionComponent = AbilityCharacter.GetComponentByClass(UHitReactionComponent);
		if (!IsValid(HitReactionComponent))
		{
			EndAbility();
			return;
		}

		if (bUseDeadExplode)
		{
			//直接赋予Tag
			GetLyraAbilitySystemComponentFromActorInfo().AddLooseGameplayTag(BlockGeneralDeadTag);
			AbilityCharacter.OnCharacterPreDeath.AddUFunction(this, n"OnCharacterDead");
		}
		else
		{
			HitReactionComponent.OnBodyPartHealthDepleted.AddUFunction(this, FName("OnPartDestroy"));
		}
	}

};
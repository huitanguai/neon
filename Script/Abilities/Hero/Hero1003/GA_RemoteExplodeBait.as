class UScriptNeonGameplayAbility_Shin_RemoteExplodeBait : UNeonSkillGameplayAbilityBase
{
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Abilities")
	TSubclassOf<UNeonGameplayAbility_Shin_TacticalAbility> TacticalGAClass;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Abilities")
	TSubclassOf<UNeonGameplayAbility> BaitExplodeSelfGAClass;

    default InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    default NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
    default ActivationPolicy = ELyraAbilityActivationPolicy::OnInputTriggered;
    default SkillCD = 0.f;
	default CooldownPolicy = EAbilityCooldownPolicy::NoCooldown;

	UFUNCTION(BlueprintOverride)
	void ActivateAbility()
	{
		PlayRemoteExplodeBaitAnimMontage();
		TryRemoteExplodeBait();
	}

	UFUNCTION(BlueprintOverride)
	bool CanActivateAbility(FGameplayAbilityActorInfo ActorInfo, const FGameplayAbilitySpecHandle Handle, FGameplayTagContainer&out RelevantTags) const
	{
		ULyraAbilitySystemComponent ASC = GetLyraAbilitySystemComponentFromActorInfo();
		if (!IsValid(ASC))
		{
			Error(f"LyraAbilitySystemComponent is not valid in {GetName()}");
			return false;
		}
		bool bIsBaitSpawned = ASC.HasGameplayTag(GameplayTags::OwnedTag_Hero_Action_Skill_Active_LeftHand_1003Q1Bait);
		bool bHasDetonationReachedMinTime = NeonAbilitySystem::HasDetonationReachedMinTime(ASC, TacticalGAClass, System::GetGameTimeInSeconds());
		bool bCanActivateAbility = bIsBaitSpawned && bHasDetonationReachedMinTime;

		return bCanActivateAbility;
	}

	void TryRemoteExplodeBait()
	{
		const ANeonAIBotCharacterBase BaitCharacter = NeonAbilitySystem::GetBaitFromAbilityInstance(GetLyraAbilitySystemComponentFromActorInfo(), TacticalGAClass);
		if (IsValid(BaitCharacter))
		{
			// 远程引爆诱饵
			BaitCharacter.GetLyraAbilitySystemComponent().TryActivateAbilityByClass(BaitExplodeSelfGAClass);
			EndAbility();
		}
	}

	UFUNCTION(BlueprintEvent)
	void PlayRemoteExplodeBaitAnimMontage()
	{}
}
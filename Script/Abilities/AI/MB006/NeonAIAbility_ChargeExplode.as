UCLASS(meta = (DisplayName = "ChargeExplode", Category = "NeonAI|Ability"))
class UNeonAIAbility_ChargeExplode : UNeonAIAbilityBase
{

	UPROPERTY(EditDefaultsOnly, Category = "Config", DisplayName = "从技能激活开始 多少秒后爆炸")
	float ExplodeTime = 10.f;

	UPROPERTY(EditDefaultsOnly, Category = "Config", DisplayName = "从技能激活开始 多少秒后开始播放倒计时Loop音")
	float StartSoundTime = 3.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Config", DisplayName = "从技能激活开始 多少秒后开始播放倒计时加速音")
	float StartFastSoundTime = 5.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Config", DisplayName = "播放音效GC", meta = (Categories = "GameplayCue"))
	FGameplayTag SoundGCTag;

	UPROPERTY(EditDefaultsOnly, Category = "Config", DisplayName = "激活爆炸的GATag")
	FGameplayTagContainer ExplodeGATag;

	FTimerHandle ExplodeTimerHandle;

	FTimerHandle StartSoundTimerHandle;

	FTimerHandle StartFastSoundTimeHandle;

	UFUNCTION()
	void ActivateExplode()
	{
		// 激活爆炸GA
		GetAbilitySystemComponentFromActorInfo().TryActivateAbilitiesByTag(ExplodeGATag);
		GetAbilitySystemComponentFromActorInfo().RemoveGameplayCue(SoundGCTag);
		EndAbility();
	}

	UFUNCTION()
	void PlayStartSound()
	{
		// 激活爆炸GA
		FGameplayCueParameters GameplayCueParameters;
		GameplayCueParameters.AbilityLevel = 0;
		GameplayCueParameters.Location = GetAvatarActorFromActorInfo().GetActorLocation();
		GetAbilitySystemComponentFromActorInfo().AddGameplayCueWithParameters(SoundGCTag, GameplayCueParameters);
	}

	UFUNCTION()
	void PlayStartFastSound()
	{
		// 激活爆炸GA
		FGameplayCueParameters GameplayCueParameters;
		GameplayCueParameters.AbilityLevel = 1;
		GameplayCueParameters.Location = GetAvatarActorFromActorInfo().GetActorLocation();
		GetAbilitySystemComponentFromActorInfo().AddGameplayCueWithParameters(SoundGCTag, GameplayCueParameters);
	}


	UFUNCTION(BlueprintOverride)
	void ActivateAbility()
	{
		ExplodeTimerHandle = System::SetTimer(this, "ActivateExplode", ExplodeTime, false);
		StartSoundTimerHandle = System::SetTimer(this, "PlayStartSound", StartSoundTime, false);
		StartFastSoundTimeHandle = System::SetTimer(this, "PlayStartFastSound", StartFastSoundTime, false);
	}

	UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
	{
		System::ClearAndInvalidateTimerHandle(ExplodeTimerHandle);
		System::ClearAndInvalidateTimerHandle(StartSoundTimerHandle);
		System::ClearAndInvalidateTimerHandle(StartFastSoundTimeHandle);
	}
};
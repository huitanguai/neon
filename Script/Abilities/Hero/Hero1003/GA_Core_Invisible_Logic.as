
/*
 * 该GA是真正实现隐身逻辑的地方, 监听GameplayTag的Add/Remove来激活/取消隐身效果
 * GA_Core_Invisible_Active和GA_CheatDeath都会触发该GA
 * GameplayTag的Add/Remove由GameplayEffect来实现
 */
UCLASS()
class UScriptNeonGameplayAbility_InvisibleLogic : UNeonSkillGameplayAbilityBase
{
    access Internal = private;

	default InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	default NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	default ActivationPolicy = ELyraAbilityActivationPolicy::OnInputTriggered;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Config|Invisible")
	UShinAbilityConfig AbilityConfig;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|Invisible")
	TSubclassOf<UDroneEffectComponent> DroneEffectComponentClass;

	access:Internal
	UDroneEffectComponent DroneEffectComponent;
	FName DroneEffectSocketName1 = n"sev01Socket";
	FName DroneEffectSocketName2 = n"sev02Socket";

	access:Internal
	UAbilityAsync_WaitGameplayTagAdded WaitForWeaponFireTask;

	// 隐身GEHandle
	access:Internal
	FActiveGameplayEffectHandle ActiveGameplayEffectHandle;

	UFUNCTION(BlueprintCallable)
	void InitializeDroneEffectComponent()
	{
		DroneEffectComponent = GetAvatarActorFromActorInfo().GetOrCreateComponent(DroneEffectComponentClass);
		if (IsValid(DroneEffectComponent))
		{
			DroneEffectComponent.Initialize();
			DroneEffectComponent.InitializeDroneSet(DroneEffectComponent.DroneMeshComp, DroneEffectSocketName1);
			DroneEffectComponent.InitializeDroneSet(DroneEffectComponent.DroneMeshComp, DroneEffectSocketName2);
		}
	}

    UFUNCTION(BlueprintOverride)
    void ActivateAbilityFromEvent(const FGameplayEventData& EventData)
    {
        ListenForWeaponFire();
		PlayDroneFlyAnimMontage();
        ActivateInvisibleLogic();
    }

	UFUNCTION(BlueprintOverride)
	void OnEndAbility(bool bWasCancelled)
	{
		StopDroneFlyAnimMontage();
		RemoveListenForWeaponFire();
		ChangeSpeedRatio(1.f);
		StartExitInvisibilityState();
		EndAffectAI();
		EndCameraPostProcess();
		PlayExitInvisibleAudio();
	}

    access:Internal
	void ActivateInvisibleLogic()
	{
		ChangeSpeedRatio(AbilityConfig.InvisibleAccelerationRate);
		StartEnterInvisibilityState();
		TryAffectAI();
		StartCameraPostProcess();
		PlayEnterInvisibleAudio();
	}

	access:Internal
	UFUNCTION()
	void OnEnterInvisibleAudioEventLoaded(UObject LoadedObject)
	{
		UAkAudioEvent AudioEvent = Cast<UAkAudioEvent>(LoadedObject);
		if (AudioEvent == nullptr)
			return;

		if (AbilityConfig.EnterInvisibleAudioEvent.Get() == AudioEvent)
		{
			PlayAKSound(AudioEvent);
		}
	}

	access:Internal
	void PlayEnterInvisibleAudio()
	{
		if (!AbilityConfig.EnterInvisibleAudioEvent.IsNull() && AbilityConfig.EnterInvisibleAudioEvent.IsPending())
		{
			AbilityConfig.EnterInvisibleAudioEvent.LoadAsync(FOnSoftObjectLoaded(this, n"OnEnterInvisibleAudioEventLoaded"));
		}
		else
		{
			PlayAKSound(AbilityConfig.EnterInvisibleAudioEvent.Get());
		}
		PlayAKSound(AbilityConfig.InvisibleTriggerVoiceAudioEvent.Get());
	}

	access:Internal
	UFUNCTION()
	void OnExitInvisibleAudioEventLoaded(UObject LoadedObject)
	{
		UAkAudioEvent AudioEvent = Cast<UAkAudioEvent>(LoadedObject);
		if (AudioEvent == nullptr)
			return;

		if (AbilityConfig.ExitInvisibleAudioEvent.Get() == AudioEvent)
		{
			PlayAKSound(AudioEvent);
		}
	}

	access:Internal
	void PlayExitInvisibleAudio()
	{
		if (!AbilityConfig.ExitInvisibleAudioEvent.IsNull())
		{
			if (AbilityConfig.ExitInvisibleAudioEvent.IsValid())
			{
				PlayAKSound(AbilityConfig.ExitInvisibleAudioEvent.Get());
			}
			else
			{
				AbilityConfig.ExitInvisibleAudioEvent.LoadAsync(FOnSoftObjectLoaded(this, n"OnExitInvisibleAudioEventLoaded"));
			}
		}
	}

	void StartEnterInvisibilityState()
	{
		UNeonScriptAbilityLogicHelperPawnComponent AbilityLogicHelperPawnComponent = ScriptAbilityLogicHelperPawnComponent::FindScriptAbilityLogicHelperPawnComponent(GetLyraCharacterFromActorInfo());
		if (!IsValid(AbilityLogicHelperPawnComponent))
			return;

		AbilityLogicHelperPawnComponent.EnterInvisibilityState(GetLyraCharacterFromActorInfo(), AbilityConfig.InvisibleFadeOutDuration);
	}

	void StartExitInvisibilityState()
	{
		UNeonScriptAbilityLogicHelperPawnComponent AbilityLogicHelperPawnComponent = ScriptAbilityLogicHelperPawnComponent::FindScriptAbilityLogicHelperPawnComponent(GetLyraCharacterFromActorInfo());
		if (!IsValid(AbilityLogicHelperPawnComponent))
			return;

		AbilityLogicHelperPawnComponent.ExitInvisibilityState(GetLyraCharacterFromActorInfo(), AbilityConfig.InvisibleFadeInDuration);
	}

	void TryAffectAI()
	{
		UNeonAIStimulusSubsystem AIStimulusSubsystem = UNeonAIStimulusSubsystem::Get();
		if (IsValid(AIStimulusSubsystem))
		{
			ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(GetAvatarActorFromActorInfo());
			if (IsValid(LyraCharacter))
			{
				AIStimulusSubsystem.TryAffectAIPerception(LyraCharacter, this);
			}
		}
	}

	void EndAffectAI()
	{
		UNeonAIStimulusSubsystem AIStimulusSubsystem = UNeonAIStimulusSubsystem::Get();
		if (IsValid(AIStimulusSubsystem))
		{
			ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(GetAvatarActorFromActorInfo());
			if (IsValid(LyraCharacter))
			{
				AIStimulusSubsystem.EndAffectAIPerception(LyraCharacter, this);
			}
		}
	}

	void PlayDroneFlyAnimMontage()
	{
		if (IsValid(DroneEffectComponent))
		{
			DroneEffectComponent.SetDroneVisibility(true);
		}
	}

	void StopDroneFlyAnimMontage()
	{
		if (IsValid(DroneEffectComponent))
		{
			DroneEffectComponent.SetDroneVisibility(false);
		}
	}

	void StartCameraPostProcess()
	{
		UNeonCameraPostProcessMgrComponent CameraPostProcessMgrComponent = UNeonCameraPostProcessMgrComponent::FindNeonCameraPostProcessMgrComponent(GetControllerFromActorInfo());
		if (IsValid(CameraPostProcessMgrComponent))
		{
			CameraPostProcessMgrComponent.StartCameraPostProcessByTag(GameplayTags::CameraPostProcess_Invisible);
			ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(GetAvatarActorFromActorInfo());
			if (IsValid(LyraCharacter))
			{
				LyraCharacter.Mesh.SetCustomDepthStencilValue(1);
			}
		}
	}

	void EndCameraPostProcess()
	{
		UNeonCameraPostProcessMgrComponent CameraPostProcessMgrComponent = UNeonCameraPostProcessMgrComponent::FindNeonCameraPostProcessMgrComponent(GetControllerFromActorInfo());
		if (IsValid(CameraPostProcessMgrComponent))
		{
			CameraPostProcessMgrComponent.EndCameraPostProcessByTag(GameplayTags::CameraPostProcess_Invisible);
			ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(GetAvatarActorFromActorInfo());
			if (IsValid(LyraCharacter))
			{
				LyraCharacter.Mesh.SetCustomDepthStencilValue(0);
			}
		}
	}

	void PlayAKSound(UAkAudioEvent AudioEvent)
	{
		AkGameplay::PostEventAtLocation(AudioEvent, GetLyraCharacterFromActorInfo().GetActorLocation(), FRotator::ZeroRotator);
	}

	// 监听开火打断隐身
	void ListenForWeaponFire() 
	{
		WaitForWeaponFireTask = AngelscriptAbilityAsync::WaitGameplayTagAddToActor(GetAvatarActorFromActorInfo(), GameplayTags::OwnedTag_Hero_Action_Weapon_Fire);
		WaitForWeaponFireTask.Added.AddUFunction(this, n"OnWeaponFireInterrupt");
		WaitForWeaponFireTask.Activate();
	}

	// 开火打断隐身, 但是如果当前处于消音状态, 则不打断隐身
	UFUNCTION()
	void OnWeaponFireInterrupt()
	{
		// 如果当前处于消音状态, 则不打断隐身
		UAbilitySystemComponent ASC = GetAbilitySystemComponentFromActorInfo();
		if (ASC.IsValid_())
		{
			FGameplayTagContainer OwnedTags;
			ASC.GetOwnedGameplayTags(OwnedTags);
			if (OwnedTags.HasTagExact(GameplayTags::Status_Active_GhostTrigger)) return;
		}

		// 打断隐身
		CancelAbility();
	}

	// 移除监听开火打断隐身
	void RemoveListenForWeaponFire()
	{
		if (WaitForWeaponFireTask.IsValid_())
		{
			WaitForWeaponFireTask.EndAction();
			WaitForWeaponFireTask = nullptr;
		}
	}

    void ChangeSpeedRatio(float InSpeedRatio)
    {
        ALyraCharacter LyraCharacter = GetLyraCharacterFromActorInfo();
        UCharacterMovementComponent CharacterMovement = LyraCharacter.CharacterMovement;
        if (CharacterMovement.IsValid_())
        {
            UNeonCharacterMovementComponentBase CharacterMovementBase = Cast<UNeonCharacterMovementComponentBase>(CharacterMovement);
            if (CharacterMovementBase.IsValid_())
            {
                CharacterMovementBase.SetSpeedScale(InSpeedRatio);
            }
        }
    }
}
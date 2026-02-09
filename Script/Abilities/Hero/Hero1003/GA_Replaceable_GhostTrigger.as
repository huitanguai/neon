enum ECurrentAnimationState
{
	Default,
	ShoulderToWaist,
	ShoulderToMuzzle,
	MuzzleToWaist,
	WaistToMuzzle,
	WaistToShoulder,
	MuzzleToShoulder,
	WaistLoop,
	MuzzleLoop,
}

class UScriptNeonGameplayAbility_GhostTrigger : UNeonGameplayAbility_Replaceable_GhostTrigger
{
	access Internal = private;

	default InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	default NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	default ActivationPolicy = ELyraAbilityActivationPolicy::OnInputTriggered;
	default CooldownPolicy = EAbilityCooldownPolicy::StartCooldownOnEndAbility;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|AbilityConfig")
	UShinAbilityConfig AbilityConfig;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config")
	FName DeviceSocketName = n"DetonationDeviceSocket";

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config")
	FName ShoulderToWaistSectionName = n"ShoulderToWaist";

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config")
	FName ShoulderToMuzzleSectionName = n"ShoulderToMuzzle";

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config")
	FName WaistToShoulderSectionName = n"WaistToShoulder";

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config")
	FName MuzzleToShoulderSectionName = n"MuzzleToShoulder";

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config")
	FName MuzzleToWaistSectionName = n"MuzzleToWaist";

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config")
	FName WaistToMuzzleSectionName = n"WaistToMuzzle";

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config")
	FName WaistLoopNotifyName = n"WaistLoop";

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config")
	FName MuzzleLoopNotifyName = n"MuzzleLoop";

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config")
	FName RetrievalNotifyName = n"Retrieval";

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config")
	TArray<FName> DeviceBoneNames;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config")
	TArray<FName> DroneBoneSocketNames;

	access:Internal
    USkeletalMeshComponent GhostTriggerDeviceComponent;

	access:Internal
	USkeletalMeshComponent GhostTriggerDroneMeshComponent;

	access:Internal
	ECurrentAnimationState CurrentAnimationState = ECurrentAnimationState::Default;

	access:Internal
	FActiveGameplayEffectHandle ActiveEffectHandle;

	access:Internal
	UNiagaraSystem GhostTriggerDroneNiagaraEffect;

	access:Internal
	UNiagaraSystem GhostTriggerMuzzleNiagaraEffect;

	access:Internal
	TArray<UNiagaraComponent> DroneNiagaraComponents;

	access:Internal
	UNiagaraComponent MuzzleNiagaraComponent;

	access:Internal
	bool bIsAiming = false;

	access:Internal
	UPlayMontageCallbackProxy MontageProxy;

	UFUNCTION(BlueprintOverride)
	void InitAbilityConfig()
	{
		if (ensure(AbilityConfig != nullptr))
		{
			SkillCD = AbilityConfig.GhostTriggerSkillCD;
			GhostTriggerDroneNiagaraEffect = AbilityConfig.GhostTriggerDroneNiagaraEffect.Get();
			GhostTriggerMuzzleNiagaraEffect = AbilityConfig.GhostTriggerMuzzleNiagaraEffect.Get();
		}
	}

	UFUNCTION(BlueprintOverride)
	void ActivateAbility()
	{
		GhostTriggerDeviceComponent = GetAvatarActorFromActorInfo().FindComponentByTag(USkeletalMeshComponent, n"SkillDevice");
		GhostTriggerDroneMeshComponent = GetAvatarActorFromActorInfo().FindComponentByTag(USkeletalMeshComponent, n"GhostTriggerDroneMesh");

		bool bIsValid = ensure(GhostTriggerDeviceComponent != nullptr && GhostTriggerDroneMeshComponent != nullptr);
		ErrorIf(!bIsValid, n"LogAbilitysystem", "GhostTriggerDeviceComponent or GhostTriggerDroneMeshComponent is nullptr!");

		SetupDelayedAbilityEnd();
		PlayGhostTriggerActivateMontage();
		PlayGhostTriggerActivateVoiceAudioEvent();
		NotifyMuffleWeapon();
		NotifyWidgetVisible(true);
		PlayDroneDeploymentAnimation();
		ApplyGhostTriggerGameplayEffect();
		AddCameraEffect();
		System::SetTimer(this, f"RemoveCameraEffect", AbilityConfig.CameraEffectDuration, false);
	}

	UFUNCTION(BlueprintOverride)
	void OnTick(float DeltaTime)
	{
		SpawnMuzzleNiagaraEffect();
		TryChangeAnimationState();
	}

	UFUNCTION(BlueprintOverride)
	void OnEndAbility(bool bWasCancelled)
	{
		NotifyUnMuffleWeapon();
		NotifyWidgetVisible(false);
		PlayDroneRetrievalAnimation();
		RemoveGhostTriggerGameplayEffect();
		PlayGhostEndVoiceAudioEvent();
	}

	UFUNCTION(BlueprintOverride)
	void GetGhostTriggerConfig(float32& AlertSuppressionDistance, float32& ThreatImmunityDistance)
	{
		AlertSuppressionDistance = AbilityConfig.AlertSuppressionDistance;
		ThreatImmunityDistance = AbilityConfig.ThreatImmunityDistance;
	}

	access:Internal
    UFUNCTION()
	void CallEndAbility()
	{
		EndAbility();
	}

	/**
	 * @brief 技能持续时间结束后结束GA
	 */
	access:Internal
    void SetupDelayedAbilityEnd()
	{
		UAbilityTask_WaitDelay WaitDelayTask = AngelscriptAbilityTask::WaitDelay(this, AbilityConfig.GhostTriggerDuration);
		WaitDelayTask.OnFinish.AddUFunction(this, n"CallEndAbility");
		WaitDelayTask.ReadyForActivation();
	}

	/**
	 * @brief 播放消音激活动画
	 */
	access:Internal
    void PlayGhostTriggerActivateMontage()
	{
		UAbilityTask_PlayMontageAndWait PlayMontageTask = AngelscriptAbilityTask::PlayMontageAndWait(this, n"GhostTriggerActivateMontage", AbilityConfig.GhostTriggerActivateMontage.Get());
		PlayMontageTask.ReadyForActivation();
	}

	/**
	 * @brief 播放消音激活语音
	 */
	access:Internal
    void PlayGhostTriggerActivateVoiceAudioEvent()
	{
		AkGameplay::PostEvent(AbilityConfig.GhostTriggerActivateAudioEvent, GetAvatarActorFromActorInfo(), 0);
	}

	access:Internal
	void PlayGhostEndVoiceAudioEvent()
	{
		AkGameplay::PostEvent(AbilityConfig.GhostTriggerEndAudioEvent, GetAvatarActorFromActorInfo(), 0);
	}

	/**
	 * @brief 通知武器消音
	 */
	access:Internal
    void NotifyMuffleWeapon()
	{
		if (Neon::IsDedicatedServerOrStandalone(this))
		{
			UNeonScriptAbilityLogicHelperPawnComponent AbilityLogicHelperPawnComponent = ScriptAbilityLogicHelperPawnComponent::FindScriptAbilityLogicHelperPawnComponent(GetLyraCharacterFromActorInfo());
			if (!IsValid(AbilityLogicHelperPawnComponent))
				return;

			AbilityLogicHelperPawnComponent.MulticastSetShouldMuffleWeapon(true);
		}
	}

	/**
	 * @brief 通知武器取消消音
	 */
	access:Internal
    void NotifyUnMuffleWeapon()
	{
		if (Neon::IsDedicatedServerOrStandalone(this))
		{
			UNeonScriptAbilityLogicHelperPawnComponent AbilityLogicHelperPawnComponent = ScriptAbilityLogicHelperPawnComponent::FindScriptAbilityLogicHelperPawnComponent(GetLyraCharacterFromActorInfo());
			if (!IsValid(AbilityLogicHelperPawnComponent))
				return;

			AbilityLogicHelperPawnComponent.MulticastSetShouldMuffleWeapon(false);
		}
	}

	/**
	 * @brief 通知GhostTriggerWidget是否可见
	 * @param bVisible 是否可见
	 */
	access:Internal
	void NotifyWidgetVisible(bool bVisible)
	{
		FNeonMessageWithBool Message;
		Message.bFlag = bVisible;
		UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Ability_Message_Activation_GhostTrigger, Message);
	}

	/**
	 * @brief 播放无人机激活Montage
	 */
	access:Internal
	void PlayDroneDeploymentAnimation()
	{
		bIsAiming = Neon::GetIsGunAiming(GetLyraCharacterFromActorInfo());
		// 根据是否瞄准状态选择播放的montage section
		FName StartSectionName = bIsAiming ? ShoulderToMuzzleSectionName : ShoulderToWaistSectionName;

		if (Neon::IsClientOrStandalone(this))
		{
			// 本地客户端播放Montage
			MontageProxy = Gameplay::CreateProxyObjectForPlayMontage(
				GhostTriggerDroneMeshComponent,
				AbilityConfig.GhostTriggerDroneMontage.Get(),
				1.f,
				0.f,
				StartSectionName
			);
			MontageProxy.OnNotifyBegin.AddUFunction(this, n"OnDroneDeploymentAnimationCompleted");

			// 本地客户端生成无人机特效
			SpawnDroneNiagaraEffect();

			ECurrentAnimationState NewState = bIsAiming ? ECurrentAnimationState::ShoulderToMuzzle : ECurrentAnimationState::ShoulderToWaist;
			ChangeAnimationState(NewState);

			// 服务器多播其他客户端播放无人机激活Montage
			UNeonScriptAbilityLogicHelperPawnComponent AbilityLogicHelperPawnComponent = ScriptAbilityLogicHelperPawnComponent::FindScriptAbilityLogicHelperPawnComponent(GetLyraCharacterFromActorInfo());
			if (AbilityLogicHelperPawnComponent.IsValid_())
			{
				AbilityLogicHelperPawnComponent.ServerPlayDroneAnimMontage(GhostTriggerDroneMeshComponent, AbilityConfig.GhostTriggerDroneMontage.Get(), StartSectionName);
				AbilityLogicHelperPawnComponent.ServerSetDroneVisible(GhostTriggerDroneMeshComponent, GhostTriggerDeviceComponent, DeviceBoneNames, true);
				AbilityLogicHelperPawnComponent.ServerSpawnDroneNiagaraEffect(GhostTriggerDroneNiagaraEffect, GhostTriggerDroneMeshComponent, DroneBoneSocketNames);
			}
		}
	}

	access:Internal
    UFUNCTION()
	void OnDroneDeploymentAnimationCompleted(FName NotifyName)
	{
		if (CurrentAnimationState == ECurrentAnimationState::ShoulderToMuzzle && NotifyName == MuzzleLoopNotifyName)
		{
			ChangeAnimationState(ECurrentAnimationState::MuzzleLoop);
		}
		else if (CurrentAnimationState == ECurrentAnimationState::ShoulderToWaist && NotifyName == WaistLoopNotifyName)
		{
			ChangeAnimationState(ECurrentAnimationState::WaistLoop);
		}
	}

	/**
	 * @brief 生成无人机特效
	 */
	access:Internal
	void SpawnDroneNiagaraEffect()
	{
		if (GhostTriggerDroneNiagaraEffect.IsValid_())
		{
			for (int i = 0; i < DroneBoneSocketNames.Num(); i++)
			{
				UNiagaraComponent NiagaraComp = Niagara::SpawnSystemAttached(
					GhostTriggerDroneNiagaraEffect,
					GhostTriggerDroneMeshComponent,
					DroneBoneSocketNames[i],
					FVector::ZeroVector,
					FRotator::ZeroRotator,
					EAttachLocation::SnapToTarget,
					false
				);

				DroneNiagaraComponents.AddUnique(NiagaraComp);
			}
		}
	}

	/**
	 * @brief 播放无人机收回Montage
	 */
	access:Internal
	void PlayDroneRetrievalAnimation()
	{
		if (!Neon::IsClientOrStandalone(this))
			return;

		bIsAiming = Neon::GetIsGunAiming(GetLyraCharacterFromActorInfo());
		// 根据是否瞄准状态选择播放的montage section
		FName EndSectionName = bIsAiming ? MuzzleToShoulderSectionName : WaistToShoulderSectionName;

		// 当前处于MuzzleLoop或WaistLoop状态时, 播放收回Montage
		if (CurrentAnimationState == ECurrentAnimationState::MuzzleLoop || CurrentAnimationState == ECurrentAnimationState::WaistLoop)
		{
			MontageProxy = Gameplay::CreateProxyObjectForPlayMontage(
				GhostTriggerDroneMeshComponent,
				AbilityConfig.GhostTriggerDroneMontage.Get(),
				1.f,
				0.f,
				EndSectionName
			);
			MontageProxy.OnNotifyBegin.AddUFunction(this, n"OnDroneRetrievalAnimationCompleted");

			// 服务器多播其他客户端播放无人机激活Montage
			UNeonScriptAbilityLogicHelperPawnComponent AbilityLogicHelperPawnComponent = ScriptAbilityLogicHelperPawnComponent::FindScriptAbilityLogicHelperPawnComponent(GetLyraCharacterFromActorInfo());
			if (AbilityLogicHelperPawnComponent.IsValid_())
			{
				AbilityLogicHelperPawnComponent.ServerPlayDroneAnimMontage(GhostTriggerDroneMeshComponent, AbilityConfig.GhostTriggerDroneMontage.Get(), EndSectionName);
			}
		}

		// 切换对应状态
		ECurrentAnimationState NewState = bIsAiming ? ECurrentAnimationState::MuzzleToShoulder : ECurrentAnimationState::WaistToShoulder;
		ChangeAnimationState(NewState);
	}

	/**
	 * @brief 无人机收回Montage播放完成回调
	 */
	access:Internal
    UFUNCTION()
	void OnDroneRetrievalAnimationCompleted(FName NotifyName)
	{
		if (NotifyName == RetrievalNotifyName)
		{
			// 无人机收回完成后, 销毁特效以及隐藏Mesh
			DestroyDroneNiagaraEffect();
			GhostTriggerDroneMeshComponent.SetVisibility(false);

			// 切换回默认状态
			ChangeAnimationState(ECurrentAnimationState::Default);

			// 广播其他客户端回收无人机
			UNeonScriptAbilityLogicHelperPawnComponent AbilityLogicHelperPawnComponent = ScriptAbilityLogicHelperPawnComponent::FindScriptAbilityLogicHelperPawnComponent(GetLyraCharacterFromActorInfo());
			if (AbilityLogicHelperPawnComponent.IsValid_())
			{
				AbilityLogicHelperPawnComponent.ServerSetDroneVisible(GhostTriggerDroneMeshComponent, GhostTriggerDeviceComponent, DeviceBoneNames, false);
				AbilityLogicHelperPawnComponent.ServerDestroyDroneNiagaraEffect();
			}
		}
	}

	/**
	 * @brief 销毁无人机特效
	 */
	access:Internal
	void DestroyDroneNiagaraEffect()
	{
		for (UNiagaraComponent NiagaraComp : DroneNiagaraComponents)
		{
			if (NiagaraComp.IsValid_())
			{
				NiagaraComp.DestroyComponent();
			}
		}
		DroneNiagaraComponents.Empty();
		
		if (MuzzleNiagaraComponent != nullptr)
		{
			MuzzleNiagaraComponent.DestroyComponent();
			MuzzleNiagaraComponent = nullptr;
		}
	}

	access:Internal
	void TryChangeAnimationState()
	{
		if (!Neon::IsClientOrStandalone(this))
			return;

		FName FunctionName = NAME_None;
		FName SectionName = NAME_None;
		ECurrentAnimationState NewState = ECurrentAnimationState::Default;
		bIsAiming = Neon::GetIsGunAiming(GetLyraCharacterFromActorInfo());
		switch (CurrentAnimationState)
		{
			case ECurrentAnimationState::MuzzleLoop: // 当前处于MuzzleLoop状态
			{
				// 如果当前瞄准状态为false, 则MuzzleLoop->MuzzleToWaist
				if (!bIsAiming)
				{
					NewState = ECurrentAnimationState::MuzzleToWaist;
					FunctionName = n"OnDroneMuzzleToWaistAnimationCompleted";
					SectionName = MuzzleToWaistSectionName;
				}
			}
			break;
			case ECurrentAnimationState::WaistLoop: // 当前处于WaistLoop状态
			{
				// 如果当前瞄准状态为true, 则WaistLoop->WaistToMuzzle
				if (bIsAiming)
				{
					NewState = ECurrentAnimationState::WaistToMuzzle;
					FunctionName = n"OnDroneWaistToMuzzleAnimationCompleted";
					SectionName = WaistToMuzzleSectionName;
				}
			}
			break;
			default:
			{
				break;
			}
		}

		if (NewState == ECurrentAnimationState::Default)
			return;

		// 本地客户端播放Montage
		MontageProxy = Gameplay::CreateProxyObjectForPlayMontage(
			GhostTriggerDroneMeshComponent,
			AbilityConfig.GhostTriggerDroneMontage.Get(),
			1.f,
			0.f,
			SectionName
		);

		MontageProxy.OnNotifyBegin.AddUFunction(this, FunctionName);
		ChangeAnimationState(NewState);

		// 发送ServerPRC到服务器, 服务器广播到其他客户端播放无人机激活Montage
		UNeonScriptAbilityLogicHelperPawnComponent AbilityLogicHelperPawnComponent = ScriptAbilityLogicHelperPawnComponent::FindScriptAbilityLogicHelperPawnComponent(GetLyraCharacterFromActorInfo());
		if (AbilityLogicHelperPawnComponent.IsValid_())
		{
			AbilityLogicHelperPawnComponent.ServerPlayDroneAnimMontage(GhostTriggerDroneMeshComponent, AbilityConfig.GhostTriggerDroneMontage.Get(), SectionName);
		}
	}

	access:Internal
	void SpawnMuzzleNiagaraEffect()
	{
		bIsAiming = Neon::GetIsGunAiming(GetLyraCharacterFromActorInfo());
		if (Neon::IsClientOrStandalone(this))
		{
			// 获取武器枪口位置
			FVector OutPos, OutDir;
			GetLyraCharacterFromActorInfo().GetMainHandShootWeaponFireSocketPosData(OutPos, OutDir);
			// 获取特效的旋转角度, 它的X轴应该和武器枪口方向一致
			FRotator OutDirRotator = OutDir.ToOrientationRotator();

			if (MuzzleNiagaraComponent == nullptr && bIsAiming)
			{
				MuzzleNiagaraComponent = Niagara::SpawnSystemAtLocation(
					GhostTriggerMuzzleNiagaraEffect,
					OutPos,
					OutDirRotator
				);

				// 在其他客户端广播生成特效
				UNeonScriptAbilityLogicHelperPawnComponent AbilityLogicHelperPawnComponent = ScriptAbilityLogicHelperPawnComponent::FindScriptAbilityLogicHelperPawnComponent(GetLyraCharacterFromActorInfo());
				if (AbilityLogicHelperPawnComponent.IsValid_())
				{
					AbilityLogicHelperPawnComponent.ServerSpawnMuzzleNiagaraEffect(GhostTriggerMuzzleNiagaraEffect, OutPos, OutDirRotator);
				}
			}
			else if (MuzzleNiagaraComponent != nullptr && !bIsAiming)
			{
				MuzzleNiagaraComponent.DestroyComponent();
				MuzzleNiagaraComponent = nullptr;

				// 在其他客户端广播销毁特效
				UNeonScriptAbilityLogicHelperPawnComponent AbilityLogicHelperPawnComponent = ScriptAbilityLogicHelperPawnComponent::FindScriptAbilityLogicHelperPawnComponent(GetLyraCharacterFromActorInfo());
				if (AbilityLogicHelperPawnComponent.IsValid_())
				{
					AbilityLogicHelperPawnComponent.ServerDestroyMuzzleNiagaraEffect();
				}
			}
			else if (MuzzleNiagaraComponent != nullptr && bIsAiming)
			{
				MuzzleNiagaraComponent.SetWorldLocationAndRotation(OutPos, OutDirRotator);
			}
		}
	}

	/**
	 * @brief 换到新的动画状态, Client Only
	 * @param NewState 新的动画状态
	 */
	access:Internal
	void ChangeAnimationState(ECurrentAnimationState NewState)
	{
		CurrentAnimationState = NewState;
	}

	/**
	 * @brief 无人机从WaistToMuzzle切换到MuzzleLoop状态回调, 如果此时技能已经结束, 则回收无人机
	 */
	access:Internal
	UFUNCTION()
	void OnDroneWaistToMuzzleAnimationCompleted(FName NotifyName)
	{
		// 此时技能已经结束, 回收无人机
		if (CurrentAnimationState == ECurrentAnimationState::WaistToShoulder || CurrentAnimationState == ECurrentAnimationState::MuzzleToShoulder)
		{
			MontageProxy = Gameplay::CreateProxyObjectForPlayMontage(
				GhostTriggerDroneMeshComponent,
				AbilityConfig.GhostTriggerDroneMontage.Get(),
				1.f,
				0.f,
				MuzzleToShoulderSectionName
			);
			MontageProxy.OnNotifyBegin.AddUFunction(this, n"OnDroneRetrievalAnimationCompleted");

			// 服务器多播其他客户端播放无人机激活Montage
			UNeonScriptAbilityLogicHelperPawnComponent AbilityLogicHelperPawnComponent = ScriptAbilityLogicHelperPawnComponent::FindScriptAbilityLogicHelperPawnComponent(GetLyraCharacterFromActorInfo());
			if (AbilityLogicHelperPawnComponent.IsValid_())
			{
				AbilityLogicHelperPawnComponent.ServerPlayDroneAnimMontage(GhostTriggerDroneMeshComponent, AbilityConfig.GhostTriggerDroneMontage.Get(), MuzzleToShoulderSectionName);
			}
		}
		else
		{
			ChangeAnimationState(ECurrentAnimationState::MuzzleLoop);
		}
	}

	access:Internal
	UFUNCTION()
	void OnDroneMuzzleToWaistAnimationCompleted(FName NotifyName)
	{
		// 此时技能已经结束, 回收无人机
		if (CurrentAnimationState == ECurrentAnimationState::WaistToShoulder || CurrentAnimationState == ECurrentAnimationState::MuzzleToShoulder)
		{
			MontageProxy = Gameplay::CreateProxyObjectForPlayMontage(
				GhostTriggerDroneMeshComponent,
				AbilityConfig.GhostTriggerDroneMontage.Get(),
				1.f,
				0.f,
				WaistToShoulderSectionName
			);
			MontageProxy.OnNotifyBegin.AddUFunction(this, n"OnDroneRetrievalAnimationCompleted");

			// 服务器多播其他客户端播放无人机激活Montage
			UNeonScriptAbilityLogicHelperPawnComponent AbilityLogicHelperPawnComponent = ScriptAbilityLogicHelperPawnComponent::FindScriptAbilityLogicHelperPawnComponent(GetLyraCharacterFromActorInfo());
			if (AbilityLogicHelperPawnComponent.IsValid_())
			{
				AbilityLogicHelperPawnComponent.ServerPlayDroneAnimMontage(GhostTriggerDroneMeshComponent, AbilityConfig.GhostTriggerDroneMontage.Get(), WaistToShoulderSectionName);
			}
		}
		else
		{
			ChangeAnimationState(ECurrentAnimationState::WaistLoop);
		}
	}

	/**
	 * @brief 应用消音触发的GameplayEffect, 设置EffectSpec的Duration为技能持续时间, 用于UI显示
	 */
	access:Internal
	void ApplyGhostTriggerGameplayEffect()
	{
		FGameplayEffectSpecHandle EffectSpecHandle = MakeOutgoingGameplayEffectSpec(UNeonGameplayEffect_Duration);
		EffectSpecHandle.AddDynamicAssetTag(GameplayTags::GameplayEffect_GhostTrigger);
		AbilitySystem::SetDuration(EffectSpecHandle, AbilityConfig.GhostTriggerDuration);
		ActiveEffectHandle = ApplyGameplayEffectSpecToOwner(EffectSpecHandle);
	}

	/**
	 * @brief 移除消音触发的GameplayEffect
	 */
	access:Internal
	void RemoveGhostTriggerGameplayEffect()
	{
		RemoveGameplayEffectFromOwnerWithHandle(ActiveEffectHandle);
	}

	/** 
	 * @brief 添加相机效果
	 */
	access:Internal
	void AddCameraEffect()
	{
		if (Neon::IsClientOrStandalone(this))
		{
			GetLyraAbilitySystemComponentFromActorInfo().AddLooseGameplayTag(GameplayTags::Camera_Skill_GhostTrigger);
		}
	}

	/** 
	 * @brief 移除相机效果
	 */
	access:Internal
	UFUNCTION()
	void RemoveCameraEffect()
	{
		if (Neon::IsClientOrStandalone(this))
		{
			GetLyraAbilitySystemComponentFromActorInfo().RemoveLooseGameplayTag(GameplayTags::Camera_Skill_GhostTrigger);
		}
	}
}

enum EChargeState
{
	None,
	WindUp,
	Charging,
	FullCharge
}

class UScriptNeonGameplayAbility_Replaceable_ChargeAttack : UNeonGameplayAbility_Replaceable_ChargeAttack
{
	access Internal = private;

	default InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	default NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	default ActivationPolicy = ELyraAbilityActivationPolicy::OnInputTriggered;
	default CooldownPolicy = EAbilityCooldownPolicy::StartCooldownOnEndAbility;
	default SkillCD = 1.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|AbilityConfig")
	UShinAbilityConfig AbilityConfig;

	// 导爆索类
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|DetonationCord")
	TSubclassOf<ADetonationCord> DetonationCordClass;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|DetonationCord")
	FName DetonationCordSocketName = n"DetonationCordSocket";

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|DetonationCord")
	FName DetonationChargeSocketName = n"DetonationChargeSocket";

	UPROPERTY(BlueprintReadOnly,EditDefaultsOnly,Category = "Config|AO")
	FGameplayTag SkillAimOffsetTag;

	UPROPERTY(BlueprintReadOnly,EditDefaultsOnly,Category = "Config|AO")
  	UBlendSpace SkillAimOffsetBS;

	// 导爆头类
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|DetonationHead")
	TSubclassOf<ADetonationHead> DetonationHeadClass;

	access:Internal
    EChargeState CurState = EChargeState::None;

	access:Internal
    float TotalChargeTime = 0.f;

	access:Internal
	float CurChargeTime = 0.f;

	access:Internal
	float ChargingSectionLength = 1.f;

	access:Internal
	float AttackRange = 0.f;

	access:Internal
	float AttackWidth = 0.f;

	access:Internal
	float AttackHeight = 0.f;

	access:Internal
	UNiagaraSystem ExplostionNiagaraSystem;

	access:Internal
	float ExplosionStep = 150.f;

	access:Internal
	float ExplosionScaleRate = 1.f;

	access:Internal
	FNeonCommonDamageConfig DamageConfig;

	access:Internal
	float Damage = 0.f;

	access:Internal
    FName StartSection = n"WindUp";

	access:Internal
    FName ReleaseAttackSection = n"ReleaseAttack";

	access:Internal
    const int32 AK_INVALID_PLAYING_ID = 0;

	access:Internal
	int32 WindUpSoundEffectEventID = AK_INVALID_PLAYING_ID;

	access:Internal
    int32 ChargingSoundEffectEventID = AK_INVALID_PLAYING_ID;

	access:Internal
	int32 ChargingAudioEventID = AK_INVALID_PLAYING_ID;

	access:Internal
	int32 ChargingFinishSoundEffectEventID = AK_INVALID_PLAYING_ID;

	access:Internal
	int32 ChargingFinishAudioEventID = AK_INVALID_PLAYING_ID;

	access:Internal
    int32 FullChargeSoundEffectEventID = AK_INVALID_PLAYING_ID;

	access:Internal
    int32 ReleaseAttackSoundEffectEventID = AK_INVALID_PLAYING_ID;

	access:Internal
	int32 ReleaseAttackAudioEventID = AK_INVALID_PLAYING_ID;

	access:Internal
	UNiagaraComponent ChargingNiagaraComp;

	access:Internal
	UNiagaraComponent HUDNiagaraComp;

	access:Internal
	ADetonationCord DetonationCord;

	access:Internal
	ADetonationHead DetonationHead;

	access:Internal
	FGameplayMessageListenerHandle ApplyDamageHandle;

	access:Internal
	bool bIsExplosionOccurred = false;

	access:Internal
	bool bApplyDamage = false;

	access:Internal
	USkeletalMeshComponent SkillDeviceComponent;

	UFUNCTION(BlueprintOverride)
	void InitAbilityConfig()
	{
		if (ensure(AbilityConfig != nullptr))
		{
			SkillCD = AbilityConfig.ChargeAttackSkillCD;
			DamageConfig = AbilityConfig.CommonDamageConfig.CommonDamageInfo;
			LoadAysncAsset();
			// LoadAysncSound(AbilityConfig.ChargingAudioEvent);
			// LoadAysncSound(AbilityConfig.FullChargeAudioEvent);
			// LoadAysncSound(AbilityConfig.ReleaseAttackAudioEvent);
			// LoadAysncSound(AbilityConfig.DetonationCordExplosionAudioEvent);
			// LoadAysncEffect(AbilityConfig.ChargingNiagaraEffect);
			// LoadAysncEffect(AbilityConfig.FullChargeNiagaraEffect);
			// LoadAysncEffect(AbilityConfig.DetonationCordExplosionNiagaraEffect);
		}
	}

	UFUNCTION(BlueprintOverride)
	void OnTick(float DeltaTime)
	{
		if (Neon::IsClientOrStandalone(this))
		{
			if (ChargingNiagaraComp.IsValid_())
			{
				float Percent = 0.f;
				float TimeValue = 0.f;
				if (CurState == EChargeState::Charging)
				{
					CurChargeTime += DeltaTime;
					Percent = CurChargeTime / ChargingSectionLength;
					TimeValue = Math::GetMappedRangeValueClamped(FVector2D(0.f, 1.f), FVector2D(0.3f, 1.f), Percent);
				}
				else if (CurState == EChargeState::FullCharge)
				{
					Percent = 1.f;
					TimeValue = 1.f;
				}
				// 修改蓄力特效的进度和颜色
				ChargingNiagaraComp.SetVariableFloat(n"Time", Percent);
				FLinearColor ChargingNiagaraColor = GetChargingNiagaraColor(Percent);
				ChargingNiagaraComp.SetVariableLinearColor(n"Color", ChargingNiagaraColor);
			}

			if (SkillDeviceComponent.IsValid_() && HUDNiagaraComp.IsValid_())
			{
				FVector SkillDeviceLocation = SkillDeviceComponent.GetSocketLocation(DetonationCordSocketName);
				FVector FinalHookDirection;
				GetHookDirection(FinalHookDirection);
				FVector TargetPointInWorld = SkillDeviceLocation + FinalHookDirection * AbilityConfig.BaseAttackRange;
				HUDNiagaraComp.SetVariablePosition(n"Beam_End_Location", TargetPointInWorld);
				
				if (AbilityConfig.bDrawDebug)
				{
					System::DrawDebugSphere(TargetPointInWorld, 20.f, 12, FLinearColor::Red, 2.f, 1.f);
				}
			}
		}
	}

	UFUNCTION(BlueprintOverride)
	void ActivateAbility()
	{
		SkillDeviceComponent = GetAvatarActorFromActorInfo().FindComponentByTag(USkeletalMeshComponent, n"SkillDevice");
		RegisterSkillAimOffset();
		StartChargeAttack();
		PlayDetonationCordMontage(StartSection);
		ListenGameplayEvent();
		// 添加镜头效果
		AddCameraEffect();
	}

	UFUNCTION(BlueprintOverride)
	void OnEndAbility(bool bWasCancelled)
	{
		// 移除镜头
		RemoveCameraEffect();
		UnregisterSkillAimOffset();
		Cleanup();
		// 停止蓄力音效
		StopAudioEvent(FullChargeSoundEffectEventID);
	}

	UFUNCTION(BlueprintOverride)
	void WaitInputReleaseCallBack(float TimeHeld)
	{
		ULyraAbilitySystemComponent LyraASC = GetLyraAbilitySystemComponentFromActorInfo();
		if (LyraASC.IsValid_())
		{
			// 获取前摇长度, 计算蓄力时间
			float WindUpSectionLength = 0;
			WindUpSectionLength = Neon::GetSectionLength(AbilityConfig.ChargeMontage.Get(), 0);
			TotalChargeTime = TimeHeld - WindUpSectionLength;
			GetAttackDamageConfig(AttackRange, AttackWidth, AttackHeight, Damage, ExplosionScaleRate, ExplosionStep);
			ExplostionNiagaraSystem = TotalChargeTime <= 0.6f ? AbilityConfig.FirstLevelExplosionNiagaraEffect.Get() : (TotalChargeTime > 0.6f && TotalChargeTime <= 1.5f ? AbilityConfig.SecondLevelExplosionNiagaraEffect.Get() : AbilityConfig.ThirdLevelExplosionNiagaraEffect.Get());

			// 如果Montage没有正常Blendout, 那么强制结束Ability
			System::SetTimer(this, f"ForceEndAbility", 2.f, false);

			OnReleaseAttack();
		}
	}

	UFUNCTION()
	access:Internal
	void ForceEndAbility()
	{
		// 兜底逻辑, 如果Montage没有正常Blendout, 强制结束Ability
		if (AbilitySystem::IsGameplayAbilityActive(this))
		{
			EndAbility();
		}
	}

	access:Internal
	FLinearColor GetChargingNiagaraColor(float Percent)
	{
		FLinearColor ChargingColor = FLinearColor::White;
		if (Percent >= 0.f && Percent < 0.25f)
		{
			ChargingColor = Math::Lerp(AbilityConfig.ChargingNiagaraColors[0], AbilityConfig.ChargingNiagaraColors[1], Percent * 4.f);
		}
		else if (Percent >= 0.25f && Percent < 0.5f)
		{
			ChargingColor = Math::Lerp(AbilityConfig.ChargingNiagaraColors[1], AbilityConfig.ChargingNiagaraColors[2], (Percent - 0.25f) * 4.f);
		}
		else if (Percent >= 0.5f && Percent < 0.75f)
		{
			ChargingColor = Math::Lerp(AbilityConfig.ChargingNiagaraColors[2], AbilityConfig.ChargingNiagaraColors[3], (Percent - 0.5f) * 4.f);
		}
		else if (Percent >= 0.75f && Percent <= 1.f)
		{
			ChargingColor = Math::Lerp(AbilityConfig.ChargingNiagaraColors[3], AbilityConfig.ChargingNiagaraColors[4], (Percent - 0.75f) * 4.f);
		}
		else if (Percent >= 1.f)
		{
			ChargingColor = AbilityConfig.ChargingNiagaraColors[4];
		}
		return ChargingColor;
	}

	access:Internal
	void GetAttackDamageConfig(float& OutAttackRange, float& OutAttackWidth, float& OutAttackHeight, float& OutDamage, float& OutExplosionScaleRate, float& OutExplosionStep)
	{
		// 获取蓄力长度
		OutAttackRange = AbilityConfig.BaseAttackRange;
		OutAttackWidth = AbilityConfig.BaseAttackWidth;
		OutAttackHeight = AbilityConfig.BaseAttackHeight;
		OutDamage = AbilityConfig.CommonDamageConfig.Damage;
		OutExplosionScaleRate = AbilityConfig.SmallExplosionScaleRate;
		OutExplosionStep = AbilityConfig.SmallExplosionStep;
		
		int32 AttackLevel = AbilityConfig.CommonDamageConfig.CommonDamageInfo.AttackLevel;
		float AttackImpulse = AbilityConfig.CommonDamageConfig.CommonDamageInfo.AttackImpulse;
		float HitVal = AbilityConfig.CommonDamageConfig.CommonDamageInfo.HitVal;
		float SceneDestroyableDamage = AbilityConfig.CommonDamageConfig.CommonDamageInfo.SceneDestroyableDamage;
		int32 SceneDestroyableLevel = AbilityConfig.CommonDamageConfig.CommonDamageInfo.SceneDestroyableLevel;
		float SceneDestroyableMagnitude = AbilityConfig.CommonDamageConfig.CommonDamageInfo.SceneDestroyableMagnitude;
		float OverrideSameTeamDamageMultiplier = AbilityConfig.CommonDamageConfig.CommonDamageInfo.OverrideSameTeamDamageMultiplier;
		switch (CurState)
		{
			case EChargeState::Charging:
			{
				// 计算出Increase/s, 然后添加到BaseValue
				OutAttackRange = OutAttackRange + (TotalChargeTime / ChargingSectionLength) * (AbilityConfig.FullChargeAttackRange - AbilityConfig.BaseAttackRange);
				OutDamage = OutDamage + (TotalChargeTime / ChargingSectionLength) * (AbilityConfig.FullChargeDamage - AbilityConfig.CommonDamageConfig.Damage);
				OutExplosionScaleRate = AbilityConfig.ChargingExplosionScaleRate;
				OutExplosionStep = AbilityConfig.ChargingExplosionStep;
				AttackLevel = AttackLevel + Math::FloorToInt((TotalChargeTime / ChargingSectionLength) * (AbilityConfig.FullChargeAttackLevel - AbilityConfig.CommonDamageConfig.CommonDamageInfo.AttackLevel));
				AttackImpulse = AttackImpulse + (TotalChargeTime / ChargingSectionLength) * (AbilityConfig.FullChargeAttackImpulse - AbilityConfig.CommonDamageConfig.CommonDamageInfo.AttackImpulse);
				HitVal = HitVal + (TotalChargeTime / ChargingSectionLength) * (AbilityConfig.FullChargeHitVal - AbilityConfig.CommonDamageConfig.CommonDamageInfo.HitVal);
				SceneDestroyableDamage = SceneDestroyableDamage + (TotalChargeTime / ChargingSectionLength) * (AbilityConfig.FullChargeSceneDestroyableDamage - AbilityConfig.CommonDamageConfig.CommonDamageInfo.SceneDestroyableDamage);
				SceneDestroyableLevel = SceneDestroyableLevel + Math::FloorToInt((TotalChargeTime / ChargingSectionLength) * (AbilityConfig.FullChargeSceneDestroyableLevel - AbilityConfig.CommonDamageConfig.CommonDamageInfo.SceneDestroyableLevel));
				SceneDestroyableMagnitude = SceneDestroyableMagnitude + (TotalChargeTime / ChargingSectionLength) * (AbilityConfig.FullChargeSceneDestroyableMagnitude - AbilityConfig.CommonDamageConfig.CommonDamageInfo.SceneDestroyableMagnitude);
				OverrideSameTeamDamageMultiplier = OverrideSameTeamDamageMultiplier + (TotalChargeTime / ChargingSectionLength) * (AbilityConfig.FullChargeOverrideSameTeamDamageMultiplier - AbilityConfig.CommonDamageConfig.CommonDamageInfo.OverrideSameTeamDamageMultiplier);
				break;
			}
			case EChargeState::FullCharge:
			{
				OutAttackRange = AbilityConfig.FullChargeAttackRange;
				OutAttackWidth = AbilityConfig.FullChargeAttackWidth;
				OutAttackHeight = AbilityConfig.FullChargeAttackHeight;
				OutDamage = AbilityConfig.FullChargeDamage;
				OutExplosionStep = AbilityConfig.FullChargeExplosionStep;
				OutExplosionScaleRate = AbilityConfig.FullChargeExplosionScaleRate;
				AttackLevel = AbilityConfig.FullChargeAttackLevel;
				AttackImpulse = AbilityConfig.FullChargeAttackImpulse;
				HitVal = AbilityConfig.FullChargeHitVal;
				SceneDestroyableDamage = AbilityConfig.FullChargeSceneDestroyableDamage;
				SceneDestroyableLevel = AbilityConfig.FullChargeSceneDestroyableLevel;
				SceneDestroyableMagnitude = AbilityConfig.FullChargeSceneDestroyableMagnitude;
				OverrideSameTeamDamageMultiplier = AbilityConfig.FullChargeOverrideSameTeamDamageMultiplier;
				break;
			}
			default:
			{
				break;
			}
		}

		DamageConfig.AttackLevel = AttackLevel;
		DamageConfig.AttackImpulse = AttackImpulse;
		DamageConfig.HitVal = HitVal;
		DamageConfig.SceneDestroyableDamage = SceneDestroyableDamage;
		DamageConfig.SceneDestroyableLevel = SceneDestroyableLevel;
		DamageConfig.SceneDestroyableMagnitude = SceneDestroyableMagnitude;
		DamageConfig.OverrideSameTeamDamageMultiplier = OverrideSameTeamDamageMultiplier;
	}

	access:Internal
	void DelayExecuteChargeAttack()
	{
		System::SetTimer(this, f"ExecuteChargeAttack", AbilityConfig.DamageDelayTime, false);
	}

	access:Internal
	UFUNCTION()
	void ExecuteChargeAttack()
	{
		if (bApplyDamage)
			return;

		bApplyDamage = true;
		TArray<AActor> ValidTargets;
		if (FindValidTargetsInAttackArea(ValidTargets))
		{
			for (AActor Target : ValidTargets)
			{
				ApplyDamageToTarget(Target);
			}
		}
	}

	access:Internal
    bool FindValidTargetsInAttackArea(TArray<AActor>& OutValidTargets)
	{
		TArray<AActor> IgnoreActors;
		IgnoreActors.AddUnique(GetAvatarActorFromActorInfo());

		FVector Pos, Direction;
		NeonAbilitySystem::GetCameraPositionAndDirection(GetLyraCharacterFromActorInfo(), Pos, Direction);
		
		FVector StartLoc = GetAvatarActorFromActorInfo().GetActorLocation() + GetAvatarActorFromActorInfo().GetActorUpVector() * 30.f;
		FVector TraceStartLoc = StartLoc + Direction * AbilityConfig.AttackStartOffset;
		FVector BoxCenter = TraceStartLoc + Direction * (AttackRange / 2.f);
		FVector BoxExtents = FVector(AttackRange / 2.0f, AttackWidth / 2.0f, AttackHeight / 2.0f);
		FRotator BoxRotation = Direction.Rotation();
		TArray<EObjectTypeQuery> ObjectTypes;
		ObjectTypes.AddUnique(EObjectTypeQuery::NeonAIPawn);
		ObjectTypes.AddUnique(EObjectTypeQuery::Pawn);
		TArray<AActor> PotentialTargets;
		bool bOverlapped = GlobalFunctionLibrary::GetActorsInOrientedBox(PotentialTargets, ObjectTypes, BoxCenter, BoxExtents, BoxRotation, IgnoreActors, AbilityConfig.bDrawDebug);

		if (!bOverlapped)
			return false;

		TArray<AActor> ActorsToIgnore = PotentialTargets;
		for (AActor Target : PotentialTargets)
		{
			if (!Target.IsValid_())
				continue;

			FHitResult InitialHitResult;
			const auto DebugType = AbilityConfig.bDrawDebug ? EDrawDebugTrace::ForDuration : EDrawDebugTrace::None;
			// todo:暂时去掉对范围内的Actor进行射线检测, 避免穿墙没有伤害的问题, 后续优化
			OutValidTargets.AddUnique(Target);
			// if (GlobalFunctionLibrary::CheckLineOfSight(Target, GetLyraCharacterFromActorInfo().GetActorLocation(), Target.GetActorLocation(), ECollisionChannel::ECC_Visibility, DebugType, InitialHitResult, ActorsToIgnore))
			// {
			// 	OutValidTargets.AddUnique(Target);
			// }
		}

		return !OutValidTargets.IsEmpty();
	}

	access:Internal
    void ApplyDamageToTarget(AActor Target)
	{
		FNeonDamageContext DamageContext;
		DamageContext.Instigator = GetAvatarActorFromActorInfo();
		DamageContext.DamageCauser = GetAvatarActorFromActorInfo();
		DamageContext.Damage = Damage;
		DamageContext.DamageTypeTag = AbilityConfig.CommonDamageConfig.DamageTypeTag;
		// 穿甲随着时间增加, 向下取整
		DamageContext.CommonDamageInfo = DamageConfig;

		UNeonHitCommon::ApplyDamage(Target, DamageContext);
	}

	access:Internal
	UFUNCTION()
	void OnChargeAttackMontageLoaded(UObject LoadedObject)
	{
		if (LoadedObject == AbilityConfig.ChargeMontage.Get())
		{
			ChargingSectionLength = Neon::GetSectionLength(AbilityConfig.ChargeMontage.Get(), 1);
		}
	}

	access:Internal
    void LoadAysncAsset()
	{
		ChargingSectionLength = Neon::GetSectionLength(AbilityConfig.ChargeMontage.Get(), 1);
		// if (!AbilityConfig.ChargeAttackMontage.IsNull() && AbilityConfig.ChargeAttackMontage.IsPending())
		// {
		// 	AbilityConfig.ChargeAttackMontage.LoadAsync(FOnSoftObjectLoaded(this, n"OnChargeAttackMontageLoaded"));
		// }
		// else
		// {
		// 	ChargingSectionLength = Neon::GetSectionLength(AbilityConfig.ChargeAttackMontage.Get(), 1);
		// }

		// if (!DetonationCordClass.IsNull() && DetonationCordClass.IsPending())
		// {
		// 	DetonationCordClass.LoadAsync(FOnSoftClassLoaded());
		// }

		// if (!DetonationHeadClass.IsNull() && DetonationHeadClass.IsPending())
		// {
		// 	DetonationHeadClass.LoadAsync(FOnSoftClassLoaded());
		// }

		// if (!AbilityConfig.ChargingDecalMaterial.IsNull() && AbilityConfig.ChargingDecalMaterial.IsPending())
		// {
		// 	AbilityConfig.ChargingDecalMaterial.LoadAsync(FOnSoftObjectLoaded());
		// }
	}

	access:Internal
    void LoadAysncSound(TSoftObjectPtr<UAkAudioEvent> AkEvent)
	{
		if (!AkEvent.IsNull() && AkEvent.IsPending())
		{
			AkEvent.LoadAsync(FOnSoftObjectLoaded());
		}
	}

	access:Internal
    void LoadAysncEffect(TSoftObjectPtr<UNiagaraSystem> Effect)
	{
		if (!Effect.IsNull() && Effect.IsPending())
		{
			Effect.LoadAsync(FOnSoftObjectLoaded());
		}
	}

	UFUNCTION()
	access:Internal
    void StartChargeAttack()
	{
		PlayChargeMontageSection(StartSection);
	}

	access:Internal
    void PlayChargeMontageSection(FName SectionName)
	{
		UAbilityTask_PlayMontageAndWait PlayMontageAndWaitTask = AngelscriptAbilityTask::PlayMontageAndWait(this, n"ChargeAttackMontageTask", AbilityConfig.ChargeMontage.Get(), 1.f, SectionName, true);
		PlayMontageAndWaitTask.ReadyForActivation();
	}

	UFUNCTION()
	access:Internal
	void PlayDetonationCordMontage(FName SectionName)
	{
		UNeonScriptAbilityLogicHelperPawnComponent AbilityLogicHelperPawnComponent = ScriptAbilityLogicHelperPawnComponent::FindScriptAbilityLogicHelperPawnComponent(GetLyraCharacterFromActorInfo());
		if (AbilityLogicHelperPawnComponent.IsValid_() && SkillDeviceComponent.IsValid_())
		{
			AbilityLogicHelperPawnComponent.MulticastPlayDetonationCordMontage(SkillDeviceComponent, AbilityConfig.DetonationCordMontage.Get(), SectionName);
		}
	}

	access:Internal
    UFUNCTION()
	void OnMontageBlendOut()
	{
		// 如果客户端就结束GA, 那么服务器的EndAbility可能比OnMontageBlendOut先触发, 那么服务器的OnMontageBlendOut就不会触发了
		// 但是OnMontageBlendOut本身只有结束GA的作用, 不会触发其他事件, 所以ok
		EndAbility();
	}

	access:Internal
	UFUNCTION()
	void OnMontageInterrupted()
	{
		CancelAbility();
	}

	access:Internal
    void ListenGameplayEvent()
	{
		UAbilityTask_WaitGameplayEvent WindUpEvent = AngelscriptAbilityTask::WaitGameplayEvent(this, GameplayTags::Event_Montage_ChargeAttack_WindUp);
		WindUpEvent.EventReceived.AddUFunction(this, n"OnWindUp");
		WindUpEvent.ReadyForActivation();

		UAbilityTask_WaitGameplayEvent ChargingEvent = AngelscriptAbilityTask::WaitGameplayEvent(this, GameplayTags::Event_Montage_ChargeAttack_Charging);
		ChargingEvent.EventReceived.AddUFunction(this, n"OnCharging");
		ChargingEvent.ReadyForActivation();

		// 满蓄动画会一直循环, 所以只触发一次回调事件,
		UAbilityTask_WaitGameplayEvent FullChargeEvent = AngelscriptAbilityTask::WaitGameplayEvent(this, GameplayTags::Event_Montage_ChargeAttack_FullChargeLoop, nullptr, true);
		FullChargeEvent.EventReceived.AddUFunction(this, n"OnFullCharge");
		FullChargeEvent.ReadyForActivation();

		UAbilityTask_WaitGameplayEvent ChargeCameraShakeEvent = AngelscriptAbilityTask::WaitGameplayEvent(this, GameplayTags::Event_Montage_ChargeAttack_ChargeCameraShake);
		ChargeCameraShakeEvent.EventReceived.AddUFunction(this, n"StartChargeCameraShake");
		ChargeCameraShakeEvent.ReadyForActivation();

		UAbilityTask_WaitGameplayEvent FullChargeCameraShakeEvent = AngelscriptAbilityTask::WaitGameplayEvent(this, GameplayTags::Event_Montage_ChargeAttack_FullChargeCameraShake, nullptr, true);
		FullChargeCameraShakeEvent.EventReceived.AddUFunction(this, n"StartFullChargeCameraShake");
		FullChargeCameraShakeEvent.ReadyForActivation();

		UAbilityTask_WaitGameplayEvent ReleaseAttackCameraShakeEvent = AngelscriptAbilityTask::WaitGameplayEvent(this, GameplayTags::Event_Montage_ChargeAttack_ReleaseAttackCameraShake);
		ReleaseAttackCameraShakeEvent.EventReceived.AddUFunction(this, n"StartReleaseAttackCameraShake");
		ReleaseAttackCameraShakeEvent.ReadyForActivation();
	}

	access:Internal
    UFUNCTION()
	void OnWindUp(FGameplayEventData Payload)
	{
		CurState = EChargeState::WindUp;
		PlayWindUpAudioEvent();
	}

	access:Internal
    void PlayWindUpAudioEvent()
	{
		WindUpSoundEffectEventID = AkGameplay::PostEvent(AbilityConfig.WindUpAudioEvent.Get(), GetAvatarActorFromActorInfo(), 0);
	}

	access:Internal
    UFUNCTION()
	void OnCharging(FGameplayEventData Payload)
	{
		CurState = EChargeState::Charging;
		PlayChargingAudioEvent();
		PlayChargingNiagaraEffect();
		PlayChargingHUDEffect();
	}

	access:Internal
    void PlayChargingAudioEvent()
	{
		ChargingSoundEffectEventID = AkGameplay::PostEvent(AbilityConfig.ChargingAudioEvent.Get(), GetAvatarActorFromActorInfo(), 0);
		ChargingAudioEventID = AkGameplay::PostEvent(AbilityConfig.ChargeAttackStartVoiceAudioEvent.Get(), GetAvatarActorFromActorInfo(), 0);
	}

	access:Internal
    void PlayChargingNiagaraEffect()
	{
		if (Neon::IsClientOrStandalone(this))
		{
			if (SkillDeviceComponent.IsValid_())
			{
				ChargingNiagaraComp = Niagara::SpawnSystemAttached(
					AbilityConfig.ChargingNiagaraEffect.Get(),
					SkillDeviceComponent,
					DetonationChargeSocketName,
					FVector::ZeroVector,
					FRotator::ZeroRotator,
					EAttachLocation::SnapToTarget,
					false,
					true
				);

				ChargingNiagaraComp.SetVariableFloat(n"Scale", AbilityConfig.ChargingNiagaraScale);
				ChargingNiagaraComp.SetVariableFloat(n"alpha", AbilityConfig.ChargingNiagaraAlpha);
			}
		}
	}

	access:Internal
	void PlayChargingHUDEffect()
	{
		if (Neon::IsClientOrStandalone(this))
		{
			if (SkillDeviceComponent.IsValid_())
			{
				HUDNiagaraComp = Niagara::SpawnSystemAttached(
					AbilityConfig.ChargingHUDNiagaraEffect.Get(),
					SkillDeviceComponent,
					DetonationChargeSocketName,
					FVector::ZeroVector,
					FRotator::ZeroRotator,
					EAttachLocation::SnapToTarget,
					false,
					true
				);

				HUDNiagaraComp.SetVariableFloat(n"UI_Anim_Intensity", ChargingSectionLength);
			}
		}
	}

	access:Internal
    UFUNCTION()
	void OnFullCharge(FGameplayEventData Payload)
	{
		CurState = EChargeState::FullCharge;
		PlayFullChargeAudioEvent();
		PlayFullChargeNiagaraEffect();
		// 停止蓄力音效
		StopAudioEvent(FullChargeSoundEffectEventID);
	}

	access:Internal
    void PlayFullChargeAudioEvent()
	{
		ChargingFinishSoundEffectEventID = AkGameplay::PostEvent(AbilityConfig.ChargingFinishAudioEvent.Get(), GetAvatarActorFromActorInfo(), 0);
		FullChargeSoundEffectEventID = AkGameplay::PostEvent(AbilityConfig.FullChargeAudioEvent.Get(), GetAvatarActorFromActorInfo(), 0);
		ChargingFinishAudioEventID = AkGameplay::PostEvent(AbilityConfig.FullChargeVoiceAudioEvent.Get(), GetAvatarActorFromActorInfo(), 0);
	}

	access:Internal
    void PlayFullChargeNiagaraEffect()
	{
	}

	access:Internal
    UFUNCTION()
	void OnReleaseAttack()
	{
		// 播放释放montage
		MontageStop();
		UAbilityTask_PlayMontageAndWait PlayMontageAndWaitTask = AngelscriptAbilityTask::PlayMontageAndWait(this, n"ReleaseAttackMontageTask", AbilityConfig.ReleaseAttackMontage.Get(), 1.f);
		PlayMontageAndWaitTask.OnBlendOut.AddUFunction(this, n"OnMontageBlendOut");
		PlayMontageAndWaitTask.OnInterrupted.AddUFunction(this, n"OnMontageInterrupted");
		PlayMontageAndWaitTask.ReadyForActivation();
		// 播放装置释放Montage
		PlayDetonationCordMontage(ReleaseAttackSection);
		// 停止蓄力音效
		StopAudioEvent(FullChargeSoundEffectEventID);

		PlayReleaseAttackAudioEvent();
		ListenApplyDamageEvent();
		SpawnDetonationWeapon();

		// 销毁3DUI特效
		if (HUDNiagaraComp.IsValid_())
		{
			HUDNiagaraComp.DestroyComponent();
			HUDNiagaraComp = nullptr;
		}
	}

	access:Internal
    void PlayReleaseAttackAudioEvent()
	{
		int32 CallbackMask = 1 << EAkCallbackType::EndOfEvent;
		// 监听音效播放结束事件
		ReleaseAttackSoundEffectEventID = AkGameplay::PostEvent(AbilityConfig.ReleaseAttackAudioEvent.Get(), GetAvatarActorFromActorInfo(), CallbackMask, FOnAkPostEventCallback(this, n"OnReleaseAttackAudioEnd"));
		ReleaseAttackAudioEventID = AkGameplay::PostEvent(AbilityConfig.ReleaseAttackVoiceAudioEvent.Get(), GetAvatarActorFromActorInfo(), 0);
	}

	/**
	 * @brief 监听导爆索造成伤害事件
	 */
	access:Internal
	void ListenApplyDamageEvent()
	{
		if (!Neon::IsDedicatedServerOrStandalone(this))
			return;

		ApplyDamageHandle = UGameplayMessageSubsystem::Get().RegisterListener(
			GameplayTags::Event_Montage_ChargeAttack_ApplyDamage,
			this,
			n"HandleApplyDamage",
			FNeonMessageWithBool()
		);
	}

	/**
	 * @brief 当导爆索头飞到指定距离后, 造成伤害并销毁导爆索
	 */
	access:Internal
	UFUNCTION()
	void HandleApplyDamage(FGameplayTag ActualTag, FNeonMessageWithBool EventData)
	{
		bIsExplosionOccurred = true;
		DelayExecuteChargeAttack();
		PlayDetonationCordExplosionNiagaraEffect();
		DestroyDetonationWeapon();
		DestroyNiagaraComponents();
	}

	/**
	 * @brief 在服务器生成导爆索, 然后复制到所有客户端
	 */
	access:Internal
	void SpawnDetonationWeapon()
	{
		if (Neon::IsDedicatedServerOrStandalone(this))
		{
			if (SkillDeviceComponent.IsValid_())
			{
				FVector SkillDeviceLocation = SkillDeviceComponent.GetSocketLocation(DetonationCordSocketName);
				FVector FinalHookDirection;
				GetHookDirection(FinalHookDirection);
				DetonationHead = SpawnActor(DetonationHeadClass, SkillDeviceLocation, GetAvatarActorFromActorInfo().GetActorRotation(), n"DetonationHead");
				if (DetonationHead.IsValid_())
				{
					DetonationHead.SetOwner(GetAvatarActorFromActorInfo());
					DetonationHead.SetFlyTime(AbilityConfig.DetonationCordFlyTime);
					DetonationHead.SetLimitDistanceAndCalculateVelocity(AttackRange, FinalHookDirection);
					DetonationHead.CacheDetonationCordSocketName = DetonationCordSocketName;
				}

				DetonationCord = SpawnActor(DetonationCordClass, SkillDeviceLocation, GetAvatarActorFromActorInfo().GetActorRotation(), n"DetonatingCord");
				if (DetonationCord.IsValid_() && DetonationHead.IsValid_())
				{
					DetonationCord.SetOwner(GetAvatarActorFromActorInfo());
					DetonationCord.CacheDetonationCordSocketName = DetonationCordSocketName;
					DetonationCord.MulticastAttachParentAndEndComponent(SkillDeviceComponent, DetonationHead.DefaultSceneRoot, DetonationCordSocketName);
				}
			}
		}
	}

	/*
	 * @brief 计算导爆索飞行的方向
	 * @param OutDirection 输出导爆索飞行的方向
	 */
	access:Internal
	void GetHookDirection(FVector& OutDirection)
	{
		FVector SkillDeviceLocation = SkillDeviceComponent.GetSocketLocation(DetonationCordSocketName);
		FVector CameraPos, CameraDir;
		NeonAbilitySystem::GetCameraPositionAndDirection(GetLyraCharacterFromActorInfo(), CameraPos, CameraDir);
		const float TraceMaxDistance = 100000.0f;
		// + CameraDir * 100.f 是因为摄像机位置在玩家后面, 如果玩家仰头, 会导致TraceStart位置在地面下, 可能会打到地面
		FVector TraceStart = CameraPos + CameraDir * 100.f;
		FVector TraceEnd = TraceStart + CameraDir * TraceMaxDistance;

		if (AbilityConfig.bDrawDebug)
		{
			System::DrawDebugSphere(TraceStart, 30.f, 32, FLinearColor::Blue, 3.f);
			System::DrawDebugSphere(TraceEnd, 30.f, 32, FLinearColor::Purple, 3.f);
		
			System::DrawDebugLine(TraceStart, TraceEnd, FLinearColor::Red, 3.f);
		}

		FVector ActualTargetPointInWorld = TraceEnd;
		OutDirection = (ActualTargetPointInWorld - SkillDeviceLocation).GetSafeNormal();
		if (AbilityConfig.bDrawDebug)
		{
			System::DrawDebugLine(SkillDeviceLocation, ActualTargetPointInWorld, FLinearColor::DPink, 3.f);
		}
	}

	access:Internal
    UFUNCTION()
	void OnReleaseAttackAudioEnd(EAkCallbackType CallbackType, UAkCallbackInfo CallbackInfo)
	{
		if (CallbackType == EAkCallbackType::EndOfEvent)
		{
			// 不需要手动停止音效, 这会打断音效的自然播放
			// if (ReleaseAttackSoundEffectEventID != AK_INVALID_PLAYING_ID)
			// {
			// 	StopAudioEvent(ReleaseAttackSoundEffectEventID);
			// }

			// if (ReleaseAttackAudioEventID != AK_INVALID_PLAYING_ID)
			// {
			// 	StopAudioEvent(ReleaseAttackAudioEventID);
			// }
		}
	}

	access:Internal
    void StopAudioEvent(int32& EventID)
	{
		if (EventID != AK_INVALID_PLAYING_ID)
		{
			Neon::StopSoundEvent(EventID);
			EventID = AK_INVALID_PLAYING_ID;
		}
	}

	access:Internal
    void Cleanup()
	{
		ForceCleanupDetonationCord();
		DestroyNiagaraComponents();
		UGameplayMessageSubsystem::Get().UnregisterListener(ApplyDamageHandle);
		CurChargeTime = 0.f;
		bIsExplosionOccurred = false;
		bApplyDamage = false;
	}

	access:Internal
	void ForceCleanupDetonationCord()
	{
		if (Neon::IsDedicatedServerOrStandalone(this))
		{
			if (!bIsExplosionOccurred)
			{
				ExecuteChargeAttack();
				PlayDetonationCordExplosionNiagaraEffect();
				DestroyDetonationWeapon();
			}
		}
	}

	access:Internal
	void PlayDetonationCordExplosionNiagaraEffect()
	{
		if (ExplostionNiagaraSystem != nullptr)
		{
			UNeonScriptAbilityLogicHelperPawnComponent AbilityLogicHelperPawnComponent = ScriptAbilityLogicHelperPawnComponent::FindScriptAbilityLogicHelperPawnComponent(GetAvatarActorFromActorInfo());
			if (AbilityLogicHelperPawnComponent.IsValid_() && DetonationHead.IsValid_())
			{
				FVector ExplosionLocation = DetonationHead.GetActorLocation();
				FVector ExplosionDirection = (GetAvatarActorFromActorInfo().GetActorLocation() + FVector(0.f, 0.f, 50.f) - ExplosionLocation).GetSafeNormal();
				AbilityLogicHelperPawnComponent.MulticastPlayDetonationCordExplosionNiagaraEffect(ExplostionNiagaraSystem, ExplosionLocation, ExplosionDirection, AbilityConfig.AttackStartOffset, ExplosionStep, ExplosionScaleRate, AbilityConfig.DetonationCordExplosionOffset, AbilityConfig.DetonationCordExplosionRightOffset, AbilityConfig.DetonationCordExplosionInterval, AbilityConfig.DetonationCordExplosionAudioEvent.Get());
			}
		}
	}

	/**
	 * @brief 销毁导爆索和导爆头
	 */
	access:Internal
	void DestroyDetonationWeapon()
	{
		if (DetonationCord.IsValid_())
		{
			DetonationCord.DestroyActor();
			DetonationCord = nullptr;
		}
		if (DetonationHead.IsValid_())
		{
			DetonationHead.DestroyActor();
			DetonationHead = nullptr;
		}
	}

	access:Internal
	void DestroyNiagaraComponents()
	{
		if (ChargingNiagaraComp.IsValid_())
		{
			ChargingNiagaraComp.DestroyComponent();
			ChargingNiagaraComp = nullptr;
		}

		if (HUDNiagaraComp.IsValid_())
		{
			HUDNiagaraComp.DestroyComponent();
			HUDNiagaraComp = nullptr;
		}
	}

	access:Internal
	UFUNCTION()
	void StartChargeCameraShake(FGameplayEventData Payload)
	{
		// 激活蓄力的相机效果
		ActivateCameraShakeByMapId(0);
	}

	access:Internal
	UFUNCTION()
	void StartFullChargeCameraShake(FGameplayEventData Payload)
	{
		// 清除蓄力的相机效果
		ClearCameraHandlesByMapId(0);
		// 激活满蓄力的相机效果
		ActivateCameraShakeByMapId(1);
	}

	UFUNCTION()
	access:Internal
	void StartReleaseAttackCameraShake(FGameplayEventData Payload)
	{
		// 清除蓄力和满蓄力的相机效果
		ClearCameraHandlesByMapId(0);
		ClearCameraHandlesByMapId(1);
		// 激活释放攻击的相机效果
		ActivateCameraShakeByMapId(2);
	}

	/** 
	 * @brief 添加相机效果
	 */
	access:Internal
	void AddCameraEffect()
	{
		if (Neon::IsClientOrStandalone(this))
		{
			// 初始化CameraMode
			InitCameraMode(AbilityConfig.CurveArray, AbilityConfig.CameraModeClass);
			GetLyraAbilitySystemComponentFromActorInfo().AddLooseGameplayTag(GameplayTags::Camera_Skill_ChargeAttack);
		}
	}

	/** 
	 * @brief 移除相机效果
	 */
	access:Internal
	void RemoveCameraEffect()
	{
		if (Neon::IsClientOrStandalone(this))
		{
			// 清除所有的相机效果
			ClearCameraHandlesByMapId(0);
			ClearCameraHandlesByMapId(1);
			ClearCameraHandlesByMapId(2);
			GetLyraAbilitySystemComponentFromActorInfo().RemoveLooseGameplayTag(GameplayTags::Camera_Skill_ChargeAttack);
		}
	}

	/** 
	 * @brief 注册技能的AO偏移Tag, 需要配置SkillAimOffsetTag和SkillAimOffsetBS
	 */
	access:Internal
	void RegisterSkillAimOffset()
	{
		if (SkillAimOffsetTag.IsValid())
		{
			ULyraAbilitySystemComponent ASC = GetLyraAbilitySystemComponentFromActorInfo();
			UVMM_AnimInstance AnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo());
			if (AnimInstance.IsValid_() && ASC.IsValid_())
    		{
                AnimInstance.RegisterSkillAimOffset(SkillAimOffsetTag, SkillAimOffsetBS);
				ASC.AddLooseGameplayTag(SkillAimOffsetTag);
            }
		}
	}

	/** 
	 * @brief 注销技能的AO偏移Tag, 需要配置SkillAimOffsetTag
	 */
	access:Internal
	void UnregisterSkillAimOffset()
	{
		if (SkillAimOffsetTag.IsValid())
		{
			ULyraAbilitySystemComponent ASC = GetLyraAbilitySystemComponentFromActorInfo();
			UVMM_AnimInstance AnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo());
			if (AnimInstance.IsValid_() && ASC.IsValid_())
    		{
				ASC.RemoveLooseGameplayTag(SkillAimOffsetTag);
                AnimInstance.UnregisterSkillAimOffset(SkillAimOffsetTag);
            }
		}
	}
}
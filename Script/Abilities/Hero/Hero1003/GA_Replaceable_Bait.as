class UScriptNeonGameplayAbility_Shin_Tactical : UNeonGameplayAbility_Shin_TacticalAbility
{
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Config|AbilityConfig")
	UShinAbilityConfig AbilityConfig;

	UPROPERTY(BlueprintReadWrite, NotVisible)
	bool bHasSpawnedBait = false;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	UNiagaraSystem DroneNiagaraSystem;

	UPROPERTY(BlueprintReadOnly, NotVisible)
	float CapsuleHalfHeight = 95.f;

	UPROPERTY(BlueprintReadOnly, NotVisible)
	float CapsuleRadius = 35.f;

	ALyraCharacter PlayerCharacter;
	FName DroneNiagaraSocketName = n"Soket_ItemUse";

	default InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	default NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	default ActivationPolicy = ELyraAbilityActivationPolicy::OnInputTriggered;
	default BaitTargetLocation = FVector::ZeroVector;

	UFUNCTION(BlueprintOverride)
	void ActivateAbility()
	{
		// 缓存玩家引用
		CachePlayerRef();
		EndListenForExplodeTask();
		ActivateAbilityLogic();
	}

	UFUNCTION(BlueprintOverride)
	bool CanActivateAbility(FGameplayAbilityActorInfo ActorInfo, const FGameplayAbilitySpecHandle Handle, FGameplayTagContainer& RelevantTags) const
	{
		// 客户端本地激活时获取诱饵生成的Transform, 如果失败则不激活GA
		if (IsLocallyControlled())
		{
			const bool bIsGetSpawnTransformSuccess = TryGetSpawnTransform();
			RelevantTags.AddTag(GameplayTags::ActivateFailTags_NoAvailableSpaceToSpawnBait);
			return bIsGetSpawnTransformSuccess;
		}
		// 服务器直接返回true
		return true;
	}

	UFUNCTION(BlueprintOverride)
	void InitAbilityConfig()
	{
		if (ensure(AbilityConfig != nullptr))
		{
			// 读取配置参数
			SkillCD = AbilityConfig.BaitSkillCD;
			SwitchTime = AbilityConfig.SwitchTime;
			MinDetonationTime = AbilityConfig.MinDetonationTime;
			BaitSustainTime = AbilityConfig.BaitSustainTime;
			SpawnLength = AbilityConfig.SpawnLength;
			MaxTryHeightAbove = AbilityConfig.MaxTryHeightAbove;
			MaxTryHeightBelow = AbilityConfig.MaxTryHeightBelow;
			BaitClass = AbilityConfig.BaitClass;
			TraceSphereRadius = AbilityConfig.TraceSphereRadius;
			StepBackDistance = AbilityConfig.StepBackDistance;
			MinSpawnDistance = AbilityConfig.MinTraceDistance;
			TraceAboveSteps = AbilityConfig.TraceAboveSteps;
			MaxTargetLocDistance = AbilityConfig.MaxTargetLocDistance;
		}
		// 缓存诱饵胶囊数据
		CacheBaitCapsuleData();
	}

	// ServerOnly
	UFUNCTION(BlueprintOverride)
	void OnBaitSpawnedSuccess()
	{
		UNeonScriptAbilityLogicHelperPawnComponent AbilityLogicHelperPawnComponent = ScriptAbilityLogicHelperPawnComponent::FindScriptAbilityLogicHelperPawnComponent(GetLyraCharacterFromActorInfo());
		if (!IsValid(AbilityLogicHelperPawnComponent))
			return;
		
		AbilityLogicHelperPawnComponent.ClientPlaySpawnBaitVoiceAudioEvent(AbilityConfig.SpawnBaitSuccessVoiceAudioEvent.Get());
	}

	void CachePlayerRef()
	{
		ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(GetAvatarActorFromActorInfo());
		if (IsValid(LyraCharacter))
		{
			PlayerCharacter = LyraCharacter;
		}
	}

	void CacheBaitCapsuleData()
	{
		if (IsValid(BaitClass))
		{
			UObject BaitDefaultObject = BaitClass.GetDefaultObject();
			if (IsValid(BaitDefaultObject))
			{
				ALyraCharacter CDOBaitCharacter = Cast<ALyraCharacter>(BaitDefaultObject);
				if (IsValid(CDOBaitCharacter))
				{
					UCapsuleComponent CapsuleComp = CDOBaitCharacter.CapsuleComponent;
					if (IsValid(CapsuleComp))
					{
						CapsuleHalfHeight = CapsuleComp.GetScaledCapsuleHalfHeight();
						CapsuleRadius = CapsuleComp.GetScaledCapsuleRadius();
					}
					else
					{
						Warning(f"BaitCharacter does not have a valid CapsuleComponent!");
					}
				}
			}
		}
	}

	UFUNCTION(BlueprintOverride)
	void StartSpawnBaitLogic(const FTransform& SpawnTransform, const FVector& InTargetLocation)
	{
		// 生成诱饵
		SpawnBaitCharacter(SpawnTransform, InTargetLocation);
	}

	UFUNCTION(BlueprintOverride)
	void OnEndAbility(bool bWasCancelled)
	{
		bHasSpawnedBait = false;

		// 诱饵生成失败
		if (IsLocallyControlled() && bWasCancelled)
		{
			OnSpawnBaitFailed();
		}
	}

	UFUNCTION(BlueprintOverride)
	void NotifyAbilityActivateFailed(const FGameplayTagContainer& GameplayTags)
	{
		// 在CD中不提示生成失败
		if (!CheckAbilityCooldown()) return;
		OnSpawnBaitFailed();
	}

	UFUNCTION()
	private void OnSpawnBaitFailedAudioEventLoaded(UObject LoadedObject)
	{
		UAkAudioEvent AudioEvent = Cast<UAkAudioEvent>(LoadedObject);
		if (AudioEvent == nullptr)
			return;

		if (AbilityConfig.SpawnBaitFailedAudioEvent.Get() == AudioEvent)
		{
			AkGameplay::PostEventAtLocation(AbilityConfig.SpawnBaitFailedAudioEvent.Get(), GetAvatarActorFromActorInfo().GetActorLocation(), FRotator::ZeroRotator);
		}
	}

	void PlaySpawnBaitFailedAudio()
	{
		if (!AbilityConfig.SpawnBaitFailedAudioEvent.IsNull())
		{
			if (AbilityConfig.SpawnBaitFailedAudioEvent.IsValid())
			{
				AkGameplay::PostEventAtLocation(AbilityConfig.SpawnBaitFailedAudioEvent.Get(), GetAvatarActorFromActorInfo().GetActorLocation(), FRotator::ZeroRotator);
			}
			else
			{
				AbilityConfig.SpawnBaitFailedAudioEvent.LoadAsync(FOnSoftObjectLoaded(this, n"OnSpawnBaitFailedAudioEventLoaded"));
			}
		}
	}

	// 生成诱饵失败的回调
	UFUNCTION(BlueprintOverride)
	void OnSpawnBaitFailed()
	{
		PlaySpawnBaitFailedAudio();
		BroadcastSpawnedFailed();
	}

	UFUNCTION(BlueprintOverride)
	void TryRemoteExplodeBait(float TimeHeld)
	{
		const float ExplodeTime = GetWorld().GetTimeSeconds();
		const float ElapsedTime = ExplodeTime - ActivatedTime;
		if (ElapsedTime < MinDetonationTime)
			return;

		AbilitySystemComponent.TryActivateAbilityByClass(RemoteExplodeBaitGAClass);
	}

	UFUNCTION(BlueprintCallable)
	void SpawnDroneNiagara()
	{
		USkeletalMeshComponent MeshComp = PlayerCharacter.Mesh;
		FVector SpawnLocation = MeshComp.GetSocketLocation(DroneNiagaraSocketName);
		SpawnLocation.Z += 15.f;
		UNiagaraComponent DroneNiagaraComp = Niagara::SpawnSystemAttached(DroneNiagaraSystem, MeshComp, DroneNiagaraSocketName, SpawnLocation, FRotator::ZeroRotator, EAttachLocation::KeepWorldPosition, true);
		if (IsValid(DroneNiagaraComp))
		{
			DroneNiagaraComp.SetAbsolute(false, true, false);
			FHitResult HitResult;
			DroneNiagaraComp.SetWorldRotation(FRotator::ZeroRotator, false, HitResult, false);
		}
	}

	// 通知诱饵生成失败
	void BroadcastSpawnedFailed()
	{
		// 弹出激活失败提示
		FText ActivationFailedText = NeonL10N::GetCodeText("ActivationFailed_SpawnBait");
		FName UIResID = n"T_Skill_Hero001_001";
		ViewUtil::ShowSkillTips(ActivationFailedText, nullptr, UIResID);
	}

	UFUNCTION(BlueprintEvent, BlueprintCallable)
	void EndListenForExplodeTask()
	{}

	UFUNCTION(BlueprintEvent, BlueprintCallable)
	void ActivateAbilityLogic()
	{}
}
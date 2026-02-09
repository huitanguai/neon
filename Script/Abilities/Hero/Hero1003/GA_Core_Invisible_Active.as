/*
 * 该GA用于主动激活隐身逻辑, 即触发GA_Core_Invisible_Logic
 * 本身只 播放隐身动画、广播CD等逻辑
 */
UCLASS()
class UScriptNeonGameplayAbility_InvisibleActive : UNeonSkillGameplayAbilityBase
{
    access Internal = private;

    default InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	default NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	default ActivationPolicy = ELyraAbilityActivationPolicy::OnInputTriggered;

    UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Config|Invisible")
	UShinAbilityConfig AbilityConfig;

    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|Invisible")
	TObjectPtr<UAnimMontage> InvisibleMontage;

    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|Invisible")
	UNiagaraSystem DroneNiagaraSystem;

    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|Invisible")
    TSubclassOf<UGameplayEffect> TriggerInvisibleLogicEffectClass;

    access:Internal
	float InvisibleTime = 8.f;

    // 最小取消技能间隔
	access:Internal
	float MinCancelTime = 0.5f;

    // 激活时间戳
	access:Internal
	float ActivateTimeStamp = 0.f;

    access:Internal
    FName DroneNiagaraSocketName = n"hand_rSocket";

    access:Internal
	UAbilityTask_WaitDelay WaitAbilityEndTask;

    access:Internal
	UNeonAbilityTask_PlayMontageAndWaitWithNotify MontageTask;

    access:Internal
    UAbilityTask_WaitGameplayEffectRemoved EffectRemovedTask;

    // 激活隐身逻辑的GEHandle, 用于结束时移除
    access:Internal
    FActiveGameplayEffectHandle ActiveInvisibleEffectHandle;

    UFUNCTION(BlueprintOverride)
	void InitAbilityConfig()
	{
		if (ensure(AbilityConfig != nullptr))
		{
			MinCancelTime = AbilityConfig.MinCancelTime;
			SkillCD = AbilityConfig.InvisibleSkillCD;
			InvisibleTime = AbilityConfig.InvisibleTime;
		}
	}

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        ActivateTimeStamp = System::GetGameTimeInSeconds();
        PlayMontageAndWaitWithNotify();
    }

    UFUNCTION(BlueprintOverride)
    void WaitInputPressCallBack(float TimeHeld)
    {
        float CurrentTimeStamp = System::GetGameTimeInSeconds();
		float ActivatedElapsedTime = CurrentTimeStamp - ActivateTimeStamp;
		if (ActivatedElapsedTime <= MinCancelTime) return;

        // 移除隐身GE, 结束隐身状态
        if (HasAuthority())
        {
            RemoveGameplayEffectFromOwnerWithHandle(ActiveInvisibleEffectHandle);
        }
    }

    UFUNCTION()
	void OnAbilityCountdownEnd()
	{
		EndAbility();
	}

    access:Internal
    void PlayMontageAndWaitWithNotify()
	{
		MontageTask = NeonAngelscriptAbilityTask::PlayMontageAndWaitWithNotify(
			this, 
			NAME_None, 
			InvisibleMontage
		);
		MontageTask.OnCompleted.AddUFunction(this, n"OnMontageCompleted");
		MontageTask.OnInterrupted.AddUFunction(this, n"OnMontageInterrupted");
		MontageTask.OnCancelled.AddUFunction(this, n"OnMontageCancelled");
		MontageTask.OnNotifyBegin.AddUFunction(this, n"OnMontageNotifyBegin");
		MontageTask.ReadyForActivation();
	}

	access:Internal
	UFUNCTION()
	void OnMontageCompleted(FName NotifyName)
	{
		SetShouldBlockOtherAbilities(false);
	}

	access:Internal
	UFUNCTION()
	void OnMontageInterrupted(FName NotifyName)
	{
		SetShouldBlockOtherAbilities(false);
		TriggerInvisibleLogicAbility();
	}

	access:Internal
	UFUNCTION()
	void OnMontageCancelled(FName NotifyName)
	{
		SetShouldBlockOtherAbilities(false);
        CancelAbility();
	}

	access:Internal
	UFUNCTION()
	void OnMontageNotifyBegin(FName NotifyName)
	{
		if (NotifyName == n"Notify_NiagaraEffect")
		{
			SpawnDroneNiagaraEffect();
		}

		if (NotifyName == n"Notify_ApplyInvisible")
		{
            TriggerInvisibleLogicAbility();
		}
	}

    access:Internal
	void SpawnDroneNiagaraEffect()
	{
		if (IsLocallyControlled())
		{
			USkeletalMeshComponent MeshComp = GetLyraCharacterFromActorInfo().Mesh;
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
	}

    access:Internal
    void TriggerInvisibleLogicAbility()
    {
        // 激活隐身逻辑Ability, 通过GE的方式, GE结束时结束隐身
        if (HasAuthority())
        {
            if (TriggerInvisibleLogicEffectClass != nullptr)
            {
                FGameplayEffectSpecHandle EffectSpecHandle = MakeOutgoingGameplayEffectSpec(TriggerInvisibleLogicEffectClass, GetAbilityLevel());
                AbilitySystem::SetDuration(EffectSpecHandle, InvisibleTime);
                ActiveInvisibleEffectHandle = ApplyGameplayEffectSpecToOwner(EffectSpecHandle);
                
                // 监听ActiveInvisibleEffectHandle的移除
                EffectRemovedTask = NeonAngelscriptAbilityTask::WaitForGameplayEffectRemoved(this, ActiveInvisibleEffectHandle);
                EffectRemovedTask.OnRemoved.AddUFunction(this, n"OnInvisibleEffectRemoved");
                EffectRemovedTask.ReadyForActivation();
            }
        }
    }

    access:Internal
    UFUNCTION()
    void OnInvisibleEffectRemoved(const FGameplayEffectRemovalInfo&in GameplayEffectRemovalInfo)
    {
        EndAbility();
    }
}
UCLASS()
class UScriptNeonGameplayAbility_MiasmaDRecovery : UNeonGameplayAbility_MiasmaDRecovery
{
    //御瘴值恢复GameplayEffect
    UPROPERTY(BlueprintReadWrite, Category = "AbilityConfig")
    TSubclassOf<UGameplayEffect> MiasmaDRecoveryGameplayEffectClass;

	//阻止恢复的Tag
	//UPROPERTY(BlueprintReadOnly, Category = "AbilityConfig")
	//TArray<FGameplayTag> StopRecoverTags;
    //祟瘴的Tag
	UPROPERTY(BlueprintReadOnly, Category = "AbilityConfig")
	FGameplayTag Miasma1Tag;
    //祟瘴的Tag
	UPROPERTY(BlueprintReadOnly, Category = "AbilityConfig")
	FGameplayTag Miasma2Tag;
    //祟瘴的Tag
	UPROPERTY(BlueprintReadOnly, Category = "AbilityConfig")
	FGameplayTag Miasma3Tag;
    //祟瘴的Tag
	UPROPERTY(BlueprintReadOnly, Category = "AbilityConfig")
	FGameplayTag Miasma4Tag;
    //祟瘴的Tag
	UPROPERTY(BlueprintReadOnly, Category = "AbilityConfig")
	FGameplayTag Miasma5Tag;
    //祟瘴毒气的配置
    UPROPERTY(BlueprintReadWrite, Category = "AbilityConfig")
    TSubclassOf<UNeonBuffBase> MiasmaLv1PoisonBuff;
    UPROPERTY(BlueprintReadWrite, Category = "AbilityConfig")
    TSubclassOf<UNeonBuffBase> MiasmaLv2PoisonBuff;
    UPROPERTY(BlueprintReadWrite, Category = "AbilityConfig")
    TSubclassOf<UNeonBuffBase> MiasmaLv3PoisonBuff;
    UPROPERTY(BlueprintReadWrite, Category = "AbilityConfig")
    TSubclassOf<UNeonBuffBase> MiasmaLv4PoisonBuff;
    UPROPERTY(BlueprintReadWrite, Category = "AbilityConfig")
    TSubclassOf<UNeonBuffBase> MiasmaLv5PoisonBuff;
    // 影响御瘴值的GE
    UPROPERTY(BlueprintReadWrite, Category = "MiasmaGE")
    TSubclassOf<UGameplayEffect> MiasmaLv1GEClass;
    UPROPERTY(BlueprintReadWrite, Category = "MiasmaGE")
    TSubclassOf<UGameplayEffect> MiasmaLv2GEClass;
    UPROPERTY(BlueprintReadWrite, Category = "MiasmaGE")
    TSubclassOf<UGameplayEffect> MiasmaLv3GEClass;
    UPROPERTY(BlueprintReadWrite, Category = "MiasmaGE")
    TSubclassOf<UGameplayEffect> MiasmaLv4GEClass;
    UPROPERTY(BlueprintReadWrite, Category = "MiasmaGE")
    TSubclassOf<UGameplayEffect> MiasmaLv5GEClass;

    bool HasTick =  false;

	bool HasRegister = false;

	float NoCostStartRecoveryTime =  1.0f;

	float NoCostCume = 0.0f;

	UPROPERTY(BlueprintHidden)
	FActiveGameplayEffectHandle GE_MiasmaD_Recovery_Handler;

    bool bIsGEHValid = false;

	//TArray<FDelegateHandle> TagHandles;

	//UPROPERTY(BlueprintHidden)
	//TMap<ENeonCharacterState, FActiveGameplayEffectHandle> CharacterStateCostEffectHandle;

    UFUNCTION(BlueprintOverride)
    void OnTick(float DeltaTime)
    {
        if(NoCostCume >= NoCostStartRecoveryTime)
        {
            StartRecoveryMiasmaDefence();
		    return;
        }
        NoCostCume += DeltaTime;
    }

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        if (!HasAuthority()) return;
	    RegisterMiasmaDefenceChangedEvent();
    }

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        if (!HasAuthority()) return;
	    UnRegisterMiasmaDefenceChangedEvent();
    }

    void RegisterMiasmaDefenceChangedEvent()
    {
        if (HasRegister) return;
	    ALyraCharacter LChara = GetLyraCharacterFromActorInfo();
	    if (!IsValid(LChara)) return;
	    ULyraHealthComponent LHComp = ULyraHealthComponent::FindHealthComponent(LChara);
	    if (!IsValid(LHComp)) return;
	    LHComp.OnMiasmaDefenceChanged.AddUFunction(this, n"OnMiasmaDefenceChangedEvent");
	    ULyraAbilitySystemComponent LASC = LChara.GetLyraAbilitySystemComponent();
	    if (!IsValid(LASC)) return;

	    HasRegister = true;
    }

    void UnRegisterMiasmaDefenceChangedEvent()
    {
        ALyraCharacter LChara = GetLyraCharacterFromActorInfo();
	    if (!IsValid(LChara)) return;
	    ULyraHealthComponent LHComp = ULyraHealthComponent::FindHealthComponent(LChara);
	    if (!IsValid(LHComp)) return;
	    LHComp.OnMiasmaDefenceChanged.Unbind(this, n"OnMiasmaDefenceChangedEvent");
	    ULyraAbilitySystemComponent LASC = LChara.GetLyraAbilitySystemComponent();
	    if (!IsValid(LASC)) return;

	    HasRegister = false;
    }

    UFUNCTION()
    void OnMiasmaDefenceChangedEvent(ULyraHealthComponent HealthComponent, float32 OldValue, float32 NewValue, AActor Instigator)
    {
        if (NewValue <= OldValue)
	    {
		    NoCostCume = 0.f;
		    StopRecoveryMiasmaDefence();
		    if (NewValue <= SMALL_NUMBER)
		    {
		    	GetMiasmaPoisonBuff();
                Log(n"MiasmaPoisonFog", "GetMiasmaPoisonBuff " + (GetOwningActorFromActorInfo().HasAuthority() ? "MiasmaServer." : "MiasmaClient."));
		    }
		    StartMiasmaDefenceRecoveryTick();
	    }
	    else
	    {
	    	ALyraCharacter LChara = GetLyraCharacterFromActorInfo();
	    	if (!IsValid(LChara)) return;
	    	ULyraHealthComponent LHComp = ULyraHealthComponent::FindHealthComponent(LChara);
	    	if (!IsValid(LHComp)) return;
	    	float MiasmaDMax = LHComp.GetMaxMiasmaDefence();
	    	if (NewValue >= MiasmaDMax)
	    	{
                //RemoveMiasmaPoisonBuff();
	    		StopRecoveryMiasmaDefence();
	    	}
	    }
    }

    void StartRecoveryMiasmaDefence()
    {
        if (!bIsGEHValid)
	    {
	    	GE_MiasmaD_Recovery_Handler = ApplyGameplayEffectToOwner(MiasmaDRecoveryGameplayEffectClass,1,1);
            bIsGEHValid = true;
	    }
	    EndMiasmaDefenceRecoveryTick();
    }

	void StopRecoveryMiasmaDefence()
    {
        if (bIsGEHValid)
	    {
            RemoveGameplayEffectFromOwnerWithHandle(GE_MiasmaD_Recovery_Handler, -1);
            GE_MiasmaD_Recovery_Handler = FActiveGameplayEffectHandle();
            bIsGEHValid = false;
	    }
	    EndMiasmaDefenceRecoveryTick();
    }

	void GetMiasmaPoisonBuff()
    {
        ALyraCharacter LChara = GetLyraCharacterFromActorInfo();
	    if (!IsValid(LChara)) return;
	    ULyraAbilitySystemComponent LASC = LChara.GetLyraAbilitySystemComponent();
	    if (!IsValid(LASC)) return;

        FBuffConfig MiasmaConfig;

        if(LASC.HasGameplayTag(Miasma5Tag))
        {
            //int32 level = GetGEClassLevel(MiasmaLv5GEClass);
            MiasmaConfig.BuffClass = MiasmaLv5PoisonBuff;
            MiasmaConfig.BuffType = ENeonBuffType::Miasma;
            MiasmaConfig.Duration = GetCurveData(n"MiasmaDebuffDuration", 5);
            MiasmaConfig.ValuePerStack = GetCurveData(n"MiasmaDebuffDamage", 5) / 5.0f;
            MiasmaConfig.StacksPerAdd = 5;
            MiasmaConfig.MaxStacks = 5;
        }
        else if(LASC.HasGameplayTag(Miasma4Tag))
        {
            //int32 level = GetGEClassLevel(MiasmaLv4GEClass);
            MiasmaConfig.BuffClass = MiasmaLv4PoisonBuff;
            MiasmaConfig.BuffType = ENeonBuffType::Miasma;
            MiasmaConfig.Duration = GetCurveData(n"MiasmaDebuffDuration", 4);
            MiasmaConfig.ValuePerStack = GetCurveData(n"MiasmaDebuffDamage", 4) / 4.0f;
            MiasmaConfig.StacksPerAdd = 4;
            MiasmaConfig.MaxStacks = 4;
        }
        else if(LASC.HasGameplayTag(Miasma3Tag))
        {
            //int32 level = GetGEClassLevel(MiasmaLv3GEClass);
            MiasmaConfig.BuffClass = MiasmaLv3PoisonBuff;
            MiasmaConfig.BuffType = ENeonBuffType::Miasma;
            MiasmaConfig.Duration = GetCurveData(n"MiasmaDebuffDuration", 3);
            MiasmaConfig.ValuePerStack = GetCurveData(n"MiasmaDebuffDamage", 3) / 3.0f;
            MiasmaConfig.StacksPerAdd = 3;
            MiasmaConfig.MaxStacks = 3;
        }
        else if(LASC.HasGameplayTag(Miasma2Tag))
        {
            //int32 level = GetGEClassLevel(MiasmaLv2GEClass);
            MiasmaConfig.BuffClass = MiasmaLv2PoisonBuff;
            MiasmaConfig.BuffType = ENeonBuffType::Miasma;
            MiasmaConfig.Duration = GetCurveData(n"MiasmaDebuffDuration", 2);
            MiasmaConfig.ValuePerStack = GetCurveData(n"MiasmaDebuffDamage", 2) / 2.0f;
            MiasmaConfig.StacksPerAdd = 2;
            MiasmaConfig.MaxStacks = 2;
        }
        else if(LASC.HasGameplayTag(Miasma1Tag))
        {
            //int32 level = GetGEClassLevel(MiasmaLv1GEClass);
            MiasmaConfig.BuffClass = MiasmaLv1PoisonBuff;
            MiasmaConfig.BuffType = ENeonBuffType::Miasma;
            MiasmaConfig.Duration = GetCurveData(n"MiasmaDebuffDuration", 1);
            MiasmaConfig.ValuePerStack = GetCurveData(n"MiasmaDebuffDamage", 1);
            MiasmaConfig.StacksPerAdd = 1;
            MiasmaConfig.MaxStacks = 1;
        }
        else
        {
            return;
        }
        AddMiasmaPoisonBuff(MiasmaConfig);
    }

	void RemoveMiasmaPoisonBuff()
    {
        FBuffContext RemoveContext;
        UNeonBuffManagerSubsystem::Get().RemoveBuff(GetOwningActorFromActorInfo(), ENeonBuffType::Miasma, RemoveContext);
    }

    void AddMiasmaPoisonBuff(FBuffConfig BuffConfig)
    {
        FBuffContext Context;
        float BuffCurrLevel = UNeonBuffManagerSubsystem::Get().GetBuffStacks(GetOwningActorFromActorInfo(), ENeonBuffType::Miasma);
        if(BuffCurrLevel > BuffConfig.MaxStacks) return;
        if(BuffCurrLevel < BuffConfig.MaxStacks)
        {
            RemoveMiasmaPoisonBuff();
        }
        //施加祟瘴Buff
        UNeonBuffManagerSubsystem::Get().AddBuff(GetOwningActorFromActorInfo(), BuffConfig, Context);
    }

	void StartMiasmaDefenceRecoveryTick()
    {
        if (!HasTick)
	    {
	    	StartTick();
	    	HasTick = true;
	    }
    }

	void EndMiasmaDefenceRecoveryTick()
    {
        EndTick();
	    HasTick = false;
    }

}
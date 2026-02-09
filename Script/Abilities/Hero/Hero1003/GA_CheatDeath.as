UENUM()
enum ECheatDeathLimitMode
{
    PerLife   UMETA(DisplayName = "Once Per Life"), // 每条命一次（死亡重置）
    PerMatch  UMETA(DisplayName = "Once Per Match") // 整局游戏一次
};

UCLASS()
class UScriptNeonGameplayAbility_CheatDeath : UNeonGameplayAbility_PassiveBase
{
    access Internal = private;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|CheatDeath")
    ECheatDeathLimitMode CheatDeathLimitMode = ECheatDeathLimitMode::PerLife;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|CheatDeath", Meta = (Categories = "TriggerTag.Notify.Hero"))
    FGameplayTag CheatDeathTriggerTag;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|CheatDeath")
    TSubclassOf<UGameplayEffect> CheatDeathEffectClass;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|CheatDeath")
    TSubclassOf<UGameplayEffect> TriggeredInvisibleEffectClass;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|CheatDeath")
	UShinAbilityConfig AbilityConfig;

    // Has triggered cheat death already this match
    access:Internal
    bool bHasTriggeredCheatDeath = false;

    access:Internal
    FGameplayMessageListenerHandle CheatDeathListenerHandle;

    access:Internal
    FActiveGameplayEffectHandle CheatDeathEffectHandle;

    /*
    * Register to listen for cheat death trigger events
    */
    UFUNCTION(BlueprintOverride)
    void OnAbilityAdded()
    {
        if (HasAuthority())
        {
            if (UGameplayMessageSubsystem::HasInstance(GetAvatarActorFromActorInfo()))
            {
                CheatDeathListenerHandle = UGameplayMessageSubsystem::Get().RegisterListener(
                    CheatDeathTriggerTag,
                    this,
                    n"OnCheatDeathTriggered",
                    FLyraVerbMessage()
                );
            }
        }
    }

    /*
     * Unregister listener for cheat death trigger events
     */
    UFUNCTION(BlueprintOverride)
    void OnAbilityRemoved()
    {
        if (HasAuthority())
        { 
            if (UGameplayMessageSubsystem::HasInstance(this))
            {
                UGameplayMessageSubsystem::Get().UnregisterListener(CheatDeathListenerHandle);
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnCharacterRespawn(FGameplayTag MessageTag, const FLyraVerbMessage& Message)
    {
        if (HasAuthority())
        {
            ALyraPlayerState PS = GetLyraPlayerControllerFromActorInfo().GetLyraPlayerState();
            bHasTriggeredCheatDeath = (PS != nullptr ? PS.bHasTriggeredCheatDeath : false);
            // Reset cheat death trigger on respawn if mode is PerLife
            if (CheatDeathLimitMode == ECheatDeathLimitMode::PerLife)
            {
                ApplyCheatDeathEffect();
            }
            else if (CheatDeathLimitMode == ECheatDeathLimitMode::PerMatch)
            {
                // only trigger once per match
                if (!bHasTriggeredCheatDeath)
                {
                    ApplyCheatDeathEffect();
                }
            }
        }
    }

    /*
     * Remove the cheat death effect when triggered
     */
    access:Internal
    UFUNCTION()
    void OnCheatDeathTriggered(FGameplayTag Channel, const FLyraVerbMessage& Message)
    {
        if (Message.Instigator == GetAvatarActorFromActorInfo())
        {
            ALyraPlayerState PS = GetLyraPlayerControllerFromActorInfo().GetLyraPlayerState();
            PS.bHasTriggeredCheatDeath = true;
            bHasTriggeredCheatDeath = true;
            RemoveGameplayEffectFromOwnerWithHandle(CheatDeathEffectHandle);

            // active invisible ability for 10 seconds
            FGameplayEffectSpecHandle TriggeredInvisibleEffectSpecHandle = MakeOutgoingGameplayEffectSpec(TriggeredInvisibleEffectClass, GetAbilityLevel());
            ApplyGameplayEffectSpecToOwner(TriggeredInvisibleEffectSpecHandle);
        }
    }

    access:Internal
    void ApplyCheatDeathEffect()
    {
        if (CheatDeathEffectClass == nullptr)
        {
            Error("CheatDeathEffectClass is not set in Cheat Death Ability");
            return;
        }

        // Apply the cheat death effect to the character
        FGameplayEffectSpecHandle CheatDeathEffectSpecHandle = MakeOutgoingGameplayEffectSpec(CheatDeathEffectClass, GetAbilityLevel());
        CheatDeathEffectHandle = ApplyGameplayEffectSpecToOwner(CheatDeathEffectSpecHandle);
    }
}
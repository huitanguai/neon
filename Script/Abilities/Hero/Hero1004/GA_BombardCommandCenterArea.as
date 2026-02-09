class UScriptNeonGameplayAbility_BombardCommandCenter : UNeonSkillGameplayAbilityBase
{
    access Internal = private;

    default CooldownPolicy = EAbilityCooldownPolicy::StartCooldownOnEndAbility;

    UPROPERTY(EditDefaultsOnly, Category = "Config")
    UAbilityConfig1004 AbilityConfig1004;

    UPROPERTY(EditDefaultsOnly, Category = "Config")
    FString ActivateFailedText;

    UFUNCTION(BlueprintOverride)
	void InitAbilityConfig()
    {
        if (ensure(AbilityConfig1004 != nullptr))
        {
            SkillCD = AbilityConfig1004.BombardCommandCenterSkillCD + AbilityConfig1004.TotalActiveDuration;
            PreloadAudioEvent(AbilityConfig1004.BombardReleaseAudio);
        }
        else
        {
            Error(f"AbilityConfig1004 is null in {GetName()}");
        }
    }

    // TODO yk refactor
    void PreloadAudioEvent(TSoftObjectPtr<UAkAudioEvent> AkEvent)
    {
        if (!AkEvent.IsNull() && AkEvent.IsPending())
        {
            AkEvent.LoadAsync(FOnSoftObjectLoaded());
        }
    }

    UFUNCTION(BlueprintOverride)
    bool CanActivateAbility(FGameplayAbilityActorInfo ActorInfo, const FGameplayAbilitySpecHandle Handle, FGameplayTagContainer& RelevantTags) const
    {
        UNeonScriptAbilityLogicHelperControllerComponent LogicHelperComp = ScriptAbilityLogicHelperControllerComponent::FindScriptAbilityLogicHelperControllerComponent(GetAvatarActorFromActorInfo());
        if (!LogicHelperComp.IsValid_())
        {
            return false;
        }
        UNeonCommandCenterSubsystem CCSubsystem = UNeonCommandCenterSubsystem::Get();
        ANeonCommandCenter CommandCenter = CCSubsystem.GetActiveCommandCenter(GetAvatarActorFromActorInfo());

        FText ActivationFailedText = NeonL10N::GetCodeText("ActivationFailed_NoCommandCenter");
        FName UIResID = n"T_Skill_Hero004_001";
        // 没有激活的指挥中枢, 直接不激活GA
        if (!CommandCenter.IsValid_())
        {
            // 弹出激活失败提示
            ViewUtil::ShowSkillTips(ActivationFailedText, nullptr, UIResID);
            RelevantTags.AddTag(GameplayTags::ActivateFailTags_NoCommandCenter);
            return false;
        }

        // 没有火车无法释放技能
        ANeonTrainBase TrainCar;
        GlobalFunctionLibrary::CacheTrainActor(TrainCar);
        if (!TrainCar.IsValid_())
        {
            // 弹出激活失败提示
            ViewUtil::ShowSkillTips(ActivationFailedText, nullptr, UIResID);
            return false;
        }

        return true;
    }

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        PlayRequestBombardmentMontage();
        ExecuteBombardment();

        if (IsLocallyControlled())
        {
            AkGameplay::PostEvent(AbilityConfig1004.BombardReleaseAudio, GetAvatarActorFromActorInfo(), 0);
        }

        // 激活GA之后直接结束GA, 逻辑在LogicHelperComp中处理
        EndAbility();
    }

    access:Internal
    void PlayRequestBombardmentMontage()
    {
        UAbilityTask_PlayMontageAndWait RequestBombardmentMontageTask = AngelscriptAbilityTask::PlayMontageAndWait(this, n"Task_PlayMontageAndWait_RequestBombardment", AbilityConfig1004.RequestBombardmentMontage);
        RequestBombardmentMontageTask.ReadyForActivation();
    }

    access:Internal
    void ExecuteBombardment()
    {
        UNeonScriptAbilityLogicHelperControllerComponent LogicHelperComp = ScriptAbilityLogicHelperControllerComponent::FindScriptAbilityLogicHelperControllerComponent(GetAvatarActorFromActorInfo());
        LogicHelperComp.StartExecuteBombardment(AbilityConfig1004);
    }
}
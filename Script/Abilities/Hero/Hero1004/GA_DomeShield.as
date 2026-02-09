class UGA_DomeShield : UNeonSkillGameplayAbilityBase
{
    UPROPERTY(EditDefaultsOnly)
    TSoftClassPtr<ANeonDomeShield> DomeShieldClass;

    AActor DomeShield;

    UFUNCTION(BlueprintOverride)
    bool CanActivateAbility(FGameplayAbilityActorInfo ActorInfo, FGameplayAbilitySpecHandle Handle,
                            FGameplayTagContainer& RelevantTags) const
    {
        UNeonCommandCenterSubsystem CCSubsystem = UNeonCommandCenterSubsystem::Get();
        ANeonCommandCenter CommandCenter = CCSubsystem.GetActiveCommandCenter(GetAvatarActorFromActorInfo());
        if (!IsValid(CommandCenter))
        {
            // 弹出激活失败提示
            FText ActivationFailedText = NeonL10N::GetCodeText("ActivationFailed_NoCommandCenter");
            FName UIResID = n"T_Skill_Hero004_003";
            ViewUtil::ShowSkillTips(ActivationFailedText, nullptr, UIResID);
            RelevantTags.AddTag(GameplayTags::ActivateFailTags_NoCommandCenter);
            return false;
        }
        return true;
    }

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        if (HasAuthority())
        {
            if (DomeShieldClass.IsNull())
            {
                EndAbility();
                return;
            }

            if (IsValid(DomeShield))
            {
                DomeShield.DestroyActor();
                EndAbility();
                return;
            }
            DomeShieldClass.LoadAsync(FOnSoftClassLoaded(this, n"OnClassLoaded"));
        }
    }

    UFUNCTION()
    void OnClassLoaded(UClass LoadedClass)
    {
        if (!IsValid(LoadedClass))
        {
            return;
        }
        UNeonCommandCenterSubsystem CCSubsystem = UNeonCommandCenterSubsystem::Get();
        ANeonCommandCenter CommandCenter = CCSubsystem.GetActiveCommandCenter(GetAvatarActorFromActorInfo());
        FVector SpawnLocation = CommandCenter.GetActorLocation();
        DomeShield = SpawnActor(LoadedClass, SpawnLocation);
        EndAbility();
    }
}
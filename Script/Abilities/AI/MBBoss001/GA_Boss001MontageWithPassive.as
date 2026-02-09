class UGA_Boss001MontageWithPassive_AS : UNeonAIAbilityMontageBase
{
    // 触发的被动技能的类
    UPROPERTY(Category = "Config")
    TSubclassOf<UNeonAIAbilityBase> PassiveAbilityClass;
    // 激活技能后多久后触发被动技能
    UPROPERTY(Category = "Config")
    float WaitActivePassiveAbilityTime = 2.f;

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        System::SetTimerByName(this, n"OnToTryActivateAbility", WaitActivePassiveAbilityTime, false);
    }

    UFUNCTION()
    void OnToTryActivateAbility()
    {
        if (PassiveAbilityClass.IsValid())
        {
            GetLyraAbilitySystemComponentFromActorInfo().TryActivateAbilityByClass(PassiveAbilityClass);
        }
    }
}
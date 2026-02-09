// 这是男角色Q2 Mark技能的buff
class UNeonMarkBuff : UNeonBuffBase
{
    UFUNCTION(BlueprintOverride)
    void OnBuffApplied(const FBuffContext& Context)
    {
        if (Neon::IsDedicatedServerOrStandalone(this))
        {
            auto Target = Cast<ANeonCharacterBase>(GetOwner());
            if (IsValid(Target))
            {
                Target.OnCharacterDeath.AddUFunction(this, n"HandleTargetDeath");
            }
        }
    }

    UFUNCTION()
    void HandleTargetDeath(ACharacter DeadCharacter)
    {
        // Only executes on server
        FBuffContext RemoveContext;
        UNeonBuffManagerSubsystem::Get().RemoveBuff(DeadCharacter, GetBuffType(), RemoveContext);

        auto Target = Cast<ANeonCharacterBase>(DeadCharacter);
        if (IsValid(Target))
        {
            Target.OnCharacterDeath.Unbind(this, n"HandleTargetDeath");
        }
    }
}
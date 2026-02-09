// 回血增伤buff。不同来源buff只取最大值。
class UNeonCommandCenterBuff : UNeonBuffBase
{
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Command Center")
	TArray<FNeonCCBuffData> CCBuffData;

    UFUNCTION(BlueprintOverride)
    void ProcessBuffTick(float DeltaTime) 
    {
        int32 MaxStacks = Math::RoundToInt(GetCurrentStacks());
        // 设置一下最大值
        if (CCBuffData.Num() < MaxStacks)
        {
            MaxStacks = CCBuffData.Num();
        }

        // 倒地就走了
        if (IsValid(GetOwner()))
        {
            if (NeonAbilitySystem::HasMatchingTags(GetOwner(), FGameplayTag::RequestGameplayTag(n"OwnedTag.Hero.Alive.Active.Downed")))
            {
                return;
            }
            ULyraHealthComponent::FindHealthComponent(GetOwner()).AddHealth(CCBuffData[MaxStacks - 1].RegenPerSec * GetCurrentTickInterval(), GetInstigator().GetOwner(), GetInstigator());
        }
    }

    // float 
    UFUNCTION(BlueprintOverride)
    void OnBuffApplied(const FBuffContext& Context)
    {
        auto NeonCharacter = Cast<ANeonCharacterBase>(GetOwner());
        if (IsValid(NeonCharacter))
        {
            int32 MaxStacks = Math::RoundToInt(GetCurrentStacks());
            // 设置一下最大值
            if (CCBuffData.Num() < MaxStacks)
            {
                MaxStacks = CCBuffData.Num();
            }


            NeonCharacter.SetCurrentDealtDamageMultiplier(CCBuffData[MaxStacks - 1].DamageBonus);
            
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnBuffRemoved(const FBuffContext& Context)
    {
        auto NeonCharacter = Cast<ANeonCharacterBase>(GetOwner());
        if (IsValid(NeonCharacter))
        {
            NeonCharacter.SetCurrentDealtDamageMultiplier(1.0f);
        }
    }

}
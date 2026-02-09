UCLASS(meta = (DisplayName = "Kill Self", Category = "NeonAI|Ability"))
class UNeonAIAbility_KillSelf : UNeonAIAbilityBase
{
    default bCheckTargetActor = false;
    default bCheckTargetInteractionComponent = false;

    default AbilityTags.AddTag(GameplayTags::AbilityTag_AI_Action_Skill_Active_Common_KillSelf);
    default AbilityTriggers.Add(FAbilityTriggerData());
    default AbilityTriggers[0].TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
    default AbilityTriggers[0].TriggerTag = UNeonAIAbilitySettings.GetDefaultObject().KillSelfAbilityTriggerTag;

    UPROPERTY(EditAnywhere, DisplayName = "默认自杀伤害类型", Category = "KillSelf", Meta = (Categories = "Damage"))
    FGameplayTag DefaultDamageTypeTag = GameplayTags::Damage_KillSelf;

    UFUNCTION(BlueprintOverride)
    void ActivateAbilityFromEvent(FGameplayEventData EventData)
    {
        FGameplayTag OverrideDamageTypeTag;

        for (auto& Tag : EventData.TargetTags.GameplayTags)
        {
            if (Tag.MatchesTag(GameplayTags::Damage))
            {
                OverrideDamageTypeTag = Tag;
                break;
            }
        }

        if (OverrideDamageTypeTag.IsValid())
        {
            ApplyDamageToSelf(OverrideDamageTypeTag);
            Log(f"NeonAIAbility_KillSelf::ActivateAbilityFromEvent {GetAvatarActorFromActorInfo().GetName()} DamageTypeOverride {OverrideDamageTypeTag.ToString()}");
        }
        else
        {
            ApplyDamageToSelf(DefaultDamageTypeTag);
        }
        EndAbility();
    }
    
    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        ApplyDamageToSelf(DefaultDamageTypeTag);
        EndAbility();
    }

    void ApplyDamageToSelf(FGameplayTag DamageTag)
    {
        auto Actor = GetAvatarActorFromActorInfo();
        ANeonAICharacter NeonAICharacter = Cast<ANeonAICharacter>(Actor);
        if (IsValid(NeonAICharacter) && NeonAICharacter.IsAlive() && DamageTag.IsValid())
        {
            FNeonDamageContext DamageContext;
            DamageContext.Damage = NeonAICharacter.GetMaxHealth();
            DamageContext.DamageTypeTag = DamageTag;
            DamageContext.Instigator = Actor;
            DamageContext.DamageCauser = Actor;
            FHitResult FakeHitResult(Actor, NeonAICharacter.Mesh, Actor.GetActorLocation(), Actor.GetActorForwardVector());
            DamageContext.DamageHitResult = FakeHitResult;
            DamageContext.DamageCauserExtendInfo.CauserOrigin = Actor.GetActorLocation();
            DamageContext.DamageCauserExtendInfo.DamageRadius = 500.f;
            FNeonDamageResult DamageResult = UNeonHitCommon::ApplyDamage(Actor, DamageContext);
            Log(f"NeonAIAbility_KillSelf::ApplyDamageToSelf {Actor.GetName()} DamageType {DamageTag.ToString()} DamageResult {DamageResult.bWasFatal}");
            if (!DamageResult.bWasFatal)
            {
                Error(f"NeonAIAbility_KillSelf::ApplyDamageToSelf {Actor.GetName()} ApplyDamage failed");
            }
        }
        else
        {
            Error(f"NeonAIAbility_KillSelf::ApplyDamageToSelf {Actor.GetName()} is not ANeonAICharacter or is not alive or DamageTag {DamageTag.ToString()} is not valid");
        }
    }   
}
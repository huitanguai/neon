UCLASS(meta = (DisplayName = " BT Task Melee"), NotBlueprintable)
class UNeonAIAbilityBTTaskMelee : UNeonAIAbilityMeleeBase
{
    default bEnableCommonDamageInfo = true;
    default AbilityTags.AddTag(GameplayTags::Ability_AI_Melee_BT);
}

UCLASS(meta = (DisplayName = "Ability Melee Attack", Category = "NeonAI | UseAbility"), HideCategories = "AbilityClass")
class UNeonAIBTTask_AbilityMeleeAttack : UNeonAIBTTask_UseAbilityByClass
{
    default AbilityClass = UNeonAIAbilityBTTaskMelee;
    default bCanGiveAbility = true;
}
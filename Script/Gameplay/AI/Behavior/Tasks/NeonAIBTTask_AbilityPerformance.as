UCLASS(meta = (DisplayName = "Ability Performance", Category = "NeonAI | UseAbility"), HideCategories = "Initialize AbilityClass DamageConfig")
class UNeonAIBTTask_AbilityPerformance : UNeonAIBTTask_UseAbilityByClass
{
    default AbilityClass = UNeonAIAbility_PlayMontage;
    default bCanGiveAbility = true;
}
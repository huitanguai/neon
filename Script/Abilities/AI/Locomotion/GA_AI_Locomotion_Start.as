UCLASS(meta = (DisplayName = "AI Locomotion Start", Category = "NeonAI|Ability|Locomotion"))
class UGA_AI_Locomotion_Start : UVMM_GameplayAbility_AI_Locomotion_Start
{
    default AbilityTags.AddTag(UNeonGameplayGlobalGameSetting::GetLocomotion_Status_Start_Tag());

}